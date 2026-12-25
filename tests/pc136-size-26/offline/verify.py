"""Check R26 ELF call sites, protected bus routines and the actual HEX data."""
from pathlib import Path
import json
import re
import runpy
import sys

HERE=Path(__file__).resolve().parents[1]
previous=runpy.run_path(str(HERE.parent/'pc136-size-25/offline/verify.py'))
avr=previous['avr']
r24=previous['previous']
checks=r24['checks']
bus=previous['bus']


def examine(path):
    """Verify every EEPROM size load by ELF identity before comparing the instructions."""
    result=r24['examine'](path)
    objects=avr['elf_sram_objects'](path/'firmware.elf')
    (address,size),=[(a,n) for a,n,name in objects if name=='eepSize']
    assert size==2
    # Both timing branches read the same little-endian word in r24:r25.
    # Keep every opcode, register, port, branch, delay and padding byte.
    code=bytearray(result['writeWord_Acclaim_MD'])
    assert len(code)==168
    for start in (58,108):
        for i in (0,1):
            off=start+4*i
            assert code[off:off+2]==(0x9000+((24+i)<<4)).to_bytes(2,'little')
            assert code[off+2:off+4]==(address+i).to_bytes(2,'little')
            matches=[(name,n,address+i-a) for a,n,name in objects if a<=address+i<a+n]
            assert matches==[('eepSize',2,i)]
            code[off+2:off+4]=i.to_bytes(2,'little')
    result['writeWord_Acclaim_MD']=bytes(code)
    print('Acclaim',path.parent.name,path.name,'eepSize',hex(address))
    return result


# Repeat the R24 and R25 checks with ELF-verified EEPROM size references.
def legacy(folder,row):
    checks['check'](folder,row)
    stats=checks['compare'](folder)
    a,b=examine(folder/'before'),examine(folder/'both')
    for name in ('writeWord_MD','writeWord_CM','writeWord_Acclaim_MD','pulse_clock','readWord_MD','epilogue'):
        assert a[name]==b[name],(folder,name)
    assert b['writeEepromLines_MD'] and b['setAcclaimLines_MD'] and b['waitEepromAck_MD']
    listing=(folder/'both'/'avr-objdump.txt').read_text(errors='replace')
    cleanup=len(re.findall(r'\br?(?:call|jmp)\s+[^<\n]*<HybridFsFile::~HybridFsFile\(\)>',listing))
    assert cleanup>1
    for helper,method in [('readPcMenuByte','read'),('pcMenuInputReady','available')]:
        start=listing.index('<'+helper+'()>:')
        at=int(listing[listing.rindex('\n',0,start)+1:start].strip(),16)
        calls=[]
        for line in listing[start:start+1200].splitlines():
            instruction=re.match(r'^\s*([\da-f]+):',line)
            if instruction and int(instruction[1],16)>=at+len(b[helper]):
                break
            target=re.search(r'\br?(?:call|jmp)\s+[^<]*<PcSerial::(\w+)\(',line)
            if target:
                calls.append(target[1])
        assert calls==[method],(folder,helper,calls)
    assert b['pcPrintFlash'] and b['pcPrintlnFlash']
    if row['key'].startswith('usual-'):
        for name in ('readData_MSX','readBankR94_SFM_SV','writeBank_SFM','controlOut_SFM','controlIn_SFM'):
            assert a[name]==b[name],(folder,name)
        assert a['readBlocks_MSX'] and b['readBlocks_MSX']
        if row['key'].endswith('-1'):
            assert b['selectMappingPage_SFM'] and b['resetMappingPair_SFM']
    print('R24',folder.name,stats['both']['callSites'],cleanup,len(b['readPcMenuByte']),len(b['pcMenuInputReady']))
    before,after=[bus(folder/m) for m in ('before','both')]
    assert before==after,(folder,[k for k in before if before[k]!=after[k]])
    nm=(folder/'both/avr-nm.txt').read_text()
    listing=(folder/'both/avr-objdump.txt').read_text(errors='replace')
    targets={
        'readCurrentFileByte':'HybridFsFile::read()',
        'readIntoSdBuffer':'HybridFsFile::read(void*, unsigned int)',
        'writeFromSdBuffer':'HybridFsFile::write(unsigned char const*, unsigned int)',
        'currentFileLength':'HybridFsFile::fileSize() const',
        'shortDelayMs':'delay',
    }
    counts={}
    for name,target in targets.items():
        addr,size=re.search(r'^(\w+) (\w+) [Tt] '+name+r'\(',nm,re.M).groups()
        start=listing.index(addr+' <'+name+'(')
        calls=[]
        for line in listing[start:start+2000].splitlines():
            ins=re.match(r'^\s*([\da-f]+):',line)
            if ins and int(ins[1],16)>=int(addr,16)+int(size,16):
                break
            call=re.search(r'\br?(?:call|jmp)\s+[^<]*<(.+)>',line)
            if call:
                calls.append(call[1])
        assert calls==[target],(folder,name,calls)
        count=len(re.findall(r'\br?(?:call|jmp)\s+[^<\n]*<'+name+r'\(',listing))
        assert count>=2,(folder,name,count)
        counts[name]=count
    print('R25',folder.name,counts)


