"""Stabilize only planted idle-foot patches; keep upper poses and action art.
Patches use the same direction's original planted idle foot (see JSON recipe).
--restore is used before original-MPQ regeneration. Runtime work is unchanged.
"""
from pathlib import Path
import argparse,json,re,hashlib
ROOT=Path(__file__).resolve().parent

def frames(text):
 return [list(map(int,r.split(','))) for r in re.findall(r'\{([^}]+)\}',text.split('rangedFrames[]={')[1].split('};')[0])]
def region(data,w,box):
 x0,y0,x1,y1=box;return bytes(data[y*w+x] for y in range(y0,y1) for x in range(x0,x1))
def paste(data,w,box,patch):
 x0,y0,x1,y1=box;i=0
 for y in range(y0,y1):
  for x in range(x0,x1):data[y*w+x]=patch[i];i+=1

def main():
 ap=argparse.ArgumentParser();ap.add_argument('--restore',action='store_true');args=ap.parse_args()
 spec=json.loads((ROOT/'idle-feet-patches.json').read_text());assets=(ROOT/'assets.h').read_text();header=(ROOT/'ranged_assets.h').read_text();ff=frames(header);bank=bytearray((ROOT/'ranged-pixels.bin').read_bytes())
 changed=0
 for patch in spec['patches']:
  name=patch['name'];box=patch['box'];original=bytes.fromhex(patch['original']);fixed=bytes.fromhex(patch['fixed'])
  if patch['bank']=='warrior':
   match=re.search(r'(static const u8 '+name+r'\[\]=\{)([^}]+)(\};)',assets);data=bytearray(map(int,match[2].split(',')));w=122
  else:
   f=ff[patch['index']];off,_,w,h,*_=f;data=bank[off:off+w*h]
  assert region(data,w,box) in (original,fixed),name
  paste(data,w,box,original if args.restore else fixed)
  changed+=sum(a!=b for a,b in zip(original,fixed))
  if patch['bank']=='warrior':assets=assets[:match.start(2)]+','.join(map(str,data))+assets[match.end(2):]
  else:
   bank[off:off+w*h]=data;f[6:8]=patch['original_foot'] if args.restore else patch['fixed_foot']
 (ROOT/'assets.h').write_text(assets);(ROOT/'ranged-pixels.bin').write_bytes(bank)
 bounds=[]
 for f in ff:
  off,_,w,h,*_=f;f[1]=len(bounds)
  for y in range(h):
   xs=[x for x in range(w) if bank[off+y*w+x]!=255];a,b=(min(xs),max(xs)+1) if xs else (0,0);bounds.append(a|(b<<8))
 header=re.sub(r'(rangedFrames\[\]=\{).*?(\};)',lambda m:m[1]+'\n'+'\n'.join('{'+','.join(map(str,f))+'},' for f in ff)+'\n'+m[2],header,flags=re.S)
 header=re.sub(r'(rangedBounds\[\]=\{)[^}]+',lambda m:m[1]+','.join(map(str,bounds)),header)
 (ROOT/'ranged_assets.h').write_text(header)
 manifest=json.loads((ROOT/'ranged-assets-manifest.json').read_text());manifest['bank_sha256']=hashlib.sha256(bank).hexdigest()
 manifest['idle_feet_fix']=not args.restore
 for a,f in zip(manifest['frames'],ff):
  off,_,w,h,*_=f;p=bank[off:off+w*h];a.update(converted_opaque=sum(v!=255 for v in p),opaque_black=p.count(0),transparent=p.count(255))
 (ROOT/'ranged-assets-manifest.json').write_text(json.dumps(manifest,indent=2)+'\n')
 print(('Restored' if args.restore else 'Fixed'),'idle foot patches:',len(spec['patches']),'frames;',changed,'changed pixel indices; no runtime work')
if __name__=='__main__':main()
