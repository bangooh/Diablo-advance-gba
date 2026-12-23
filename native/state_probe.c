#include <mgba/core/core.h>
#include <mgba/core/serialize.h>
#include <mgba/core/log.h>
#include <mgba/gba/core.h>
#include <mgba-util/vfs.h>
#include <assert.h>
#include <stdio.h>
#include <fcntl.h>
#include "build/state-symbols.h"
static color_t pixels[240*160];
static void quiet(struct mLogger*l,int c,enum mLogLevel level,const char*f,va_list a){if(level==mLOG_FATAL||level==mLOG_ERROR||level==mLOG_WARN){vfprintf(stderr,f,a);fputc('\n',stderr);}}
static struct mLogger logger={quiet,0};
static struct mCore*load(const char*rom,const char*state){
 struct mCore*c=GBACoreCreate();assert(c->init(c));mCoreConfigInit(&c->config,"blocked-move");c->setVideoBuffer(c,pixels,240);assert(c->loadROM(c,VFileOpen(rom,O_RDONLY)));c->reset(c);
 struct VFile*f=VFileOpen(state,O_RDONLY);assert(f);assert(mCoreLoadStateNamed(c,f,0));f->close(f);return c;
}
static int get(struct mCore*c,unsigned a){return (int)c->busRead32(c,a);}
int main(int argc,char**argv){
 assert(argc==3);mLogSetDefaultLogger(&logger);setbuf(stdout,NULL);struct mCore*c=load(argv[1],argv[2]);
 int x=get(c,S_px),z=get(c,S_pz);
 printf("{\"initial\":{\"px\":%d,\"pz\":%d,\"fx\":%d,\"fz\":%d,\"yaw\":%d,\"heading\":%d,\"health\":%d,\"attackActive\":%d,\"attackTime\":%d,\"prevKeys\":%d},\"nearby\":[",x,z,get(c,S_fx),get(c,S_fz),get(c,S_yaw),get(c,S_heading),get(c,S_playerHealth),get(c,S_attackActive),get(c,S_attackTime),get(c,S_prevKeys));
 int sep=0;
 for(int i=0;i<80;i++){
  unsigned m=S_enemies+i*40;int mx=get(c,m),mz=get(c,m+4),dx=mx-x,dz=mz-z;
  if(dx*dx+dz*dz>1024*1024)continue;
  printf("%s{\"id\":%d,\"x\":%d,\"z\":%d,\"distance_sq\":%d,\"hp\":%u,\"type\":%u,\"state\":%u,\"corpse\":%u,\"fromX\":%d,\"fromZ\":%d,\"toX\":%d,\"toZ\":%d}",sep++?",":"",i,mx,mz,dx*dx+dz*dz,c->busRead16(c,m+24),c->busRead8(c,m+28),c->busRead8(c,m+29),c->busRead8(c,m+38),get(c,m+8),get(c,m+12),get(c,m+16),get(c,m+20));
 }
 printf("]}\n");c->deinit(c);
 const int keys[]={64,80,16,144,128,160,32,96};
 for(int heal=0;heal<2;heal++)for(int d=0;d<8;d++){
  c=load(argv[1],argv[2]);c->setKeys(c,keys[d]);
  for(int n=0;n<120;n++){if(heal)c->busWrite32(c,S_playerHealth,70);c->runFrame(c);}
  printf("{\"heal\":%d,\"keys\":%d,\"dx\":%d,\"dz\":%d,\"hp\":%d,\"attack\":%d}\n",heal,keys[d],get(c,S_px)-x,get(c,S_pz)-z,get(c,S_playerHealth),get(c,S_attackActive));c->deinit(c);
 }
 return 0;
}
