from menu import *
def use(t):
 i,j,src=t
 b=Path('tests',src,'ew').read_bytes()
 start=0x29790 if src=='cls262' else 0x297a0
 n='service26%d_%d'%(i,j)
 cmd=' '.join(f'b{0x2000000+p:x}={b[p]:x}'for p in range(start,start+16))
 if i==7:
  item=Path('tests/grow260/ew').read_bytes()[0x3a0f8:0x3a108]
  cmd=' '.join(f'b{0x20297a0+p:x}={v:x}'for p,v in enumerate(item))
 if j==4:cmd+=' b20297a5=1'
 if src=='cls262':cmd+=' b2029798=1'
 b=run(n,'tests/npc26%d/s'%i,cmd+' 20 '+' 14:80 25 '*j+' 14:1 65 @menu 14:1 60 @a 14:1 60 @b 14:1 65')
 print(n,[(int.from_bytes(m[0x29720:0x29724],'little'),m[start+4:start+10].hex())for y in ['menu','a','b','ew']if(m:=Path('tests',n,y).read_bytes())])
 return n
group(pool(use,[(0,3,'pay260_1'),(0,4,'pay260_1'),(3,3,'cls262'),(7,1,'pay260_2')]),'service')
