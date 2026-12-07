#!/usr/bin/env python3
"""Conservative source and linked-instruction guards for the measured FAST paths.

Address-only branch relocation is ignored. Register allocation, instruction
selection, loop bounds, and immediates remain visible. A changed PC instruction
sequence requires review and is never silently treated as speed-equivalent.
"""
from __future__ import annotations

import argparse
import difflib
import hashlib
import json
import re
import struct
import subprocess
from pathlib import Path


KERNELS = [core + "SdFastCrc" + ram + "Send512"
           for core in ("gba", "snes", "gb", "md", "n64") for ram in ("", "Ram")]
KERNELS += ["sdTightGbaReturn", "sdTightPairReturn"]
PC_HOT = re.compile(r"PcLink::(?:sendGba|sendMd|sendGeneric|sendCallback|sendCommonFast|sendFastCrc|sendCompactRetry|sendInlineRetry|sendLegacy|gbaRetryTransfer|gbaRetryMask|writePayloadBytes|writePrefetchedSpan|streamWrite)")


def read_json(path: Path):
    return json.loads(path.read_text(encoding="utf-8-sig"))


def write_json(path: Path, data):
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_text(json.dumps(data, indent=2) + "\n", encoding="utf-8")


def git(repo: Path, *args: str) -> bytes:
    return subprocess.check_output(["git", "-C", str(repo), *args])


def symbol_name(name: str) -> str:
    return re.sub(r"\.(constprop|isra|lto_priv)\.\d+", r".\1.N", name)


def elf_text(path: Path):
    data = path.read_bytes()
    if data[:6] != b"\x7fELF\x01\x01":
        raise ValueError("Expected a little-endian ELF32 AVR file")
    header = struct.unpack_from("<16sHHIIIIIHHHHHH", data)
    sections = [struct.unpack_from("<10I", data, header[6] + index * header[11]) for index in range(header[12])]
    names = sections[header[13]]
    strings = data[names[4]:names[4] + names[5]]
    for section in sections:
        name = strings[section[0]:].split(b"\0", 1)[0]
        if name == b".text":
            return section[3], data[section[4]:section[4] + section[5]]
    raise ValueError("Missing ELF .text section")


