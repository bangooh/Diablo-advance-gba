"""Lossless native-size monster frames, shared body animation and per-kind TRNs."""
import sys,json,re,struct,zlib,hashlib
from pathlib import Path
R=Path(__file__).resolve().parents[2];sys.path[:0]=[str(R),str(R/'tools'),str(R/'tools/vendor/mpyq')]
from build_monsters import decode,normalize_translation
from mpq_read import read_mpq
from native_tables import retail,table
import mpyq
arc=mpyq.MPQArchive(sys.argv[1],listfile=False)
recipe = R/'roster.json'
if not recipe.exists():
 source=retail((R/'reference/monstdat.cpp').read_text());rows=table(source,'MonsterData monsterdata[] = {')
 avail=[x!='MAT_NEVER' for x in re.findall(r'MAT_\w+',re.search(r'char MonstAvailTbl\[\] = \{(.*?)\};',source,re.S)[1])]
old=(R/'monster_assets.h').read_text();frames=[tuple(map(int,re.findall(r'-?\d+',x))) for x in re.findall(r'\{([^{}]+)\}',old.split('static const MonsterFrame monsterFrames[]={')[1].split('};')[0])]
oldcount=len(frames);raw=(R/'monster-pixels.bin').read_bytes();bank=bytearray();lengths=[];escapes=[];seen={};new=[];rawhash=hashlib.sha256()
def emit(pixels,frame,escape=255):
 escapes.append(escape)
 assert len(pixels)<=38400
 rawhash.update(pixels);packed=zlib.compress(pixels,9)[2:-4]
 assert zlib.decompress(packed,-15)==pixels
 if packed not in seen:seen[packed]=len(bank);bank.extend(packed)
 new.append((seen[packed],*frame[1:]));lengths.append(len(packed))
