"""Repair source blue-gray lower-leg samples in every Rogue bow pose."""
from pathlib import Path
import argparse,json,re
from build_monsters import decode,read_mpq,mpyq
from build_idle_feet import frames,region,paste
from clean_sprite_fringe import FRINGE

def main():
 ap=argparse.ArgumentParser();ap.add_argument('mpq');args=ap.parse_args()
 archive=mpyq.MPQArchive(args.mpq,listfile=False)
 ff=frames(Path('ranged_assets.h').read_text())
 bank=bytearray(Path('ranged-pixels.bin').read_bytes())
 total=0;index=0
 for action,width in [('AS',96),('AW',96),('AT',128)]:
  groups=decode(read_mpq(archive,fr'PlrGFX\Rogue\RLB\RLB{action}.CL2'),width)
  for group in groups:
   for height,rows in group:
    off,_,w,h,ax,ay,*_=ff[index];index+=1
    x0=width//2-ax;y0=height-6-ay
    for y,row in enumerate(rows):
     if y<height*3//4:continue
     for x,v in enumerate(row):
      if v not in (184,185,186,187,188,189,190):continue
      xx=x-x0;yy=y-y0
      if not(0<=xx<w and 0<=yy<h):continue
      at=off+yy*w+xx
      old=bank[at]
      if old in FRINGE:
       bank[at]=FRINGE[old];total+=1
 Path('ranged-pixels.bin').write_bytes(bank)
 print('Source-index lower-leg correction:',index,'Rogue frames;',total,'opaque pixels')
if __name__=='__main__':main()
