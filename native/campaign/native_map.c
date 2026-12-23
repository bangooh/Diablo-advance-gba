#include "native_map.h"
#include "terrain_tables.inc"
unsigned campaignRegion(unsigned floor){return floor>=1&&floor<=16?(floor-1)/4+1:0;}
unsigned campaignDoorOrientation(unsigned region,unsigned p){
 if(region==1)return p==44?1:p==46?2:0;
 if(region==2)return p==12||p==540?1:p==16||p==541?2:0;
 /* L3 AddFenceDoors puts macro 146 between X neighbours and 147
  * between Y neighbours. Their doorway tiles are 530/537 and 533/540.
  * Orientation 2 spans X, so motion through that opening is along Z. */
 if(region==3)return p==530||p==537?2:p==533||p==540?1:0;
 return 0;
}
int campaignExpandNative(unsigned floor,const uint8_t macros[1600],uint8_t cells[6400],uint16_t pieces[6400]){
 unsigned region=campaignRegion(floor),count,solCount;const uint16_t *tiles;const uint8_t *sol;
#define REGION(N) case N:tiles=campaignL##N##TIL;sol=campaignL##N##SOL;count=sizeof(campaignL##N##TIL)/sizeof(uint16_t);solCount=sizeof(campaignL##N##SOL);break
 switch(region){REGION(2);REGION(3);REGION(4);default:return 0;}
#undef REGION
 /* Validate every index before publishing any output. */
 for(unsigned c=0;c<1600;c++)if(macros[c]&&(unsigned)macros[c]*4>count)return 0;
 for(unsigned i=0;i<count;i++)if(tiles[i]>=solCount)return 0;
 for(unsigned y=0;y<80;y++)for(unsigned x=0;x<80;x++){
  unsigned m=macros[y/2*40+x/2],p=m?tiles[(m-1)*4+(y&1)*2+(x&1)]:0;
  if(region==2){if(p==540)p=12;else if(p==541)p=16;}
  if(region==3){if(p==530)p=537;else if(p==533)p=540;}
  pieces[y*80+x]=(uint16_t)p;
  cells[y*80+x]=campaignDoorOrientation(region,p)?2:!(sol[p]&1);
 }
 return 1;
}
int campaignNearestOpen(const uint8_t cells[6400],int x,int y){
 int best=-1;unsigned distance=~0u;
 if((unsigned)x>=80||(unsigned)y>=80)return -1;
 for(int c=0;c<6400;c++)if(cells[c]){
  int dx=c%80-x,dy=c/80-y;unsigned d=(unsigned)(dx*dx+dy*dy);
  if(d<distance){distance=d;best=c;}
 }
 return best;
}
