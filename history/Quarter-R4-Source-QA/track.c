#include <mgba/internal/arm/arm.h>
#include <mgba/flags.h>
#include <mgba/core/core.h>
#include <stdio.h>
#include <mgba/core/blip_buf.h>
#include <stdlib.h>
static color_t pic[160*240];
int main(int argc,char**argv){
 struct mCore*c=mCoreFind(argv[1]);if(!c||!c->init(c))return 2;
 mCoreInitConfig(c,NULL);c->setVideoBuffer(c,pic,240);if(!mCoreLoadFile(c,argv[1]))return 3;
#define R(a) c->busRead32(c,a)
#define W(a,v) c->busWrite16(c,a,v)
#define X R(0x2025f98)
#define Y R(0x2025f94)
 c->reset(c);
 blip_t *b=c->getAudioChannel(c,0), *r=c->getAudioChannel(c,1);
 blip_set_rates(b,c->frequency(c),32768);blip_set_rates(r,c->frequency(c),32768);
 size_t sz=c->stateSize(c);void*s=malloc(sz);FILE*e=fopen(argv[2],"rb");
 if(!e||fread(s,1,sz,e)!=sz||!c->loadState(c,s))return 10;
 fclose(e);free(s);
 FILE *keys=fopen(argv[6],"rb");
 int mode=atoi(argv[3]),x=atoi(argv[4]),y=atoi(argv[5]);
 if(mode>=2){W(0x2025f98,x*256+128);W(0x2025f94,y*256+128);W(0x2032342,x);W(0x2032346,y);}
 W(0x2028a48,0x7000);
 unsigned dir[]={16,128,32,64,144,160,96,80},d=0,px=0,py=0;
 short buf[2048];int warm=mode>=2?22:60;
 for(int j=-warm;j<1800;j++){
  if(j>=0&&mode==1&&j%30==0){
    if(j && (j%150==0 || (abs((int)(X-px))+abs((int)(Y-py))<32)))d=(d+1)%8;
    px=X;py=Y;
  }
  unsigned key=j<0?0:mode==1?dir[d]:mode==2?1:0;
  if(j>=0){unsigned t[3];if(fread(t,4,3,keys)!=3)return 6;W(0x2025f98,t[0]);W(0x2025f94,t[1]);W(0x2032342,t[0]>>8);W(0x2032346,t[1]>>8);key=t[2];}
  c->setKeys(c,key);
  c->runFrame(c);
  int n=blip_read_samples(b,buf,2048,0),hi=0;
  for(int i=0;i<n;i++)if(abs(buf[i])>hi)hi=abs(buf[i]);
  blip_read_samples(r,buf,2048,0);
  unsigned h=0;for(int i=0;i<240*160;i++)h=h*16777619u^pic[i];
  if(j>=-1)printf("%d %u %u %u %u %u %u %u %u %u %u %u %u %d %u %u\n",j,h,R(0x2025fb4),X,Y,R(0x2025f70),R(0x2025fac),R(0x2029a98),c->busRead16(c,0x2028a48),R(0x3007114),R(0x3007118),R(0x203fed4),key,hi,((struct ARMCore*)c->cpu)->gprs[15],R(0x203ff28));
 }
 c->deinit(c);
}
