exec(open('r44/capture.py').read().split('b=snap()')[0])
import wave,math
ch=ct.CFUNCTYPE(P,P,ct.c_int)((P*320).from_address(c)[234])
channels=[P(ch(c,j)) for j in (0,1)]
for v in channels:D.blip_set_rates(v,ct.c_double(Frequency()),ct.c_double(32768))
def read():
 buf=(ct.c_short*8192)()
 for v in channels:n=D.blip_read_samples(v,buf,8192,0)
 return bytes(buf)[:n*2]
def mem():return tuple(rd(k) for k in [0x3ff00,0x3ff28,0x3ff2c,0x3ff30,0x3ff34,0x3ff3c,0x3ac68])
print('initial',mem(),BusRead32(0x3007114),BusRead32(0x3007118))
BusWrite32(0x3007114,int(sys.argv[3]) if len(sys.argv)>3 else 0)
if len(sys.argv)>4:BusWrite32(0x3007118,int(sys.argv[4]))
press(60);read()
a=0x28a54;x,z=rd(0x25f98),rd(0x25f94);t=int(sys.argv[2]);dist=180 if t not in [26,50,76,92] else 540
for k in (0,8,16):wr(a+k,x);wr(a+k+4,z+dist)
wr(a+24,20000*65537);wr(a+28,t);wr(a+32,128);wr(a+36,0)
audio=bytearray();last=None
for i in range(270):
 wr(0x28a48,70);press(1);data=read();audio.extend(data)
 info=mem();state=(BusRead8(0x2028a71),BusRead8(0x2028a72))
 if (info,state)!=last and (info[3] or state[0] in (2,5) or not last or last[0]!=info):
  print(i,state,info,max(map(abs,memoryview(data).cast('h')),default=0))
 last=info,state
with wave.open(str(out/('mob%d.wav'%t)),'wb') as w:
 w.setparams((1,2,32768,0,'NONE',''));w.writeframes(audio)
