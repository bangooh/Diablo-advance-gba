from scenes import *
for i,(x,y) in enumerate([(22,16),(22,15),(21,15),(23,15)]):
 cmd=' '.join(f'w{0x2028a54+40*j+24:x}=0 w{0x2028a54+40*j+26:x}=0' for j in range(80) if j!=4)+' w2028b0c=1 w2028b0e=1 w2028a48=7000 @init 1 @check 260:1 100 @end +done'
 go('fight%d'%i,Path('lake/s').resolve(),x,y,128,cmd,False)
 b=Path(f'fight{i}/end').read_bytes()
 print(i,b[0x28b0c:0x28b10].hex(),b[0x26611],b[0x26621])
