"""PC136 size survey. Build disposable sketches, never edit users' Config.h."""
from itertools import combinations
from pathlib import Path
import argparse
import hashlib
import json
import random
import re
import shutil
import subprocess
import zipfile

ROOT = Path(__file__).resolve().parents[2]
BASE = '3a004921d2ad3103b21780c9032224b574e33f48'
VIC20_FIX = '9af5646323007e509c803bbc0a421acb3e193819'
BASIC = set('GBX N64 NES SMS MD SNES'.split())
USUAL = BASIC | set('NGP MSX PCE SFM SV ST VBOY WS'.split())
ADDONS = {'SFM', 'SV', 'ST', 'GPC'}
EXTRA = {'FLASH', 'FLASH8', 'FLASH16', 'CONTROLLERTEST'}
CONFIG = (ROOT / 'Cart_Reader/Config.h').read_text()
MODULES = CONFIG.split('==== GAME SYSTEM CORES')[1].split('==== FIRMWARE OPTIONS')[0]
CORES = sorted(set(re.findall(r'^(?://)?#define ENABLE_(\w+)', MODULES, re.M)) - EXTRA)
assert len(CORES) == 45 and USUAL <= set(CORES)
NAMES = {k: k.lower()+'Menu' for k in CORES}
NAMES.update({'2600':'a2600Menu', '5200':'a5200Menu', '7800':'a7800Menu',
              'COLV':'colMenu', 'JAGUAR':'jagMenu', 'CPS3':'cpsMenu',
              'SUPRACAN':'suprAcanMenu', 'GBX':'gbxMenu gbMenu gbaMenu',
              'MD':'mdMenu mdCartMenu', 'N64':'n64Menu n64CartMenu', 'NES':'nesMenu readCHR'})
FLAG = 'no-move-loop-invariants'


def systems(selected):
    s = set(selected)
    assert s and s <= set(CORES)
    if ADDONS & s:
        s.add('SNES')
    return sorted(s)


def plan(mode='survey'):
    rows = []
    def add(key, selected, board='HW3', flash=False):
        rows.append(dict(key=key, board=board, flash=flash, systems=systems(selected),
                         targets=sorted(selected)))
    if mode == 'pairs':
        for a, b in combinations(CORES, 2):
            add('pair-'+a+'-'+b, [a, b])
        return rows
    for board in ('HW3', 'HW5'):
        for flash in (False, True):
            for label, group in [('usual', USUAL), ('basic', BASIC)]:
                add(f'{label}-{board}-{int(flash)}', group, board, flash)
    for core in CORES:
        add('single-'+core, [core])
    # Nine groups of five. Every two systems co-occur in at least one job.
    rng = random.Random(13618)
    shuffled = CORES.copy()
    rng.shuffle(shuffled)
    groups = [shuffled[i:i+5] for i in range(0, len(shuffled), 5)]
    for i, (a, b) in enumerate(combinations(groups, 2)):
        add(f'cover-{i:02}', a+b)
    for i in range(8):
        add(f'mixed-{i}', rng.sample(CORES, 7+i%6),
            ('HW3', 'HW5')[i%2], bool(i&2))
    for i in range(4):
        add(f'usual-subset-{i}', BASIC | set(rng.sample(sorted(USUAL-BASIC), 2+i)),
            ('HW3', 'HW5')[i%2], bool(i&2))
    return rows


def retry(row):
    # Only these R17 builds failed. The LCD branch does not read the OLED button.
    return row['board']=='HW3' and 'VIC20' in row['systems']


def configure(row, config):
    active = set(row['systems'])
    if 'CPS3' in active:
        active |= {'FLASH8', 'FLASH16'}
    if row['flash']:
        active.add('FLASH')
    flags = {'ENABLE_'+x for x in active} | {row['board']}
    known = {'HW3', 'HW5'} | {'ENABLE_'+x for x in CORES + sorted(EXTRA)}
    seen = set()
    def toggle(m):
        name = m[1]
        if name not in known:
            return m[0]
        assert name not in seen, name
        seen.add(name)
        return ('' if name in flags else '//') + '#define ' + name
    result = re.sub(r'^(?://)?#define (HW[35]|ENABLE_\w+)\b', toggle, config, flags=re.M)
    assert seen == known, seen ^ known
    return result


def declarations(functions, flag=FLAG):
    return ''.join('void '+f+'('+('bool' if f=='readCHR' else '')+
                   ') __attribute__((optimize("'+flag+'")));\n' for f in functions)


