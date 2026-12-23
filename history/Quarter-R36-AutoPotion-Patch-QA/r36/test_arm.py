#!/usr/bin/env python3
"""Execute the actual injected ARMv4T code in a narrow, fail-closed interpreter.
Not a whole-ROM emulator: unrelated render/audio/game functions are fixtures.
The real R35 dynamic-max routines and belt slot deletion wrapper are executed.
"""
from pathlib import Path
import struct,sys,json,itertools
ROM=Path(sys.argv[1]).read_bytes(); BASE=0x08000000; END=0x0f000000; STATE=0x0203ff40; BELT=0x0203a0b3; HP=0x02028a48; MP=0x02039f80; PAGE=0x02025f70; MAGIC=0x02025f74; CURSOR=0x020289e0; SNAP=0x0202ba3c
S={k:BASE+int(v,16) for k,v in json.loads(Path(sys.argv[2]).read_text())['symbols'].items()}
MASK=0xffffffff

def s32(x):return x if x<0x80000000 else x-(1<<32)
def rot(x,n):return ((x>>n)|(x<<(32-n)))&MASK if n else x&MASK
class CPU:
 def __init__(self):
  self.r=[0]*16;self.mem={};self.N=self.Z=self.C=self.V=0;self.stubs={};self.steps=0;self.calls=[]
 def rb(self,a):
  if BASE<=a<BASE+len(ROM):return ROM[a-BASE]
  assert 0x02000000<=a<0x02040000 or 0x03000000<=a<0x03008000,hex(a)
  return self.mem.get(a,0)
 def rd(self,a,n=4):return sum(self.rb(a+i)<<(8*i) for i in range(n))
 def wr(self,a,v,n=4):
  for i in range(n):
   assert 0x02000000<=a+i<0x02040000 or 0x03000000<=a+i<0x03008000,hex(a+i)
   self.mem[a+i]=(v>>(8*i))&255
 def string(self,a):
  out=[]
  while (v:=self.rb(a)):out.append(v);a+=1;assert len(out)<80
  return bytes(out).decode()
 def reg(self,i,pc):return pc+8 if i==15 else self.r[i]
 def cond(self,c):
  n,z,k,v=self.N,self.Z,self.C,self.V
  return [z,not z,k,not k,n,not n,v,not v,k and not z,not k or z,n==v,n!=v,not z and n==v,z or n!=v,True,False][c]
 def flags(self,res,carry=None,overflow=None):
  self.N=bool(res&0x80000000);self.Z=res==0
  if carry is not None:self.C=bool(carry)
  if overflow is not None:self.V=bool(overflow)
 def shifter(self,w,pc,imm=True):
  if imm and w&(1<<25):
   n=(w>>7)&30;v=rot(w&255,n);return v,(v>>31 if n else self.C)
  v=self.reg(w&15,pc);typ=(w>>5)&3
  if w&16:n=self.reg((w>>8)&15,pc)&255
  else:n=(w>>7)&31
  if typ==0:return ((v<<n)&MASK,((v>>(32-n))&1) if n else self.C) if n<=32 else (0,0)
  if typ==1:n=n or 32;return (v>>n,(v>>(n-1))&1) if n<=32 else (0,0)
  if typ==2:n=min(n or 32,32);return ((s32(v)>>n)&MASK,(v>>(n-1))&1)
  if not n:return ((int(self.C)<<31)|(v>>1),v&1)
  return rot(v,n%32),(v>>((n-1)%32))&1
 def step(self):
  pc=self.r[15];self.steps+=1
  if pc in self.stubs:
   self.stubs[pc](self);self.r[15]=self.r[14];return
  w=self.rd(pc);self.r[15]=pc+4
  if not self.cond(w>>28):return
  if w&0x0ffffff0==0x012fff10: self.r[15]=self.reg(w&15,pc)&~1;return
  if w&0x0e000000==0x0a000000:
   d=w&0xffffff;d=d-(1<<24) if d&(1<<23) else d
   if w&(1<<24):self.r[14]=pc+4
   self.r[15]=pc+8+d*4;return
  # Multiply-long (old rotation path), then MUL.
  if w&0x0f8000f0==0x00800090:
   a=self.reg(w&15,pc);b=self.reg((w>>8)&15,pc)
   if w&(1<<22):a=s32(a);b=s32(b)
   lo=(w>>12)&15;hi=(w>>16)&15;res=a*b
   if w&(1<<21):res+=(self.r[hi]<<32)|self.r[lo]
   self.r[lo]=res&MASK;self.r[hi]=(res>>32)&MASK
   if w&(1<<20):self.N=bool(res&(1<<63));self.Z=(res&0xffffffffffffffff)==0
   return
  if w&0x0fc000f0==0x00000090:
   v=self.reg(w&15,pc)*self.reg((w>>8)&15,pc)
   if w&(1<<21):v+=self.reg((w>>12)&15,pc)
   self.r[(w>>16)&15]=v&MASK
   if w&(1<<20):self.flags(v&MASK)
   return
  # Block transfers, including stack pushes and pops.
  if w&0x0e000000==0x08000000:
   p=bool(w&(1<<24));up=bool(w&(1<<23));write=bool(w&(1<<21));load=bool(w&(1<<20));rn=(w>>16)&15
   regs=[i for i in range(16) if w&(1<<i)];base=self.reg(rn,pc);n=len(regs)
   addr=base+(4 if p else 0) if up else base-4*n+(0 if p else 4)
   for i in regs:
    if load:self.r[i]=self.rd(addr)
    else:self.wr(addr,self.reg(i,pc))
    addr+=4
   if write:self.r[rn]=(base+4*n if up else base-4*n)&MASK
   return
  # Halfword transfer (immediate/register offset), no signed byte needed.
  if w&0x0e000090==0x00000090 and w&0x60:
   assert w&0x60==0x20,(hex(pc),hex(w))
   rn=(w>>16)&15;rt=(w>>12)&15;b=self.reg(rn,pc);d=((w>>4)&0xf0)|(w&15) if w&(1<<22) else self.reg(w&15,pc)
   if not w&(1<<23):d=-d
   a=b+d if w&(1<<24) else b
   if w&(1<<20):self.r[rt]=self.rd(a,2)
   else:self.wr(a,self.reg(rt,pc),2)
   if not w&(1<<24) or w&(1<<21):self.r[rn]=(b+d)&MASK
   return
  # LDR/STR word or byte.
  if w&0x0c000000==0x04000000:
   rn=(w>>16)&15;rt=(w>>12)&15;b=self.reg(rn,pc);d=self.shifter(w,pc,False)[0] if w&(1<<25) else w&4095
   if not w&(1<<23):d=-d
   a=b+d if w&(1<<24) else b;n=1 if w&(1<<22) else 4
   if w&(1<<20):self.r[rt]=self.rd(a,n)
   else:self.wr(a,self.reg(rt,pc),n)
   if not w&(1<<24) or w&(1<<21):self.r[rn]=(b+d)&MASK
   return
  if w&0x0c000000==0:
   op=(w>>21)&15;rn=(w>>16)&15;rd=(w>>12)&15;a=self.reg(rn,pc);b,carry=self.shifter(w,pc);ov=None;fl=bool(w&(1<<20)) or op in (8,9,10,11)
   if op in (0,8):v=a&b
   elif op in (1,9):v=a^b
   elif op in (2,10):v=(a-b)&MASK;carry=a>=b;ov=((a^b)&(a^v)&0x80000000)!=0
   elif op==3:v=(b-a)&MASK;carry=b>=a;ov=((b^a)&(b^v)&0x80000000)!=0
   elif op in (4,11):v=(a+b)&MASK;carry=a+b>MASK;ov=((~(a^b))&(a^v)&0x80000000)!=0
   elif op==5:v=(a+b+int(self.C))&MASK;carry=a+b+int(self.C)>MASK
   elif op==12:v=a|b
   elif op==13:v=b
   elif op==14:v=a&~b
   elif op==15:v=(~b)&MASK
   else:raise AssertionError((hex(pc),hex(w),op))
   v&=MASK
   if fl:self.flags(v,carry,ov)
   if op not in (8,9,10,11):self.r[rd]=v
   return
  raise AssertionError((hex(pc),hex(w)))
 def run(self,addr,regs=None,stop=END,sp=0x03007d00):
  self.r=[0]*16;self.r[13]=sp;self.r[14]=END;self.r[15]=addr;self.N=self.Z=self.C=self.V=0
  if regs:
   for k,v in regs.items():self.r[k]=v&MASK
  start=self.steps
  while self.r[15]!=stop:
   if self.steps-start>3000:raise AssertionError(('timeout',hex(self.r[15])))
   self.step()
  return self.r

