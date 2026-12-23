#include <mgba/core/core.h>
#include <mgba/core/log.h>
#include <mgba/gba/core.h>
#include <mgba-util/vfs.h>
#include <stdio.h>
#include <assert.h>
#include <fcntl.h>
#ifdef MEASURE_PROFILE
#include "build/symbols-profile.h"
#else
#include "build/symbols-release.h"
#endif
static color_t pixels[240*160];
static void quiet(struct mLogger*l,int c,enum mLogLevel level,const char*f,va_list a){if(level==mLOG_FATAL||level==mLOG_ERROR)vfprintf(stderr,f,a);}
static struct mLogger logger={quiet,0};
enum { UPDATE,AI,FLOOR_BUILD,FLOOR_COPY,SORT,CORPSE,SHADOW,LIVE,PLAYER,MONSTER,HUD,WAIT,N };
static const char*phaseNames[]={"update","ai","floor_build","floor_copy","sort","corpse","shadow","live","player_sprite","monster_sprite","hud","wait"};
static void run(struct mCore*c,int keys,int n,int heal){c->setKeys(c,keys);for(int i=0;i<n;i++){if(heal&&i%60==0)c->busWrite32(c,S_playerHealth,70);c->runFrame(c);}}
static void clearEnemies(struct mCore*c){for(int i=0;i<80;i++){unsigned m=S_enemies+i*40;for(int j=0;j<40;j+=4)c->busWrite32(c,m+j,0);c->busWrite8(c,m+38,1);}}
static void populateSix(struct mCore*c){
 int x=c->busRead32(c,S_px),z=c->busRead32(c,S_pz);
 for(int i=0;i<6;i++){unsigned m=S_enemies+i*40;c->busWrite32(c,m,x+(i%3-1)*460);c->busWrite32(c,m+4,z+480+(i/3)*370);
 c->busWrite16(c,m+24,192);c->busWrite16(c,m+26,192);c->busWrite8(c,m+28,i);c->busWrite8(c,m+32,128);c->busWrite8(c,m+33,20);c->busWrite8(c,m+38,0);}
}
static void snap(struct mCore*c,unsigned*cycles,unsigned*calls){
#ifdef MEASURE_PROFILE
 for(int i=0;i<N;i++){cycles[i]=c->busRead32(c,S_profileCycles+i*4);calls[i]=c->busRead32(c,S_profileCalls+i*4);}
#endif
}
int main(int argc,char**argv){
 assert(argc==2);mLogSetDefaultLogger(&logger);setbuf(stdout,NULL);
#ifdef MEASURE_PROFILE
 const int scenarios=5;
#else
 const int scenarios=4;
#endif
 const char*names[]={"start_idle","moving","rotating","six_monsters_idle","moving_frozen_floor"};
 for(int scene=0;scene<scenarios;scene++){
  struct mCore*c=GBACoreCreate();assert(c->init(c));mCoreConfigInit(&c->config,"bottleneck");c->setVideoBuffer(c,pixels,240);
  assert(c->loadROM(c,VFileOpen(argv[1],O_RDONLY)));c->reset(c);run(c,0,120,0);
  if(scene)clearEnemies(c);if(scene==3)populateSix(c);
  int keys=(scene==1||scene==4)?16:scene==2?256:0;
  run(c,keys,120,scene==3);
#ifdef MEASURE_PROFILE
  if(scene==4)c->busWrite32(c,S_profileFlags,1);
#endif
  unsigned before[N]={0},after[N]={0},bc[N]={0},ac[N]={0};snap(c,before,bc);
  unsigned f=c->busRead32(c,S_renderFrames);int x=c->busRead32(c,S_px),z=c->busRead32(c,S_pz);
  run(c,keys,1200,scene==3);unsigned frames=c->busRead32(c,S_renderFrames)-f;snap(c,after,ac);
  printf("{\"scene\":\"%s\",\"vblanks\":1200,\"frames\":%u,\"fps\":%.4f,\"dx\":%d,\"dz\":%d,\"hp\":%u,\"active\":%u",names[scene],frames,frames*59.7275/1200,(int)c->busRead32(c,S_px)-x,(int)c->busRead32(c,S_pz)-z,c->busRead32(c,S_playerHealth),c->busRead32(c,S_activeMonsters));
#ifdef MEASURE_PROFILE
  printf(",\"floor_pixels\":%u,\"stages\":{",c->busRead32(c,S_profileFloorPixels));
  for(int i=0;i<N;i++)printf("%s\"%s\":{\"cycles\":%u,\"calls\":%u}",i?",":"",phaseNames[i],after[i]-before[i],ac[i]-bc[i]);
  printf("}");
#endif
  printf("}\n");c->deinit(c);
 }
 return 0;
}
