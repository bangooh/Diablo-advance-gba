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

#define S_floorRows 0x0202a830

#define S_floorFirst 0x02011228

#define S_floorLast 0x0201122c
int main(){struct mCore*c=GBACoreCreate();c->init(c);mCoreConfigInit(&c->config,"range");c->setVideoBuffer(c,pixels,240);if(!c->loadROM(c,VFileOpen("Diablo-Quarter-v0.20.gba",O_RDONLY)))return 1;c->reset(c);frames(c,0,240);
 int spanPixels=0;for(int y=0;y<112;y++){int start=c->busRead32(c,S_floorRows+y*20),end=c->busRead32(c,S_floorRows+y*20+4);if(end>start)spanPixels+=end-start;}
 printf("CHECK floor span pixels=%d first=%u last=%u\n",spanPixels,c->busRead32(c,S_floorFirst),c->busRead32(c,S_floorLast));
 for(int n=0;n<3;n++){
 if(n==1){pos(c,12928,6272,64);c->busWrite32(c,S_yaw,64);}
 if(n==2){pos(c,16320,3456,64);c->busWrite32(c,S_yaw,64);}
 frames(c,0,180);char name[40];sprintf(name,"range-bench-scene-%d.ppm",n);dump(name);
 int flips=0,prev=c->busRead16(c,0x4000000);for(int k=0;k<600;k++){frames(c,0,1);int now=c->busRead16(c,0x4000000);flips+=now!=prev;prev=now;}
 printf("CHECK scene %d flips=%d/600 x=%u z=%u\n",n,flips,c->busRead32(c,S_px),c->busRead32(c,S_pz));
 }c->deinit(c);return 0;}
