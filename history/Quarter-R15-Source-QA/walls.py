from inspectwall import *
t=np.frombuffer(b,'<u4',982*32,0x29f180).reshape(-1,32)
def get(i):
 return Image.fromarray(pal[np.frombuffer(b,'u1')[t[i]+np.arange(80)[:,None]*32+0x29f180]])
if __name__=='__main__':
 print(hex(int(t.max())+0x29f180+79*32+7),np.unique(np.diff(t.astype(int),axis=1),return_counts=True)[0][:10])
 for i in (0,1,240,751):
  m=Image.new('RGB',(320,80))
  for n in range(10):m.paste(get(i+n),(32*n,0))
  m.resize((640,160),0).save('q%d.png'%i)
