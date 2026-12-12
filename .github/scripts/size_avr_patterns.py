"""Read measured AVR instructions, keeping symbol bounds and register constraints."""
import re
from collections import defaultdict
from dataclasses import dataclass, field


@dataclass(frozen=True)
class Instruction:
    addr: int
    size: int
    op: str
    args: str
    target: int | None = None


@dataclass
class Routine:
    name: str
    addr: int
    size: int
    code: list = field(default_factory=list)
    entries: set = field(default_factory=set)


LABEL = re.compile(r"^([0-9a-fA-F]+) <(.+)>:$")
INS = re.compile(r"^\s*([0-9a-fA-F]+):\s+((?:[0-9a-fA-F]{2}\s+)+)(\w+)\s*(.*)$")
REG = re.compile(r"\br(\d+)\b")
# SREG is implicit. Exclude I/O, memory, stack, jumps, skip instructions and calls.
ALU = set("mov movw ldi add adc adiw sub subi sbc sbci sbiw eor and andi or ori lsl lsr asr rol ror swap com neg inc dec cp cpc cpi".split())


def load_elf(directory, prefix):
    symbols = {}
    code_sizes = {}
    for row in (directory / f"{prefix}-nm.txt").read_text(encoding="utf-8").splitlines():
        fields = row.rsplit(None, 3)
        if len(fields) != 4 or not fields[2].isdecimal() or not fields[3].isdecimal():
            continue
        name, kind, addr, size = fields
        if int(size):
            symbols[name] = (kind, int(addr), int(size))
            if kind in "tTwW":
                code_sizes[int(addr)] = max(int(size), code_sizes.get(int(addr), 0))
    routines, local_names, targets = {}, set(), set()
    routine = None
    path = directory / f"{prefix}-disassembly.txt"
    with path.open(encoding="utf-8", errors="replace") as lines:
        for line in lines:
            label = LABEL.match(line.rstrip())
            if label:
                addr, name = int(label[1], 16), label[2]
                if "(" in name and ")::" in name:
                    local_names.add(name.split("(")[0])
                elif addr in code_sizes and re.match(r"^[\w:~]+\(", name):
                    routine = Routine(name.split("(")[0], addr, code_sizes[addr])
                    routines[addr] = routine
                continue
            if routine is None:
                continue
            ins = INS.match(line.rstrip())
            if not ins:
                continue
            addr = int(ins[1], 16)
            if not routine.addr <= addr < routine.addr + routine.size:
                routine = None
                continue
            args, _, comment = ins[4].partition(";")
            op = ins[3].lower()
            target = None
            if op.startswith("br") or op in ("jmp", "rjmp", "call", "rcall"):
                match = re.search(r"0x([\da-fA-F]+)", comment or args)
                if match:
                    target = int(match[1], 16)
                    targets.add(target)
            routine.code.append(Instruction(addr, len(ins[2].split()), op, args.strip(), target))
    for fn in routines.values():
        fn.entries = {i.addr for i in fn.code if i.addr in targets}
    return routines, local_names, symbols


def signature(window):
    # Preserve word-pair adjacency, high-register restrictions, call-saved class
    # and fixed r0/r1, frame/pointer registers. Constants are never wildcarded.
    pairs = {}
    def rename(match):
        reg = int(match[1])
        if reg < 2 or reg >= 26:
            return f"r{reg}"
        group = "low" if reg < 16 else "savedHi" if reg < 18 else "arg"
        pair = group, reg // 2
        return f"{group}{pairs.setdefault(pair, len(pairs))}.{reg % 2}"
    return tuple((ins.op, REG.sub(rename, ins.args).replace(" ", "")) for ins in window)


def windows(fn, lengths):
    block = []
    skip_next = False
    for ins in fn.code:
        if skip_next:
            block.clear()
            skip_next = False
            continue
        if ins.op in {"sbrc", "sbrs", "sbic", "sbis", "cpse"}:
            skip_next = True
        if ins.addr in fn.entries or (block and block[-1].addr + block[-1].size != ins.addr):
            block.clear()
        if ins.op not in ALU:
            block.clear()
            continue
        block.append(ins)
        for length in lengths:
            if len(block) >= length:
                window = block[-length:]
                yield signature(window), window[0].addr, ins.addr + ins.size
        if len(block) > max(lengths):
            block.pop(0)


def normalized_matches(routines):
    groups = defaultdict(list)
    for fn in routines:
        for key, start, end in windows(fn, (8, 12)):
            hits = groups[key]
            if not hits or hits[-1][2] <= start:
                hits.append((fn, start, end))
    ranked = []
    for key, hits in groups.items():
        if len(hits) < 2 or len({op for op, args in key}) < 3:
            continue
        # Keep one body, allow 4 B/CALL + 2 B/RET; ABI moves and SREG preservation extra.
        width = hits[0][2] - hits[0][1]
        model = (len(hits) - 1) * width - 4 * len(hits) - 2
        if model > 0:
            ranked.append((model, key, hits))
    return sorted(ranked, key=lambda r: -r[0])


def saved_pairs(fn):
    pushes = []
    for ins in fn.code:
        if ins.op != "push":
            break
        pushes.append(ins.args)
    if not pushes or len(set(pushes)) != len(pushes):
        return []
    for i, ins in enumerate(fn.code):
        if ins.op == "ret" and i >= len(pushes):
            tail = fn.code[i-len(pushes):i]
            if all(t.op == "pop" for t in tail) and [t.args for t in tail] == pushes[::-1]:
                return pushes
    return []
