"""Prepare a private Windows fixture. Never edit the repository's Config.h."""
from pathlib import Path
import sys
sys.path.insert(0,str(Path(__file__).resolve().parents[1]/'pc136-size-18'))
from sweep import plan, configure, CONFIG, USUAL

name, file = sys.argv[1:]
out=Path(file)
assert out.resolve()!=Path('Cart_Reader/Config.h').resolve()
profiles={r['key']:r for r in plan()}
if name in ('customFlash3','customFlash5'):
    spec=dict(systems=sorted(USUAL | {'FLASH8','FLASH16'}),board='HW'+name[-1],flash=True)
elif name=='custom13':
    spec=dict(systems=sorted(USUAL-{'WS'}),board='HW3',flash=True)
elif name=='custom7':
    spec=dict(systems=sorted(set(profiles['basic-HW5-0']['systems'])|{'WS'}),board='HW5',flash=False)
else:
    spec=profiles[name]
text=configure(spec,CONFIG)
if name.startswith('custom'):
    assert text not in [configure(p,CONFIG) for p in profiles.values()]
out.write_bytes(text.replace('\n','\r\n').encode())
