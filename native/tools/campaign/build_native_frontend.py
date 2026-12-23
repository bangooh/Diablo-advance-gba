"""Import the port's exact indexed frontend/loading assets and proportional font."""
from pathlib import Path
import struct,re,sys
R=Path(__file__).resolve().parents[2]
G=R.parent/'diablo-gba-reference/game-source/generated'
sys.path.insert(0,str(G.parent/'tools'))
from lz77 import decompress

def prepare_font():
 # Execute the exact final port frontend font stage, excluding unrelated HUD
 # output that requires dungeon palettes. Keep its approved source bitmap.
 import ast,json
 source=(G.parent/'tools/pack_exocet_font.py').read_text()
 env=dict(rows=(G.parent/'source_assets/exocet/exocet-8x8-1bpp.bin').read_bytes(),
          glyphs='ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789 /:-',out=G,struct=struct,json=json,decompress=decompress)
 tree=ast.parse(source)
 for node in tree.body:
  if isinstance(node,ast.FunctionDef) and node.name in ['colors','nearest','bevel']:
   exec(compile(ast.Module(body=[node],type_ignores=[]),str(G.parent/'tools/pack_exocet_font.py'),'exec'),env)
 exec(source[source.index("palette = colors(decompress"):],env)

def prepare(mpq):
 import os,subprocess
 env=os.environ.copy();env['PYTHONPATH']=str(R/'tools/vendor/mpyq')+':'+str(R/'tools')+':'+str(G.parent/'tools')
 G.mkdir(exist_ok=True)
 for folder in ['frontend','frontend_stage81']:(G.parent/'source_assets'/folder).mkdir(exist_ok=True)
 for script,args in [('pack_front_screens.py',[mpq]),('pack_frontend_stage81.py',['--mpq',mpq]),('pack_loading.py',[mpq]),('pack_loading_town.py',[mpq])]:
  subprocess.run([sys.executable,str(G.parent/'tools'/script),*args],env=env,check=True,cwd=G.parent)

def extend(header,bank):
 prepare_font()
 def add(data):
  while len(bank)%4:bank.append(0)
  off=len(bank);bank.extend(data);return off,len(data)
 def records(name,rows):
  return 'static const unsigned '+name+'[][2]={'+','.join('{%d,%d}'%r for r in rows)+'};\n'
 def indexed(name):
  data=(G/(name+'.lz')).read_bytes();n=struct.unpack_from('<I',data)[0];offs=struct.unpack_from('<'+'I'*n,data,4)
  return [add(data[o:min([p for p in offs if p>o]+[len(data)])]) for o in offs]
 header=re.sub(r'static const unsigned townFront\[\]\[2\]=\{.*?\};',records('townFront',indexed('front_screens')).strip(),header,flags=re.S)
 header+=records('townHeroChoices',indexed('hero_choices'))
 off,n=add((G/'front_credits.lz').read_bytes());header+=records('townCredits',[(off,n)])
 def array(name,ctype,values):
  return 'static const '+ctype+' '+name+'[]={'+','.join(map(str,values))+'};\n'
 pal=struct.unpack('<256H',decompress((G/'front_palette.lz').read_bytes()))
 # Same fixed R2/G1 curve as brightness_ui_color in the port.
 def bright(c):
  curve=[0,3,5,6,7,9,10,11,12,13,14,15,16,17,18,19,20,20,21,22,23,24,24,25,26,27,27,28,29,30,30,31]
  m=max((c>>s)&31 for s in [0,5,10])
  return sum(min(31,((((c>>s)&31)*curve[m]+m//2)//m)*12//10)<<s for s in [0,5,10]) if m else 0
 header+=array('nativeFrontPalette','u16',map(bright,pal))
 header+='\n'.join(line.replace('FRONT_FONT_','NATIVE_FRONT_FONT_') for line in (G/'frontend_font.h').read_text().splitlines() if line.startswith('#define'))+'\n'
 header+=array('nativeFrontFont','u8',(G/'front_font.lz').read_bytes())
 header+=array('nativeFrontWidths','u8',(G/'front_font_widths.lz').read_bytes())
 stage=(G/'frontend_stage81.h').read_text()
 header+=re.search(r'static const uint8_t front_focus81.*?;\n',stage,re.S)[0].replace('uint8_t','u8')
 header+=stage[stage.index('typedef struct'):].replace('uint8_t','u8')
 loading=[]
 for name in ['cuttt','cutl1d','cut2','cut3','cut4','tristram']:
  loading.append(add((G/('loading_'+name+'.lz')).read_bytes()))
  p=struct.unpack('<256H',(G/('loading_'+name+'_palette.bin')).read_bytes())
  header+=array('loadingPalette_'+name,'u16',map(bright,p))
 header+=records('nativeLoading',loading)
 header+='static const u16*const nativeLoadingPalettes[]={'+','.join('loadingPalette_'+n for n in ['cuttt','cutl1d','cut2','cut3','cut4','tristram'])+'};\n'
 return header,bank

def ground_npcs(header):
 def rows(name,width):
  match=re.search(r'(\b'+name+r'\[[^;]+?=\{)(.*?)(\};)',header,re.S)
  v=list(map(int,re.findall(r'\d+',match[2])))
  return match,[v[i:i+width] for i in range(0,len(v),width)]
 m,frames=rows('townNpcFrames',6)
 _,npcs=rows('townNpcs',4)
 for x,z,first,count in npcs:
  # One stable contact plane across the animation, without following each
  # frame's moving bottom pixel. CEL transparent padding is not world height.
  pad=min(f[5]-f[3] for f in frames[first:first+count])
  for f in frames[first:first+count]:f[5]-=pad
 body=','.join('{'+','.join(map(str,row))+'}' for row in frames)
 return header[:m.start(2)]+body+header[m.end(2):]

if __name__=='__main__':
 h,b=extend(ground_npcs((R/'campaign/town_assets.h').read_text()),bytearray((R/'campaign/town-bank.bin').read_bytes()))
 (R/'campaign/town_assets.h').write_text(h);(R/'campaign/town-bank.bin').write_bytes(b)
 print('bank',len(b))
