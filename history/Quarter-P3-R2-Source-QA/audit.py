from bench import *
from hashlib import sha256
b=rom.read_bytes()
a=Path('base.gba').read_bytes()
assert len(a)==len(b)==33554432
assert a[:0x81a4]==b[:0x81a4] and a[0x8260:0x5de60]==b[0x8260:0x5de60] and a[0x5de68:]==b[0x5de68:]
for n in ['normal','title','mob12','mob16','end','R2guard']:
 assert Path(n+'/iw').read_bytes()[0x6f3c:0x7004]==b[0x1268+0x6f3c:0x1268+0x7004]
for i in range(1,17):
 assert Path(f'P3mob{i}/shots/08.rgb').read_bytes()==Path(f'mob{i}/shots/08.rgb').read_bytes()
print('16 initial screen pairs match, cold and restored IWRAM code verified')
for k in ['normal','mute','off','end']:
 s=[l.split() for l in Path(k+'/log').read_text().splitlines() if l.startswith('S ')]
 assert max(int(r[7]) for r in s)==dict(normal=484,mute=484,off=0,end=191)[k]
 assert not any(int(r[8]) for r in s)
print('Speech counters passed')
for k in ('mob','long'):
 rows=[r for r in csv.reader(open('perf.csv')) if r[0].startswith(k)]
 print(k,[sum(int(r[i]) for r in rows) for i in [2,3]])
print(sha256(b).hexdigest())
