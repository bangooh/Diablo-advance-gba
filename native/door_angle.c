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
int main(){struct mCore*c=GBACoreCreate();c->init(c);mCoreConfigInit(&c->config,"doors");c->setVideoBuffer(c,pixels,240);if(!c->loadROM(c,VFileOpen("preview.gba",O_RDONLY)))return 1;c->reset(c);frames(c,0,240);
int positions[4][4]={{16320,3456,48,1104},{10624,11712,16,3721},{16704,3456,192,1104},{10624,12096,128,3721}};
for(int n=0;n<2;n++)for(int state=0;state<2;state++){
 int*p=positions[n];pos(c,p[0],p[1],p[2]);c->busWrite32(c,S_yaw,p[2]);c->busWrite8(c,S_openDoors+p[3],state);frames(c,0,120);char name[64];sprintf(name,"door-angle-%d-%s.ppm",n,state?"open":"closed");dump(name);printf("CAPTURE %s\n",name);
}
c->deinit(c);return 0;}
