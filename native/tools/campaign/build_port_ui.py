"""Import port inventory panels/font/cursor; preserve source palette pixels."""
from pathlib import Path
import sys,re,struct,importlib.util
from PIL import Image
R=Path(__file__).resolve().parents[2];ref=R.parent/'diablo-gba-reference/game-source';out=R/'campaign/port_items/generated';sys.path.insert(0,str(ref/'tools'))
mpq=sys.argv[1] if len(sys.argv)>1 else str(R.parent/'port-inputs/DIABDAT.MPQ')
raw=(ref/'source_assets/inventory/town.pal').read_bytes();pal=[sum((raw[i*3+k]>>3)<<(5*k) for k in range(3)) for i in range(256)]
(ref/'generated/town_palette.bin').write_bytes(struct.pack('<256H',*pal))
import pack_npc_cursor_stage62 as cursor
outputs,_,_=cursor.build();(out/'npc_menu_cursor.h').write_bytes(outputs['npc_menu_cursor.h'])
s=(ref/'src/fixed_ui.h').read_text();part=s[:s.index('static __attribute__')];(out/'port_fixed_ui.h').write_text(part)
remap=list(map(int,re.search(r'fixed_ui_remap.*?=\{\{.*?\},\{(.*?)\}\}',s,re.S)[1].split(',')))
slots=[171,205,252,253,254,207,175,223];colors=[30|30<<5|30<<10,19|20<<5|24<<10,27|24<<5|15<<10,31|23<<5|23<<10,27|22<<5|13<<10,12|12<<5|12<<10,8|8<<5|8<<10,4|4<<5|4<<10]
ui=pal.copy()
for i,c in zip(slots,colors):ui[i]=c
# Same nearest-colour policy as quick_ink in the port.
def nearest(c,indices):return min(indices,key=lambda i:sum(((pal[i]>>k&31)-(c>>k&31))**2 for k in (0,5,10)))
allowed=[i for i in range(256) if remap[i]==i]
framepal=lambda c:nearest(c,allowed)
from font3x5 import GLYPHS,ROWS
tiny=[v for c in GLYPHS for v in ROWS[c]]
# Generated status tiles from pack_exocet_font.py, retaining the port RGB555 palette.
# Its matcher works in expanded RGB8 and excludes index zero.
def pick(rgb):return min(range(1,256),key=lambda i:sum(((pal[i]>>k&31)*255//31-v)**2 for k,v in zip((0,5,10),rgb)))
bg=pick((0,0,0));gold=pick((150,128,80));light=pick((202,181,127));dark=pick((54,48,36));frame=[]
for ty in range(3):
 for tx in range(3):
  for y in range(8):
   for x in range(8):
    v=bg
    if (ty==0 and y in (0,1,2)) or (tx==0 and x in (0,1,2)):v=light if y==1 or x==1 else gold
    if (ty==2 and y in (5,6,7)) or (tx==2 and x in (5,6,7)):v=dark if y==7 or x==7 else gold
    frame.append(remap[v])
panels=[]
for n in ['Inv','Inv_rog','Inv_Sor']:
 im=Image.open(ref/f'source_assets/inventory/{n}-gba.png');panels.extend(bytes(remap[v] for v in im.tobytes()))
border=[];im=Image.open(ref/'source_assets/inventory/Inv-gba.png')
for y in range(128):
 for x in range(120):border.append(framepal(pal[im.getpixel((x+8,y))]) if x<3 or x>=117 or y<3 or y>=125 else 0)
small=(ref/'source_assets/exocet/exocet-5x5-1bpp.bin').read_bytes()
def array(name,data,t='u8'):return f'static const {t} {name}[{len(data)}]={{'+','.join(map(str,data))+'};\n'
system=(R/'system_art.h').read_text()
def values(name):return list(map(int,re.search(name+r'\[.*?\]\s*=\s*\{([^}]+)',system,re.S)[1].strip().strip(',').split(',')))
shell=values('systemPalette');shell=[pal[framepal(c)] for c in shell]
for index,c in zip([33,34,35,36,37,38,39],[colors[0],colors[2],colors[5],colors[4],pal[framepal(6|5<<5|3<<10)],0,colors[3]]):shell[index]=c
for i,c in enumerate(colors):shell[240+i]=c
used=set(range(89))|set(range(240,248));nextslot=89
border_shell=[]
for v in border:
 c=pal[v]
 matches=[i for i in sorted(used) if shell[i]==c]
 if matches:idx=matches[0]
 else:
  assert nextslot<240
  idx=nextslot;nextslot+=1;used.add(idx);shell[idx]=c
 border_shell.append(idx)
# Original CharBut frame 2 and source pack_ui128.py's square cross crop.
import mpyq
from extract_assets import read_mpq
archive=mpyq.MPQArchive(mpq,listfile=False)
raw=read_mpq(archive,'Data\\CharBut.CEL');start,end=struct.unpack_from('<II',raw,8);data=raw[start:end];pixels=bytearray();at=0
while at<len(data):
 n=data[at];at+=1
 if n>=128:pixels.extend(bytes(256-n))
 else:pixels.extend(data[at:at+n]);at+=n
button=Image.frombytes('P',(41,22),bytes(pixels)).transpose(Image.Transpose.FLIP_TOP_BOTTOM)
button_small=button.crop((10,0,31,22)).resize((10,10),Image.Resampling.NEAREST)
for y in range(10):
 button_small.putpixel((0,y),button.getpixel((0,y*22//10)));button_small.putpixel((9,y),button.getpixel((40,y*22//10)))
plus=[]
for v in button_small.tobytes():
 c=pal[framepal(pal[v])];matches=[i for i in sorted(used) if shell[i]==c]
 if matches:idx=matches[0]
 else:
  assert nextslot<240
  idx=nextslot;nextslot+=1;used.add(idx);shell[idx]=c
 plus.append(idx)
# Execute the supplied port's belt packers on its original extracted artwork.
import subprocess
control=ref/'source_assets/control';control.mkdir(exist_ok=True)
if not (control/'Panel8-0.png').exists():subprocess.run([sys.executable,str(ref/'tools/extract_control.py'),mpq,str(control)],check=True,stdout=subprocess.DEVNULL)
subprocess.run([sys.executable,str(ref/'tools/pack_belt.py')],check=True,stdout=subprocess.DEVNULL)
subprocess.run([sys.executable,str(ref/'tools/pack_belt129.py')],check=True,stdout=subprocess.DEVNULL)
def packed_belt(file,name):
 source=(ref/'generated'/file).read_text();return bytes(map(int,re.search(name+r'\[.*?=\{([^}]+)',source)[1].split(',')))
belt=packed_belt('belt_tiles.h','belt_tiles')+packed_belt('belt_right_tiles.h','belt_right_tiles')+packed_belt('belt_tiles.h','belt_marker')
beltpal=[(0,0,0),(4,4,5),(10,10,11),(20,19,15),(8,0,0),(18,0,0),(31,3,0),(0,0,4),(0,0,18),(3,8,31),(31,26,0),(31,30,20),(2,2,3),(31,31,31),(20,20,20),(0,0,0)]
beltpal=[sum(v<<(5*k) for k,v in enumerate(c)) for c in beltpal]
globes=(ref/'src/globes.h').read_text();(out/'port_globes.h').write_text(globes.replace('static __attribute__((section(".text.ui"),noinline))','static ROM_CODE'))
globe_targets=[tuple(map(int,c)) for c in re.findall(r'GL_RGB\((\d+),(\d+),(\d+)\)',globes)]
globe_colors=[]
for t,rgb in enumerate(globe_targets):
 choices=[]
 for i in range(1,256):
  r,g,b=(pal[i]>>shift&31 for shift in (0,5,10))
  if 11<=t<16 and (not r or r<4*g or r<4*b):continue
  if t>=16 and (not b or b<2*r or b<2*g):continue
  choices.append(i)
 c=sum(v<<(5*k) for k,v in enumerate(rgb));globe_colors.append(remap[nearest(c,choices)])
(out/'port_ui_art.h').write_text(array('portUiPalette',ui,'u16')+array('portUiRemap',remap)+array('portStatusFrame',frame)+array('portInventoryPanels',panels)+array('portInventoryBorder',border)+array('portInfoFont',small)+array('portTinyFont',tiny)+array('portShellPalette',shell,'u16')+array('portShellBorder',border_shell)+array('portStatPlus',plus)+array('portBeltTiles',struct.unpack('<368H',belt),'u16')+array('portBeltPalette',beltpal,'u16')+array('portGlobeColors',globe_colors))
if '--art-only' in sys.argv:sys.exit(0)
# Import the port's complete item-description formatter without gameplay HUD drawing.
s=(ref/'src/infopanel.inc').read_text();a=s.index('static char info_lines');b=s.index('static UI_FN void info_render')
# section before info_render also contains unrelated raster plumbing: select functions by name.
def fn(text,name):
 m=re.search(r'^.*\b'+name+r'\([^\n]*\)\{',text,re.M);assert m,name;a=m.start();i=text.index('{',a)+1;depth=1
 while depth:
  if text[i]=='{':depth+=1
  if text[i]=='}':depth-=1
  i+=1
 return text[a:i]+'\n'
text='static char info_lines[5][23];\nstatic unsigned info_count,info_name_style;\n'
for name in ['info_reset','info_add','info_add_name','info_line_color','info_uint','info_value','info_range','info_affix','info_item']:text+=fn(s,name)
text=re.sub(r'__attribute__\(\(target\("thumb"\),minsize\)\)','',text).replace('THUMB_FN ','').replace('UI_FN','ROM_CODE').replace('game_spell_name','portSpellName').replace('game_spell_requirement','portSpellRequirement').replace('game_belt_code','portBeltCode')
text=text.replace('HUD_WHITE','0')
source=(ref/'src/quick_canvas.inc').read_text()
text+=fn(source,'quick_tiny_bits').replace('UI_FN','ROM_CODE').replace('overlay_rows[i][y]','portTinyFont[i*5+y]')
for file,names in [('shop_ui.inc',['shop_detail_collect','shop_detail_format']),('ui_panels.inc',['inventory_detail_add','inventory_unique_format'])]:
 source=(ref/'src'/file).read_text()
 for name in names:text+=fn(source,name).replace('UI_FN','ROM_CODE').replace('__attribute__((minsize))','').replace('dialogue_glyph','portGlyph')
(out/'port_item_info.inc').write_text(text)
print('Imported source UI panels, native border, paired 8px cursor and original item formatter')
