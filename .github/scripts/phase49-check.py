#!/usr/bin/env python3
"""Conservative source and linked-instruction guards for the measured FAST paths.

Only reviewed, ELF-proven address relocations are ignored. Register allocation,
instruction selection, loop bounds, and other immediates remain visible. A
changed PC instruction sequence requires review.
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
KERNELS += [core + "SdFastCrc" + ram + "Send512"
            for core in ("pceRaw", "pceSwap", "ws") for ram in ("", "Ram")]
SUPPORT_FUNCTIONS = {"prefetchWordGBA(unsigned char*)"}
# Additional checks for the explicitly reviewed phase 53 retry only.
PHASE53_RETEST_BASE = "87397811d24c94e6af8813916482a6b501a47a5c"
NES_DB_PARSER = "static uint32_t __attribute__((noinline,noclone)) parseBoundedHexP53(const char* p) {\n  while (*p == ' ' || (uint8_t(*p) >= 9 && uint8_t(*p) <= 13)) ++p;\n  const bool negative = *p == '-';\n  if (negative || *p == '+') ++p;\n  if (*p == '0' && (uint8_t(p[1]) | 0x20) == 'x') p += 2;\n  uint32_t value = 0;\n  for (;;) {\n    uint8_t c = uint8_t(*p++);\n    uint8_t d = c - '0';\n    if (d > 9) {\n      d = (c | 0x20) - 'a';\n      if (d > 5) break;\n      d += 10;\n    }\n    value = (value << 4) | d;\n  }\n  return negative ? 0U - value : value;\n}"
NES_DB_EDITS = (
    ("entry->crc = strtoul(entry->crc_str, NULL, 16);", "entry->crc = parseBoundedHexP53(entry->crc_str);"),
    ("entry->crc512 = strtoul(entry->crc512_str, NULL, 16);", "entry->crc512 = parseBoundedHexP53(entry->crc512_str);"),
)
NES_RETEST_HOT = re.compile(r"^(?:readPRG|readCHR|read_prg_byte|read_chr_byte|read_NES|dump(?:PRG|CHR|BankPRG|BankCHR)\w*|dump\w*_NES|writePrgBankAndDump\w*_NES|writeChrBankAndDump\w*_NES|write_prg_byte|write_prg_pulsem2|setOuterPrg\w*_NES)\(")
NES_REQUIRED = {"readPRG(bool)", "readCHR(bool)", "read_prg_byte(unsigned int)", "read_chr_byte(unsigned int)", "read_NES(char const*, unsigned char const*, unsigned char, bool)"}
# Verified avr-libc 24-bit word-index jump-table helper from actual HW3/HW5 ELF.
NES_TABLE_HELPER_BYTES = bytes.fromhex("ee0fff1f881f8bbf0790f691e02d1994")
NES_SWITCH_LAYOUTS = {
    "readPRG(bool)": (397, bytes.fromhex("2d3881e0380738f4f9018827")),
    "readCHR(bool)": (273, bytes.fromhex("e13181e0f80730f48827")),
}

def reviewed_nes_db_delta(base, before, after, core_after):
    if base != PHASE53_RETEST_BASE or core_after.replace("\r\n", "\n").count(NES_DB_PARSER) != 1:
        return False
    expected = before
    for old, new in NES_DB_EDITS:
        if expected.count(old) != 1:
            return False
        expected = expected.replace(old, new)
    return after == expected

def nes_retest_hot(name):
    return bool(NES_RETEST_HOT.match(name)) and "::__" not in name

def nes_table_targets(text_address, text_bytes, table_address, count, start, length, by_address):
    offset = table_address - text_address
    if offset < 0 or offset + count * 2 > len(text_bytes):
        return None
    targets = []
    for word in struct.unpack_from("<" + str(count) + "H", text_bytes, offset):
        destination = word * 2
        kind = "direct"
        if not start <= destination < start + length:
            stub = destination - text_address
            if stub < 0 or stub + 4 > len(text_bytes):
                return None
            destination = absolute_jump(text_bytes[stub:stub + 4])
            kind = "single-jmp-trampoline"
        if destination is None or not start <= destination < start + length or destination not in by_address:
            return None
        targets.append((kind, destination - start))
    return targets

def nes_switch_operands(name, start, length, text_address, text_bytes, by_address, destination):
    # Only the two previously inspected mapper switches: verify the complete
    # bound/register sequence, the exact helper and each of its 397/273 targets.
    # No generic address masking, altered bounds, altered branch or jump width.
    layout = NES_SWITCH_LAYOUTS.get(symbol_name(name))
    if layout is None:
        return {}, []
    count, prefix = layout
    output, evidence = {}, []
    for address in range(start, start + length - 9, 2):
        instructions = [by_address.get(address + j) for j in (0, 2, 4, 6)]
        if not all(instructions):
            continue
        first, second, third, jump = instructions
        if [x[2] for x in instructions] != ["subi", "sbci", "sbci", "jmp"]:
            continue
        decoded = [byte_immediate(x[1], op) for x, op in zip(instructions[:3], ("subi", "sbci", "sbci"))]
        if any(x is None for x in decoded) or [x[0] for x in decoded] != [30, 31, 24]:
            continue
        offset = address - text_address
        if address - len(prefix) < start or text_bytes[offset-len(prefix):offset] != prefix:
            continue
        helper = absolute_jump(jump[1])
        if helper is None or destination(helper, start, length, name, "") != "__tablejump2__":
            continue
        helper_offset = helper - text_address
        if text_bytes[helper_offset:helper_offset + len(NES_TABLE_HELPER_BYTES)] != NES_TABLE_HELPER_BYTES:
            continue
        table_address = 2 * ((-sum(x[1] << (8 * j) for j, x in enumerate(decoded))) & 0xffffff)
        targets = nes_table_targets(text_address, text_bytes, table_address, count, start, length, by_address)
        if targets is None:
            continue
        digest = hashlib.sha256(json.dumps(targets, separators=(",", ":")).encode()).hexdigest()
        token = "nes-mapper-switch[" + str(count) + "]:" + digest
        for j, (register, _) in enumerate(decoded):
            output[address + 2*j] = "r" + str(register) + ", byte" + str(j) + "(" + token + ")"
        evidence.append({"function": name, "table_address": table_address, "entries": count, "targets_sha256": digest})
    return output, evidence

PC_HOT = re.compile(r"PcLink::(?:sendGba|sendMd|sendGeneric|sendCallback|sendCommonFast|sendFastCrc|sendCompactRetry|sendInlineRetry|sendLegacy|gbaRetryTransfer|gbaRetryMask|writePayloadBytes|writePrefetchedSpan|streamWrite)")
FRAME_SIGNATURE = "(unsigned long, unsigned char, bool, void (*)(unsigned long), void (*)(unsigned char*))"
CODE_POINTER_TARGETS = {"prefetchWordGBA(unsigned char*)", "PcLink::sendCommonFastFrame512" + FRAME_SIGNATURE}
CODE_POINTER_TARGETS.update("void PcLink::sendGbaRetryFrame<" + option + ">" + FRAME_SIGNATURE for option in ("1024u, false", "256u, true"))
CODE_POINTER_TARGETS.update("void PcLink::sendGbaCompactFastFrame<" + option + ">" + FRAME_SIGNATURE for option in ("false", "true"))
RETRY_TRANSFER = "PcLink::gbaRetryTransfer(unsigned char, unsigned long, void (*)(unsigned long), void (*)(unsigned char*), unsigned char, unsigned long*, void (*)(unsigned char), bool, void (*)(unsigned long), unsigned long (*)(unsigned long, unsigned long const*))"
SRAM_POINTER_CALLS = {
    "Serial": {"HardwareSerial::read()", "HardwareSerial::write(unsigned char)", "HardwareSerial::flush()", "HardwareSerial::available()"},
    "PcConsole": {"Print::println(__FlashStringHelper const*)"},
}


def read_json(path: Path):
    return json.loads(path.read_text(encoding="utf-8-sig"))


def write_json(path: Path, data):
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_text(json.dumps(data, indent=2) + "\n", encoding="utf-8")


def git(repo: Path, *args: str) -> bytes:
    return subprocess.check_output(["git", "-C", str(repo), *args])


def symbol_name(name: str) -> str:
    return re.sub(r"\.(constprop|isra|lto_priv)\.\d+", r".\1.N", name)


def elf_sections(path: Path):
    data = path.read_bytes()
    if data[:6] != b"\x7fELF\x01\x01":
        raise ValueError("Expected a little-endian ELF32 AVR file")
    header = struct.unpack_from("<16sHHIIIIIHHHHHH", data)
    sections = [struct.unpack_from("<10I", data, header[6] + index * header[11]) for index in range(header[12])]
    names = sections[header[13]]
    strings = data[names[4]:names[4] + names[5]]
    return data, sections, strings


def elf_text(path: Path):
    data, sections, strings = elf_sections(path)
    for section in sections:
        name = strings[section[0]:].split(b"\0", 1)[0]
        if name == b".text":
            return section[3], data[section[4]:section[4] + section[5]]
    raise ValueError("Missing ELF .text section")


def elf_code_ranges(path: Path):
    data, sections, _ = elf_sections(path)
    ranges = set()
    for section in sections:
        if section[1] != 2:  # SHT_SYMTAB
            continue
        for offset in range(section[4], section[4] + section[5], section[9]):
            _, address, size, info, _, index = struct.unpack_from("<IIIBBH", data, offset)
            # AVR libc prologue helpers can be STT_NOTYPE with an explicit size.
            # GCC debug labels are size zero in the ELF even though nm with
            # --size-sort synthesizes misleading lengths for them.
            if size and info & 15 in (0, 2) and index < len(sections) and sections[index][2] & 4:
                ranges.add((address, size))
    if not ranges:
        raise ValueError("No explicit ELF code symbol ranges")
    return ranges


def elf_sram_objects(path: Path):
    data, sections, section_names = elf_sections(path)
    objects = []
    for section in sections:
        if section[1] != 2:
            continue
        strings_section = sections[section[6]]
        strings = data[strings_section[4]:strings_section[4] + strings_section[5]]
        for offset in range(section[4], section[4] + section[5], section[9]):
            name_at, address, size, info, _, index = struct.unpack_from("<IIIBBH", data, offset)
            if not size or info & 15 != 1 or index >= len(sections):  # STT_OBJECT only.
                continue
            owner = sections[index]
            section_name = section_names[owner[0]:].split(b"\0", 1)[0]
            if section_name not in (b".data", b".bss", b".noinit") or not 0x800200 <= address < address + size <= 0x810000:
                continue
            name = strings[name_at:].split(b"\0", 1)[0].decode()
            objects.append((address - 0x800000, size, symbol_name(name)))
    return objects


def absolute_jump(raw: bytes):
    if len(raw) == 4:
        first, second = struct.unpack("<HH", raw)
        if first & 0xfe0e == 0x940c:  # AVR JMP, word address encoded in 22 bits.
            return 2 * (((first & 0x1f0) << 13) | ((first & 1) << 16) | second)
    return None


def call_target(address: int, raw: bytes, mnemonic: str):
    if mnemonic == "call" and len(raw) == 4:
        first, second = struct.unpack("<HH", raw)
        if first & 0xfe0e == 0x940e:
            return 2 * (((first & 0x1f0) << 13) | ((first & 1) << 16) | second)
    if mnemonic == "rcall" and len(raw) == 2:
        word = int.from_bytes(raw, "little")
        if word & 0xf000 == 0xd000:
            offset = word & 0xfff
            return address + 2 + 2 * (offset if offset < 0x800 else offset - 0x1000)
    return None


def byte_immediate(raw: bytes, opcode: str):
    if len(raw) == 2:
        word = int.from_bytes(raw, "little")
        if word & 0xf000 == {"ldi": 0xe000, "subi": 0x5000, "sbci": 0x4000}[opcode]:
            return 16 + ((word >> 4) & 15), ((word >> 4) & 0xf0) | (word & 15)
    return None


def ldi_value(raw: bytes, register: int):
    decoded = byte_immediate(raw, "ldi")
    return decoded[1] if decoded is not None and decoded[0] == register else None


def disassembly(path: Path, relocation_evidence=None, pointer_evidence=None, sram_evidence=None, nes_retest=False, nes_evidence=None):
    # Use sized nm ranges, not objdump headings: GCC 15 emits .LBB/.LBE
    # headings inside functions, including inside the protected byte loops.
    ranges = elf_code_ranges(path.with_name("firmware.elf"))
    objects = elf_sram_objects(path.with_name("firmware.elf"))
    symbols = []
    for line in path.with_name("avr-nm.txt").read_text(encoding="utf-8-sig").splitlines():
        match = re.match(r"^([0-9a-fA-F]+)\s+([0-9a-fA-F]+)\s+(\w)\s+(.+)$", line.strip())
        if (match and match[3] in ("t", "T", "w", "W")
                and (int(match[1], 16), int(match[2], 16)) in ranges
                and not match[4].startswith(".") and not any(ord(char) < 32 for char in match[4])):
            symbols.append((int(match[1], 16), int(match[2], 16), match[4]))
    protected = [(start, length, name) for start, length, name in symbols
                 if name in KERNELS or name in SUPPORT_FUNCTIONS or (PC_HOT.search(name) and "::__" not in name) or (nes_retest and nes_retest_hot(name))]
    instructions = []
    for line in path.read_text(encoding="utf-8-sig").splitlines():
        insn = re.match(r"^\s*([0-9a-fA-F]+):\s+((?:(?:[0-9a-fA-F]{2})\s+)+)(\S+)\s*(.*)$", line)
        if insn:
            address, raw_bytes, mnemonic, operands = insn.groups()
            instructions.append((int(address, 16), bytes.fromhex(raw_bytes), mnemonic, operands))
    text_address, text_bytes = elf_text(path.with_name("firmware.elf"))
    by_address = {item[0]: item for item in instructions}
    def sram_reference(address):
        matches = {(name, size, address - start) for start, size, name in objects if start <= address < start + size}
        if len(matches) != 1:
            return None
        name, size, offset = next(iter(matches))
        return name, size, offset, "sram(" + name + "+" + hex(offset) + ";size=" + str(size) + ")"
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
        # An unresolved/ambiguous local label must not make two different
        # callees appear equal. Keep the address so relocation needs review.
        return "unresolved@" + hex(address) + ":" + symbol_name(annotated)
    functions = {}
    for start, length, name in protected:
        if name in functions:
            raise ValueError("Ambiguous protected function: " + name)
        code = []
        prologue_operands = {}
        for address, raw, mnemonic, _ in instructions:
            if not start <= address < start + length or mnemonic != "ldi" or ldi_value(raw, 30) is None:
                continue
            second, jump = by_address.get(address + 2), by_address.get(address + 4)
            if not second or not jump or second[2] != "ldi" or ldi_value(second[1], 31) is None or jump[2] not in ("jmp", "rjmp"):
                continue
            target = absolute_jump(jump[1])
            if jump[2] == "rjmp" and len(jump[1]) == 2:
                word = int.from_bytes(jump[1], "little")
                if word & 0xf000 == 0xc000:
                    offset = word & 0xfff
                    target = jump[0] + 2 + 2 * (offset if offset < 0x800 else offset - 0x1000)
            if target is None:
                continue
            helper = destination(target, start, length, name, "")
            if not re.fullmatch(r"__prologue_saves__(?:\+0x[0-9a-f]+)?", helper):
                continue
            following = jump[0] + len(jump[1])
            loaded = 2 * (ldi_value(raw, 30) | (ldi_value(second[1], 31) << 8))
            if not start <= following < start + length:
                continue
            kind = "direct" if loaded == following else None
            if kind is None and text_address <= loaded and loaded + 4 <= text_address + len(text_bytes):
                stub = text_bytes[loaded - text_address:loaded - text_address + 4]
                if absolute_jump(stub) == following:
                    kind = "single-jmp-trampoline"
            if kind is None:
                continue
            # Only the Z pair feeding the actual shared prologue is replaced.
            # X's frame size, helper entry offset, and all jump opcodes remain.
            token = "prologue-return[" + kind + "]:" + symbol_name(name) + "+" + hex(following - start)
            prologue_operands[address] = "r30, lo8(" + token + ")"
            prologue_operands[address + 2] = "r31, hi8(" + token + ")"
            if relocation_evidence is not None:
                relocation_evidence.append({"function": name, "pair_address": address, "loaded_byte_address": loaded,
                                            "return_byte_address": following, "helper": helper, "kind": kind})
        pointer_operands = {}
        if nes_retest:
            operands, evidence = nes_switch_operands(name, start, length, text_address, text_bytes, by_address, destination)
            pointer_operands.update(operands)
            if nes_evidence is not None:
                nes_evidence.extend(evidence)
        if symbol_name(name) in (RETRY_TRANSFER, RETRY_TRANSFER + " [clone .constprop.N]"):
            for address, raw, mnemonic, _ in instructions:
                if not start <= address < start + length or mnemonic not in ("ldi", "subi") or address in prologue_operands:
                    continue
                first = byte_immediate(raw, mnemonic)
                second = by_address.get(address + 2)
                expected = "ldi" if mnemonic == "ldi" else "sbci"
                if first is None or first[0] % 2 or not second or second[2] != expected:
                    continue
                high = byte_immediate(second[1], expected)
                if high is None or high[0] != first[0] + 1 or address + 4 > start + length:
                    continue
                loaded = 2 * (first[1] | (high[1] << 8))
                targets = {(symbol_name(target_name), size) for target_start, size, target_name in symbols
                           if target_start == loaded and symbol_name(target_name) in CODE_POINTER_TARGETS}
                if len(targets) != 1:
                    continue
                target_name, target_size = next(iter(targets))
                token = "pm(" + target_name + ";size=" + str(target_size) + ")"
                pointer_operands[address] = "r" + str(first[0]) + ", lo8(" + token + ")"
                pointer_operands[address + 2] = "r" + str(high[0]) + ", hi8(" + token + ")"
                if pointer_evidence is not None:
                    pointer_evidence.append({"function": name, "pair_address": address, "opcode": mnemonic,
                                             "register_pair": [first[0], high[0]], "target": target_name,
                                             "target_byte_address": loaded, "target_size": target_size})
        for address, raw, mnemonic, _ in instructions:
            if not start <= address < start + length or mnemonic != "ldi" or ldi_value(raw, 24) is None:
                continue
            second, call = by_address.get(address + 2), by_address.get(address + 4)
            if not second or second[2] != "ldi" or ldi_value(second[1], 25) is None or not call or call[0] + len(call[1]) > start + length:
                continue
            target = call_target(call[0], call[1], call[2])
            if target is None:
                continue
            loaded = ldi_value(raw, 24) | (ldi_value(second[1], 25) << 8)
            reference = sram_reference(loaded)
            if reference is None or reference[2] != 0 or reference[0] not in SRAM_POINTER_CALLS:
                continue
            callee = destination(target, start, length, name, "")
            if callee not in SRAM_POINTER_CALLS[reference[0]]:
                continue
            pointer_operands[address] = "r24, lo8(" + reference[3] + ")"
            pointer_operands[address + 2] = "r25, hi8(" + reference[3] + ")"
            if sram_evidence is not None:
                sram_evidence.append({"function": name, "instruction_address": address, "kind": "this-pointer",
                                      "target_byte_address": loaded, "symbol": reference[0], "size": reference[1], "offset": 0, "callee": callee})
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
            if address in prologue_operands:
                operands = prologue_operands[address]
            elif address in pointer_operands:
                operands = pointer_operands[address]
            elif mnemonic in ("lds", "sts") and len(raw_bytes) == 4:
                first, loaded = struct.unpack("<HH", raw_bytes)
                expected = 0x9000 if mnemonic == "lds" else 0x9200
                reference = sram_reference(loaded) if first & 0xfe0f == expected else None
                if reference is not None:
                    register = "r" + str((first >> 4) & 31)
                    operands = register + ", " + reference[3] if mnemonic == "lds" else reference[3] + ", " + register
                    if sram_evidence is not None:
                        sram_evidence.append({"function": name, "instruction_address": address, "kind": mnemonic,
                                              "target_byte_address": loaded, "symbol": reference[0], "size": reference[1], "offset": reference[2]})
                else:
                    operands = operands.split(";", 1)[0].strip()
            elif target and target_address and (mnemonic in ("call", "jmp", "rcall", "rjmp") or mnemonic.startswith("br")):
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
    reviewed_exceptions = []
    for path in paths:
        if path == "Cart_Reader/NES.ino" and base == "264575791b65eae359ee15e39115f38e8a4166ea" and head == "496f2fd3321ef17368a3598073ecce6c69da09ce":
            # The immutable reviewed speed candidate adds only a seek in getMapping.
            old_nes = git(repo, "show", base + ":" + path).decode().replace("\r\n", "\n")
            new_nes = git(repo, "show", head + ":" + path).decode().replace("\r\n", "\n")
            anchor = "    if (database.isPc()) database.findRecord(1, crcStr, differentCrc ? crcStrAlt : nullptr);\n"
            insertion = """    else {
      // Keep the legacy exclusion of the all-FF PRG block CRC.
      const char* first = oldcrc32 != 0xBD7BC39F ? crcStr : crcStrAlt;
      const char* second = differentCrc && oldcrc32 != 0xBD7BC39F && oldcrc32MMC3 != 0xBD7BC39F ? crcStrAlt : nullptr;
      seekInitialDbP52(database, sdBuffer, sizeof(sdBuffer), P52_NES, first, second);
    }
