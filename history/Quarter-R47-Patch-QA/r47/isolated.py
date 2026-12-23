exec(open('r45/sound.py').read().split('a=0x28a54;')[0])
import csv,struct,audioop,subprocess
clips=list(csv.DictReader(open('r47/events.csv')))
romdata=Path(rom).read_bytes()
recordings={}
for rec in clips:
 n=int(rec['samples']);idx=int(rec['id']);at=int(rec['address']);blocks=int(rec['blocks'])
 if idx in recordings:continue
 press(10);read()
 wr(0x3ff28,idx);wr(0x3ff2c,at);wr(0x3ff30,blocks)
 data=bytearray()
 for j in range(math.ceil(blocks*2.5)+15):
  press(1);data.extend(read())
 assert rd(0x3ff30)==0 and rd(0x3ff2c)==at+blocks*132
 ref=bytearray()
 for k in range(blocks):
  pos=at-0x8000000+k*132
  ref+=audioop.adpcm2lin(romdata[pos+4:pos+132],2,struct.unpack_from('<hH',romdata,pos))[0]
 test=audioop.ratecv(bytes(data),2,1,32768,6143,None)[0]
 pos,f=audioop.findfit(test,ref)
 corr=f*audioop.rms(ref,2)/max(1,audioop.rms(test[2*pos:2*(pos+len(ref)//2)],2))
 print(idx,n,round(corr,3),audioop.max(data,2),rec['name'])
 assert audioop.max(data,2)>0
 recordings[idx]=bytes(data)
def norm(v):return audioop.mul(v,2,19000/audioop.max(v,2))
ab=bytearray()
for t in [14,6,84,54,92,96]:
 for j in [0,2]:
  ab+=norm(recordings[int(clips[4*t+j]['id'])])+bytes(13000)
 if t!=96:
  assert len(ab)<=6*65536*([14,6,84,54,92].index(t)+1)
  ab+=bytes(-len(ab)%(6*65536))
subprocess.run(['ffmpeg','-y','-loglevel','error','-f','s16le','-ar','32768','-ac','1','-i','pipe:0','-ar','44100','-b:a','160k','r47/Quarter-R47-Sounds.mp3'],input=ab,check=True)
