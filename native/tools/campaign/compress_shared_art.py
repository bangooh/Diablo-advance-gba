from pathlib import Path
import re,zlib,hashlib,json
R=Path(__file__).resolve().parents[2]
def values(text,marker):return [list(map(int,re.findall(r'-?\d+',s))) for s in re.findall(r'\{([^{}]+)\}',text.split(marker)[1].split('};')[0])]
report=[]
for bank in ['ranged','magic']:
 h=(R/(bank+'_assets.h')).read_text();raw=(R/(bank+'-pixels.bin')).read_bytes();frames=values(h,'static const '+('RangedFrame rangedFrames' if bank=='ranged' else 'MagicFrame magicFrames')+'[]={')
 if bank=='magic':rows=values(h,'static const MagicRow magicRows[]={')
 payload=bytearray();offsets=[];sizes=[];seen={};digest=hashlib.sha256()
 for f in frames:
  if bank=='ranged':offset,bounds,w,height,*rest=f;pixels=raw[offset:offset+w*height]
  else:
   first,w,height,*rest=f;pixels=bytearray([255])*(w*height)
   for y in range(height):
    offset,bounds=rows[first+y];lo=bounds&255;hi=bounds>>8;pixels[y*w+lo:y*w+hi]=raw[offset:offset+hi-lo]
   pixels=bytes(pixels)
  assert len(pixels)<=38400;digest.update(pixels);packed=zlib.compress(pixels,9)[2:-4];assert zlib.decompress(packed,-15)==pixels
  if packed not in seen:seen[packed]=len(payload);payload.extend(packed)
  offsets.append(seen[packed]);sizes.append(len(packed))
 name=bank.capitalize();(R/f'campaign/{bank}_codec.h').write_text(f'static const unsigned campaign{name}Offsets[]={{'+','.join(map(str,offsets))+'};\n'+f'static const u16 campaign{name}Sizes[]={{'+','.join(map(str,sizes))+'};\n')
 if bank=='magic':
  with (R/'campaign/magic_codec.h').open('a') as f:f.write('static const u16 campaignMagicBounds[]={'+','.join(str(row[1]) for row in rows)+'};\n')
 (R/f'campaign/{bank}-pixels.bin').write_bytes(payload);(R/f'campaign/{bank}_bank.s').write_text(f'.section .rodata\n.balign 4\n.global {bank}Pixels\n{bank}Pixels:\n.incbin "campaign/{bank}-pixels.bin"\n')
 report.append(dict(bank=bank,frames=len(frames),original_bytes=len(raw),compressed_bytes=len(payload),source_pixel_hash=digest.hexdigest(),sha256=hashlib.sha256(payload).hexdigest()))
 print(report[-1],flush=True)
(R/'campaign/shared-art-codec.json').write_text(json.dumps(report,indent=2)+'\n')