def measure(ide, gcc, out, shard, total, mode):
    work = out.parent/'r18'
    work.mkdir()
    build = work/'build'
    build.mkdir()
    archive = work/'base.zip'
    revision = BASE
    if mode=='verify':
        request = json.loads(Path(__file__).with_name('request.json').read_text())
        revision = request['candidates'][0]['head']
    subprocess.run(['git','archive','-o',str(archive),revision,'Cart_Reader'],check=True)
    with zipfile.ZipFile(archive) as z:
        z.extractall(work)
    src = work/'Cart_Reader'
    if mode!='verify':
        # Apply the same one-line fix to both arms, independent of menu options.
        vic = 'Cart_Reader/VIC20.ino'
        fixed = subprocess.check_output(['git','show',VIC20_FIX+':'+vic])
        original_vic = (work/vic).read_bytes().replace(b'\r\n',b'\n')
        assert fixed.replace(b'\r\n',b'\n').replace(b'  boolean& buttonVal1 = oledButton1.buttonVal;\n',b'') == original_vic
        (work/vic).write_bytes(fixed)
    main = src/'Cart_Reader.ino'
    config = src/'Config.h'
    original = main.read_bytes()
    needle = b'#include "OSCR.h"'
    assert original.count(needle)==1 and config.read_text()==CONFIG
    cmd = [ide/'arduino-builder.exe','-compile','-hardware',ide/'hardware',
           '-tools',ide/'tools-builder','-tools',ide/'hardware/tools/avr',
           '-built-in-libraries',ide/'libraries','-libraries',ide/'portable/sketchbook/libraries',
           '-fqbn','arduino:avr:mega:cpu=atmega2560']
    for line in (ROOT/'.github/scripts/portable-platform.local.txt').read_text().splitlines():
        if line.partition('=')[2]:
            cmd.extend(['-prefs',line])
    cmd.extend(['-build-path',build,main])
    elf = build/'Cart_Reader.ino.elf'
    def compile_one(code):
        main.write_bytes(original.replace(needle,needle+b'\r\n'+code.encode()) if code else original)
        if (build/'sketch').exists():
            shutil.rmtree(build/'sketch')
        elf.unlink(missing_ok=True)
        proc = subprocess.run(cmd,stdout=subprocess.PIPE,stderr=subprocess.STDOUT,timeout=300)
        if proc.returncode and b'runtime: unknown pc' in proc.stdout:
            # The Windows Go runtime can crash inside arduino-builder. Retry once
            # from an empty build directory. Keep compiler errors and mismatches fatal.
            print('arduino-builder runtime crash, retrying clean build', row['key'], flush=True)
            shutil.rmtree(build)
            build.mkdir()
            proc = subprocess.run(cmd,stdout=subprocess.PIPE,stderr=subprocess.STDOUT,timeout=300)
        if proc.returncode or not elf.exists():
            log = proc.stdout.decode(errors='replace')
            return dict(error=log[-1150:])
        raw = subprocess.check_output([gcc/'avr-size.exe','-A',elf],text=True)
        sizes = {k:int(v) for k,v in re.findall(r'^\s*(\.\w+)\s+(\d+)',raw,re.M)}
        image = work/'program.bin'
        subprocess.run([gcc/'avr-objcopy.exe','-O','binary','-j','.text','-j','.data',elf,image],check=True)
        data = image.read_bytes()
        assert len(data)>=sizes['.text']+sizes['.data']
        return dict(flash=len(data),ram=sizes['.data']+sizes['.bss']+sizes.get('.noinit',0),
                    sha256=hashlib.sha256(data).hexdigest())
    results = []
    profiles = plan(mode)
    if mode=='verify':
        # The eight main profiles have their own paired build jobs.
        from policy import decisions, samples
        picks = decisions()
        evidence = {r['key']:m for r,m in samples()}
        profiles = profiles[8:]
    if mode=='repair':
        profiles = [r for r in profiles if retry(r)]
    for row in profiles[shard::total]:
        config.write_bytes(configure(row, CONFIG).replace('\n','\r\n').encode())
        if mode=='verify':
            actual = compile_one('')
            key = row['key']
            winner = picks[key]['winner']
            assert winner in ('all','baseline')
            flash, ram = picks[key][winner]
            digest = evidence[key]['trial_sha256' if winner=='all' else 'base_sha256']
            expected = dict(flash=flash,ram=ram,sha256=digest)
            match = actual==expected
            print('R18_VERIFY',key,winner,actual.get('flash'),match,flush=True)
            results.append(dict(key=key,winner=winner,expected=expected,actual=actual,match=match))
            (out/f'verify-{shard}.json').write_text(json.dumps(results,indent=2))
            continue
        functions = [fn for k in row['targets'] for fn in NAMES[k].split()]
        base = compile_one('')
        trial = compile_one(declarations(functions)) if 'error' not in base else dict(error='baseline failed')
        record = dict(**row, base=base, trial=trial)
        print(row['key'],base.get('flash','error'),trial.get('flash','error'),flush=True)
        results.append(record)
        (out/f'shard-{shard}.json').write_text(json.dumps(results,indent=2))


    if mode=='verify' and not all(r['match'] for r in results):
        raise SystemExit('Some images differ from measured winners. See the shard report.')


if __name__ == '__main__':
    parser = argparse.ArgumentParser()
    parser.add_argument('ide',type=Path)
    parser.add_argument('gcc',type=Path)
    parser.add_argument('out',type=Path)
    parser.add_argument('shard',type=int)
    parser.add_argument('total',type=int)
    parser.add_argument('mode',choices=['survey','pairs','repair','verify'])
    measure(**vars(parser.parse_args()))
