/* Run against a fresh release ROM and its matching map, using mGBA.
 * Set up only the actors, positions and RNG. Decisions, velocities, impact,
 * recovery, melee and the Flash round trip all run inside the game. */
#define TRAVEL_HELPERS_ONLY 1
#include "travel_test.c"

enum { STAND, WALK, ATTACK, HIT };
enum { ZOMBIE=6, BLACK_DEATH=9, FIEND=42, BLINK=43, GLOOM=44, FAMILIAR=45, BUTCHER=55, VIPER=80, AZURE=83 };
enum { EX=0, EZ=4, VX=8, VZ=12, QX=16, QZ=20, KIND=28, STATE=29,
       FRAME=30, WAIT=33, DELAY=34, FEAR=35, RALLY=36 };
static unsigned e,x,z;
static unsigned byte(unsigned index){return c->busRead8(c,e+index);}

static void position(unsigned a,unsigned b){
 writev("px",a);writev("pz",b);writev("fx",a*256);writev("fz",b*256);
 writev("floorCached",0);writev("quickPage",0);writev("aNeedsRelease",0);
 writev("attackActive",0);writev("meleeLock",-1);writev("playerHealth",70);
}
static void lane(void){
 /* Props regenerate on load. Retain them and pick a genuinely clear lane. */
 unsigned map=readv("dungeonCells"),props=sym(S,"worldProps"),count=readv("worldPropCount");
 /* Cathedral landing cells can be marked as floor under solid masonry.
  * Keep the lane away from both footprints, including the arched wings. */
 int ux=(readv("dungeonSpawnX")>>8)-1,uz=readv("dungeonSpawnZ")>>8;
 int dx=readv("dungeonDownX"),dz=readv("dungeonDownZ");
 for(int zz=3;zz<77;zz++)for(int xx=3;xx<70;xx++){
  if(zz>=uz-6&&zz<=uz+2&&xx<=ux+3&&xx+7>=ux-3)continue;
  if(zz>=dz-4&&zz<=dz+1&&xx<=dx+2&&xx+7>=dx-2)continue;
  int ok=1;
  for(unsigned a=0;a<8;a++)for(int b=-1;b<=1;b++)
   if(c->busRead8(c,map+(zz+b)*80+xx+a)!=1)ok=0;
  for(unsigned j=0;ok&&j<count;j++){
   int tx=c->busRead16(c,props+8*j)>>8,tz=c->busRead16(c,props+8*j+2)>>8;
   if(tz==zz&&tx>=xx&&tx<xx+8)ok=0;
  }
  if(ok){x=xx*256+128;z=zz*256+128;return;}
 }
 assert(0 && "no safe eight-tile lane");
}
static void setup(unsigned type,unsigned distance,unsigned seed){
 writev("quickPage",5);rendered(2);empty();
 for(unsigned j=0;j<40;j+=4)c->busWrite32(c,e+j,0);
 c->busWrite32(c,e+EX,x);c->busWrite32(c,e+EZ,z);
 c->busWrite16(c,e+24,10000);c->busWrite16(c,e+26,10000);c->busWrite8(c,e+KIND,type);
 writev("shieldEquipped",0);writev("rng",seed);writev("logicRemainder",0);
 position(x+distance*256,z);
}
static void raiderBoot(int argc,char **argv){
 assert(argc==4);setbuf(stdout,NULL);S=argv[2];mLogSetDefaultLogger(&logger);
 c=GBACoreCreate();assert(c->init(c));mCoreConfigInit(&c->config,"completion-raiders");
 c->setVideoBuffer(c,pixels,240);assert(c->loadROM(c,VFileOpen(argv[1],O_RDONLY)));
 c->reset(c);rendered(2);if(getenv("QA_DELAY"))run(atoi(getenv("QA_DELAY")));
 key(8);for(int i=0;i<4;i++)key(1);assert(readv("inTown"));
 position(readv("dungeonDownX")*256+128,readv("dungeonDownZ")*256+128);key(1);
 assert(!readv("inTown")&&!readv("dungeonFloorNumber"));
 empty();e=sym(S,"enemies");lane();printf("seed %08x lane %u,%u\n",readv("campaignSeed"),x,z);
}

