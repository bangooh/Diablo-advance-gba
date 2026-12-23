# Same order, including aliases and doubled weights, as the two nested loops.
mapping=b[0x7c60c:0x7c60c+105]
items=[]
for row in range(1,156):
 d=b[0x7b01c+36*row:0x7b01c+36*(row+1)]
 for i in range(1,105):
  if mapping[i]==row and d[18] and 1<=d[21]<=9 and any(d[12:14]):
   items.extend([(d[23],i)]*(1+(d[18]==2)))
assert 0<len(items)<=210
# r8=count, fp=destination, sl=shop. Keep the original randomization.
pos=0x1e9ac
ops=[0xe28db02a,0xe5da5008,0xe59f401c,0xe0d460b2,0xe20670ff,0xe1550007,0x21a06426,0x27cb6008,0x22888001,0xe2533001,0x1afffff7,0xea000000|((0x1ea54-(pos+11*4)-8)//4),0x09a2d000]
# insert counter before loop
ops.insert(3,0xe3a03000|len(items))
ops[2]+=8
ops[-2]-=1
assert not any(rom[0x1a2d000:0x1a2d000+2*len(items)])
rom[0x1a2d000:0x1a2d000+2*len(items)]=bytes(v for pair in items for v in pair)
struct.pack_into('<%dI'%len(ops),rom,pos,*ops)
# Replace fallback linear item lookup only. Preserve special scroll/book paths.
reverse=bytes(next((i for i in range(1,105) if mapping[i]==r),255) for r in range(156))
assert not any(rom[0x1a2d100:0x1a2d19c])
rom[0x1a2d100:0x1a2d19c]=reverse
# Map rows directly at entry. Match the original special spell checks.
ids=bytearray(reverse)
for r in range(156):
 t,spell=b[0x7b01c+r*36+32:0x7b01c+r*36+34]
 if t==24 or (t in (21,22) and 1<=spell<=36 and any(b[0x7ceac+spell*16:0x7ceb0+spell*16])):ids[r]=21
rom[0x1a2d100:0x1a2d19c]=ids
struct.pack_into('<6I',rom,0x201c0,0xe350009c,0x359f1008,0x37d10000,0x23a000ff,0xe12fff1e,0x09a2d100)
