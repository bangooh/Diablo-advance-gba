"""Compare direct ROM row sampling with the unchanged full-image rasterizer."""
from pathlib import Path
import subprocess
R=Path(__file__).resolve().parents[2]
s=(R/'main.c').read_text();start=s.index('static void blitBounded(');end=s.index('\n#if HW_FLOOR && CAMPAIGN_NATIVE\nstatic ROM_CODE void blitMonsterStrips',start);body=s[start:end]
reference=body.replace('blitBounded(', 'referenceBlit(',1).replace('pixels+(spriteRomOffsets?spriteRomOffsets[(sy>>16)-bandFirst]-(bounds[(sy>>16)-bandFirst]&255):((sy>>16)-bandFirst)*sw)','pixels+((sy>>16)-bandFirst)*sw')
assert 'spriteRomOffsets' not in reference
prefix=r'''
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <assert.h>
typedef uint8_t u8;typedef uint16_t u16;
#define HW_FLOOR 1
#define CAMPAIGN_NATIVE 1
#define VIEW_HEIGHT 112
#define DEPTH_ROW(y) (depthBuffer+(y)*240)
static u16 spriteLimits[256],fullBounds[256],depthBuffer[240*112],framebuffer[240*112/2],expected[240*112/2],initial[240*112/2];
static u8 raw[65536],blob[65536],shades[16][256],palette[256],spriteComposedPalette[256];
static const u16*spriteRomOffsets;
static int spriteBandFirst,spriteBandBegin,spriteBandEnd,actorDepth,terrainVisible,spriteSourceEscape;
static const u8*spriteTint,*spriteSourcePalette;
static volatile u16*fb=framebuffer;
static int divi(int a,int b){return a/b;}
static int actorRowDepth(int y){return actorDepth+y*3;}
static unsigned rng=57391;static unsigned next(void){rng=rng*1664525+1013904223;return rng;}
int campaignDecodeRows(uint8_t*,unsigned,const uint8_t*,unsigned);
'''
suffix=r'''
int main(void){
 for(int s=0;s<16;s++)for(int x=0;x<256;x++)shades[s][x]=next()>>24;
 for(int x=0;x<256;x++)palette[x]=next()>>24;
 for(int test=0;test<10000;test++){
  int sw=1+next()%180,sh=1+next()%180;unsigned size=((sw*sh+1)&~1)+2*sh;
  memset(blob,0,sizeof blob);blob[0]=32;blob[1]=size;blob[2]=size>>8;blob[3]=size>>16;blob[4]=sw;blob[6]=sh;
  unsigned at=8+4*sh;if(at<(unsigned)sw)at=sw;
  u16*bounds=(u16*)(blob+8),*offsets=(u16*)(blob+8+2*sh);
  for(int y=0;y<sh;y++){
   int lo=next()%(sw+1),hi=lo+next()%(sw-lo+1);
   for(int x=0;x<sw;x++)raw[y*sw+x]=x<lo||x>=hi||next()%4==0?255:next()>>24;
   while(lo<hi&&raw[y*sw+lo]==255)lo++;
   while(hi>lo&&raw[y*sw+hi-1]==255)hi--;
   if(lo==hi)lo=hi=sw;
   bounds[y]=fullBounds[y]=lo|(hi<<8);offsets[y]=at;
   memcpy(blob+at,raw+y*sw+lo,hi-lo);at+=hi-lo;
  }
  u8 decoded[65536];assert(!campaignDecodeRows(decoded,size,blob,at));assert(!memcmp(decoded,raw,sw*sh));assert(!memcmp(decoded+((sw*sh+1)&~1),bounds,2*sh));
  for(int i=0;i<240*112/2;i++)initial[i]=next()>>16;
  for(int i=0;i<240*112;i++)depthBuffer[i]=next()%1000;
  int left=(int)(next()%650)-320,top=(int)(next()%450)-230,w=1+next()%450,h=1+next()%440,shade=next()%16,white=next()%2;
  actorDepth=next()%500;terrainVisible=next()%2;spriteTint=next()%2?shades[next()%16]:0;spriteSourcePalette=next()%2?palette:0;spriteSourceEscape=17;
  spriteBandFirst=spriteBandBegin=spriteBandEnd=0;
  if(test&1){int first=next()%sh,last=first+1+next()%(sh-first),step=sh*65536/h;spriteBandFirst=first;spriteBandBegin=(first*65536+step-1)/step;spriteBandEnd=(last*65536+step-1)/step;}
  memcpy(framebuffer,initial,sizeof initial);spriteRomOffsets=0;referenceBlit(raw+spriteBandFirst*sw,sw,sh,left,top,w,h,shade,white,fullBounds+spriteBandFirst);memcpy(expected,framebuffer,sizeof expected);
  memcpy(framebuffer,initial,sizeof initial);spriteRomOffsets=offsets+spriteBandFirst;blitBounded(blob,sw,sh,left,top,w,h,shade,white,bounds+spriteBandFirst);assert(!memcmp(expected,framebuffer,sizeof expected));spriteRomOffsets=0;
 }
 puts("PASS 10000 direct-row framebuffer and fallback-decode comparisons");return 0;
}
'''
out=R/'build/direct-sprite';out.mkdir(exist_ok=True)
(out/'test.c').write_text(prefix+reference+body+suffix)
subprocess.run(['cc','-O2','-fsanitize=undefined','-fno-sanitize-recover=all',str(out/'test.c'),str(R/'campaign/direct_rows.c'),'-o',str(out/'test')],check=True)
subprocess.run([str(out/'test')],check=True)
