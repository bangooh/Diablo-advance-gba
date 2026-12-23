"""Check cached contours against a fresh rebuild at all eight orientations."""
from pathlib import Path
import math,subprocess
R=Path(__file__).resolve().parents[2]
s=(R/'system_ui.inc').read_text();s=s[s.index('#include "map_arrow_art.h"'):s.index('static int mapLineOfSight')]
prefix='''#include <assert.h>
#include <string.h>
#include <stdio.h>
typedef unsigned char u8;typedef unsigned short u16;
#define ROM_CODE
static int px,pz,yaw,heading,mapMoveX,mapMoveZ,mapVisible=1,mapCacheValid;
static int dungeonDownX=60,dungeonDownZ=60;
static u8 dungeonCells[6400],exploredMap[800],pixels[240*160];
static int absi(int n){return n<0?-n:n;}
static int direction(int x,int z){return 0;}
static void writePixel(int x,int y,int c){assert(x>=0&&x<240&&y>=0&&y<160);pixels[y*240+x]=c;}
'''+ 'static const int sine[256]={'+','.join(str(round(math.sin(i*math.pi/128)*256)) for i in range(256))+'};\n'
reference=s[s.index('static ROM_CODE void rebuildMapContours'):s.index('static void mapContourDot')].replace('rebuildMapContours(', 'rebuildMapContoursReference(').replace('for(int y=y0;y<y1;y++)','for(int y=0;y<MAP_SAMPLE_SIZE;y++)').replace('for(int x=x0+((x0+p+qq)&1);x<x1;x+=2)','for(int x=(p+qq)&1;x<MAP_SAMPLE_SIZE;x+=2)')
reference+=s[s.index('static ROM_CODE void drawSystemMap'):].replace('drawSystemMap(', 'drawSystemMapReference(').replace('rebuildMapContours(', 'rebuildMapContoursReference(')
main='''
int main(void){
 memset(exploredMap,255,sizeof exploredMap);
 for(int z=0;z<80;z++)for(int x=0;x<80;x++)dungeonCells[z*80+x]=(x%7!=0&&z%9!=0);
 unsigned comparisons=0,reused=0;
 for(int phase=0;phase<3;phase++){
 memset(exploredMap,phase==0?255:0,sizeof exploredMap);
 if(phase)for(int z=phase==1?20:0;z<60;z+=2)for(int x=phase==1?20:0;x<60;x+=2){int at=z*80+x;exploredMap[at>>3]|=3<<(at&7);exploredMap[(at>>3)+10]|=3<<(at&7);}
 for(int d=0;d<256;d+=32)for(int start=6;start<75;start+=17){
  yaw=d;px=start*256+128;pz=(80-start)*256+128;mapCacheValid=0;drawSystemMap();
  for(int step=0;step<45;step++){
   px+=33;pz-=19;int oldp=mapOriginP,oldq=mapOriginQ;
   memset(pixels,0,sizeof pixels);drawSystemMap();
   reused+=(oldp==mapOriginP&&oldq==mapOriginQ);
   u8 cached[sizeof pixels];memcpy(cached,pixels,sizeof pixels);
   u16 contours[sizeof mapContourPixels/2];memcpy(contours,mapContourPixels,sizeof contours);int cp=mapOriginP,cq=mapOriginQ,cn=mapContourCount;
   memset(pixels,0,sizeof pixels);mapCacheValid=0;drawSystemMapReference();
   if(memcmp(cached,pixels,sizeof pixels)){for(int k=0;k<sizeof pixels;k++)if(cached[k]!=pixels[k])fprintf(stderr,"difference d%d step%d px%d pz%d old%d,%d new%d,%d pixel%d,%d\\n",d,step,px,pz,cp,cq,mapOriginP,mapOriginQ,k%240,k/240);return 1;}comparisons++;
   memcpy(mapContourPixels,contours,sizeof contours);mapOriginP=cp;mapOriginQ=cq;mapContourCount=cn;
  }
 }
 }
 assert(reused>1000);printf("PASS %u cached/fresh pixel comparisons across eight orientations, edges and fractional positions (%u reused)\\n",comparisons,reused);
}
'''
p=R/'build/minimap_cache_test.c';p.write_text(prefix+s+reference+main)
subprocess.run(['cc','-O2','-I',str(R),str(p),'-o',str(R/'build/minimap_cache_test')],check=True)
subprocess.run([str(R/'build/minimap_cache_test')],check=True)
