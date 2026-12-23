from pathlib import Path
old,new=[Path(r+'.gba').read_bytes()[0x2160:0x21a8] for r in ['r29','r30']]
for path in [*Path('/dev/shm/r359/cold').glob('seed*/s[0-9]*'),*Path('tests').glob('*/s')]:
 b=path.read_bytes()
 if b[0x19ef8:0x19f40]==old:path.with_name(path.name+'.30').write_bytes(b.replace(old,new,1))
