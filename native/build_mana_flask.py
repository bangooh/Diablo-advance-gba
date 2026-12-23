"""Original P8Bulbs empty-life art, aligned to the existing 240x54 panel.
DrawLifeFlask/UpdateLifeFlask use 80 fill units and a native y=85 boundary.
"""
from pathlib import Path
import sys,re,struct,json,hashlib
from build_monsters import read_mpq,mpyq
ROOT=Path(__file__).resolve().parent
def cel(data,width,index=0):
    a,b=struct.unpack_from('<II',data,4+index*4);src=data[a:b];p=0;pixels=[]
    while p<len(src):
        n=src[p];p+=1
        if n>=128:pixels.extend([0]*(256-n))
        else:pixels.extend(src[p:p+n]);p+=n
    assert len(pixels)%width==0
    h=len(pixels)//width
    return [pixels[y*width:(y+1)*width] for y in reversed(range(h))]
mpq=mpyq.MPQArchive(sys.argv[1],listfile=False)
path=r'CtrlPan\P8Bulbs.CEL';data=read_mpq(mpq,path);empty=cel(data,88,1)
assert len(empty)==88
text=(ROOT/'panel_assets.h').read_text()
pal=list(map(int,re.search(r'panelPalette\[88\]=\{([^}]+)',text)[1].split(',')))
rgb=[((v&31)*255//31,((v>>5)&31)*255//31,((v>>10)&31)*255//31) for v in pal]
native=(ROOT/'L1.PAL').read_bytes()
lut=[168+min(range(88),key=lambda j:sum((rgb[j][k]-native[i*3+k])**2 for k in range(3))) for i in range(256)]
colors=[];masks=[];ys=[]
for y in range(33):
    sy=((2*y+1)*144)//108;ys.append(sy)
    for x in range(174,207):
        sx=((2*x+1)*640)//480;v=empty[sy][sx-464]
        colors.append(lut[v])
        masks.append(int((3<=sy<16 and 477<=sx<536 and v!=0) or 16<=sy<85))
def array(name,values):return 'static const u8 '+name+'['+str(len(values))+']={'+','.join(map(str,values))+'};\n'
(ROOT/'mana_flask.h').write_text('/* Native control.cpp flask sampling, at existing panel scale. */\n'+array('manaEmpty',colors)+array('manaMask',masks)+array('manaNativeY',ys))
(ROOT/'mana-flask-manifest.json').write_text(json.dumps(dict(source=path,sha256=hashlib.sha256(data).hexdigest(),source_dimensions=[88,88],screen_rect=[174,106,33,33],native_fill_units=80,native_boundary_y=85,logic=['DrawLifeFlask','UpdateLifeFlask','SetFlaskHeight']),indent=2)+'\n')
print('Original empty mana-flask CEL imported: 33x33 screen samples')
