from more import *
def reboot(n):
 save=n+'.sav';Path(save).unlink(missing_ok=True)
 run('save'+n,state(n),' 50 @before '+Path('r32/regression/save').read_text()+' 150',save=save)
 b=run('load'+n,None,Path('r32/regression/load').read_text()+' 14:1 430 +s',save=save)
 a=Path('tests/save'+n+'/before').read_bytes()
 print(n,Path(save).stat().st_size,a[0x26604:0x26624]==b[0x26604:0x26624],a[0x29794:0x29a80]==b[0x29794:0x29a80],a[0x29a98],b[0x29a98],b[0x26604:0x26624].hex())
if __name__=='__main__':
 pool(reboot,['staff2','lazkill','z2','stone'])
 jobs=[('gate',state('town'),'w2026624=ffff down '+a),('scroll',5,'clear '+copy('staff2')+' b20297a4=5e 40 14:8 20 14:10 40 14:1 100'),('aqua',state('lake'),isolate(4)+tp(22,16)+weak(4)+' 1 260:1 100'),('g3',state('g2'),a*4),('endmenu',state('d2'),' 60 16:8 360'),('next16',state('lazkill'),act(19,16)+'ready 90 clear down '+a+' ready 100'),('m1',state('lazkill'),'up '+a+'ready 120')]
 play(jobs)