"""
            if old_nes.count(anchor) == 1 and new_nes == old_nes.replace(anchor, anchor + insertion):
                reviewed_exceptions.append("FAST14 initial DB experiment: exact reviewed getMapping seek insertion only; all NES ROM read paths unchanged in source")
                continue
        if path == "Cart_Reader/NES.ino" and base == PHASE53_RETEST_BASE:
            old_nes = git(repo, "show", base + ":" + path).decode()
            new_nes = git(repo, "show", head + ":" + path).decode()
            new_core = git(repo, "show", head + ":Cart_Reader/Cart_Reader.ino").decode()
            if reviewed_nes_db_delta(base, old_nes, new_nes, new_core):
                reviewed_exceptions.append("Phase53 retry: only two bounded database CRC parsing calls; all other NES source identical; additional linked NES checks required")
                continue
        if (not path.startswith("Cart_Reader/") or path.endswith("/Config.h")
                or path.rsplit("/", 1)[-1] in {"NES.ino", "NesOuterBanks.h", "NesSimpleBankRecipes.h",
                                                "PcePcRom.h", "WsPcRom.h", "PceWsRomFast.h"}
                or path.endswith(".S")):
            forbidden.append(path)
        elif re.search(r"(?:Avr\.S|/Sd[^/]*\.(?:h|cpp)|/(?:Gba|Snes)Sd[^/]*\.(?:h|cpp))$", path):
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
    callback_begin = "static inline __attribute__((always_inline)) uint16_t prefetchWordValueGBA() {"
    callback_end = "// Mode 38 direct call:"
    def callback_region(commit):
        source = git(repo, "show", commit + ":Cart_Reader/GBA.ino").decode().replace("\r\n", "\n")
        start = source.index(callback_begin)
        return source[start:source.index(callback_end, start)]
    if callback_region(base) != callback_region(head):
        forbidden.append("GBA.ino: prefetchWordValueGBA and prefetchWordGBA ROM callback")
    for path in ("Cart_Reader/PCE.ino", "Cart_Reader/WS.ino"):
        if path in paths:
            forbidden.append(path + ": recently validated PCE/WS speed path")
    return {"status": "ok" if not forbidden else "changed_protected_source", "violations": forbidden, "changed_paths": paths, "reviewed_exceptions": reviewed_exceptions}


def inspect(directory: Path, nes_retest=False):
    size = read_json(directory / "size.json")
    prologue_returns = []
    code_pointers = []
    sram_references = []
    nes_evidence = []
    functions = disassembly(directory / "avr-objdump.txt", prologue_returns, code_pointers, sram_references, nes_retest, nes_evidence)
    protected = {name: code for name, code in functions.items() if name in KERNELS or name in SUPPORT_FUNCTIONS or (PC_HOT.search(name) and "::__" not in name) or (nes_retest and nes_retest_hot(name))}
    required = KERNELS
    if size.get("feature_profile"):
        enabled = set(size["enabled_cores"])
        if "GBX" not in enabled:
            raise ValueError("Feature profile must keep GBX protection")
        prefixes = {"gba", "gb", "sdTight"}
        for core, names in {"SNES": ("snes",), "MD": ("md",), "N64": ("n64",),
                            "PCE": ("pceRaw", "pceSwap"), "WS": ("ws",)}.items():
            if core in enabled:
                prefixes.update(names)
        required = [name for name in KERNELS if any(name.startswith(prefix) for prefix in prefixes)]
    missing = [name for name in required if name not in functions] if size["board"] == "HW3" else []
    missing_support = sorted(SUPPORT_FUNCTIONS - functions.keys())
    missing_nes = sorted(NES_REQUIRED - {symbol_name(name) for name in functions}) if nes_retest else []
    if nes_retest and sorted((symbol_name(e['function']), e['entries']) for e in nes_evidence) != sorted((name, count) for name, (count, _) in NES_SWITCH_LAYOUTS.items()):
        missing_nes.append('verified PRG/CHR mapper jump tables')
    tables = []
    for line in (directory / "avr-nm.txt").read_text(encoding="utf-8-sig").splitlines():
        match = re.match(r"^([0-9a-fA-F]+)\s+([0-9a-fA-F]+)\s+(\w)\s+(.+)$", line.strip())
        if match and "gbaRepairCrc32Table" in match[4]:
            tables.append({"address": int(match[1], 16), "size": int(match[2], 16), "name": match[4]})
    table_ok = len(tables) == 1 and tables[0]["size"] == 1024 and tables[0]["address"] + 1024 <= 0x10000
    if size["board"] == "HW3":
        table_ok = table_ok and tables[0]["address"] % 256 == 0 if tables else False
    pc_count = sum(bool(PC_HOT.search(name)) for name in protected)
    report = {"status": "ok" if not missing and not missing_support and not missing_nes and table_ok and pc_count else "invalid_fast_build",
              "board": size["board"], "commit": size["commit"], "missing_kernels": missing,
              "missing_support_functions": missing_support,
              "missing_nes_functions": missing_nes, "nes_switch_tables": nes_evidence,
              "crc32_tables": tables, "crc32_table_valid": table_ok, "pc_functions": pc_count,
              "prologue_returns": prologue_returns,
              "known_code_pointers": code_pointers,
              "sram_references": sram_references,
              "functions": protected,
              "digests": {name: hashlib.sha256("\n".join(code).encode()).hexdigest() for name, code in protected.items()}}
    write_json(directory / "protected.json", report)
    return report


def normalize_reviewed_nes_literals(directory, functions):
    # Only five reviewed constant string arguments in three named NES
    # functions. Each immediate must decode to the exact NUL-terminated
    # .data string and be consumed by the exact previously reviewed call
    # sequence. Keep all register numbers, opcodes and call widths.
    raw, sections, names = elf_sections(directory / "firmware.elf")
    data_sections = [s for s in sections if names[s[0]:].split(b"\0", 1)[0] == b".data"]
    if len(data_sections) != 1:
        raise ValueError("Missing unique ELF .data section")
    section = data_sections[0]
    origin = section[3] - 0x800000
    data = raw[section[4]:section[4]+section[5]]
    evidence = []
    normalized = dict(functions)

    def call_is(line, callee):
        return bool(re.fullmatch(r"(?:call|rcall) <" + re.escape(callee) + r">", line))

    def pointer(code, index, register, literal):
        if index < 0 or index + 1 >= len(code):
            return None
        low = re.fullmatch(r"ldi r" + str(register) + r", 0x([0-9A-Fa-f]{2})", code[index])
        high = re.fullmatch(r"ldi r" + str(register+1) + r", 0x([0-9A-Fa-f]{2})", code[index+1])
        if not low or not high:
            return None
        address = int(low[1], 16) | (int(high[1], 16) << 8)
        offset = address-origin
        expected = literal.encode("ascii") + b"\0"
        if offset < 0 or offset + len(expected) > len(data) or data[offset:offset+len(expected)] != expected:
            return None
        return address

    def replace(code, name, index, register, literal, callee):
        address = pointer(code, index, register, literal)
        if address is None:
            raise ValueError("Reviewed NES literal not proven: " + name + " / " + literal)
        evidence.append({"function": name, "instruction_index": index, "register_pair": [register, register+1],
                         "address": address, "literal": literal, "callee": callee})
        code[index] = "ldi r" + str(register) + ", lo8(data-literal:" + literal + ")"
        code[index+1] = "ldi r" + str(register+1) + ", hi8(data-literal:" + literal + ")"

    for function, literal in (("readCHR(bool)", "CHR"), ("readPRG(bool)", "PRG")):
        candidates = [n for n in normalized if symbol_name(n) == function]
        if len(candidates) != 1:
            raise ValueError("Missing unique reviewed NES function: " + function)
        name = candidates[0]
        code = normalized[name] = list(normalized[name])
        callee = "createNewFile(char const*, char const*) [clone .constprop.N]"
        sites = [i for i in range(len(code)-4) if pointer(code, i, 22, literal) is not None
                 and code[i+2:i+4] == ["movw r24, r28", "adiw r24, 0x01"]
                 and call_is(code[i+4], callee)]
        if len(sites) != 1:
            raise ValueError("Unexpected NES file-create literal site: " + function)
        replace(code, name, sites[0], 22, literal, callee)

    function = "read_NES(char const*, unsigned char const*, unsigned char, bool)"
    candidates = [n for n in normalized if symbol_name(n) == function]
    if len(candidates) != 1:
        raise ValueError("Missing unique reviewed NES function: " + function)
    name = candidates[0]
    code = normalized[name] = list(normalized[name])
    callee = "createFolderAndOpenFile(char const*, char const*, char const*, char const*)"
    sites = [i for i in range(len(code)-4) if pointer(code, i, 22, "ROM") is not None
             and pointer(code, i+2, 24, "NES") is not None and call_is(code[i+4], callee)]
    if len(sites) != 1:
        raise ValueError("Unexpected NES folder literal site")
    replace(code, name, sites[0], 22, "ROM", callee)
    replace(code, name, sites[0]+2, 24, "NES", callee)
    callee = "compareCRC(char const*, unsigned long, bool, int) [clone .isra.N]"
    sites = [i for i in range(len(code)-2) if pointer(code, i, 24, "nes.txt") is not None and call_is(code[i+2], callee)]
    if len(sites) != 1:
        raise ValueError("Unexpected NES CRC database literal site")
    replace(code, name, sites[0], 24, "nes.txt", callee)
    return normalized, evidence


def compare(before: Path, after: Path, output: Path):
    left_size, right_size = read_json(before / "size.json"), read_json(after / "size.json")
    if left_size.get("feature_profile") or right_size.get("feature_profile"):
        for field in ("feature_profile", "enabled_cores", "board", "profile", "config_sha256"):
            if left_size.get(field) != right_size.get(field):
                raise ValueError("Feature comparison identity mismatch: " + field)
    # Retest is anchored to the immutable phase53 result and only extends,
    # never replaces, the old protected function comparisons.
    nes_retest = left_size["commit"] in {PHASE53_RETEST_BASE, "264575791b65eae359ee15e39115f38e8a4166ea"} and "NES" in left_size.get("enabled_cores", [])
    left, right = inspect(before, nes_retest), inspect(after, nes_retest)
    literal_evidence = {}
    if left_size["commit"] == "264575791b65eae359ee15e39115f38e8a4166ea" and right_size["commit"] == "496f2fd3321ef17368a3598073ecce6c69da09ce" and left_size["profile"] == right_size["profile"] == "fast14-v1-gba1-none" and nes_retest:
        for field in ("board", "enabled_cores", "config_sha256", "compiler", "flags", "linker_flags"):
            if left_size.get(field) != right_size.get(field):
                raise ValueError("Reviewed literal relocation identity mismatch: " + field)
        left["functions"], literal_evidence["base"] = normalize_reviewed_nes_literals(before, left["functions"])
        right["functions"], literal_evidence["head"] = normalize_reviewed_nes_literals(after, right["functions"])
    changes, kernel_changes, pc_changes, support_changes, nes_changes = [], [], [], [], []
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
            (kernel_changes if name in KERNELS else support_changes if name in SUPPORT_FUNCTIONS else nes_changes if nes_retest and nes_retest_hot(name) else pc_changes).append(name)
    output.mkdir(parents=True, exist_ok=True)
    (output / "protected.asm.diff").write_text("\n".join(changes) + "\n", encoding="utf-8")
    report = {"status": "ok" if left["status"] == right["status"] == "ok" and not changes else "review_required",
              "baseline": left["commit"], "head": right["commit"], "kernel_changes": kernel_changes,
              "pc_changes": pc_changes, "baseline_build_valid": left["status"] == "ok", "head_build_valid": right["status"] == "ok",
              "support_changes": support_changes,
              "nes_retest": nes_retest, "nes_changes": nes_changes,
              "reviewed_nes_literal_relocations": literal_evidence,
              "compared_nes_function_count": sum(nes_retest_hot(name) for name in left["functions"]),
              "nes_switch_tables_base": left["nes_switch_tables"], "nes_switch_tables_head": right["nes_switch_tables"],
              "missing_nes_base": left["missing_nes_functions"], "missing_nes_head": right["missing_nes_functions"],
              "compared_kernel_count": sum(name in KERNELS for name in left["functions"]),
              "compared_pc_function_count": left["pc_functions"],
              "compared_support_function_count": sum(name in SUPPORT_FUNCTIONS for name in left["functions"]),
              "note": "Resolved branches, LTO clone numbering, ELF-proven prologue returns, six reviewed code pointers in gbaRetryTransfer, and explicit SRAM object references are normalized. SRAM LDI is limited to Serial/PcConsole this pointers immediately consumed by reviewed calls. Direct/trampoline kind, symbol identity/size/offset, other operands and all opcodes remain visible."}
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
