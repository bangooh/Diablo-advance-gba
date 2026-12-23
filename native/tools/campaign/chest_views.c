#define TRAVEL_HELPERS_ONLY 1
#include "travel_test.c"
static void pose(int x,int z,int yaw){x=(x-8)*256+128;z=(87-z)*256+128;writev("px",x);writev("pz",z);writev("fx",x*256);writev("fz",z*256);writev("yaw",yaw);writev("floorCached",0);writev("quickPage",0);writev("aNeedsRelease",0);writev("meleeLock",-1);rendered(3);run(3);}
/* The north side can put a closed door within A-button range. */
static void position(int x,int z){
 writev("px",x);writev("pz",z);writev("fx",x*256);writev("fz",z*256);
 writev("floorCached",0);writev("aNeedsRelease",0);writev("meleeLock",-1);
}
#include "prop_approach.h"
int main(int argc,char**argv){
 assert(argc==4);S=argv[2];mLogSetDefaultLogger(&logger);c=GBACoreCreate();assert(c->init(c));mCoreConfigInit(&c->config,"water-well");c->setVideoBuffer(c,pixels,240);assert(c->loadROM(c,VFileOpen(argv[1],O_RDONLY)));c->reset(c);rendered(2);key(8);for(int i=0;i<4;i++)key(1);assert(readv("inTown"));
 pose(25,29,0);key(1);assert(!readv("inTown"));empty();
 unsigned props=sym(S,"worldProps"),count=readv("worldPropCount"),mask=0;
 for(unsigned i=0;i<count;i++){
  unsigned p=props+8*i;if(c->busRead8(c,p+4)!=1)continue;
  unsigned size=c->busRead8(c,p+5);assert(size<3);mask|=1u<<size;
  printf("CHEST slot%u size%u\n",i,size);
  propApproach(p);assert(readv("spentProps")&(1u<<i));
 }
 assert(mask==7);
 unsigned spent=readv("spentProps");travel(0);travel(1);assert(readv("spentProps")==spent);empty();
 /* Put the three sizes at equal depth in a clear room for side by side inspection. */
 unsigned cells=readv("dungeonCells");int best=0,x=0,z=0;
 for(int j=5;j<75;j++)for(int i=5;i<75;i++){
  int n=0;for(int y=-3;y<=3;y++)for(int a=-3;a<=3;a++)n+=c->busRead8(c,cells+80*(j+y)+i+a)==1;
  if(n>best){best=n;x=i*256+128;z=j*256+128;}
 }
 assert(best>=45);position(x+175,z);writev("yaw",0);writev("heading",32);writev("worldPropCount",3);writev("pickupNoticeTime",0);
 for(int i=0;i<3;i++){
  unsigned p=props+8*i;c->busWrite16(c,p,x+(i-1)*361);c->busWrite16(c,p+2,z+276);
  c->busWrite8(c,p+4,1);c->busWrite8(c,p+5,(i+1)%3);c->busWrite16(c,p+6,0);
 }
 /* Same seed and positions across closed, opening and spent captures. */
 for(int side=0;side<2;side++){
  if(side)writev("campaignSeed",readv("campaignSeed")^1);
  for(int j=0;j<3;j++){
   writev("spentProps",j?7:0);writev("floorCached",0);
   for(int i=0;i<3;i++)c->busWrite16(c,props+8*i+6,j==1?1:0);
   rendered(3);run(2);
   if(j==1)assert(c->busRead16(c,props+6)<2048);
   screenshot(side*3+j,argv[3]);
  }
 }
 writev("worldPropCount",2);position(x,z);
 for(int i=0;i<2;i++){
  unsigned p=props+8*i;c->busWrite16(c,p,x+(i?240:-240));
  c->busWrite8(c,p+4,i?6:20);c->busWrite8(c,p+5,0);
 }
 for(int j=0;j<2;j++){
  writev("spentProps",j?3:0);writev("floorCached",0);rendered(6);run(2);screenshot(6+j,argv[3]);
 }
 assert(!readv("campaignInflateFailures"));puts("PASS three chests");c->deinit(c);
}
