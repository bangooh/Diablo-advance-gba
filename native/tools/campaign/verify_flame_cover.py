"""Check all Inferno pairs from linked data and test the renderer's ordering guard."""
import re,struct,sys,subprocess,tempfile
from pathlib import Path
from verify_hot_effects import frames

label=sys.argv[1]
bank=Path(f'Diablo-Quarter-v0.93-{label}.gba').read_bytes()
sym={k:int(a,16)-0x8000000 for a,k in re.findall(r'^(\w+) \w (\w+)$',Path(f'build/{label}-symbols.txt').read_text(),re.M)}
art=int(re.search(r'#define ART_INFERNO (\d+)',Path('magic_assets.h').read_text())[1])
first,n,dirs=struct.unpack_from('<HBB',bank,sym['magicClips']+4*art)
assert (n,dirs)==(20,1)
masks=struct.unpack_from('<20I',bank,sym['coveredByFlame'])
poses=list(frames(label))[first:first+n]
assert len({x[:4] for x in poses})==1
for i,(*_,a) in enumerate(poses):
    for j,(*_,b) in enumerate(poses):
        # Composite over a distinct background. Index 255 is transparent.
        assert bool(masks[i]&(1<<j))==all(x==255 or y!=255 for x,y in zip(a,b))
        if masks[i]&(1<<j):
            assert all((y if y!=255 else x)==y for x,y in zip(a,b))

src=Path('magic_render.inc').read_text()
fn=src[src.index('static ROM_CODE int hiddenFlame'):].split('\n}',1)[0]+'\n}'
prefix="""#include <assert.h>
#define ROM_CODE
enum {MAGIC_EFFECTS=16, SPELL_INFERNO=7, ACID_POOL=129};
typedef struct {int spell,x,z,age,action;} MagicEffect;
static MagicEffect magicEffects[MAGIC_EFFECTS];
static unsigned coveredByFlame[]={"""+','.join(map(str,masks))+'};\n'
test="""
int main(void){
 for(int a=0;a<20;a++)for(int b=0;b<20;b++){
  MagicEffect *e=magicEffects;
  e[0]=(MagicEffect){7,31,41,a,0};
  e[1]=(MagicEffect){0};
  e[15]=(MagicEffect){7,31,41,b+20,0};
  assert(hiddenFlame(e,a)==!!(coveredByFlame[a]&(1u<<b)));
  assert(!hiddenFlame(e+15,b));
  e[15].x++;assert(!hiddenFlame(e,a));e[15].x--;
  e[15].z++;assert(!hiddenFlame(e,a));e[15].z--;
  e[1].spell=9;assert(!hiddenFlame(e,a));
  e[1].spell=7;e[1].action=ACID_POOL;assert(!hiddenFlame(e,a));
 }
}
"""
with tempfile.TemporaryDirectory() as d:
    exe=Path(d)/'test'
    subprocess.run(['cc','-O2','-x','c','-','-o',str(exe)],input=prefix+fn+test,text=True,check=True)
    subprocess.run([str(exe)],check=True)
print('PASS 400 pose pairs and ordering checks;',sum(bin(m).count('1') for m in masks),'fully covered pairs')