def setup(h=0,m=0,hp=70,mp=640,maxhp=70,maxmp=640):
 c=CPU();c.wr(STATE,h,1);c.wr(STATE+1,m,1);c.wr(HP,hp);c.wr(MP,mp)
 # Actual R35 maximum routines use equipped-stat HP and MP fields.
 c.wr(0x0203773c+18,maxhp,2);c.wr(0x0203773c+20,maxmp//64,2)
 def create(c):c.wr(c.r[0]+4,c.r[1],1)
 def use(c):
  p=c.r[0];k=c.rb(p+4);assert c.r[1]==47
  if k in (1,78,3,80):c.wr(HP,maxhp)
  if k in (2,79,3,80):c.wr(MP,maxmp)
  c.calls.append(k);c.wr(p+4,255,1);c.r[0]=1
 c.stubs[BASE+0x1bc04]=create;c.stubs[BASE+0x3aa88]=use
 return c

def tick(c,dt=0):c.run(S['auto_tick'],{0:dt});assert c.r[13]==0x03007d00

def putbelt(c,slots):
 for i,k in enumerate(slots):c.wr(BELT+i,k,1)

def test():
 n=0
 for h,m in itertools.product(range(9),repeat=2):
  for lowh,lowm in itertools.product([False,True],repeat=2):
   for a,b,d in itertools.product([0,1,78,2,79,3,80,81],repeat=3):
    # Sample all 512 color arrangements once, full threshold pairs separately below.
    if (h,m)!=(3,4):continue
    c=setup(h,m,1 if lowh else 70,0 if lowm else 640);b0=[0]*10;b0[0]=a;b0[5]=b;b0[9]=d;putbelt(c,b0)
    red=next((i for i,k in enumerate(b0) if k in (1,78)),None);blue=next((i for i,k in enumerate(b0) if k in (2,79)),None);yellow=next((i for i,k in enumerate(b0) if k in (3,80)),None)
    expected=red if lowh and red is not None else blue if lowm and blue is not None else yellow if (lowh or lowm) and red is None and blue is None else None
    tick(c);assert c.calls==([] if expected is None else [b0[expected]]),(lowh,lowm,b0,c.calls,expected)
    assert [c.rb(BELT+i) for i in range(10)]==[0 if i==expected else k for i,k in enumerate(b0)];n+=1
 for setting in range(9):
  for hp in range(1,74):
   c=setup(setting,0,hp,640,maxhp=73);putbelt(c,[1]);tick(c);assert bool(c.calls)==(hp*10<73*setting);n+=1
  for mp in range(0,6401,16):
   c=setup(0,setting,70,mp,maxmp=6400);putbelt(c,[2]);tick(c);assert bool(c.calls)==(mp*10<6400*setting);n+=1
 # Cooldown, menu, death, unused elixir, recheck and state transitions.
 c=setup(8,8,1,0);putbelt(c,[1,2,3,81]);tick(c);assert c.calls==[1] and c.rd(STATE+4)==16384
 tick(c,16383);assert c.calls==[1] and c.rd(STATE+4)==1
 c.wr(PAGE,7);tick(c,90000);assert c.rd(STATE+4)==1
 c.wr(PAGE,0);c.wr(MAGIC,1,1);tick(c,90000);assert c.rd(STATE+4)==1
 c.wr(MAGIC,0,1);tick(c,1);assert c.calls==[1,2];tick(c,16384);assert c.calls==[1,2]
 c.wr(HP,1);c.wr(MP,0);tick(c);assert c.calls==[1,2,3];c.wr(HP,0);tick(c,16384);assert c.calls==[1,2,3];n+=1
 # Real function entry and previous audio/update wrapper call.
 c=setup(3,0,70);putbelt(c,[1]);seen=[]
 def orig(c):seen.append(tuple(c.r[:2]));c.wr(HP,1)
 c.stubs[BASE+0x1a2b484]=orig;c.run(BASE+0x20a44,{0:4096,1:1},stop=BASE+0x20a48);assert seen==[(4096,1)] and c.calls==[1];n+=1
 # Options: execute patched entry plus the old input continuation for old rows.
 c=setup();c.wr(CURSOR,0);c.stubs[BASE+0x3d758]=lambda c:None
 def enter(c):assert c.r[0]==5;c.wr(PAGE,5)
 c.stubs[BASE+0x23e98]=enter
 def key(k):c.run(BASE+0x2be18,{0:k});assert c.r[13]==0x03007d00
 key(64);assert c.rd(CURSOR)==6;key(128);assert c.rd(CURSOR)==0
 key(16);assert c.rd(0x03007114)==5;key(16);assert c.rd(0x03007114)==10;key(32);assert c.rd(0x03007114)==5
 key(128);key(16);assert c.rd(0x03007118)==5
 key(128);key(16);assert c.rd(0x02025f5c)==1
 key(128);key(16);assert c.rd(0x0203aa18)==1;key(32);assert c.rd(0x0203aa18)==0
 key(128);assert c.rd(CURSOR)==4
 for _ in range(12):key(16)
 assert c.rb(STATE)==8
 for _ in range(12):key(32)
 assert c.rb(STATE)==0
 key(16);key(128);key(16);key(16);assert c.rb(STATE)==1 and c.rb(STATE+1)==2
 key(128);key(1);assert c.rd(PAGE)==5;n+=1
 # Execute original option draw routine with only rendering primitives stubbed.
 c=setup(3,8);c.wr(CURSOR,5);draw=[];cursors=[]
 c.stubs[BASE+0x66828]=lambda c:None;c.stubs[BASE+0x67df4]=lambda c:None
 c.stubs[BASE+0x6bebc]=lambda c:cursors.append(tuple(c.r[:2]))
 c.stubs[BASE+0x68740]=lambda c:draw.append((c.r[0],c.r[1],c.string(c.r[2])))
 c.stubs[BASE+0x67fcc]=lambda c:draw.append((c.r[0],c.r[1],c.string(c.r[2])))
 def uint(c):s=str(c.r[1]).encode();[c.wr(c.r[0]+i,v,1) for i,v in enumerate(s+b'\0')];c.r[0]=len(s)
 c.stubs[BASE+0x699cc]=uint
 c.run(BASE+0x66658)
 assert [(y,s) for x,y,s in draw if x==39]==list(zip(range(30,121,15),['Music','Sound','Brightness','D-pad Rotation','HP Potion Below','MP Potion Below','Previous Menu'])),draw
 assert (181,90,'30%') in draw and (181,105,'80%') in draw and (22,104) in cursors and (215,104) in cursors,draw
 n+=1
 # Save and load hooks at the precise machine-code sites. Verify only padding
 # and the displaced active-slot store are modified; legacy quest data untouched.
 for h,m in itertools.product(range(9),repeat=2):
  c=setup(h,m);c.wr(SNAP+0x3b6e,0x37f,2);c.wr(SNAP+0x106c,0xabcd,2);c.wr(SNAP+0x1070,0x12345678)
  c.run(BASE+0x3c65c,{9:SNAP,0:2,1:123,2:456,3:789,14:0x12345678},stop=BASE+0x3c660)
  assert c.rd(SNAP+0x106c,2)==0xabcd and c.rd(SNAP+0x1070)==0x12345678 and c.rd(SNAP+0x3b6e,2)==0x37f
  assert c.rb(SNAP+0x106e)==h|(m<<4) and c.rb(SNAP+0x106f)==0xa6 and c.rb(SNAP+4077)==2
  assert c.r[:4]==[2,123,456,789] and c.r[14]==0x12345678
  c.wr(STATE,0,2);c.wr(STATE+4,6000);c.run(BASE+0x2cbdc,{10:SNAP,0:2,1:0x02028a40,2:456,3:789},stop=BASE+0x2cbe0)
  assert c.rb(STATE)==h and c.rb(STATE+1)==m and c.rd(STATE+4)==0 and c.rb(0x02028a40)==2;n+=1
 c=setup(8,8);c.run(BASE+0x2cbdc,{10:SNAP,0:1,1:0x02028a40},stop=BASE+0x2cbe0);assert c.rd(STATE,2)==0;n+=1
 c.wr(SNAP+0x106e,0xff,1);c.wr(SNAP+0x106f,0xa6,1);c.run(BASE+0x2cbdc,{10:SNAP,0:1,1:0x02028a40},stop=BASE+0x2cbe0);assert c.rd(STATE,2)==0;n+=1
 c=setup(5,6);c.run(BASE+0x63ae8,{0:0x12345678},stop=BASE+0x63aec,sp=0x03007c60);assert c.r[0]==0x14315678 and c.r[13]==0x03007d00;n+=1
 print(f'PASS: {n} ARM instruction-level scenarios; real R35 maximum and belt-slot consumption wrappers, actual option input/draw control flow, save padding hooks and menu revision. Rendering/audio/recovery and full game are fixtures.')
if __name__=='__main__':test()
