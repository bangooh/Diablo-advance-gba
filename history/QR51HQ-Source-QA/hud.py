# Pre-resolve immutable masks and colors at the two overhanging orb rims.
s=['.syntax unified','.arm','.text','ldr r0,[sp,#32]','ldr r1,[sp,#64]','ldr r2,[sp,#60]']
for j in range(10):
 y,a,e=b[0x257202+3*j:][:3]
 assert y==1+j//2 and 41<=a<e<=200
 right=a>=174
 s+=['add r0,r0,#240'] if not right else []
 k=j+1
 s+=[f'cmp r{1+right},#{b[0x257661+y]}',f'bhi empty{k}']
 for empty in (False,True):
  if empty:s+=[f'b fin{k}',f'empty{k}:']
  colors={}
  for x in range(a,e):
   z=y*240+x
   if not b[0x257ac4+z]:continue
   c=b[0x8bca8+z]
   if empty and (not right or 179<=x<=200):
    u=y*33+x-(174 if right else 36)
    if not b[(0x2584a5 if right else 0x258064)+u]:continue
    c=b[(0x257682 if right else 0x257220)+u]
   colors[x]=c
  for x in range(a&~1,e,2):
   if x in colors and x+1 in colors:
    s += [f'mov r3,#{colors[x]}',f'orr r3,r3,#{colors[x+1]<<8}',f'strh r3,[r0,#{x}]']
   elif x in colors or x+1 in colors:
    p=x if x in colors else x+1
    q=8*(p-x)
    s += [f'ldrh r3,[r0,#{x}]',f'bic r3,r3,#{255<<q}',f'orr r3,r3,#{colors[p]<<q}',f'strh r3,[r0,#{x}]']
 s+=[f'fin{k}:']
s+=['ldr pc,=0x08025504']
Path('rim.s').write_text('\n'.join(s)+'\n')
asm('rim',0x45da00,0x1100)
branch(0x25354,0x45da00,False)
# Skip the empty prefix of the cache tag table when pinning current actors.
branch(0x515f4,0x45eb00,False)
put(0x45eb00,0xe59f4010)
put(0x45eb04,0xe1d440b0)
put(0x45eb08,0xe59f600c)
put(0x45eb0c,0xe0866204)
branch(0x45eb10,0x51614,False)
put(0x45eb18,0x02033afa)
put(0x45eb1c,0x020336f8)