def check(folder,row):
    legacy(folder,row)
    addresses=[]
    for mode in ('before','both'):
        objects=previous['avr']['elf_sram_objects'](folder/mode/'firmware.elf')
        (address,length),=[(a,n) for a,n,name in objects if name=='sdBuffer']
        assert length==512
        addresses.append(address)
    assert addresses[0]==addresses[1],(folder,addresses)
    nm=(folder/'both/avr-nm.txt').read_text()
    listing=(folder/'both/avr-objdump.txt').read_text(errors='replace')
    sites=re.findall(r'\br?(?:call|jmp)\s+[^<\n]*<([^(\n]+)\(',listing)
    counts={}
    for name in ('advanceDisplayRow','formatRomFolder','formatTextPair',
                 'openNamedFileForRead','enterDumpFolder','printSmallNumber','printSmallNumberLine'):
        display=r'ConnectedReaderDisplay<[^>\n]+>::' if name=='advanceDisplayRow' else ''
        (addr,size,symbol),=re.findall(r'^(\w+) (\w+) [TtWw] ('+display+name+r')\(',nm,re.M)
        counts[name]=sites.count(symbol)
        assert counts[name]>=2,(folder,name,counts[name])
        start=listing.index(addr+' <'+symbol+'(')
        calls=[]
        for line in listing[start:start+5000].splitlines():
            m=re.match(r'^\s*([\da-f]+):',line)
            if m and int(m[1],16)>=int(addr,16)+int(size,16):
                break
            target=re.search(r'\br?(?:call|jmp)\s+[^<]*<([^>(]+)',line)
            if target and not target[1].startswith(('.L','L0^','__prologue','__epilogue')):
                calls.append(target[1])
        expected={'formatRomFolder':['formatText_P'],'formatTextPair':['formatText_P'],
                  'openNamedFileForRead':['HybridFsFile::open'],
                  'enterDumpFolder':['HybridSdFs::mkdir','HybridSdFs::chdir'],
                  'printSmallNumber':['print_Msg'],'printSmallNumberLine':['println_Msg']}
        if name in expected:
            assert calls==expected[name],(folder,name,calls)
    assert 'writeDumpField' in sites and 'writeDumpSizeLine' not in sites
    print('R26',folder.name,hex(addresses[0]),counts)


if __name__=='__main__':
    root=Path(sys.argv[1])
    rows=json.loads((HERE/'measurements.json').read_text())
    assert rows==json.loads((root/'measurements.json').read_text())
    assert len(rows)==101 and all(r['pass'] for r in rows)
    for i,r in enumerate(rows[:8]):
        folder=root/r['key']
        assert r==json.loads((root/f'shard-{i}.json').read_text())[0]
        check(folder,r)
