/* Run with <campaign.gba> <symbols.txt> using libmgba. No user save is mounted.
 * Game creation and confirmation use the controller. Teleport only to skip
 * walking to the church and Wirt, and set gold at each price boundary. */
#define TRAVEL_HELPERS_ONLY 1
#include "travel_test.c"

static void position(unsigned x,unsigned z){
 writev("px",x);writev("pz",z);writev("fx",x*256);writev("fz",z*256);
 writev("floorCached",0);writev("aNeedsRelease",0);
}

static void checkWirt(void){
 unsigned p=sym(S,"townNpcs")+5*8,paid=sym(S,"townWirtPaid");
 position(c->busRead16(c,p)*256+348,c->busRead16(c,p+2)*256+128);
 key(1);assert(readv("quickPage")==10&&readv("townNpc")==5);
 key(128);key(1);assert(readv("townMenuMode")==5);
 for(int k=0;k<4;k++){
  unsigned gold=k>=2?49:0,dismiss=1+(k&1);
  writev("purse",gold);key(1);assert(readv("townMenuMode")==3);
  key(dismiss);assert(readv("townMenuMode")==0);
  assert(readv("purse")==gold&&!c->busRead8(c,paid));
  key(1);assert(readv("townMenuMode")==5);
 }
 writev("purse",50);key(1);
 assert(readv("townMenuMode")==1&&!readv("purse")&&c->busRead8(c,paid)==1);
 key(1);assert(readv("townMenuMode")==2&&readv("townQuotePrice")>0);
 key(2);key(2);key(128);key(1);
 assert(readv("townMenuMode")==1&&c->busRead8(c,paid)==1);
 key(8);assert(readv("quickPage")==0);
 puts("PASS Wirt denies 0/49 gold after A and B, accepts 50 only once");
}

static void checkReload(unsigned seed,unsigned hash){
 empty();writev("purse",1778);key(12);
 assert(readv("purse")==1778&&!readv("quickPage")&&!readv("inTown"));
 key(8);key(64);key(1);run(120);assert(readv("campaignArchiveBank"));
 unsigned bank=readv("campaignArchiveBank");
 writev("playerHealth",0);writev("purse",1);key(1);run(120);
 assert(readv("campaignArchiveBank")==bank);
 key(64);key(64);key(1);assert(readv("quickPage")==8);
 key(1);assert(!readv("quickPage")&&!readv("inTown"));
 assert(readv("campaignSeed")==seed&&readv("purse")==1778&&readv("playerHealth")>0);
 assert(mapHash()==hash);
 key(8);key(64);key(128);key(128);key(1);assert(readv("quickPage")==8);
 key(2);assert(readv("campaignSeed")==seed&&readv("purse")==1778);
 key(128);key(128);key(1);assert(readv("quickPage")==8);key(1);
 assert(readv("inTown")&&readv("campaignSeed")!=seed&&readv("purse")==1778);
 puts("PASS chord, death guard, stable map after load, new-game cancellation and confirmed reroll");
}

int main(int argc,char**argv){
 assert(argc==3);S=argv[2];mLogSetDefaultLogger(&logger);setbuf(stdout,NULL);
 const unsigned delays[]={0,78,291,39,92,135};
 unsigned seeds[6],maps[6];
 for(unsigned i=0;i<6;i++){
  c=GBACoreCreate();assert(c->init(c));mCoreConfigInit(&c->config,"completion-start");
  c->setVideoBuffer(c,pixels,240);assert(c->loadROM(c,VFileOpen(argv[1],O_RDONLY)));
  c->reset(c);rendered(2);run(delays[i]);
  unsigned cls=i<3?0:i-3,difficulty=i<3?0:i==5?2:1;
  key(8);key(1);key(1);for(unsigned j=0;j<cls;j++)key(128);key(1);
  for(unsigned j=0;j<difficulty;j++)key(128);
  key(1);assert(readv("inTown")&&readv("playerClass")==cls&&readv("campaignDifficulty")==difficulty);
  seeds[i]=readv("campaignSeed");assert(seeds[i]);
  if(!i)checkWirt();
  position(readv("dungeonDownX")*256+128,readv("dungeonDownZ")*256+128);
  key(1);assert(!readv("inTown")&&readv("campaignSeed")==seeds[i]);
  maps[i]=mapHash();
  printf("boot %u delay %u seed %08x map1 %08x\n",i,delays[i],seeds[i],maps[i]);
  for(unsigned j=0;j<i;j++)assert(seeds[i]!=seeds[j]&&maps[i]!=maps[j]);
  if(i==1)checkReload(seeds[i],maps[i]);
  assert(!readv("campaignInflateFailures"));c->deinit(c);
 }
 puts("PASS six distinct campaigns including three fresh normal Warriors");
 return 0;
}