for f in frames:emit(raw[f[0]:f[0]+f[1]*f[2]],f)
oldtypes=old.split('static const MonsterType monsterTypes[]={')[1].split('};')[0].strip().rstrip(',')
oldrecords=json.loads((R/'monster-manifest.json').read_text())['roster']
types=[oldtypes];maps=[bytes(range(256))]*6;catalog=[];bodycache={};ai=['AI_ZOMBIE','AI_SKELSD','AI_FALLEN','AI_SCAV']
pal=(R/'L1.PAL').read_bytes();palette=list(map(int,re.search(r'palette\[.*?\]\s*=\s*\{([^}]+)',(R/'assets.h').read_text()).group(1).split(',')));rgb=[((c&31)*255//31,((c>>5)&31)*255//31,((c>>10)&31)*255//31) for c in palette]
lut=bytes(min(range(168),key=lambda j:sum((rgb[j][k]-pal[i*3+k])**2 for k in range(3))) for i in range(256))
if recipe.exists():
 spec=json.loads(recipe.read_text())
 roster=[];avail={}
 for native,uid,enabled,*values in spec['actors']:
  avail[native]=enabled
  roster.append((native,dict(zip(spec['fields'],values)),uid))
else:
 unique_rows=table(source,'UniqMonstStruct UniqMonst[] = {')[:10]
 enum_source=(R/'reference/gameplay/native/enums.h').read_text().split('typedef enum _monster_id {')[1].split('} _monster_id;')[0]
 native_ids={name:int(value,0) for name,value in re.findall(r'(MT_\w+)\s*=\s*(0x[0-9A-Fa-f]+|\d+)',enum_source)}
 roster=[(native,v,None) for native,v in enumerate(rows) if avail[native] or native in (50,51,110)]
 for uid,u in enumerate(unique_rows):
  native=native_ids[u[0]];v=rows[native].copy()
  v[10]=u[1];v[7]=json.dumps('Monsters\\Monsters\\'+json.loads(u[2])+'.TRN')
  v[13]=str(2*int(u[3]) if int(u[3]) else int(v[13])+5);v[14]=v[15]=u[4];v[18]=u[6];v[21]=v[25]=u[7];v[22]=v[26]=u[8];v[29]=v[30]=u[9];v[33]=str((int(v[33])*2)&65535)
  # Quest speech/protection belongs to runtime state; retain the body's native
  # movement family for its hostile phase (Counselor/Succubus/Goat/etc.).
  if native in (50,51):roster=[(n,v,uid) if n==native else (n,base,old_uid) for n,base,old_uid in roster]
  else:roster.append((native,v,uid))
for native,v,uid in roster:
 name=json.loads(v[10]);path=json.loads(v[2]);width=int(v[0]);counts=list(map(int,re.findall(r'\d+',v[8])));rates=list(map(int,re.findall(r'\d+',v[9])));an=[]
 for state,(letter,count,rate) in enumerate(zip('nwahds',counts,rates)):
  if not count:an.append((0,0,1));continue
  key=(path.replace('%c',letter),width,count)
  if key not in bodycache:
   data=read_mpq(arc,key[0]);groups=decode(data,width);first=len(new)
   for direction,g in enumerate(groups):
    assert len(g)>=count
    for height,rows2 in g[:count]:
     pts=[(x,y) for y,row in enumerate(rows2) for x,c in enumerate(row) if c>=0]
     x0=min((x for x,y in pts),default=0);x1=max((x for x,y in pts),default=0)+1;y0=min((y for x,y in pts),default=0);y1=max((y for x,y in pts),default=0)+1
     used={rows2[y][x] for x,y in pts};escape=next((i for i in range(255) if i not in used),255);assert escape!=255 or 255 not in used
     pixels=bytes((escape if rows2[y][x]==255 else rows2[y][x]) if rows2[y][x]>=0 else 255 for y in range(y0,y1) for x in range(x0,x1))
     footy=max((y for x,y in pts if abs(x-width//2)<=24),default=y1-1);footx=min((x for x,y in pts if y==footy),key=lambda x:abs(x-width//2),default=width//2)
     emit(pixels,(0,x1-x0,y1-y0,width//2-x0,height-y0,footx-x0,footy-y0),escape)
   bodycache[key]=first
  an.append((bodycache[key],count,max(1,rate)))
 trn=normalize_translation(read_mpq(arc,json.loads(v[7]))) if v[7]!='NULL' else bytes([*range(255),0])
 mapping=bytes(lut[trn[i]] for i in range(256));maps.append(mapping)
 if v[16] not in ai:ai.append(v[16])
 vals=[ai.index(v[16]),int(v[13]),int(v[14]),int(v[15]),int(v[19]),int(v[20]),int(v[21]),int(v[22]),int(v[27]),int(v[33])]
 types.append('{'+','.join(map(str,vals))+',{'+','.join('{%d,%d,%d}'%a for a in an)+'}}')
 catalog.append(dict(kind=len(maps)-1,native_id=native,name=name,min_floor=15*int(v[11])//30+1,max_floor=15*int(v[12])//30+1,normal=bool(avail[native] and uid is None),ai=v[16],**({'unique_id':uid,'intelligence':int(v[18]),'resist':v[29]} if uid is not None else {})))
 print(name,'frames',len(new),'bank',len(bank),flush=True)
h=['/* Lossless frame compression; native dimensions and all animation frames retained. */', 'typedef struct { unsigned offset; u16 w,h; short ax,ay,footx,footy; } MonsterFrame;', 'typedef struct { u16 first; u8 count,rate; } MonsterAnim;', 'typedef struct { u8 ai,level;u16 hpMin,hpMax;u8 hit,hitFrame,damageMin,damageMax,armor;u16 xp;MonsterAnim anim[6]; } MonsterType;', 'extern const u8 monsterPixels[];', 'static const MonsterFrame monsterFrames[]={'+','.join('{'+','.join(map(str,f))+'}' for f in new)+'};', 'static const u8 campaignFrameEscape[]={'+','.join(map(str,escapes))+'};', 'static const u16 campaignFrameBytes[]={'+','.join(map(str,lengths))+'};', 'static const MonsterType monsterTypes[]={'+',\n'.join(types)+'};','static const u8 campaignMonsterLut[][256]={'+','.join('{'+','.join(map(str,m))+'}' for m in maps)+'};',f'#define CAMPAIGN_OLD_FRAMES {oldcount}', 'enum {'+','.join('CAMPAIGN_'+n+'='+str(i) for i,n in enumerate(ai))+'};']
h+=['static const u8 campaignMonsterMin[]={'+','.join(['1']*6+[str(r['min_floor']) for r in catalog])+'};','static const u8 campaignMonsterMax[]={'+','.join(['4']*6+[str(r['max_floor']) for r in catalog])+'};','static const u8 campaignMonsterNormal[]={'+','.join(['1']*6+[str(int(r['normal'])) for r in catalog])+'};']
assert len(new)<65536 and max(lengths)<65536
(R/'campaign/monster_assets.h').write_text('\n'.join(h)+'\n');(R/'campaign/monster-pixels.bin').write_bytes(bank)
(R/'campaign/monster_bank.s').write_text('.section .rodata\n.balign 4\n.global monsterPixels\nmonsterPixels:\n.incbin "campaign/monster-pixels.bin"\n')
(R/'campaign/monster-catalog.json').write_text(json.dumps(dict(records=catalog,frames=len(new),bytes=len(bank),source_pixel_hash=rawhash.hexdigest(),sha256=hashlib.sha256(bank).hexdigest()),indent=2)+'\n')
print('TOTAL',len(new),len(bank),max(f[1]*f[2] for f in new))
