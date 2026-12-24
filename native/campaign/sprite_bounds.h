#include <stdint.h>
typedef uint32_t CampaignBoundsWord __attribute__((may_alias));
/* Width is at most 255; rows use a half-open [lo,hi) source interval. */
static ROM_CODE void campaignBuildBounds(const u8*dest,unsigned width,unsigned height,u16*rows){
  for(unsigned y=0;y<height;y++){
   const u8*row=dest+y*width;unsigned lo=0,hi=width;
   /* EWRAM word reads skip four transparent pixels at a time. */
   while(lo<hi&&((uintptr_t)(row+lo)&3)&&row[lo]==255)lo++;
   if(!((uintptr_t)(row+lo)&3))while(hi-lo>=4&&*(const CampaignBoundsWord*)(row+lo)==0xffffffffu)lo+=4;
   while(lo<hi&&row[lo]==255)lo++;
   while(hi>lo&&((uintptr_t)(row+hi)&3)&&row[hi-1]==255)hi--;
   if(!((uintptr_t)(row+hi)&3))while(hi-lo>=4&&*(const CampaignBoundsWord*)(row+hi-4)==0xffffffffu)hi-=4;
   while(hi>lo&&row[hi-1]==255)hi--;
   rows[y]=lo|(hi<<8);
  }
}
