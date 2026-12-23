#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
typedef uint8_t u8;typedef uint16_t u16;
#define ROM_CODE
#include "../../campaign/sprite_bounds.h"
static uint32_t seed=19;
static unsigned next(void){seed=seed*1664525u+1013904223u;return seed;}
int main(void){
 u8 storage[255*7+8];u16 rows[7];unsigned cases=0;
 for(unsigned alignment=0;alignment<4;alignment++)for(unsigned width=1;width<=255;width++)for(unsigned kind=0;kind<100;kind++){
  u8*p=storage+alignment;memset(storage,255,sizeof storage);
  for(unsigned y=0;y<7;y++){
   unsigned lo=next()%(width+1),hi=next()%(width+1);if(lo>hi){unsigned t=lo;lo=hi;hi=t;}
   if(kind==0)lo=hi=width;if(kind==1){lo=0;hi=width;}
   for(unsigned x=lo;x<hi;x++)p[y*width+x]=next()%256;
  }
  campaignBuildBounds(p,width,7,rows);
  for(unsigned y=0;y<7;y++){
   unsigned lo=0,hi=width;while(lo<hi&&p[y*width+lo]==255)lo++;while(hi>lo&&p[y*width+hi-1]==255)hi--;
   assert(rows[y]==(lo|(hi<<8)));cases++;
  }
 }
 printf("PASS %u row cases, widths1..255, all four alignments, empty/full/sparse rows\n",cases);
}
