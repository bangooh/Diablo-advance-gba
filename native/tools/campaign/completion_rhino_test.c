#define TRAVEL_HELPERS_ONLY 1
#include "travel_test.c"
static void position(int x,int z){writev("px",x);writev("pz",z);writev("fx",x*256);writev("fz",z*256);writev("floorCached",0);writev("quickPage",0);writev("aNeedsRelease",0);writev("attackActive",0);writev("meleeLock",-1);writev("playerHealth",70);}
int main(int argc,char**argv){
 assert(argc==4);S=argv[2];mLogSetDefaultLogger(&logger);c=GBACoreCreate();assert(c->init(c));mCoreConfigInit(&c->config,"completion-rhino");c->setVideoBuffer(c,pixels,240);assert(c->loadROM(c,VFileOpen(argv[1],O_RDONLY)));c->reset(c);rendered(2);key(8);for(int i=0;i<4;i++)key(1);position(readv("dungeonDownX")*256+128,readv("dungeonDownZ")*256+128);key(1);empty();writev("shieldEquipped",0);
 /* Loading regenerates props. Pick a clear lane that stays clear on reload. */
 unsigned map=readv("dungeonCells"),props=sym(S,"worldProps"),count=readv("worldPropCount"),x=0,z=0;
 for(unsigned zz=3;zz<77&&!x;zz++)for(unsigned xx=3;xx<70&&!x;xx++){
  int ok=1;
  for(unsigned a=0;a<8;a++)for(int b=-1;b<=1;b++)if(c->busRead8(c,map+(zz+b)*80+xx+a)!=1)ok=0;
  for(unsigned i=0;ok&&i<count;i++){
   unsigned tx=c->busRead16(c,props+8*i)>>8,tz=c->busRead16(c,props+8*i+2)>>8;
   if(tz==zz&&tx>=xx&&tx<xx+8)ok=0;
  }
  if(ok){x=xx*256+128;z=zz*256+128;}
 }
 assert(x);
 unsigned e=sym(S,"enemies");for(unsigned j=0;j<40;j++)c->busWrite8(c,e+j,0);c->busWrite32(c,e,x);c->busWrite32(c,e+4,z);c->busWrite32(c,e+8,32768);c->busWrite32(c,e+12,0);c->busWrite32(c,e+16,x*256);c->busWrite32(c,e+20,z*256);c->busWrite16(c,e+24,10000);c->busWrite16(c,e+26,10000);c->busWrite8(c,e+28,64);c->busWrite8(c,e+29,5);c->busWrite8(c,e+32,64);c->busWrite8(c,e+35,3);c->busWrite8(c,e+36,160);position(x+6*256,z);
 writev("quickPage",5);writev("menuCursor",0);key(1);run(600);c->busWrite8(c,e+35,0);writev("quickPage",8);writev("confirmAction",3);key(1);assert(c->busRead8(c,e+35)==3&&c->busRead32(c,e+8)==32768);writev("shieldEquipped",0);puts("PASS in-flight Rhino ray and fixed velocity survive Flash save/load");
 unsigned start=readv("px");for(unsigned t=0;t<600&&c->busRead8(c,e+35)==3;t++)c->runFrame(c);assert(c->busRead8(c,e+35)!=3);
 /* mGBA may return at VBlank after campaignRhinoStop clears the flag
  * but before the same tick applies damage and knockback. */
 rendered(1);
 assert(readv("px")==start+256&&readv("pz")==z);assert(readv("playerHealth")<70&&readv("playerHealth")>0);printf("PASS native Rhino secondary damage and one-tile impact knockback, HP %d\n",readv("playerHealth"));assert(!readv("campaignInflateFailures"));c->deinit(c);
}
