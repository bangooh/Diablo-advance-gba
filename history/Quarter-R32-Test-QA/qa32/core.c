#include <mgba/core/core.h>
#include <mgba/core/blip_buf.h>
#include <stdio.h>
#include <stdlib.h>
static struct mCore*c;
static color_t pic[160*240];
static blip_t *l,*r;
int boot(char*rom,char*save){
 c=mCoreFind(rom);if(!c||!c->init(c))return 2;
 mCoreInitConfig(c,NULL);c->setVideoBuffer(c,pic,240);if(!mCoreLoadFile(c,rom))return 3;
 if(save)mCoreLoadSaveFile(c,save,0);
 c->reset(c);l=c->getAudioChannel(c,0);r=c->getAudioChannel(c,1);blip_set_rates(r,c->frequency(c),32768);blip_set_rates(l,c->frequency(c),32768);return 0;
}
void tick(int n,int key){
 c->setKeys(c,key);while(n-->0){c->runFrame(c);short a[2048];blip_read_samples(r,a,2048,0);blip_read_samples(l,a,2048,0);}
}
int rd(unsigned x){return c->busRead32(c,x);}
void grab(char*name){FILE*f=fopen(name,"wb");fwrite(pic,sizeof pic,1,f);fclose(f);}
void stop(void){c->deinit(c);}
void loadstate(char*name){FILE*f=fopen(name,"rb");size_t len=c->stateSize(c);void*buf=malloc(len);if(!f||fread(buf,1,len,f)!=len||!c->loadState(c,buf))abort();free(buf);fclose(f);}
void poke(int addr,int v){c->busWrite32(c,addr+0x2000000,v);}
void putb(int addr,int v){c->busWrite8(c,addr+0x2000000,v);}
void puth(int addr,int v){c->busWrite16(c,addr+0x2000000,v);}
static void*s;
void snap(){if(!s)s=malloc(c->stateSize(c));c->saveState(c,s);}
void restore(){c->loadState(c,s);}
#include <mgba/internal/arm/arm.h>
static struct ARMMemory orig;
static int n;
static void watch(struct ARMCore*u,unsigned a,int v,int w){
 if(a==0x2028a48||a==0x2037700||(a>=0x203aa28&&a<0x203ab00)|| (a>=0x2028a6c&&a<0x20296ec&&(a-0x2028a6c)%40==0))
 fprintf(stderr,"%d pc=%x lr=%x a=%x w=%d v=%d r=%x %x %x %x %x %x %x %x\n",n,u->gprs[15]-8,u->gprs[14],a,w,v,u->gprs[0],u->gprs[1],u->gprs[2],u->gprs[3],u->gprs[4],u->gprs[5],u->gprs[6],u->gprs[7]);
}
#define WATCH(W) static void store##W(struct ARMCore*u,uint32_t a,int##W##_t v,int*z){watch(u,a,v,W);orig.store##W(u,a,v,z);}
WATCH(16)
WATCH(32)
WATCH(8)
void trace(int t){struct ARMCore*u=c->cpu;n=t;if(u->memory.store32==store32)return;orig=u->memory;u->memory.store32=store32;u->memory.store16=store16;u->memory.store8=store8;}
void dump(char*name){FILE*f=fopen(name,"wb");size_t len=c->stateSize(c);void*buf=malloc(len);c->saveState(c,buf);fwrite(buf,1,len,f);fclose(f);free(buf);}
