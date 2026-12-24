"""Audit original actor palettes and repair opaque blue fringe by source position."""
import argparse,hashlib,json,re,struct,ast
from pathlib import Path
from collections import Counter
from PIL import Image
from build_monsters import decode,read_mpq,mpyq,records,normalize_translation
from build_idle_feet import frames,paste,region
from clean_sprite_fringe import entries
R=Path(__file__).resolve().parent

def main():
 ap=argparse.ArgumentParser();ap.add_argument('mpq');ap.add_argument('--magic-only',action='store_true');ap.add_argument('--bank',choices=['monster','ranged','warrior','ground']);args=ap.parse_args()
 archive=mpyq.MPQArchive(args.mpq,listfile=False)
 pal=read_mpq(archive,r'Levels\L1Data\L1_1.PAL')
 colors=[tuple(pal[i:i+3]) for i in range(0,768,3)]
 text=(R/'assets.h').read_text()
 values=map(int,re.search(r'palette\[.*?\]\s*=\s*\{([^}]+)',text)[1].split(','))
 target=[tuple((v>>s&31)*255//31 for s in (0,5,10)) for v in values]
 cool={i for i,(r,g,b) in enumerate(colors) if b>max(r,g)+12 and max(r,g,b)<135}
 neutral={}
 for i in cool:
  r,g,b=colors[i];v=(54*r+183*g+19*b)//256
  neutral[i]=min(range(168),key=lambda j:sum((c-v)**2 for c in target[j])+max(0,target[j][2]-max(target[j][:2]))*100)
 counts=Counter();scanned=Counter();sources={}
 def get(path):
  raw=read_mpq(archive,path);sources[path]=hashlib.sha256(raw).hexdigest();return raw
 def points(rows,label,lower=False):
  scanned[label]+=1;h=len(rows);w=len(rows[0])
  for y,row in enumerate(rows):
   for x,v in enumerate(row):
    if v not in cool:continue
    near=[rows[yy][xx] for yy in range(max(0,y-1),min(h,y+2)) for xx in range(max(0,x-1),min(w,x+2)) if (xx,yy)!=(x,y)]
    edge=x==0 or y==0 or x==w-1 or y==h-1 or -1 in near
    warm=sum(q>=0 and colors[q][0]>=colors[q][2]+8 for q in near)
    if (lower and y>=h*3//4) or (edge and warm and sum(q in cool for q in near)<=5):
     yield x,y,neutral[v]
 def repair(data,w,h,rows,x0,y0,label,lower=False):
  for x,y,new in points(rows,label,lower):
   xx=x-x0;yy=y-y0
   if 0<=xx<w and 0<=yy<h:
    at=yy*w+xx
    if data[at]!=255 and target[data[at]][2]>max(target[data[at]][:2]) and data[at]!=new:data[at]=new;counts[label]+=1
 if not args.magic_only and args.bank in (None,'warrior'):
  for action,name,width in [('AS','player',96),('AW','walk',96),('AT','attack',128)]:
   for d,group in enumerate(decode(get(fr'PlrGFX\Warrior\WLS\WLS{action}.CL2'),width)):
    for n,(h,rows) in enumerate(group):
     key=f'{name}_{d}_{n}';m=re.search(r'(static const u8 '+key+r'\[\]=\{)([^}]+)',text)
     data=bytearray(map(int,m[2].split(',')))
     repair(data,122,99,rows,width//2-61,h-102,'warrior')
     text=text[:m.start(2)]+','.join(map(str,data))+text[m.end(2):]
  (R/'assets.h').write_text(text)
 if not args.magic_only and args.bank in (None,'ranged'):
  ff=frames((R/'ranged_assets.h').read_text());bank=bytearray((R/'ranged-pixels.bin').read_bytes());idx=0
  bow=[]
  for folder,prefix,actions in [('Rogue','RLB',[('AS',96),('AW',96),('AT',128)]),('Sorceror','SLT',[('AS',96),('AW',96),('FM',128)])]:
   for action,width in actions:
    for d,group in enumerate(decode(get(fr'PlrGFX\{folder}\{prefix}\{prefix}{action}.CL2'),width)):
     for n,(h,rows) in enumerate(group):
      off,_,w,hh,ax,ay,*_=ff[idx];idx+=1;x0=width//2-ax;y0=h-6-ay
      data=bank[off:off+w*hh]
      repair(data,w,hh,rows,x0,y0,folder.lower(),prefix=='RLB')
      bank[off:off+w*hh]=data
      if prefix=='RLB':
       candidates=[(x-x0,y-y0) for y,row in enumerate(rows) for x,v in enumerate(row) if v in cool and y<h*3//4 and abs(x-width//2)>14]
       pair=max(((a,b) for a in candidates for b in candidates),key=lambda p:(p[0][0]-p[1][0])**2+(p[0][1]-p[1][1])**2,default=((0,0),(0,0)))
       a,b=pair
       bow.append((*a,*b) if abs(a[1]-b[1])>=18 else (0,0,0,0))
  meta=json.loads((R/'ranged-assets-manifest.json').read_text())
  idx=meta['staff_clip'][0]
  for group in decode(get(r'PlrGFX\Sorceror\SLT\SLTAT.CL2'),128):
   for h,rows in group:
    off,_,w,hh,ax,ay,*_=ff[idx];idx+=1;data=bank[off:off+w*hh]
    repair(data,w,hh,rows,64-ax,h-6-ay,'sorceror')
    bank[off:off+w*hh]=data
  (R/'ranged-pixels.bin').write_bytes(bank)
  (R/'bow_strings.h').write_text('/* Source bow-tip positions, per native bow pose. */\nstatic const unsigned char bowStrings[224][4]={\n'+''.join('{'+','.join(map(str,p))+'},\n' for p in bow)+'};\n')
 if not args.magic_only and args.bank in (None,'monster'):
  mf=entries((R/'monster_assets.h').read_text(),'monsterFrames[]={');bank=bytearray((R/'monster-pixels.bin').read_bytes());idx=0
  for monster in records():
   trn=normalize_translation(get(monster['translation'])) if monster['translation'] else bytes(range(256))
   for st,letter in enumerate('nwahds'):
    count=monster['frames'][st]
    if not count:continue
    for group in decode(get(monster['path'].replace('%c',letter)),monster['width']):
     for h,rows in group[:count]:
      off,w,hh,ax,ay,*_=mf[idx];idx+=1
      translated=[[trn[v] if v>=0 else -1 for v in row] for row in rows]
      data=bank[off:off+w*hh];repair(data,w,hh,translated,monster['width']//2-ax,h-ay,'monsters')
      bank[off:off+w*hh]=data
  (R/'monster-pixels.bin').write_bytes(bank)
 if args.bank and args.bank!='ground':return
 if args.bank!='ground':
  magic=(R/'magic_assets.h').read_text();clips=entries(magic,'magicClips[]={');fs=entries(magic,'magicFrames[]={');rs=entries(magic,'magicRows[]={');bank=bytearray((R/'magic-pixels.bin').read_bytes())
  for name,path,width,hero in [('GOLEMW',r'Monsters\Golem\GolemW.CL2',96,False),('GOLEMA',r'Monsters\Golem\GolemA.CL2',96,False)]+[(prefix+'FM',fr'PlrGFX\{folder}\{prefix}\{prefix}FM.CL2',width,True) for folder,prefix,width in [('Warrior','WLS',96),('Rogue','RLB',96),('Sorceror','SLT',128)]]:
   art=int(re.search(r'#define ART_'+name+r' (\d+)',magic)[1]);first,count,dirs=clips[art];idx=first
   for group in decode(get(path),width):
    for h,rows in group[:count]:
     start,w,hh,ax,ay=fs[idx];idx+=1
     for x,y,new in points(rows,'casts_golem',name=='RLBFM'):
      xx=x-width//2+ax;yy=y-h+(6 if hero else 0)+ay
      if not(0<=xx<w and 0<=yy<hh):continue
      off,bounds=rs[start+yy];lo=bounds&255;hi=bounds>>8
      if lo<=xx<hi and bank[off+xx-lo]!=255 and target[bank[off+xx-lo]][2]>max(target[bank[off+xx-lo]][:2]) and bank[off+xx-lo]!=new:bank[off+xx-lo]=new;counts['casts_golem']+=1
  (R/'magic-pixels.bin').write_bytes(bank)
  if args.magic_only:return
 # CEL items have separate transparency conventions, supplied by their importer.
 module=ast.parse((R/'build_system_art.py').read_text());func=next(n for n in module.body if isinstance(n,ast.FunctionDef) and n.name=='cel')
 env={'struct':struct,'Image':Image};exec(compile(ast.Module(body=[func],type_ignores=[]),'cel','exec'),env)
 art=(R/'system_art.h').read_text();gf=entries(art,'static const GroundArt uiGroundFrames[] = {');m=re.search(r'(static const u8 uiGroundPixels\[\d+\] = \{)([^}]+)',art);bank=bytearray(map(int,m[2].strip().strip(',').split(',')));idx=0
 for name in ('GoldFlip','FBttle','FBttleDB','SwrdFlip','Bow','Staff','Scroll'):
  raw=get('Items\\'+name+'.CEL')
  for n in range(1,struct.unpack_from('<I',raw)[0]+1):
   im=env['cel'](raw,n,96,True);off,w,hh,ax,ay=gf[idx];idx+=1
   if not w:continue
   source=list(im.getdata());rows=[[v if v else -1 for v in source[y*96:(y+1)*96]] for y in range(im.height)]
   data=bank[off:off+w*hh];repair(data,w,hh,rows,48-ax,im.height-ay,'ground_items');bank[off:off+w*hh]=data
 art=art[:m.start(2)]+'\n'+''.join(','.join(map(str,bank[i:i+32]))+',\n' for i in range(0,len(bank),32))+art[m.end(2):];(R/'system_art.h').write_text(art)
 if args.bank=='ground':return
 # Preserve the fixed grounding patches as part of the repaired asset recipe.
 spec=json.loads((R/'idle-feet-patches.json').read_text())
 bank=bytearray((R/'ranged-pixels.bin').read_bytes());text=(R/'assets.h').read_text()
 for patch in spec['patches']:
  if patch['bank']=='warrior':
   m=re.search(r'static const u8 '+patch['name']+r'\[\]=\{([^}]+)',text);data=bytearray(map(int,m[1].split(',')));w=122
  else:
   off,_,w,h,*_=ff[patch['index']];data=bank[off:off+w*h]
  patch['fixed']=region(data,w,patch['box']).hex()
 for patch in spec['patches']:
  original=bytes.fromhex(patch['original'])
  if patch['bank']=='warrior':
   m=re.search(r'(static const u8 '+patch['name']+r'\[\]=\{)([^}]+)',text)
   data=bytearray(map(int,m[2].split(',')));paste(data,122,patch['box'],original)
   text=text[:m.start(2)]+','.join(map(str,data))+text[m.end(2):]
  else:
   off,_,w,h,*_=ff[patch['index']];data=bank[off:off+w*h]
   paste(data,w,patch['box'],original);bank[off:off+w*h]=data
 spec['source_hashes']['assets.h']=hashlib.sha256(text.encode()).hexdigest()
 spec['source_hashes']['ranged-pixels.bin']=hashlib.sha256(bank).hexdigest()
 spec['source_hashes']['monster-pixels.bin']=hashlib.sha256((R/'monster-pixels.bin').read_bytes()).hexdigest()
 (R/'idle-feet-patches.json').write_text(json.dumps(spec,indent=2)+'\n')
 report={'source_sha256':sources,'frames_scanned':dict(scanned),'pixels_changed':dict(counts),'spell_overlay_policy':'elemental composite sheets and standalone spell light retain their source colours','bow_frames':len(bow)}
 (R/'source-sprite-audit.json').write_text(json.dumps(report,indent=2)+'\n');print(json.dumps({k:v for k,v in report.items() if k!='source_sha256'}))
if __name__=='__main__':main()
