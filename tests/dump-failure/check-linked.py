#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
"""Check PC136 AVR GCC 15.2 error handlers after LTO (including the SNES tail).
Run on an artifact directory containing avr-nm -S --size-sort -C and
avr-objdump -d -z -C output, as produced by the size measurements.
"""
import argparse
from pathlib import Path
import re


def check(folder, packed):
    symbols = {}
    for row in (folder / 'avr-nm.txt').read_text().splitlines():
        fields = row.split(maxsplit=3)
        if len(fields) == 4 and fields[2] in 'tT':
            symbols[fields[3]] = (int(fields[0], 16), int(fields[1], 16))

    # AVR GCC may inline _print_Error or leave it as a common tail.
    roots = ['showInvalidChecksumTail()', 'print_Error(__FlashStringHelper const*)',
             'print_Error(int)', 'print_FatalError(__FlashStringHelper const*)',
             'print_FatalError(unsigned char)']
    legacy = ['PackedUi::print_Error(PackedUi::PackedMessage const*)',
              'PackedUi::print_FatalError(PackedUi::PackedMessage const*)']

    # R48 uses two one-byte ID banks. Both error paths in each bank
    # must store failed = true, including the one reached by the SNES tail.
    # A new label can also instantiate the ordinary pointer fallback.
    def templated(kind):
        return [f'void PackedUi::{name}<PackedUi::{kind}>(PackedUi::{kind})'
                for name in ('print_Error', 'print_FatalError')]

    paged = 'PackedUi::pages' in symbols
    pointer = templated('PackedMessage const*')
    if packed:
        if paged:
            roots.extend(templated('First') + templated('Second'))
            roots.extend(name for name in pointer + legacy if name in symbols)
        else:
            roots.extend(pointer if any(name in symbols for name in pointer) else legacy)
    elif paged or any(name in symbols for name in pointer + legacy):
        raise RuntimeError("expected an unpacked build")
    handlers = set(roots) | {'signalReaderError()', '_print_Error()'}
    body = {name: [] for name in handlers if name in symbols}
    by_addr = {}
    for name in body:
        start, length = symbols[name]
        for addr in range(start, start + length, 2):
            by_addr[addr] = name
    with (folder / 'avr-objdump.txt').open() as disasm:
        for line in disasm:
            match = re.match(r'\s*([0-9a-f]+):\s', line)
            if match:
                name = by_addr.get(int(match[1], 16))
                if name:
                    body[name].append(line.strip())

    def stores_failed(name, seen):
        if name in seen:
            return False
        lines = body.get(name, [])
        for i, line in enumerate(lines):
            # DumpFailure::failed follows path[64]. Reject a write of zero.
            store = re.search(r'\bsts\s+\w+,\s*(r\d+).*<dumpFolder\+0x40>', line)
            if store and i and re.search(r'\bldi\s+' + store[1] + r',\s*0x01\b', lines[i-1]):
                return True
            call = re.search(r'\b(?:r?jmp|r?call)\s+[^<]*<(.+)>$', line)
            if call and call[1] in body and stores_failed(call[1], seen | {name}):
                return True
        return False

    errors = [name for name in roots if not stores_failed(name, set())]
    if errors:
        raise RuntimeError("no failed = true found via " + ', '.join(errors))
    signal = body.get('signalReaderError()', [])
    if not signal or any('dumpFolder' in line for line in signal):
        raise RuntimeError("check the DB-only error notification path")
    print(f'{folder}: {len(roots)} linked error paths and DB-only signal passed')


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('folder', type=Path)
    parser.add_argument('--plain', action='store_true')
    args = parser.parse_args()
    check(args.folder, not args.plain)
