#include <stdio.h>
#include <assert.h>
#include <string.h>
#define HOST_TEST
#include "main.c"
static u8 canvas[256*256];static u16 a[240*160/2],b[240*160/2];
static void checkAdditiveMagic(void){
 for(int src=0;src<168;src++)for(int dst=0;dst<168;dst++){
  int result=palette[additiveColors[src][dst]];
  for(int shift=0;shift<=10;shift+=5)assert(((result>>shift)&31)>=((palette[dst]>>shift)&31));
  if(!src)assert(additiveColors[src][dst]==dst);
 }
 const int arts[]={ART_BLUEXFR,ART_BLUEXBK,ART_MANASHLD,ART_LGHNING,ART_MINILTNG};
 for(unsigned i=0;i<sizeof arts/sizeof *arts;i++){
  const MagicClip*clip=&magicClips[arts[i]];
  int brighter=0;
  for(int frame=0;frame<clip->count;frame++){
   const MagicFrame*f=&magicFrames[clip->first+frame];
   int w=f->w*3/2,h=f->h*3/2;
   memset(a,254,sizeof a);memset(b,2,sizeof b);
   fb=a;blitMagic(f,-10,20,w,h,0);
   fb=b;blitAdditiveMagic(f,-10,20,w,h,0);
   for(int n=0;n<240*160/2;n++)for(int shift=0;shift<=8;shift+=8){
    int src=(a[n]>>shift)&255,dst=(b[n]>>shift)&255;
    assert(dst==(src==254?2:additiveColors[src][2]));
    brighter+=dst!=2;
   }
  }
  assert(brighter);
 }
 puts("PASS blue effects blend with the background, preserve transparent pixels and never darken an underlying channel");
}
int main(void){
 actorDepth=terrainVisible=0;unsigned checks=0;
 checkAdditiveMagic();
 for(int art=ART_WLSFM;art<=ART_RLBQM;art++){
  const MagicClip*clip=&magicClips[art];
  for(int frame=0;frame<clip->count*clip->dirs;frame++)
   assert(magicFrames[clip->first+frame].w<=96);
 }
 for(unsigned n=0;n<sizeof magicFrames/sizeof*magicFrames;n++){
  const MagicFrame*f=&magicFrames[n];memset(canvas,255,sizeof canvas);
  for(int y=0;y<f->h;y++){const MagicRow*r=&magicRows[f->row+y];int lo=r->bounds&255,hi=r->bounds>>8;memcpy(canvas+y*f->w+lo,magicPixels+r->offset,hi-lo);}
  for(int v=0;v<4;v++){
   int w=f->w*(v+1)/2+1,h=f->h*(v+1)/2+1,x=v==0?-30:v==1?200:60,y=v==2?-40:20;
   memset(a,254,sizeof a);memset(b,254,sizeof b);fb=a;blitMagic(f,x,y,w,h,v);fb=b;blitBounded(canvas,f->w,f->h,x,y,w,h,v,0,0);
   assert(!memcmp(a,b,sizeof a));checks++;
  }
 }
 printf("PASS %u lossless row-span sprite renders equal independent full-canvas sampling, including clipping and opaque black\n",checks);return 0;
}
