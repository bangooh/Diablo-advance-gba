from walls import *
raw=np.frombuffer(b,'u1')
ind=t[:,:,None]+0x29f180+np.arange(80)*32
tex=raw[ind]
g=pal[tex].mean(-1)
def measure(a):
 def err(dx,dy):
  x=a[:,:-dx,10:-10];y=a[:,dx:,10+dy:70+dy]
  return np.abs(x-y).mean((1,2))
 return np.stack([err(6,i) for i in range(-6,7)],1)
if __name__=='__main__':
 e=measure(g)
 for l,h in [(0,240),(240,751),(751,982)]:
  print(np.bincount(e[l:h].argmin(1)),len(np.unique(t[l:h]*32+np.arange(32))))
 for i in [0,1,34,21,123,248,249,310,266,685,638,751,752,761,798,796,759,791,795]:
  print(i,e[i].argmin()-6,e[i,::3].round(1))
