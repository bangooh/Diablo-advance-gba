#include <mgba/core/core.h>
#include <mgba/core/log.h>
#include <mgba/gba/core.h>
#include <mgba-util/vfs.h>
#include <assert.h>
#include <stdio.h>
#include <math.h>
#include <fcntl.h>
#include "build/corpse-symbols.h"
static color_t pixels[240*160];
static void quiet(struct mLogger*l,int c,enum mLogLevel level,const char*f,va_list a){if(level==mLOG_FATAL||level==mLOG_ERROR)vfprintf(stderr,f,a);}
static struct mLogger logger={quiet,0};
static void run(struct mCore*c,int keys,int n){c->setKeys(c,keys);for(int i=0;i<n;i++)c->runFrame(c);}
static void dump(const char*name){FILE*f=fopen(name,"wb");assert(f);fprintf(f,"P6\n240 160\n255\n");for(int i=0;i<240*160;i++){unsigned v=pixels[i];unsigned char rgb[]={v&255,(v>>8)&255,(v>>16)&255};fwrite(rgb,1,3,f);}fclose(f);}
static void position(struct mCore*c,int x,int z,int yaw){c->busWrite32(c,S_px,x);c->busWrite32(c,S_pz,z);c->busWrite32(c,S_fx,x*256);c->busWrite32(c,S_fz,z*256);c->busWrite32(c,S_yaw,yaw);c->busWrite32(c,S_heading,yaw);}
static void clear(struct mCore*c){for(int i=0;i<80;i++){unsigned m=S_enemies+40*i;for(int j=0;j<40;j+=4)c->busWrite32(c,m+j,0);c->busWrite8(c,m+38,1);}c->busWrite32(c,S_floorCached,0);}
static void corpse(struct mCore*c,int i,int type,int x,int z){unsigned m=S_enemies+40*i;for(int j=0;j<40;j+=4)c->busWrite32(c,m+j,0);c->busWrite32(c,m,x);c->busWrite32(c,m+4,z);c->busWrite8(c,m+28,type);c->busWrite8(c,m+29,4);c->busWrite8(c,m+30,deathFrames[type]-1);c->busWrite8(c,m+32,128);}
int main(int argc,char**argv){
 assert(argc==4);mLogSetDefaultLogger(&logger);setbuf(stdout,NULL);struct mCore*c=GBACoreCreate();assert(c->init(c));mCoreConfigInit(&c->config,"corpse-test");c->setVideoBuffer(c,pixels,240);assert(c->loadROM(c,VFileOpen(argv[1],O_RDONLY)));c->reset(c);run(c,0,180);
 int x=c->busRead32(c,S_px),z=c->busRead32(c,S_pz),newVersion=argv[3][0]=='1';
 clear(c);corpse(c,0,5,x,z+250);run(c,0,30);assert(c->busRead8(c,S_enemies+38));
 unsigned frozen=c->busRead32(c,S_enemies+8),basis=c->busRead32(c,S_enemies+12);
 for(int a=0;a<=256;a+=16){
  double rad=a*6.283185307179586/256;position(c,x-(int)round(sin(rad)*250),z+250-(int)round(cos(rad)*250),a&255);run(c,0,15);
  char name[240];snprintf(name,sizeof(name),"%s-spin-%02d.ppm",argv[2],a/16);dump(name);
  if(newVersion){assert(c->busRead8(c,S_enemies+38)==2);assert(c->busRead32(c,S_enemies+8)==frozen&&c->busRead32(c,S_enemies+12)==basis);}
 }
 puts("PASS native 360-degree camera orbit; frozen corpse source remains unchanged in the new ROM");
 position(c,x,z,0);clear(c);for(int i=0;i<6;i++)corpse(c,i,i,x+(i%3-1)*220,z+220+(i/3)*250);run(c,0,60);
 for(int scene=0;scene<3;scene++){
  unsigned before=c->busRead32(c,S_renderFrames);run(c,scene==0?0:scene==1?256:64,600);unsigned frames=c->busRead32(c,S_renderFrames)-before;
  printf("BENCH corpses6 %s %.4f FPS\n",scene==0?"idle":scene==1?"rotate":"move",frames*59.7275/600);
 }
 c->deinit(c);return 0;
}
