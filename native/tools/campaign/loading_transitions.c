/* mGBA transition timer. Arguments: ROM, nm symbols, campaign seed.
 * Starts at stairs with an empty enemy roster. Keep the terrain version
 * fixed and quest gates disabled when comparing the two builds. */
#define TRAVEL_HELPERS_ONLY 1
#include "travel_test.c"

static void measure(void){
 unsigned old=readv("dungeonFloorNumber"),target=old+1;
 empty();
 int x=readv("dungeonDownX")*256+128,z=readv("dungeonDownZ")*256+128;
 writev("px",x);writev("pz",z);writev("fx",x*256);writev("fz",z*256);
 writev("floorCached",0);writev("quickPage",0);writev("meleeLock",-1);
 writev("aNeedsRelease",0);writev("playerHealth",70);
 c->setKeys(c,0);run(30);
 unsigned guard=sym(S,"__iwram_end")+8;
 for(int j=0;j<64;j+=4)c->busWrite32(c,guard+j,0xcafe1234);
 unsigned render=readv("renderFrames");c->setKeys(c,1);
 unsigned addr=sym(S,"campaignLoadingPhase"),prev=100,vb;
 for(vb=0;vb<3000;vb++){
  c->runFrame(c);
  unsigned phase=c->busRead32(c,addr);
  if(phase!=prev){printf(" t%u=%u",vb+1,phase);prev=phase;}
  if(readv("dungeonFloorNumber")==target&&readv("builtDungeonFloor")==target
     &&readv("renderFrames")>=render+2)break;
 }
 c->setKeys(c,0);run(40);
 assert(readv("dungeonFloorNumber")==target&&vb<3000);
 unsigned cx=readv("px")>>8,cz=readv("pz")>>8;
 assert(cx<80&&cz<80&&c->busRead8(c,readv("dungeonCells")+cz*80+cx));
 for(int j=0;j<64;j+=4)assert(c->busRead32(c,guard+j)==0xcafe1234);
 assert(!readv("campaignInflateFailures"));
 printf(" hash%08x PASS floor%u -> floor%u %u VBlanks\n",mapHash(),old+1,target+1,vb);
 fflush(stdout);
}
int main(int argc,char**argv){
 assert(argc==4);S=argv[2];mLogSetDefaultLogger(&logger);c=GBACoreCreate();assert(c->init(c));mCoreConfigInit(&c->config,"combat-analysis");c->setVideoBuffer(c,pixels,240);assert(c->loadROM(c,VFileOpen(argv[1],O_RDONLY)));c->reset(c);rendered(2);key(8);for(int i=0;i<4;i++)key(1);
 {unsigned seed=strtoul(argv[3],NULL,0);writev("campaignSeed",seed);writev("dungeonSeed",seed);writev("rng",20261205u^seed);
 c->busWrite8(c,sym(S,"questWorldVersion"),3);unsigned qpin=sym(S,"campaignQuests");const char *states="0111110111000111";
 for(unsigned j=0;j<16;j++){c->busWrite8(c,qpin+j,states[j]-'0');c->busWrite8(c,qpin+16+j,!j?2:0);}}

 writev("px",readv("dungeonDownX")*256+128);writev("pz",readv("dungeonDownZ")*256+128);writev("fx",readv("px")*256);writev("fz",readv("pz")*256);writev("floorCached",0);key(1);assert(!readv("inTown"));
 unsigned q=sym(S,"campaignQuests");
 for(unsigned f=1;f<16;f++){
  if(f==4)c->busWrite8(c,q+16+7,3);
  if(f==13)c->busWrite8(c,q+16+11,1);
  if(f==15){c->busWrite8(c,q+15,3);c->busWrite8(c,q+31,7);}
  measure();
 }
 c->deinit(c);
 return 0;
}
