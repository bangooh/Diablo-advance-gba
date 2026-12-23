#include <mgba/core/core.h>
#include <mgba/gba/core.h>
#include <mgba-util/vfs.h>
#include <stdio.h>
#include <fcntl.h>
static color_t pixels[240*160];
static void dump(char *name){FILE*f=fopen(name,"wb");fprintf(f,"P6\n240 160\n255\n");for(int i=0;i<240*160;i++){unsigned v=pixels[i];unsigned char rgb[]={v&255,(v>>8)&255,(v>>16)&255};fwrite(rgb,1,3,f);}fclose(f);}


#define S_px 0x0201121c
#define S_pz 0x02011220
#define S_fx 0x0202cdb0
#define S_fz 0x0202cdb4
#define S_heading 0x02011208
#define S_yaw 0x02004000
#define S_hp 0x02011224
#define S_attackActive 0x0201120c
#define S_hits 0x0202cdc4
#define S_travel 0x02011218

static void frames(struct mCore*c,int key,int n){c->setKeys(c,key);for(int i=0;i<n;i++)c->runFrame(c);}
static void pos(struct mCore*c,int x,int z,int heading){c->busWrite32(c,S_px,x);c->busWrite32(c,S_pz,z);c->busWrite32(c,S_fx,x*256);c->busWrite32(c,S_fz,z*256);c->busWrite32(c,S_heading,heading);}
#define S_openDoors 0x0202b4b0
#define S_openDoors 0x0202b4b0
static const unsigned short route[]={1801,1802,1803,1804,1805,1885,1965,2045,2125,2205,2285,2365,2366,2367,2368,2369,2449,2529,2609,2689,2769,2849,2929,3009,3089,3169,3249,3329,3409,3489,3569,3649,3650,3651,3652,3653,3654,3655,3656,3657,3658,3659,3660,3661,3662,3663,3743,3823,3824,3825};
int main(){struct mCore*c=GBACoreCreate();c->init(c);mCoreConfigInit(&c->config,"dungeon");c->setVideoBuffer(c,pixels,240);if(!c->loadROM(c,VFileOpen("Diablo-Quarter-v0.20.gba",O_RDONLY)))return 1;c->reset(c);frames(c,0,240);
int failed=0;
for(unsigned i=0;i<sizeof(route)/sizeof(route[0]);i++){
 int targetX=(route[i]%80)*256+128,targetZ=(route[i]/80)*256+128,reached=0;
 /* Hold B across at least one game update; a one-VBlank pulse can fall
  * between input samples at this prototype's current rendering rate. */
 if((route[i]==1104||route[i]==2054||route[i]==3650||route[i]==3721)&&!c->busRead8(c,S_openDoors+route[i])){
  frames(c,0,30);frames(c,2,30);frames(c,0,30);
  if(!c->busRead8(c,S_openDoors+route[i])){printf("CHECK route door did not open %u\n",route[i]);failed=1;break;}
 }

 for(int n=0;n<220;n++){
  int x=(int)c->busRead32(c,S_px),z=(int)c->busRead32(c,S_pz),dx=targetX-x,dz=targetZ-z;
  if(dx>=-48&&dx<=48&&dz>=-48&&dz<=48){reached=1;break;}
  int key=0;if(dx>48)key|=16;if(dx<-48)key|=32;if(dz>48)key|=64;if(dz<-48)key|=128;
  frames(c,key,1);
  if(n%30==0)frames(c,2,1);
 }
 if(!reached){printf("CHECK route failed at %u cell=%u x=%u z=%u\n",i,route[i],c->busRead32(c,S_px),c->busRead32(c,S_pz));failed=1;break;}
}
frames(c,0,30);dump("downstairs.ppm");printf("CHECK route to downstairs %s x=%u z=%u\n",failed?"FAIL":"PASS",c->busRead32(c,S_px),c->busRead32(c,S_pz));
frames(c,8,30);frames(c,0,30);pos(c,16256,3456,0);frames(c,0,30);frames(c,16,120);printf("CHECK closed door 1104 x=%u z=%u state=%u\n",c->busRead32(c,S_px),c->busRead32(c,S_pz),c->busRead8(c,S_openDoors+1104));frames(c,2,30);frames(c,0,30);printf("CHECK opened door 1104 state=%u\n",c->busRead8(c,S_openDoors+1104));frames(c,16,70);printf("CHECK crossed door 1104 x=%u z=%u\n",c->busRead32(c,S_px),c->busRead32(c,S_pz));
frames(c,8,30);frames(c,0,30);pos(c,13696,6528,0);frames(c,0,30);frames(c,16,120);printf("CHECK closed door 2054 x=%u z=%u state=%u\n",c->busRead32(c,S_px),c->busRead32(c,S_pz),c->busRead8(c,S_openDoors+2054));frames(c,2,30);frames(c,0,30);printf("CHECK opened door 2054 state=%u\n",c->busRead8(c,S_openDoors+2054));frames(c,16,70);printf("CHECK crossed door 2054 x=%u z=%u\n",c->busRead32(c,S_px),c->busRead32(c,S_pz));
frames(c,8,30);frames(c,0,30);pos(c,12672,11648,0);frames(c,0,30);frames(c,16,120);printf("CHECK closed door 3650 x=%u z=%u state=%u\n",c->busRead32(c,S_px),c->busRead32(c,S_pz),c->busRead8(c,S_openDoors+3650));frames(c,2,30);frames(c,0,30);printf("CHECK opened door 3650 state=%u\n",c->busRead8(c,S_openDoors+3650));frames(c,16,70);printf("CHECK crossed door 3650 x=%u z=%u\n",c->busRead32(c,S_px),c->busRead32(c,S_pz));
frames(c,8,30);frames(c,0,30);pos(c,10624,11648,0);frames(c,0,30);frames(c,64,120);printf("CHECK closed door 3721 x=%u z=%u state=%u\n",c->busRead32(c,S_px),c->busRead32(c,S_pz),c->busRead8(c,S_openDoors+3721));frames(c,2,30);frames(c,0,30);printf("CHECK opened door 3721 state=%u\n",c->busRead8(c,S_openDoors+3721));frames(c,64,70);printf("CHECK crossed door 3721 x=%u z=%u\n",c->busRead32(c,S_px),c->busRead32(c,S_pz));
pos(c,12928,6272,64);c->busWrite32(c,S_yaw,64);frames(c,0,40);dump("walls-close.ppm");
int flips=0,prev=c->busRead16(c,0x4000000);for(int i=0;i<600;i++){frames(c,0,1);int now=c->busRead16(c,0x4000000);flips+=now!=prev;prev=now;}printf("CHECK close-wall flips=%d/600\n",flips);c->deinit(c);return failed;}