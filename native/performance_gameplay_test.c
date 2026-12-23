#include <mgba/core/core.h>
#include <mgba/core/log.h>
#include <mgba/gba/core.h>
#include <mgba-util/vfs.h>
#include <assert.h>
#include <stdio.h>
#include <fcntl.h>
#include "build/terrain-symbols.h"
static color_t pixels[240*160];
static void quiet(struct mLogger*l,int c,enum mLogLevel level,const char*f,va_list a){if(level==mLOG_FATAL||level==mLOG_ERROR)vfprintf(stderr,f,a);}
static struct mLogger logger={quiet,0};
static void dump(const char*name){char path[160];sprintf(path,"build/terrain-%s.ppm",name);FILE*f=fopen(path,"wb");assert(f);fprintf(f,"P6\n240 160\n255\n");for(int i=0;i<240*160;i++){unsigned v=pixels[i];unsigned char rgb[]={v&255,(v>>8)&255,(v>>16)&255};fwrite(rgb,1,3,f);}fclose(f);}
static void frames(struct mCore*c,int key,int n){c->setKeys(c,key);for(int i=0;i<n;i++)c->runFrame(c);}
static void place(struct mCore*c,int x,int z,int angle){c->busWrite32(c,S_px,x);c->busWrite32(c,S_pz,z);c->busWrite32(c,S_fx,x*256);c->busWrite32(c,S_fz,z*256);c->busWrite32(c,S_yaw,angle);c->busWrite32(c,S_heading,angle);c->busWrite32(c,S_floorCached,0);}
static void empty(struct mCore*c){for(int i=0;i<80;i++){unsigned m=S_enemies+40*i;for(int j=0;j<40;j+=4)c->busWrite32(c,m+j,0);c->busWrite8(c,m+38,1);}c->busWrite32(c,S_playerHealth,70);}
static void bench(struct mCore*c,const char*label,int keys){unsigned a=c->busRead32(c,S_renderFrames);frames(c,keys,300);unsigned n=c->busRead32(c,S_renderFrames)-a;printf("FPS %s %.4f (%u flips / 300 VBlanks)\n",label,n*59.7275/300,n);}
int main(int argc,char**argv){
 assert(argc==2);
 setbuf(stdout,NULL);mLogSetDefaultLogger(&logger);struct mCore*c=GBACoreCreate();assert(c->init(c));mCoreConfigInit(&c->config,"terrain-test");c->setVideoBuffer(c,pixels,240);assert(c->loadROM(c,VFileOpen(argv[1],O_RDONLY)));c->reset(c);frames(c,0,120);
 assert(c->busRead32(c,S_quickPage)==9);dump("boot-menu");
 for(int i=0;i<4;i++){frames(c,1,30);frames(c,0,30);}
 assert(c->busRead32(c,S_quickPage)==0);dump("new-hero");
 puts("PASS actual ROM boots to the menu and starts a new hero with A");
 c->reset(c);frames(c,0,120);c->busWrite32(c,S_quickPage,0);
 assert(c->busRead32(c,S_playerHealth)==70&&c->busRead32(c,S_activeMonsters)==0);frames(c,0,30);dump("start");bench(c,"start-idle",0);
 frames(c,4,15);frames(c,0,15);assert(c->busRead32(c,S_playerClass)==1);
 frames(c,1,150);assert(c->busRead32(c,S_projectileShots)>=2);
 frames(c,0,60);c->busWrite32(c,S_playerClass,0);frames(c,12,15);frames(c,0,20);
 puts("PASS actual ROM holding A repeats Rogue bow attacks");
 empty(c);place(c,10368,5760,128);frames(c,0,30);dump("start-facing-wall");bench(c,"near-wall-idle",0);
 int before=c->busRead32(c,S_pz);frames(c,64,180);int after=c->busRead32(c,S_pz);assert(after>=21*256+40&&after<before);dump("wall-stop");puts("PASS actual ROM player stops at solid wall");
 int cells[]={1104,2054,3650,3721},xs[]={16256,13696,12672,10624},zs[]={3456,6528,11648,11648},angles[]={64,64,64,0};
 for(int i=0;i<4;i++){
  place(c,xs[i],zs[i],angles[i]);frames(c,0,30);char label[80];sprintf(label,"door%d-closed",i);dump(label);
  frames(c,64,90);unsigned x=c->busRead32(c,S_px),z=c->busRead32(c,S_pz);assert((angles[i]==64?x:z)<(angles[i]==64?(cells[i]%80)*256:(cells[i]/80)*256));
  unsigned addr=S_openDoors+(cells[i]>>3),mask=1u<<(cells[i]&7);
  frames(c,0,15);
  if(i==0){
   unsigned casts=c->busRead32(c,S_magicCasts);
   frames(c,2,120);
   assert(c->busRead32(c,S_magicCasts)==casts+1&&!(c->busRead8(c,addr)&mask));
   frames(c,0,20);
  }
  frames(c,1,90);assert(c->busRead8(c,addr)&mask);
  frames(c,0,70);frames(c,1,70);assert(!(c->busRead8(c,addr)&mask));
  frames(c,0,70);frames(c,1,70);frames(c,0,70);assert(c->busRead8(c,addr)&mask);
  sprintf(label,"door%d-open",i);dump(label);
  frames(c,64,150);x=c->busRead32(c,S_px);z=c->busRead32(c,S_pz);assert((angles[i]==64?x:z)>(angles[i]==64?(cells[i]%80)*256+256:(cells[i]/80)*256+256));
 }
 puts("PASS actual ROM B leaves doors closed, fresh A toggles all four doors, holding A does not toggle twice");
 place(c,10368,5760,0);frames(c,0,20);bench(c,"open-room-walk",64);frames(c,0,20);bench(c,"terrain-camera-turn",256);
 place(c,10368,5760,128);frames(c,0,20);bench(c,"near-wall-camera-turn",256);
 for(int cls=0;cls<3;cls++){
  place(c,10368,5760,128);c->busWrite32(c,S_playerClass,cls);frames(c,0,25);char label[80];sprintf(label,"class%d-wall",cls);dump(label);
 }
 place(c,12672,11648,64);frames(c,0,20);
 for(int k=0;k<24;k++){frames(c,256,3);char label[80];sprintf(label,"rotation-%02d",k);dump(label);}
 frames(c,12,60);frames(c,0,60);assert(c->busRead32(c,S_playerHealth)==70&&c->busRead32(c,S_activeMonsters)==0);for(int i=0;i<4;i++)assert(!(c->busRead8(c,S_openDoors+(cells[i]>>3))&(1<<(cells[i]&7))));
 puts("PASS actual ROM reset closes doors and restores safe start");
 empty(c);place(c,10368,5760,0);frames(c,0,30);
 const int route[]={1801,1802,1803,1804,1805,1885,1965,2045,2125,2205,2285,2365,2366,2367,2368,2369,2449,2529,2609,2689,2769,2849,2929,3009,3089,3169,3249,3329,3409,3489,3569,3649,3650,3651,3652,3653,3654,3655,3656,3657,3658,3659,3660,3661,3662,3663,3743,3823,3824,3825};
 for(unsigned k=0;k<sizeof(route)/sizeof(*route);k++){
  if(route[k]==3650){frames(c,0,20);frames(c,1,30);frames(c,0,20);}
  int tx=(route[k]%80)*256+128,tz=(route[k]/80)*256+128,arrived=0;
  /* Cross the new well on the front half of its level landing. The native
   * movement step can exceed 40 units; do not aim against the pit lip. */
  if(k>=47)tz+=64;
  for(int n=0;n<300;n++){
   int dx=tx-(int)c->busRead32(c,S_px),dz=tz-(int)c->busRead32(c,S_pz);
   int key=(dx>40?16:dx<-40?32:0)|(dz>40?64:dz<-40?128:0);
   if(!key){arrived=1;break;}frames(c,key,1);
  }
  if(!arrived)fprintf(stderr,"route stuck %u cell%d at%d,%d\n",k,route[k],c->busRead32(c,S_px),c->busRead32(c,S_pz));assert(arrived);
 }
 frames(c,0,60);dump("downstairs");
 puts("PASS actual ROM D-pad route crosses 50 cells and a door to the downstairs tile");
 frames(c,1,120);frames(c,0,90);
 assert(c->busRead32(c,S_dungeonFloorNumber)==1);dump("level-two");
 puts("PASS actual ROM uses stairs to load the second floor");
 c->deinit(c);return 0;
}
