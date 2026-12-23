from combat import *
def test(k):
 p='p27/item%d.sav'%k;Path(p).unlink(missing_ok=True)
 n='loot%d'%k
 a=Path('tests/cls260/ew').read_bytes()
 s=Path('r32/start').read_text()+' 120 clear down 24 16:1 85 ready 130 clear 20 w2029aa0=1 w2029aa2=0 '+enemy(a,0,1,k)+' w2028a48=7000 15 140:1 20 420:1 20 420:1 90 @before '
 z=run(n,None,s+Path('r32/regression/save').read_text()+' 200',rom='r27.gba',save=p)
 b=Path('tests',n,'before').read_bytes()
 y=run(n+'cold',None,Path('r32/regression/load').read_text()+' 14:1 430',rom='r27.gba',save=p)
 print(k,b[0x376fc],b[0x3a0f8:0x3a108].hex(),y[0x3a0f8:0x3a108].hex(),y[0x25f70],y[0x29a98],Path(p).stat().st_size)
pool(test,[111,119,133,146,159,160,161,167])
