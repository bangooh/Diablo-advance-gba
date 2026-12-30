#include "fields.h"
// Rendering only. Use the already synchronized cast animation (3/4/5).
// Never enter the local spell simulator or the combat stream.
#define span ((void(*)(int,int,int,int))0x30060ec)
__attribute__((section(".flare"))) void flare(int shadow,int x,int y,int depth){
 ((void(*)(int,int,int,int))0x871bc4c)(shadow,x,y,depth);
 if(shadow)return;
 U pose=*(volatile H*)(T+20),a=pose>>5&7,t=pose&31;
 if(a<3||a>5||t>11)return;
 U angle=(BYTE(T+16)-W(0x2028a4c))&255;
 const short *sin=(const short*)0x80942d0;
 int scale=((int(*)(int,int))0x845cc00)(175616,depth<300?300:depth);
 int reach=(t<5?7:7+(t-5)*4)*scale;
 x+=sin[angle]*reach>>16;
 y-=(24*scale>>8)+(sin[(angle+64)&255]*reach>>17);
 if((U)(x-8)>=224||(U)(y-8)>=96)return;
 U color=a==3?86:a==4?37:163;
 int r=2+((t+1)&1);
 for(int i=-r;i<=r;i++){
  int d=r-(i<0?-i:i);
  span(y+i,x-d,x+d+1,color);
 }
 span(y,x-1,x+2,13);
 for(int i=0;i<4;i++){
  int k=(t*11+i*64)&255;
  int dx=sin[k]*6>>8,dz=sin[(k+64)&255]*6>>8;
  span(y+dz,x+dx,x+dx+1,color);
 }
}
