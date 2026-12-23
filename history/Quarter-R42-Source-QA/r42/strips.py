exec(open('r42/pack.py').read().split('records=[]')[0])
records=pickle.load(open('r42/romrows','rb'))
used=collections.Counter()
strips={}
for i in range(N):
 a,w,h,n=info(i)
 if n:continue
 chunks=[struct.unpack_from('<IHH',b,a+8*j) for j in range((h+31)//32)]
 used.update(v[0] for v in chunks)
 strips[i]=chunks
added=0
for i,chunks in strips.items():
 a,w,h,n=info(i)
 if a in dead or any(used[o]>1 for o,_,_ in chunks):continue
 start=end=chunks[0][0];raw=b''
 for off,num,rows in chunks:
  assert off==end
  num&=32767
  end=off+((num+3)&~3)
  src=b[pix+off:pix+off+num]
  if src[0]==32:
   for j in range(rows):
    l,r=src[8+2*j:10+2*j];p=struct.unpack_from('<H',src,8+2*rows+2*j)[0]
    raw+=b'\xff'*l+src[p:p+r-l]+b'\xff'*(w-r) if r>l else b'\xff'*w
  else:
   sz=((w*rows+1)&~1)+2*rows
   d=c.create_string_buffer(sz);assert not f(d,sz,src,num)
   raw+=d.raw[:w*rows]
 assert len(raw)==w*h
 im=Image.frombytes('L',(w,h),raw)
 for scale in range(100,36,-4):
  enc=encode(im,round(w*scale/100),round(h*scale/100))
  if len(enc)<=end-start:
   records.append((pix+start,[i],enc,scale));added+=1;break
print('strips',added)
ranges=sorted((a,a+len(d)) for a,_,d,_ in records)
assert all(x[1]<=y[0] for x,y in zip(ranges,ranges[1:]))
pickle.dump(records,open('r42/combined','wb'))