#ifndef RAIDER_HELPERS_ONLY
static unsigned word(unsigned index){return c->busRead32(c,e+index);}
static int hostileLightning(unsigned bolts){
 for(unsigned i=0;i<16;i++){
  unsigned b=bolts+52*i;
  if(c->busRead8(c,b+45)==3&&c->busRead8(c,b+48)==1)return 1;
 }
 return 0;
}
static void saveWhileCharging(void){
 writev("quickPage",5);writev("menuCursor",0);key(1);run(600);
 assert(readv("campaignArchiveBank")&&byte(FEAR)==3);
 unsigned previous=word(EX);
 c->busWrite8(c,e+FEAR,0);c->busWrite32(c,e+VX,0);c->busWrite8(c,e+KIND,0);
 writev("quickPage",8);writev("confirmAction",3);key(1);
 assert(!readv("quickPage")&&byte(KIND)==GLOOM&&byte(FEAR)==3);
 assert(word(VX)==32768&&word(VZ)==0&&word(EX)>=previous&&word(EZ)==z);
 assert(word(QX)==word(EX)*256&&word(QZ)==z*256);
 puts("PASS Gloom in-flight Flash save/load restores actor and fixed ray");
}
static void charge(unsigned type){
 unsigned distance=type==GLOOM?6:2;
 /* First randomN(100) from 18 is 0. No forced charge or direction. */
 setup(type,distance,18);
 for(unsigned t=0;t<100&&(byte(FEAR)!=3||word(EX)==x);t++)run(1);
 printf("kind %u state %u charge %u x %u vx %u\n",type,byte(STATE),byte(FEAR),word(EX),word(VX));
 assert(byte(FEAR)==3&&word(VX)==32768&&word(VZ)==0&&word(EX)>x&&word(EZ)==z);
 if(type==GLOOM)saveWhileCharging();
 for(unsigned t=0;t<300&&byte(FEAR)==3;t++)run(1);
 /* Avoid reading a partially updated actor exactly at VBlank. */
 rendered(1);
 assert(!byte(FEAR)&&byte(STATE)==HIT&&byte(DELAY)==2&&!byte(RALLY));
 assert(word(EX)+256==readv("px")&&word(EZ)==z);
 assert(readv("px")==x+distance*256&&readv("pz")==z&&readv("playerHealth")==70);
 for(unsigned t=0;t<400&&byte(STATE)!=ATTACK;t++)run(1);
 assert(byte(STATE)==ATTACK);
 printf("PASS kind %u non-damaging charge, no knockback, recovery and melee\n",type);
}
static void zombies(void){
 /* First rolls 8, 10, 12 and 14 are just below each type's threshold.
  * Verify that the first decision moves rather than a later reroll. */
 for(unsigned type=ZOMBIE;type<=BLACK_DEATH;type++){
  unsigned seed=22+type-ZOMBIE;
  setup(type,3,seed);
  for(unsigned t=0;t<80&&byte(STATE)==STAND;t++)run(1);
  assert(byte(STATE)==WALK&&readv("rng")==seed*1664525u+1013904223u);
 }
 puts("PASS all four zombie types take the first step at intelligence-specific thresholds");
}
static void butcher(void){
 /* A roll of 96 would make the generic melee behavior wait here. */
 setup(BUTCHER,3,16);
 for(unsigned t=0;t<120&&byte(STATE)==STAND&&!byte(WAIT);t++)run(1);
 assert(byte(STATE)==WALK&&!byte(WAIT));
 for(unsigned t=0;t<300&&byte(STATE)!=ATTACK;t++)run(1);
 assert(byte(STATE)==ATTACK&&word(EX)>x&&word(EZ)==z);
 puts("PASS Butcher pursues into melee without generic random delay");
}
static void retreat(unsigned type){
 x+=256;setup(type,1,18);
 for(unsigned t=0;t<120&&byte(STATE)!=ATTACK;t++)run(1);
 assert(byte(STATE)==ATTACK);
 for(unsigned t=0;t<160&&word(EX)>=x;t++)run(1);
 assert(word(EX)<x&&word(EZ)==z&&byte(STATE)==WALK&&byte(FEAR)==2);
 for(unsigned t=0;t<160&&word(EZ)==z;t++)run(1);
 assert(word(EZ)!=z&&byte(STATE)==WALK&&!byte(FEAR));
 printf("PASS kind %u melee, backward step and side step\n",type);
 x-=256;
}
static void familiar(void){
 /* Leave the rear tile clear for the first retreat step. */
 x+=256;setup(FAMILIAR,1,18);
 unsigned bolts=sym(S,"magicBolts");int hostile=0;
 for(unsigned t=0;t<100&&!hostile;t++){
  run(1);
  hostile=hostileLightning(bolts);
 }
 assert(hostile&&byte(STATE)==ATTACK);
 for(unsigned t=0;t<160&&readv("playerHealth")==70;t++)run(1);
 assert(byte(STATE)==ATTACK&&byte(FRAME)<4); /* Before the melee impact. */
 assert(readv("playerHealth")<70&&readv("playerHealth")>0);
 for(unsigned t=0;t<200&&word(EX)>=x;t++)run(1);
 assert(word(EX)<x);x-=256;
 puts("PASS Familiar attack starts hostile Lightning, damages hero and retreats");
}
int main(int argc,char **argv){
 raiderBoot(argc,argv);
 charge(GLOOM);for(unsigned type=VIPER;type<=AZURE;type++)charge(type);
 zombies();butcher();retreat(FIEND);retreat(BLINK);familiar();assert(!readv("campaignInflateFailures"));c->deinit(c);
}
#endif
