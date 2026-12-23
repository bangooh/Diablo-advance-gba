#include <stdint.h>
#include <assert.h>
#include <stdio.h>
#include <string.h>
unsigned campaign_lz11(const uint8_t*,unsigned,uint8_t*);
int campaignFastDecode(uint8_t*,unsigned,const uint8_t*,unsigned);
static uint8_t raw[8192],encoded[16384],dest[8256];
static unsigned seed=99;static unsigned next(void){seed=seed*1664525u+1013904223u;return seed;}
int main(void){
 for(unsigned t=0;t<400;t++){
  unsigned size=t<20?t:next()%8193;
  for(unsigned i=0;i<size;i++)raw[i]=t%5==0?255:t%5==1?i%4:t%5==2?i%8:t%5==3?i%7:next()>>24;
  unsigned bytes=campaign_lz11(raw,size,encoded);assert(bytes<=sizeof encoded);
  for(unsigned alignment=0;alignment<4;alignment++){
   memset(dest,77,sizeof dest);uint8_t*out=dest+16+alignment;
   assert(!campaignFastDecode(out,size,encoded,bytes));assert(!memcmp(out,raw,size));
   for(unsigned i=0;i<16+alignment;i++)assert(dest[i]==77);
   for(unsigned i=16+alignment+size;i<sizeof dest;i++)assert(dest[i]==77);
   for(unsigned n=0;n<4;n++)assert(campaignFastDecode(out,size,encoded,n)==-1);
   assert(campaignFastDecode(out,size+1,encoded,bytes)==-1);
  }
 }
 puts("PASS 1600 LZ11 round trips, byte alignments, overlap/run patterns, boundary guards and invalid headers");
}
