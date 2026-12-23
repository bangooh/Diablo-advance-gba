"""Check entrance shadow flags without changing exterior geometry or bank."""
from pathlib import Path
import sys,re,struct
h=Path('campaign/town_assets.h').read_text();body=re.search(r'lowerFaces\[\]\[9\]=\{(.*?)\};',h,re.S)[1];n=len(re.findall(r'\{',body))
def read(rom,symbols):
 b=Path(rom).read_bytes();sy={s[2]:int(s[0],16)-0x8000000 for l in Path(symbols).read_text().splitlines() if len(s:=l.split())==3};a=sy['lowerFaces'];faces=[struct.unpack_from('<9h',b,a+i*18) for i in range(n)];return b,sy,faces
old,os,a=read(sys.argv[1],sys.argv[2]);new,ns,b=read(sys.argv[3],sys.argv[4]);a=sorted(a);b=sorted(b,key=lambda f:(f[0]&255,*f[1:]));a=sorted(a,key=lambda f:(f[0],*f[1:]));assert len(a)==len(b)
for before,after in zip(a,b):assert before==((after[0]&255),*after[1:])
assert sorted(f[0]&255 for f in b if f[0]&256)==[6,6,8]
length=Path('campaign/town-bank.bin').stat().st_size;assert old[os['townBank']:os['townBank']+length]==new[ns['townBank']:ns['townBank']+length]
print('PASS only entrance left reveal, right reveal and rear panel flagged; all geometry and entire town bank unchanged')
