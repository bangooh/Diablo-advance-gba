exec(open('r45/sound.py').read().split('a=0x28a54;')[0])
import csv,struct,audioop,subprocess
clips=list(csv.DictReader(open('r46/clips.csv')))
base=int(open('r46/table.inc').read().split()[-1],16)-253184
romdata=Path(rom).read_bytes()
recordings={}
for rec in clips:
 n=int(rec['samples']);idx=int(rec['clip']);at=base+int(rec['offset'])
 if idx in recordings:continue
 press(12);read()
 wr(0x3ff28,256+idx);wr(0x3ff2c,at);wr(0x3ff30,(n+255)//256)
 data=bytearray()
 for j in range(math.ceil(n/100)+15):
  press(1);data.extend(read())
 assert rd(0x3ff30)==0 and rd(0x3ff2c)==at+(n+255)//256*256
 ref=audioop.lin2lin(romdata[at-0x8000000:at-0x8000000+n],1,2)
 test=audioop.ratecv(bytes(data),2,1,32768,6144,None)[0]
 pos,f=audioop.findfit(test,ref)
 corr=f*audioop.rms(ref,2)/max(1,audioop.rms(test[2*pos:2*(pos+n)],2))
 print(idx,n,round(corr,3),audioop.max(data,2))
 recordings[idx]=bytes(data)
def norm(v):return audioop.mul(v,2,18500/audioop.max(v,2))
ab=bytearray()
for t in [14,26,6,54,92,84]:
 with wave.open('visual/Quarter-R45-Visual-Audio/mob%d.wav'%t) as w:
  raw=w.readframes(w.getnframes())
 start=next(i for i,v in enumerate(memoryview(raw).cast('h')) if abs(v)>110)
 v=norm(raw[2*(start-640):2*(start+5100)])+bytes(18000)+norm(recordings[int(clips[2*t]['clip'])])
 ab.extend(v+bytes(196608-len(v)))
subprocess.run(['ffmpeg','-y','-loglevel','error','-f','s16le','-ar','32768','-ac','1','-i','pipe:0','-ar','44100','-b:a','160k','r46/Quarter-R46-AB.mp3'],input=ab,check=True)
