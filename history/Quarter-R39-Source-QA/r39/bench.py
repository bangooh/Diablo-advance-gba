exec(open('visual/cap.py').read().split("save('town')")[0])
b=snap()
def run(name,x,z,key,n=95):
 LoadState(b);place(x,z);wr(0x28a4c,0);wr(0x28a50,0);press(20);press(n,key);press(18);save(name)
 print(name,x,z,'=>',rd(0x25f98),rd(0x25f94),rd(0x25fac),rd(0x3777c))
for x in [17193,17198,17207,17208,17240]:
 LoadState(b);place(x,4096);wr(0x28a4c,0);wr(0x28a50,0);press(20)
 changes=[];last=rd(0x25f94)
 for n in range(300):
  press(1,64);v=rd(0x25f94)
  if v!=last:changes.append((n,v-last));last=v
 print(x,len(changes),last,rd(0x25f98),changes[59][0] if len(changes)>=60 else '-',sorted(set(d for n,d in changes)))
