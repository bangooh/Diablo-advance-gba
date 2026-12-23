import csv,mpyq
from mpq_read import read_mpq
paths=[r['source'] for r in csv.DictReader(open('r46/clips.csv'))]
a=mpyq.MPQArchive(os.environ.get('DIABDAT',str(Path.home()/'Downloads/DIABDAT.MPQ')),listfile=False)
records=[];clips={};names={};audio=bytearray()
for t in range(249):
 for j in (1,2):
  name=paths[2*t+j-1]
  if name not in names:
   wave=read_mpq(a,name)
   key=hashlib.sha256(wave).hexdigest()
   if key not in clips:
    data=subprocess.check_output(['ffmpeg','-loglevel','error','-i','pipe:0','-ac','1','-ar','6144','-f','s16le','pipe:1'],input=wave)
    pcm=memoryview(data).cast('h')
    peak=max(map(abs,pcm));assert peak
    v=bytes(round(i*92/peak)&255 for i in pcm)
    clips[key]=(len(audio),len(v),len(clips))
    audio.extend(v+bytes(-len(v)%256))
   names[name]=clips[key]
  records.append((t,name,*names[name]))
print('audio',len(audio),len(names),len(clips),end-start)
assert start+len(audio)+len(records)*8<=end
b[start:start+len(audio)]=audio
tableaddr=start+len(audio)
with open('r46/clips.csv','w') as f:
 print('type,source,offset,samples,clip',file=f)
 for i,r in enumerate(records):
  print(*r,sep=',',file=f)
  struct.pack_into('<IHH',b,tableaddr+i*8,0x8000000+start+r[2],(r[3]+255)//256,256+r[4])
Path('r46/table.inc').write_text('.equ clips, '+hex(tableaddr+0x8000000)+'\n')
