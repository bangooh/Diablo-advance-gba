#include <mgba/core/core.h>
#include <mgba/core/log.h>
#include <mgba/gba/core.h>
#include <mgba-util/vfs.h>
#include <assert.h>
#include <stdio.h>
#include <fcntl.h>
#include "build/symbols.h"
static void quiet(struct mLogger*l,int c,enum mLogLevel level,const char*f,va_list a){if(level==mLOG_FATAL||level==mLOG_ERROR)vfprintf(stderr,f,a);}
static struct mLogger logger={quiet,0};
static color_t pixels[240*160];
static void dump(const char*name){FILE*f=fopen(name,"wb");assert(f);fprintf(f,"P6\n240 160\n255\n");for(int i=0;i<240*160;i++){unsigned v=pixels[i];unsigned char rgb[]={v&255,(v>>8)&255,(v>>16)&255};fwrite(rgb,1,3,f);}fclose(f);}
static void frames(struct mCore*c,int key,int n){c->setKeys(c,key);for(int i=0;i<n;i++)c->runFrame(c);}
static void position(struct mCore*c,int x,int z){c->busWrite32(c,S_px,x);c->busWrite32(c,S_pz,z);c->busWrite32(c,S_fx,x*256);c->busWrite32(c,S_fz,z*256);c->busWrite32(c,S_yaw,0);c->busWrite32(c,S_heading,0);}
static void isolate(struct mCore*c,int type,int dz){
 for(int i=0;i<80;i++){unsigned m=S_enemies+40*i;for(int o=0;o<40;o+=4)c->busWrite32(c,m+o,0);c->busWrite8(c,m+38,1);}
 unsigned m=S_enemies;int x=c->busRead32(c,S_px),z=c->busRead32(c,S_pz);
 c->busWrite32(c,m,x);c->busWrite32(c,m+4,z+dz);c->busWrite16(c,m+24,192);c->busWrite16(c,m+26,192);
 c->busWrite8(c,m+28,type);c->busWrite8(c,m+32,128);c->busWrite8(c,m+33,100);c->busWrite8(c,m+38,0);
 c->busWrite32(c,S_playerHealth,70);
}
int main(int argc,char**argv){
 mLogSetDefaultLogger(&logger);setbuf(stdout,NULL);struct mCore*c=GBACoreCreate();assert(c->init(c));mCoreConfigInit(&c->config,"quarter-test");c->setVideoBuffer(c,pixels,240);
 assert(c->loadROM(c,VFileOpen(argc>1?argv[1]:"Diablo-Quarter-v0.82.gba",O_RDONLY)));c->reset(c);frames(c,0,90);
 assert(c->busRead16(c,0x4000000)==0x444||c->busRead16(c,0x4000000)==0x454);
 assert(c->busRead32(c,S_activeMonsters)==0);
 for(int i=0;i<80;i++){int dx=(int)c->busRead32(c,S_enemies+40*i)-(int)c->busRead32(c,S_px),dz=(int)c->busRead32(c,S_enemies+40*i+4)-(int)c->busRead32(c,S_pz);assert(dx*dx+dz*dz>=2816*2816);}
 dump("build/monsters-start.ppm");
 unsigned begin=c->busRead32(c,S_renderFrames);frames(c,0,600);unsigned end=c->busRead32(c,S_renderFrames);
 assert(c->busRead32(c,S_playerHealth)==70&&c->busRead32(c,S_activeMonsters)==0);
 printf("CHECK safe-start population80 flips=%u/600 (%.2f FPS) HP=%u active=%u\n",end-begin,(end-begin)*59.7275/600,c->busRead32(c,S_playerHealth),c->busRead32(c,S_activeMonsters));
 for(int t=0;t<6;t++){
  frames(c,8,4);frames(c,0,4);isolate(c,t,220);c->busWrite32(c,S_enemies,c->busRead32(c,S_px)-330);frames(c,0,10);char name[100];sprintf(name,"build/monster-type-%d.ppm",t);dump(name);
  isolate(c,t,220);
  for(int k=0;k<20&&!c->busRead8(c,S_enemies+38);k++){frames(c,1,45);frames(c,0,6);c->busWrite32(c,S_playerHealth,70);}
  frames(c,0,100);assert(c->busRead8(c,S_enemies+38));
  printf("CHECK type%d A-button combat reaches persistent corpse\n",t);
  if(t==2)dump("build/monster-defeated.ppm");
 }
 frames(c,8,4);frames(c,0,4);isolate(c,0,1200);
 int x=c->busRead32(c,S_px),z=c->busRead32(c,S_pz);unsigned ticks=c->busRead32(c,S_logicTicks);
 frames(c,64,60);int delta=(int)c->busRead32(c,S_pz)-z;
 unsigned elapsedTicks=c->busRead32(c,S_logicTicks)-ticks;
 printf("CHECK up 60 VBlanks moved=%d units, logic=%u ticks\n",delta,elapsedTicks);
 assert(delta>=200&&delta<=310);assert(abs(delta*20-(int)elapsedTicks*256)<=300);assert(c->busRead32(c,S_px)==(unsigned)x);
 /* Radius boundary: outside is fully frozen; inside advances. */
 frames(c,0,3);isolate(c,0,2560);unsigned f=c->busRead8(c,S_enemies+30);frames(c,0,120);assert(c->busRead8(c,S_enemies+30)==f);assert(c->busRead32(c,S_activeMonsters)==0);
 c->busWrite32(c,S_enemies+4,c->busRead32(c,S_pz)+2500);frames(c,0,30);assert(c->busRead32(c,S_activeMonsters)==1);assert(c->busRead32(c,S_renderedMonsters)==0);
 isolate(c,2,2304);c->busWrite8(c,S_enemies+33,0);c->busWrite8(c,S_enemies+34,1);int monsterZ=c->busRead32(c,S_enemies+4);
 frames(c,0,60);assert((int)c->busRead32(c,S_enemies+4)<monsterZ);assert(c->busRead32(c,S_renderedMonsters)==0);
 printf("CHECK actual ROM 10-tile activation, off-screen approach and 4-tile drawing boundaries passed\n");
 isolate(c,0,12000);int fixedX=c->busRead32(c,S_px),fixedZ=c->busRead32(c,S_pz);c->busWrite32(c,S_yaw,250);c->busWrite32(c,S_heading,250);
 frames(c,256,90);assert(c->busRead32(c,S_yaw)==c->busRead32(c,S_heading));assert(c->busRead32(c,S_yaw)!=250);
 frames(c,512,90);assert(c->busRead32(c,S_yaw)==c->busRead32(c,S_heading));assert(c->busRead32(c,S_px)==(unsigned)fixedX&&c->busRead32(c,S_pz)==(unsigned)fixedZ);
 c->busWrite32(c,S_yaw,0);c->busWrite32(c,S_heading,0);frames(c,0,30);puts("CHECK stationary L/R turns player and camera together without translation");
 begin=c->busRead32(c,S_renderFrames);frames(c,0,600);end=c->busRead32(c,S_renderFrames);
 printf("CHECK empty scene flips=%u/600 (%.2f FPS)\n",end-begin,(end-begin)*59.7275/600);
 for(int level=0;level<3;level++){
  c->busWrite32(c,S_playerHealth,level==0?70:level==1?35:0);frames(c,0,30);
  char name[100];sprintf(name,"build/life-orb-%d.ppm",level);dump(name);
 }
 c->busWrite32(c,S_playerHealth,70);
 isolate(c,2,0);c->busWrite16(c,S_enemies+24,0);c->busWrite8(c,S_enemies+29,4);c->busWrite8(c,S_enemies+30,16);c->busWrite8(c,S_enemies+38,1);
 frames(c,0,20);dump("build/corpse-under-player.ppm");
 for(int k=0;k<18;k++){frames(c,64,5);char n[100];sprintf(n,"build/corpse-cross-%02d.ppm",k);dump(n);}
 puts("CHECK captured HP 100/50/0 and walking over a persistent corpse");
 for(int k=0;k<24;k++){frames(c,64,5);char n[100];sprintf(n,"build/shadow-walk-%02d.ppm",k);dump(n);}
 frames(c,8,4);frames(c,0,25);dump("build/monsters-reset.ppm");
 c->deinit(c);puts("PASS mGBA ROM boot, input, six-type combat, movement, culling, reset");return 0;
}
