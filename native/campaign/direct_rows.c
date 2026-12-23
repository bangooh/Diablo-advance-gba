/* Lossless raw row spans. Live sprites read these directly from ROM; corpse
 * projection retains the full-image decoder as a compatibility fallback. */
#include <stdint.h>
static unsigned get16(const uint8_t*p){return p[0]|(unsigned)p[1]<<8;}
int campaignDecodeRows(uint8_t*out,unsigned size,const uint8_t*src,unsigned bytes){
 if(bytes<8||src[0]!=32||((unsigned)src[1]|(unsigned)src[2]<<8|(unsigned)src[3]<<16)!=size)return -1;
 unsigned w=get16(src+4),h=get16(src+6),pixels=w*h,bounds=(pixels+1)&~1u;
 if(!w||w>255||!h||h>255||bounds+2*h!=size||8+4*h>bytes)return -1;
 for(unsigned i=0;i<size;i++)out[i]=255;
 if(pixels&1)out[pixels]=0;
 for(unsigned y=0;y<h;y++){
  unsigned lo=src[8+2*y],hi=src[9+2*y],off=get16(src+8+2*h+2*y);
  if(lo>hi||hi>w||off<8+4*h||off>bytes||hi-lo>bytes-off)return -1;
  for(unsigned x=lo;x<hi;x++)out[y*w+x]=src[off+x-lo];
  out[bounds+2*y]=lo;out[bounds+2*y+1]=hi;
 }
 return 0;
}
