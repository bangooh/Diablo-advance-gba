from pathlib import Path
import subprocess
R=Path(__file__).resolve().parents[2]
s=(R/'magic_render.inc').read_text()
limits=s[s.index('static void magicSpriteLimits'):s.index('static __attribute__((noinline)) void blitMagic')]
body=s[s.index('static u8 magicBlendMaps'):s.index('static ROM_CODE void magicArtAt')]
normal=s[s.index('static __attribute__((noinline)) void blitMagic'):s.index('/* Blue spell overlays')]
normalref=normal.replace('blitMagic(', 'referenceNormal(',1).replace('decoded+(rowOffsets?rowOffsets[sy>>16]:(sy>>16)*f->w+lo)', 'decoded+(sy>>16)*f->w+lo')
reference='static ROM_CODE void referenceBlit(const MagicFrame*f,int left,int top,int w,int h,int shade){\n if(w<1||h<1||left>=240||left+w<=0||top>=VIEW_HEIGHT||top+h<=0)return;\n int start=left<0?-left:0,end=left+w>240?240-left:w;\n int ys=top<0?-top:0,ye=top+h>VIEW_HEIGHT?VIEW_HEIGHT-top:h;\n int dx=divi(f->w*65536,w),dy=divi(f->h*65536,h),sy=ys*dy;\n magicSpriteLimits(f->w,dx);\n const u8*lut=shades[shade];\n#if HW_FLOOR && CAMPAIGN_NATIVE\n const u8*decoded=campaignMagicImage(f);\n#endif\n for(int y=ys;y<ye;y++,sy+=dy){\n#if HW_FLOOR && CAMPAIGN_NATIVE\n  unsigned bounds=campaignMagicBounds[f->row+(sy>>16)];int lo=bounds&255,hi=bounds>>8;\n#else\n  const MagicRow*r=&magicRows[f->row+(sy>>16)];int lo=r->bounds&255,hi=r->bounds>>8;\n#endif\n  if(lo>=hi)continue;\n  int begin=spriteLimits[lo],stop=spriteLimits[hi];\n  if(begin<start)begin=start;\n  if(stop>end)stop=end;\n  if(begin>=stop)continue;\n  const u8*row=\n#if HW_FLOOR && CAMPAIGN_NATIVE\n decoded+(sy>>16)*f->w+lo;\n#else\n magicPixels+r->offset;\n#endif\n \n  const u16*wall=actorDepth&&terrainVisible?DEPTH_ROW(top+y):0;\n  int depth=wall?actorRowDepth(top+y):0,sx=begin*dx;\n  for(int i=begin;i<stop;i++,sx+=dx){\n   int x=left+i;\n   if(wall&&depth>=wall[x])continue;\n   int color=row[(sx>>16)-lo];\n   if(color==255)continue;\n   color=lut[color];\n   if(!color||(unsigned)color>=sizeof additiveColors/sizeof *additiveColors)continue;\n   volatile u16*out=fb+(top+y)*120+(x>>1);\n   unsigned pair=*out,shift=(x&1)*8;\n   *out=(pair&~(255u<<shift))|(additiveColors[color][(pair>>shift)&255]<<shift);\n  }\n }\n}\n'

prefix=r"""
#include <stdint.h>
#include <assert.h>
#include <string.h>
#include <stdio.h>
typedef uint8_t u8;typedef uint16_t u16;
#define ROM_CODE
#define HW_FLOOR 1
#define CAMPAIGN_NATIVE 1
#define VIEW_HEIGHT 112
#define DEPTH_ROW(y) (depthBuffer+(y)*240)
typedef struct{unsigned row;int w,h;}MagicFrame;
static MagicFrame magicFrames[1];static u16 campaignMagicSizes[1];static u8 blob[65536];
static u8 source[256*160],shades[16][256],additiveColors[64][256];
static u16 campaignMagicBounds[160],spriteLimits[256],framebuffer[240*112/2],expected[240*112/2],initial[240*112/2],depthBuffer[240*112];
static volatile u16*fb=framebuffer;static int actorDepth,terrainVisible;
static const u8*campaignMagicImage(const MagicFrame*f){return campaignMagicSizes[0]?source:blob;}
static void writePixel(int x,int y,unsigned col){unsigned i=y*120+(x>>1),shift=(x&1)*8;framebuffer[i]=(framebuffer[i]&~(255u<<shift))|(col<<shift);}
static int actorRowDepth(int y){return actorDepth+y*3;}
static int divi(int a,int b){return a/b;}
static unsigned rng=0x954f239a;static unsigned next(void){rng=rng*1664525+1013904223;return rng;}
"""
suffix=r"""
#define f magicFrames[0]
int main(void){
 for(int l=0;l<16;l++)for(int c=0;c<256;c++)shades[l][c]=next()>>24;
 for(int l=0;l<64;l++)for(int c=0;c<256;c++)additiveColors[l][c]=next()>>24;
 for(int test=0;test<5000;test++){
  f=(MagicFrame){0,1+next()%160,1+next()%160};
  for(int y=0;y<f.h;y++){int lo=f.w,hi=0;for(int x=0;x<f.w;x++){unsigned c=next()>>24;if(c%3==0)c=255;source[y*f.w+x]=c;if(c!=255){if(x<lo)lo=x;hi=x+1;}}campaignMagicBounds[y]=lo|(hi<<8);}
  unsigned at=2*f.h;for(int y=0;y<f.h;y++){unsigned lo=campaignMagicBounds[y]&255,hi=campaignMagicBounds[y]>>8;((u16*)blob)[y]=at;if(lo<hi){memcpy(blob+at,source+y*f.w+lo,hi-lo);at+=hi-lo;}}
  for(int i=0;i<240*112/2;i++)initial[i]=next()>>16;
  for(int i=0;i<240*112;i++)depthBuffer[i]=next()%700;
  actorDepth=next()%400;terrainVisible=next()%2;
  int left=(int)(next()%600)-300,top=(int)(next()%340)-180,w=1+next()%360,h=1+next()%320,shade=next()%16;
  campaignMagicSizes[0]=1;memcpy(framebuffer,initial,sizeof initial);referenceBlit(&f,left,top,w,h,shade);memcpy(expected,framebuffer,sizeof expected);
  campaignMagicSizes[0]=test&1;memcpy(framebuffer,initial,sizeof initial);blitAdditiveMagic(&f,left,top,w,h,shade);assert(!memcmp(expected,framebuffer,sizeof expected));
  campaignMagicSizes[0]=1;memcpy(framebuffer,initial,sizeof initial);referenceNormal(&f,left,top,w,h,shade);memcpy(expected,framebuffer,sizeof expected);
  campaignMagicSizes[0]=test&1;memcpy(framebuffer,initial,sizeof initial);blitMagic(&f,left,top,w,h,shade);assert(!memcmp(expected,framebuffer,sizeof expected));
 }
 puts("PASS 10000 exact ordinary/additive direct-row cases (clipping, scaling, depth, odd/even pixels)");return 0;
}
"""
out=R/'build/combat-fast-test';out.mkdir(parents=True,exist_ok=True)
p=out/'additive_test.c';p.write_text(prefix+limits+reference+body+normal+normalref+suffix)
subprocess.run(['cc','-O2','-fsanitize=undefined',str(p),'-o',str(out/'additive_test')],check=True)
subprocess.run([str(out/'additive_test')],check=True)
