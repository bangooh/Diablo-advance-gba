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
