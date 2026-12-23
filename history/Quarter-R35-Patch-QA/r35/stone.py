from codec import *
for i in (0,1,2,3,4,5,9,11,14,17):
 a=0x1333ec+16*i
 v=decode(0x45fe80+get(a));w=v.copy()
 for j,c in enumerate(v):
  y,x=divmod(j,32)
  if get(a+8)==32:y%=32
  grain=(x*37+y*17+(x*y*7))%23
  r0,g,b=tc[c]
  offset=0
  if i in (0,9,11):
   u=(x+4*(y//4%2))%8
   offset=(-8 if y%4==3 or u==7 else 10 if y%4==0 else 4 if u==0 else 0)+(grain%9-4)
  elif i==17:
   if 18<=x<=28 and 33<=y<=56:
    glow=max(0,26-4*abs(x-23)-abs(y-53))
    if c==124:
     w[j]=near((16+glow*3,12+glow,10+glow//3),True)
     if y>=53-grain%6 and 20<=x<=26:w[j]=[37,38,24,28,43,2][grain%6]
     continue
    if c in (28,91):w[j]=24 if x%3 else 37;continue
   if c==124:
    w[j]=117 if y%8==0 and 10<y<39 else 125 if grain<5 else c
    continue
   offset=(grain%13-6)+(9 if x%4==1 else -7 if x%4==0 else 0)
  else:
   if r0>75 or r0<18:continue
   offset=(7 if x%5==0 else -6 if x%5==4 else 0) if i in (1,14) else 0
   if grain<5:offset+=7
   if grain==8:offset-=7
  if offset:w[j]=near((r0+offset,g+offset,b+offset),True)
 buf=pack(w)
 put(a,append(buf)-0x45fe80);put(a+4,(len(buf)+3)&~3)
