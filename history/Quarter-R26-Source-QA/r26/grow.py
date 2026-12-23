from combat import *
def grow(i):
 n='grow26'+str(i);a=Path('tests/cls260/ew').read_bytes()
 cmd='clear 20 @base '+str(i+1)+' '+''.join(enemy(a,j)+f' w2028a48=46 14 123:1 44 @k{j} ' for j in range(62))
 b=run(n,state(0),cmd)
 print(i,b[0x376fc],w(b,0x37700),b[0x3770c],b[0x29795])
if __name__=='__main__':pool(grow,[0,17,48])
