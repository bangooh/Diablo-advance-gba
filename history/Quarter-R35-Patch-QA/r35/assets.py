from pathlib import Path
import ast,sys,struct,re
from PIL import Image
root=Path('../diablo-quarter-gba-campaign-completion');sys.path.insert(0,str(root))
from build_monsters import read_mpq,mpyq
mpq=mpyq.MPQArchive(str(Path.home()/'Downloads/DIABDAT.MPQ'),listfile=False)
def read(n):return read_mpq(mpq,n)
pal=read(r'Levels\L1Data\L1_1.PAL')
t=ast.parse((root/'build_system_art.py').read_text())
exec(compile(ast.Module(body=[next(f for f in t.body if getattr(f,'name','')=='cel')],type_ignores=[]),'cel','exec'))
rom=Path('visual/b.gba').read_bytes()
def colors(at):
 return [tuple(((p>>s)&31)*255//31 for s in (0,5,10)) for p in struct.unpack_from('<256H',rom,at)]
dc=colors(0x8f0d0);tc=colors(0x29eb02)
def art(name):
 raw=read('Items\\'+name+'.CEL')
 return [cel(raw,i+1,96,True) for i in range(int.from_bytes(raw[:4],'little'))]