def disassembly(path: Path):
    # Use sized nm ranges, not objdump headings: GCC 15 emits .LBB/.LBE
    # headings inside functions, including inside the protected byte loops.
    symbols = []
    for line in path.with_name("avr-nm.txt").read_text(encoding="utf-8-sig").splitlines():
        match = re.match(r"^([0-9a-fA-F]+)\s+([0-9a-fA-F]+)\s+(\w)\s+(.+)$", line.strip())
        if match and match[3] in ("t", "T", "w", "W") and not match[4].startswith(".L"):
            symbols.append((int(match[1], 16), int(match[2], 16), match[4]))
    protected = [(start, length, name) for start, length, name in symbols
                 if name in KERNELS or (PC_HOT.search(name) and "::__" not in name)]
    instructions = []
    for line in path.read_text(encoding="utf-8-sig").splitlines():
        insn = re.match(r"^\s*([0-9a-fA-F]+):\s+((?:(?:[0-9a-fA-F]{2})\s+)+)(\S+)\s*(.*)$", line)
        if insn:
            address, raw_bytes, mnemonic, operands = insn.groups()
            instructions.append((int(address, 16), bytes.fromhex(raw_bytes), mnemonic, operands))
    text_address, text_bytes = elf_text(path.with_name("firmware.elf"))
    def destination(address, current_start, current_length, current_name, annotated):
        if current_start <= address < current_start + current_length:
            return symbol_name(current_name) + "+" + hex(address - current_start)
        exact = [(size, name) for start, size, name in symbols if start == address]
        within = [(size, name, address - start) for start, size, name in symbols if start <= address < start + size]
        if exact:
            return symbol_name(max(exact)[1])
        if within:
            _, name, offset = min(within)
            return symbol_name(name) + "+" + hex(offset)
        return symbol_name(annotated)
    functions = {}
    for start, length, name in protected:
        if name in functions:
            raise ValueError("Ambiguous protected function: " + name)
        code = []
        cursor = start
        def omitted_zeroes(end):
            nonlocal cursor
            if end == cursor:
                return
            raw = text_bytes[cursor - text_address:end - text_address]
            if end < cursor or len(raw) != end - cursor or len(raw) % 2 or any(raw):
                raise ValueError("Incomplete disassembly in " + name + " at " + hex(cursor))
            # Older -d-only artifacts can suppress a run of zero instructions.
            # Restore only ELF-proven AVR NOP words; new builds use -d -z.
            code.extend(["nop "] * (len(raw) // 2))
            cursor = end
        for address, raw_bytes, mnemonic, operands in instructions:
            if not start <= address < start + length:
                continue
            omitted_zeroes(address)
            if text_bytes[address - text_address:address - text_address + len(raw_bytes)] != raw_bytes:
                raise ValueError("Disassembly bytes differ from the ELF in " + name)
            if address + len(raw_bytes) > start + length:
                raise ValueError("Instruction crosses the sized function boundary in " + name)
            target = re.search(r"<(.+)>", operands)
            target_address = re.search(r";\s*0x([0-9a-fA-F]+)", operands)
            if target and target_address and (mnemonic in ("call", "jmp", "rcall", "rjmp") or mnemonic.startswith("br")):
                operands = "<" + destination(int(target_address[1], 16), start, length, name, target[1]) + ">"
            else:
                operands = operands.split(";", 1)[0].strip()
            code.append(mnemonic + " " + re.sub(r"\s+", " ", operands))
            cursor = address + len(raw_bytes)
        omitted_zeroes(start + length)
        if not code:
            raise ValueError("Protected function has no parsed instructions: " + name)
        functions[name] = code
    return functions


def source_guard(repo: Path, base: str, head: str):
    paths = git(repo, "diff", "--name-only", base, head).decode().splitlines()
    forbidden = []
    for path in paths:
        if not path.startswith("Cart_Reader/") or path.endswith("/Config.h"):
            forbidden.append(path)
        elif re.search(r"(?:Avr\.S|/Sd[^/]*\.(?:h|cpp)|/GbaSd[^/]*\.(?:h|cpp))$", path):
            forbidden.append(path)
    before = git(repo, "show", base + ":Cart_Reader/PcStorage.cpp").decode().replace("\r\n", "\n")
    after = git(repo, "show", head + ":Cart_Reader/PcStorage.cpp").decode().replace("\r\n", "\n")
    regions = [
        ("2M send, receive, retry and CRC paths", "static uint32_t gbaPayloadUs;", "bool enterDumpBaud()"),
        ("CRC16 table and frame header", "static const uint16_t crcByte[256]", "void stop()"),
        ("frame payload and trailer", "static uint16_t __attribute__((noinline)) writePayloadBytes(", "uint16_t call("),
        ("prefetched and ordinary stream payload", "static uint16_t __attribute__((noinline)) writePrefetchedSpan(", "bool streamCheckpoint("),
    ]
    for label, begin, end in regions:
        def region(text):
            start = text.index(begin)
            return text[start:text.index(end, start)]
        if region(before) != region(after):
            forbidden.append("PcStorage.cpp: " + label)
    return {"status": "ok" if not forbidden else "changed_protected_source", "violations": forbidden, "changed_paths": paths}


def inspect(directory: Path):
    size = read_json(directory / "size.json")
    functions = disassembly(directory / "avr-objdump.txt")
    protected = {name: code for name, code in functions.items() if name in KERNELS or (PC_HOT.search(name) and "::__" not in name)}
    missing = [name for name in KERNELS if name not in functions] if size["board"] == "HW3" else []
    tables = []
    for line in (directory / "avr-nm.txt").read_text(encoding="utf-8-sig").splitlines():
        match = re.match(r"^([0-9a-fA-F]+)\s+([0-9a-fA-F]+)\s+(\w)\s+(.+)$", line.strip())
        if match and "gbaRepairCrc32Table" in match[4]:
            tables.append({"address": int(match[1], 16), "size": int(match[2], 16), "name": match[4]})
    table_ok = len(tables) == 1 and tables[0]["size"] == 1024 and tables[0]["address"] + 1024 <= 0x10000
    if size["board"] == "HW3":
        table_ok = table_ok and tables[0]["address"] % 256 == 0 if tables else False
    pc_count = sum(bool(PC_HOT.search(name)) for name in protected)
    report = {"status": "ok" if not missing and table_ok and pc_count else "invalid_fast_build",
              "board": size["board"], "commit": size["commit"], "missing_kernels": missing,
              "crc32_tables": tables, "crc32_table_valid": table_ok, "pc_functions": pc_count,
              "functions": protected,
              "digests": {name: hashlib.sha256("\n".join(code).encode()).hexdigest() for name, code in protected.items()}}
    write_json(directory / "protected.json", report)
    return report


def compare(before: Path, after: Path, output: Path):
    left, right = inspect(before), inspect(after)
    changes, kernel_changes, pc_changes = [], [], []
    def grouped(functions):
        groups = {}
        for name, code in functions.items():
            groups.setdefault(symbol_name(name), []).append(code)
        return {name: [line for index, code in enumerate(sorted(codes)) for line in (["variant " + str(index)] + code)]
                for name, codes in groups.items()}
    old_groups, new_groups = grouped(left["functions"]), grouped(right["functions"])
    for name in sorted(set(old_groups) | set(new_groups)):
        old, new = old_groups.get(name, []), new_groups.get(name, [])
        if old != new:
            changes += list(difflib.unified_diff(old, new, fromfile="base: " + name, tofile="head: " + name, lineterm=""))
            (kernel_changes if name in KERNELS else pc_changes).append(name)
    output.mkdir(parents=True, exist_ok=True)
    (output / "protected.asm.diff").write_text("\n".join(changes) + "\n", encoding="utf-8")
    report = {"status": "ok" if left["status"] == right["status"] == "ok" and not changes else "review_required",
              "baseline": left["commit"], "head": right["commit"], "kernel_changes": kernel_changes,
              "pc_changes": pc_changes, "baseline_build_valid": left["status"] == "ok", "head_build_valid": right["status"] == "ok",
              "compared_kernel_count": sum(name in KERNELS for name in left["functions"]),
              "compared_pc_function_count": left["pc_functions"],
              "note": "Only branch destination addresses and LTO clone numbering are normalized. Every other instruction operand is retained."}
    write_json(output / "protected-comparison.json", report)
    return report


def main():
    parser = argparse.ArgumentParser()
    sub = parser.add_subparsers(dest="command", required=True)
    p = sub.add_parser("inspect"); p.add_argument("directory", type=Path)
    p = sub.add_parser("compare"); p.add_argument("before", type=Path); p.add_argument("after", type=Path); p.add_argument("output", type=Path)
    p = sub.add_parser("source"); p.add_argument("repo", type=Path); p.add_argument("base"); p.add_argument("head"); p.add_argument("output", type=Path)
    args = parser.parse_args()
    if args.command == "inspect":
        report = inspect(args.directory)
    elif args.command == "compare":
        report = compare(args.before, args.after, args.output)
    else:
        report = source_guard(args.repo, args.base, args.head)
        write_json(args.output, report)
    print(json.dumps({k: v for k, v in report.items() if k not in ("functions", "digests")}))
    raise SystemExit(0 if report["status"] == "ok" else 1)


if __name__ == "__main__":
    main()
