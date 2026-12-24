#include "coef.h"
#include "tracks.h"
#define R16(a) (*(volatile unsigned short*)(a))
#define R32(a) (*(volatile unsigned*)(a))
#define BASE 0x098ebf98u
#define BUF ((signed char*)0x030072c0)
#define DIR R32(0x0203fe80)
#define T0 R16(0x4000102)
#define T1 R16(0x4000106)
#define DMA R32(0x40000c4)
#define SRC R32(0x40000bc)
typedef struct { unsigned id,pos,side,loops,feeds,late,peak;int last,older; } State;
#define S (*(volatile State*)0x0203fec0)
static __attribute__((noinline)) void fill(signed char*dst){
 unsigned id=S.id,pos=S.pos;
 const unsigned char *p=(const unsigned char*)(BASE+tracks[id][0]+pos*35);
 unsigned h=p[0]|p[1]<<8|p[2]<<16;
 p+=3;
 int u=S.last,v=S.older;
 for(unsigned block=0;block<2;block++,h>>=12){
  int g=gain[h&63],c=a[(h>>6)&63],d=b[(h>>6)&63];
  for(unsigned i=0;i<16;i++){
   int q=*p++;
   for(unsigned j=0;j<4;j++,q>>=2){
    int z=((u*c+v*d+128)>>8)+g*((q&3)*2-3);
    if(z>8127)z=8127;
    if(z<-8128)z=-8128;
    *dst++=(u+z+64)>>7;
    *dst++=(z+32)>>6;
    v=u;u=z;
   }
  }
 }
 if(++pos>=tracks[id][1]){pos=0;u=v=0;S.loops++;}
 S.pos=pos;S.last=u;S.older=v;
}
static void mirror(void){
 for(int i=0;i<32;i++)((unsigned*)BUF)[128+i]=((unsigned*)BUF)[i];
}
void start(void){
 if(!*(volatile unsigned char*)0x2025fb8)return;
 unsigned ime=R16(0x4000208);R16(0x4000208)=0;
 unsigned id=0;
 if(!DIR)DIR=BASE;
 for(unsigned i=1;i<6;i++)if(DIR==BASE+i*0x36000)id=i;
 if(S.id!=id){S.id=id;S.pos=S.last=S.older=S.loops=0;}
 S.side=0;
 fill(BUF);fill(BUF+256);mirror();
 R32(0x2025fbc)=0;
 R16(0x4000100)=0xf555;
 R16(0x4000104)=0xff00;
 SRC=(unsigned)BUF;R32(0x40000c0)=0x40000a0;DMA=0xb6400004;
 T1=0xc4;T0=0x80;
 R16(0x4000208)=ime;
}
void feed(void){
 R16(0x4000202)=16;
 R16(0x3007ff8)|=16;
 unsigned side=S.side^1;S.side=side;
 if(!side){
  while(R16(0x4000100)>0xff80){}
  T0=0;
  unsigned clock=R16(0x4000100),delay=R16(0x4000104)&255;
  DMA=0;
  SRC=(unsigned)BUF+((delay+13)&~15u)+16;
  DMA=0xb6400004;
  R16(0x4000100)=clock;T0=128;R16(0x4000100)=0xf555;
  if(delay>96)S.late++;
  if(delay>S.peak)S.peak=delay;
 }
 fill(BUF+((side^1)<<8));
 if(side)mirror();
 S.feeds++;
}
