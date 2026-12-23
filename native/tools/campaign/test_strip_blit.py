"""Exercise the actual full/strip rasterizer bodies with independent pixel buffers."""
from pathlib import Path
import subprocess
R=Path(__file__).resolve().parents[2];s=(R/'main.c').read_text();body=s[s.index('static void blitBounded('):s.index('#ifdef HOST_TEST\nstatic void blit(')]
prefix=r'''
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <assert.h>
typedef uint8_t u8;typedef uint16_t u16;typedef uint32_t u32;
#define ROM_CODE
#define HW_FLOOR 1
#define CAMPAIGN_NATIVE 1
#define VIEW_HEIGHT 112
#include "../../campaign/sprite_bounds.h"
typedef struct{unsigned offset;u16 w,h;short ax,ay,footx,footy;}MonsterFrame;
typedef struct{u32 offset;u16 bytes,rows;}CampaignStrip;
static unsigned char monsterPixels[128+5*5500] __attribute__((aligned(4)));
static u8 source[256*160],bandPixels[256*32+64] __attribute__((aligned(4)));
static u16 framebuffer[240*112/2],reference[240*112/2],depthBuffer[240*112],allBounds[160];
static volatile u16*fb=framebuffer;
static u8 shades[16][256],palette[256],composed[256];
static const u8*spriteTint,*spriteSourcePalette;
static unsigned spriteSourceEscape;
static u8 spriteComposedPalette[256];
static u16 spriteLimits[256];
static const u16 *spriteRomOffsets;
static const u8 *floorPaletteKeys[2];
static int inTown;
static u8 connectQueue[30*256];
static MonsterFrame monsterFrames[1];
static u16 campaignFrameBytes[1];
static const u8*monsterRawImage(const MonsterFrame*sp){(void)sp;return source;}
static int spriteBandFirst,spriteBandBegin,spriteBandEnd;
static int actorDepth,terrainVisible;
#define DEPTH_ROW(y) (depthBuffer+(y)*240)
static int actorRowDepth(int y){return 123+y;}
static int divi(int n,int d){return n/d;}
static unsigned requested;
static const u8*monsterStripImage(const MonsterFrame*sp,unsigned band){
 const CampaignStrip*t=(const CampaignStrip*)monsterPixels+band;unsigned n=sp->w*t->rows;
 memcpy(bandPixels,source+band*32*sp->w,n);campaignBuildBounds(bandPixels,sp->w,t->rows,(u16*)(bandPixels+((n+1)&~1u)));requested|=1u<<band;return bandPixels;
}
'''
suffix=r'''
static unsigned seed=71;static unsigned next(void){seed=1664525*seed+1013904223;return seed;}
int main(void){
 for(unsigned c=0;c<256;c++){palette[c]=255-c;for(unsigned i=0;i<16;i++)shades[i][c]=(c+i)%255;}
 for(unsigned test=0;test<5000;test++){
  unsigned sw=1+next()%160,sh=1+next()%160;int w=1+next()%320,h=1+next()%320,left=(int)(next()%500)-250,top=(int)(next()%400)-200;
  MonsterFrame sp={0,sw,sh,0,0,0,0};for(unsigned i=0;i<sw*sh;i++)source[i]=(next()%5)?255:next()%255;
  for(unsigned b=0;b<(sh+31)/32;b++)((CampaignStrip*)monsterPixels)[b]=(CampaignStrip){0,1,sh-b*32>32?32:sh-b*32};
  for(unsigned i=0;i<240*112;i++)depthBuffer[i]=next()%300;
  for(unsigned i=0;i<sizeof framebuffer/2;i++)framebuffer[i]=next();memcpy(reference,framebuffer,sizeof framebuffer);
  actorDepth=test%2;terrainVisible=1;spriteSourcePalette=test%3?palette:0;spriteSourceEscape=33;int shade=test%16,white=test%7==0;
  campaignBuildBounds(source,sw,sh,allBounds);fb=reference;blitBounded(source,sw,sh,left,top,w,h,shade,white,allBounds);
  /* Exercise mixed direct and decoded 32-row bands in the same draw. */
  unsigned directMask=0;
  for(unsigned b=0;b<(sh+31)/32;b++){
   if((test+b)%3==0)continue;
   directMask|=1u<<b;
   CampaignStrip*t=(CampaignStrip*)monsterPixels+b;
   t->offset=128+b*5500;
   u8*base=monsterPixels+t->offset;
   unsigned rows=t->rows,used=8+rows*4;
   base[0]=32;
   memcpy(base+8,allBounds+b*32,rows*2);
   for(unsigned j=0;j<rows;j++){
    unsigned y=b*32+j,lo=allBounds[y]&255,hi=allBounds[y]>>8;
    u16 off=used;
    memcpy(base+8+rows*2+j*2,&off,2);
    memcpy(base+used,source+y*sw+lo,hi-lo);
    used+=hi-lo;
   }
   assert(used<=5500);
   t->bytes=32768|used;
  }
  fb=framebuffer;requested=0;blitMonsterStrips(&sp,left,top,w,h,shade,white);
  assert(!memcmp(reference,framebuffer,sizeof framebuffer));assert(!spriteBandEnd&&!spriteBandFirst);
  unsigned expected=0;if(left<240&&left+w>0&&top<112&&top+h>0){int first=top<0?-top:0,last=top+h>112?112-top:h,step=sh*65536/h;for(int y=first;y<last;y++)expected|=1u<<(((y*step)>>16)/32);}
  assert(requested==(expected&~directMask));assert(!spriteRomOffsets);
 }
 puts("PASS 5000 full/mixed-strip framebuffer comparisons; only sampled visible bands requested; clipping, scaling, palette, flash and depth variants");
}
'''
path=R/'build/strip-validation/test_blit.c';path.parent.mkdir(exist_ok=True);path.write_text(prefix+body+suffix)
subprocess.run(['cc','-O2','-fsanitize=undefined','-fno-sanitize-recover=undefined',str(path),'-o',str(path.with_suffix(''))],check=True)
subprocess.run([str(path.with_suffix(''))],check=True)
