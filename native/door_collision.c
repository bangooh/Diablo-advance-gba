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
int main(){struct mCore*c=GBACoreCreate();c->init(c);mCoreConfigInit(&c->config,"frames");c->setVideoBuffer(c,pixels,240);if(!c->loadROM(c,VFileOpen("Diablo-Quarter-v0.20.gba",O_RDONLY)))return 1;c->reset(c);frames(c,0,240);c->busWrite32(c,S_yaw,0);int failed=0;
int places[2][4]={{16320,3392,16,1104},{10560,11712,64,3721}};
for(int n=0;n<2;n++){int*p=places[n];pos(c,p[0],p[1],0);c->busWrite8(c,S_openDoors+p[3],1);frames(c,0,45);frames(c,p[2],120);int x=c->busRead32(c,S_px),z=c->busRead32(c,S_pz);int ok=x==p[0]&&z==p[1];failed|=!ok;printf("CHECK frame blocks off-center %d %s x=%d z=%d\n",p[3],ok?"PASS":"FAIL",x,z);}
int wider[2][4]={{16320,3408,16,1104},{10576,11712,64,3721}};
for(int n=0;n<2;n++){
 int*p=wider[n];pos(c,p[0],p[1],0);c->busWrite8(c,S_openDoors+p[3],1);frames(c,0,45);frames(c,p[2],120);
 int x=c->busRead32(c,S_px),z=c->busRead32(c,S_pz);int ok=n==0?x>16512:z>11904;
 failed|=!ok;printf("CHECK widened opening %d %s x=%d z=%d\n",p[3],ok?"PASS":"FAIL",x,z);
}
c->deinit(c);return failed;}
