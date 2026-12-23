// 16-bit writes are required for GBA video memory. Use unused OBJ space.
#include "coef.h"
#include "tracks.h"
#define R32(a) (*(volatile unsigned*)(a))
#define BASE 0x098ebf98u
typedef struct { unsigned id,pos,side,loops,feeds,late,peak;int last,older; } State;
#define S (*(volatile State*)0x0203fec0)
void decode(volatile unsigned short *dst){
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
    unsigned lo=((u+z+64)>>7)&255;
    *dst++=lo|((((unsigned)(z+32))>>6)<<8);
    v=u;u=z;
   }
  }
 }
 if(++pos>=tracks[id][1]){pos=0;u=v=0;S.loops++;}
 S.pos=pos;S.last=u;S.older=v;
}
