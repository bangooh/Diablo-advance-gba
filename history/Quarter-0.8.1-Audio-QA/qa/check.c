#include <mgba/flags.h>
#include <mgba/core/core.h>
#include <stdio.h>
#include <mgba/core/blip_buf.h>
#include <stdlib.h>
static color_t pic[160*240];
int main(int argc,char**argv){
 struct mCore*c=mCoreFind(argv[1]);if(!c||!c->init(c))return 2;
 mCoreInitConfig(c,NULL);c->setVideoBuffer(c,pic,240);if(!mCoreLoadFile(c,argv[1]))return 3;
 c->reset(c);
FILE *audio=fopen("audio.raw","wb");
blip_t *b=c->getAudioChannel(c,0);
blip_t *right=c->getAudioChannel(c,1);blip_set_rates(right,c->frequency(c),32768);blip_set_rates(b,c->frequency(c),32768);
 for(int i=2;i<argc;i++){
 unsigned key=0,n=0,addr,val;
 if(sscanf(argv[i],"w%x=%x",&addr,&val)==2){c->busWrite16(c,addr,val);continue;}
 if(sscanf(argv[i],"%u:%x",&n,&key)<1)return 4;
 c->setKeys(c,key);while(n--){
 c->runFrame(c); short out[2048];blip_read_samples(right,out,2048,0);int count=blip_read_samples(b,out,2048,0);fwrite(out,2,count,audio);
}
#define R(x) c->busRead32(c,x)
FILE *z=fopen("iw","wb");for(int j=0x7200;j<0x8000;j++)fputc(c->busRead8(c,0x3000000+j),z);fclose(z);
fprintf(stderr,"%d frame %d/%d town %d lv %d track %x pos %d loops %d feeds %d late %d peak %d npc %d tab %d cue %d sfx %d busy %d\n",i,R(0x2025fb4),R(0x2025f70),R(0x2025fac),R(0x2029a98),R(0x203fe80),R(0x203fec4),R(0x203fecc),R(0x203fed0),R(0x203fed4),R(0x203fed8),R(0x2029700),R(0x2029704),R(0x203fe94),R(0x203ac68),c->busRead16(c,0x2025f68));
 char file[48];sprintf(file,"shots/%02d.rgb",i); FILE*f=fopen(file,"wb");fwrite(pic,sizeof(pic),1,f);fclose(f);
 }
 FILE*f=fopen("ew","wb");for(int i=0;i<262144;i++)fputc(c->busRead8(c,0x2000000+i),f);fclose(f);c->deinit(c);
}
