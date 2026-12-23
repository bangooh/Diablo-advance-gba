from story import *
def route(seed):
 cmd=Path('r32/start').read_text().replace('160 ',str(160+seed)+' ')+' 100 @town '+''.join(f'clear down 24 18:1 90 ready 100 @f{i} +s{i} 'for i in range(1,16))
 n='route'+str(seed);b=run(n,None,cmd)
 print(n,[Path('tests',n,'f%d'%i).read_bytes()[0x29a98]+1 for i in range(1,16)],b[0x26604:0x26624].hex())
if __name__=='__main__':pool(route,[0,1,8])
