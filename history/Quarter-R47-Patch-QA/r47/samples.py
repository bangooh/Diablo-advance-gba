import csv,mpyq,audioop
from mpq_read import read_mpq
paths=[r['source'] for r in csv.DictReader(open('r46/clips.csv'))]
a=mpyq.MPQArchive(os.environ.get('DIABDAT',str(Path.home()/'Downloads/DIABDAT.MPQ')),listfile=False)
names={};audio={};table=bytearray();events=[]
def reserve(v):
 free.sort(key=lambda pair:pair[1]-pair[0])
 for k,(lo,hi) in enumerate(free):
  if hi-lo>=len(v):
   free[k]=(lo+len(v),hi)
   b[lo:lo+len(v)]=v
   return lo+0x8000000
 raise ValueError((len(v),free))
for j in range(89):
 for q in range(16):
  # Recover the exact signed step even if the first sample clips.
  offset=30000 if q>=8 else -30000
  raw=audioop.adpcm2lin(bytes([q<<4]),2,(offset,j))[0]
  val=struct.unpack_from('<h',raw)[0]-offset
  nxt=max(0,min(88,j+[-1,-1,-1,-1,2,4,6,8][q%8]))
  table+=struct.pack('<i',val*4096+nxt*16)
lut=reserve(table)
for t in range(249):
 for action in 'hd':
  for path in paths[2*t:2*t+2]:
   name=path[:-6]+action+path[-5:]
   if t==96 and action=='d':name=r'Sfx\Monsters\DiabloD.wav'
   if name not in names:
    wave=read_mpq(a,name)
    data=subprocess.check_output(['ffmpeg','-loglevel','error','-i','pipe:0','-ac','1','-ar','6144','-f','s16le','pipe:1'],input=wave)
    assert audioop.max(data,2)>0,name
    pcm=audioop.mul(data,2,23552/audioop.max(data,2))
    sample=bytearray();state=(0,0)
    for i in range(0,len(pcm),512):
     sample+=struct.pack('<hH',*state)
     block=pcm[i:i+512].ljust(512,b'\0')
     packed,state=audioop.lin2adpcm(block,2,state)
     sample.extend(packed)
    idx=(512 if action=='h' else 768)+sum(v[0]//256==(2 if action=='h' else 3) for v in names.values())
    names[name]=(idx,len(pcm)//2,bytes(sample))
    audio[bytes(sample)]=0
   events.append((t,action,name))
for data in sorted(audio,key=len,reverse=True):audio[data]=reserve(data)
desc=bytearray()
with open('r47/events.csv','w') as f:
 writer=csv.writer(f);writer.writerow(['type','event','name','id','samples','address','blocks'])
 for t,action,name in events:
  idx,n,data=names[name];ptr=audio[data]
  desc+=struct.pack('<IHH',ptr,len(data)//132,idx)
  writer.writerow([t,action,name,idx,n,ptr,len(data)//132])
entries=reserve(desc)
print('clips',len(names),len(audio),sum(map(len,audio)),[j-i for i,j in free])
Path('r47/table.inc').write_text(Path('r46/table.inc').read_text()+f'.equ events, {hex(entries)}\n.equ steps, {hex(lut)}\n')
