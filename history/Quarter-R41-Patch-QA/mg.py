import ctypes as ct,subprocess
lib='/tmp/mgba-build/libmgba.dylib'
D=ct.CDLL(lib)
P=ct.c_void_p
D.GBACoreCreate.restype=P
c=D.GBACoreCreate()
nm={int(s[0],16):s[-1] for l in subprocess.check_output(['nm',lib],text=True).splitlines() if len(s:=l.split())==3}
base=ct.cast(D.GBACoreCreate,P).value-next(i for i in nm if nm[i]=='_GBACoreCreate')
for i,a in enumerate((P*320).from_address(c)):
 if a and a-base in nm:
  name=nm[a-base].split('GBACore')[-1]
  if __name__=='__main__':print(i,name)
  globals()[name]=lambda *args,a=a:ct.CFUNCTYPE(ct.c_int,P,*(ct.c_int if isinstance(v,int) else P for v in args))(a)(c,*args)
pic=(ct.c_uint32*38400)()
def boot(path):
 assert Init()
 D.mCoreInitConfig(P(c),None)
 SetVideoBuffer(pic,240)
 assert D.mCoreLoadFile(P(c),path.encode())
 Reset()
def press(n,k=0):
 SetKeys(k)
 for i in range(n):RunFrame()
def seq(s):
 for token in s.split():
  n,_,k=token.partition(':');press(int(n),int(k or '0',16))
def rd(i):return BusRead32(i+0x2000000)
def wr(i,v):BusWrite32(i+0x2000000,v)
def snap():
 b=ct.create_string_buffer(StateSize());SaveState(b);return b
def shot(path):
 from PIL import Image
 Image.frombytes('RGBA',(240,160),bytes(pic)).convert('RGB').save(path)
