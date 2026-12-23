#include <mgba/flags.h>
#include <mgba/core/core.h>
#include <mgba/core/blip_buf.h>
#include <mgba/internal/gba/gba.h>
#include <mgba/internal/gba/sio/lockstep.h>
#include <ucontext.h>

#include <stdio.h>
#include <stdlib.h>
#include <stddef.h>
static struct GBASIOLockstep wire;
static struct GBASIOLockstepNode nodes[2];
static struct mCore *m[2];
static ucontext_t tasks[2],mainctx;
static char stacks[2][1<<20];
static int kick;static int left[4],ready,frame[2],current;
static unsigned pic[2][240*160];
static void yieldcpu(void){swapcontext(&tasks[current],&mainctx);}
static bool signalpeer(struct mLockstep*l,unsigned mask){if(current)ready|=mask;else kick=1;return true;}
static bool waitpeer(struct mLockstep*l,unsigned mask){kick=1;while((ready&mask)!=mask)yieldcpu();ready&=~mask;return true;}
static void add(struct mLockstep*l,int id,int n){if(id)left[id]+=n;else left[1]+=n;}
static int use(struct mLockstep*l,int id,int n){left[id]-=n;while(!kick&&left[id]<=0&&frame[0]<3080)yieldcpu();kick=0;return left[id]>0?left[id]:1;}
static int unused(struct mLockstep*l,int id){return left[id];}
static void unload(struct mLockstep*l,int id){left[id]=0;}
static void player(int i){
 struct mCore*c=m[i];short buf[2048];
 for(int f=0;f<3080;f++){
  int k=f>=160&&f<172?8:f>=212&&f<226?128:f>=256&&f<270?1:f>=460&&f<480&&!i?1:0;
  if(f>=880&&f<900)k=i?128:16;
  if(f>=720&&f<754&&!i)k=256;
  if(f>=820&&f<856&&i)k=512;
  if(getenv("EXIT")&&f>=2880&&f<2900&&!i)k=12;
  if(getenv("TURN")&&!i&&f>=500&&f<802)k=256;
  if(getenv("VIDEO")&&f==0)remove(i?"p2.raw":"p1.raw");
  if(getenv("FIGHT")){
   if(f>=720)k=0;
   if(f==850){
    int x=(i^!!getenv("CLIENT"))?0x1580:0x1480,z=0x2b80;
    c->busWrite32(c,0x2025f98,x);c->busWrite32(c,0x2025f94,z);
    c->busWrite32(c,0x2032340,x<<8);c->busWrite32(c,0x2032344,z<<8);
    if(!i){
     unsigned a=0x2028a54+70*40;
     c->busWrite32(c,a,0x1480);c->busWrite32(c,a+4,0x2e80);
     c->busWrite32(c,a+24,0x01800180);c->busWrite32(c,a+28,0);
     c->busWrite32(c,a+32,128);
    }
   }
   if(f>=1180&&f<2250&&i==!!getenv("CLIENT"))k=1;
  }else{
  if(f>=1010&&f<1034&&i)k=1;
  if(((f==1240||f==1800||(f==2320&&!c->busRead32(c,0x2025fac)))&&!i)||(f==986&&i&&getenv("GUESTSTAIRS"))){
   unsigned x=c->busRead32(c,0x3007124),z=c->busRead32(c,0x3007128);
   if(f==1240||f==986){x=c->busRead32(c,0x3007134)*256+128;z=c->busRead32(c,0x3007138)*256+128;}
   c->busWrite32(c,0x2025f98,x);c->busWrite32(c,0x2025f94,z);
   c->busWrite32(c,0x2032340,x<<8);c->busWrite32(c,0x2032344,z<<8);
  }
  if(((f>=1260&&f<1280)||(f>=1820&&f<1840)||(f>=2340&&f<2360))&&!i)k=1;
  }
  c->setKeys(c,k);c->runFrame(c);
  for(int j=0;j<2;j++)blip_read_samples(c->getAudioChannel(c,j),buf,2048,0);
  if(getenv("VIDEO")&&f>=300&&f<=2260&&f%2==0){FILE*v=fopen(i?"p2.raw":"p1.raw","ab");fwrite(pic[i],1,sizeof(pic[i]),v);fclose(v);}
  frame[i]=f+1;
  if(f>=720&&f%3==0){
#define R(a) c->busRead32(c,0x2000000+(a))
    unsigned a=0x28a54+70*40;
    unsigned b=a+320;fprintf(stderr,"B %d %d %x %x %d %d %d %d\n",f,i,R(b),R(b+4),R(b+24)&65535,R(b+28)&255,(R(b+28)>>8)&255,(R(b+28)>>16)&255);
    fprintf(stderr,"S %d %d %x %x %x %x %x %x %x\n",f,i,R(0x3ffc4),R(0x3ffc8),R(0x3ffcc),R(0x3ffd0),R(0x3ffd4),R(0x3fff0),R(a+8*40+24));
    fprintf(stderr,"M %d %d %x %x %d %d %d %d %d %x %x %x %x %x %x %x\n",f,i,R(a),R(a+4),R(a+24)&65535,R(a+28)&255,(R(a+28)>>8)&255,(R(a+28)>>16)&255,R(a+36)>>24,R(0x3ffd8),R(0x3ffdc),R(0x3fffc),R(0x3fff4),R(0x25f98),R(0x25f94),c->busRead16(c,0x400012a));
  }
  if(f>=260&&f%20==0){
#define R(a) c->busRead32(c,0x2000000+(a))
    if(f==1100||f==1680||f==2220||f==2780){
     char tmp[48];sprintf(tmp,"map%d-%d",f,i);FILE*v=fopen(tmp,"wb");
     for(int j=0;j<6400;j++)fputc(c->busRead8(c,0x2020455+j),v);
     fclose(v);
    }
    fprintf(stderr,"%d %d m%d p%d hp%d class%d xy%x/%x yaw%x dir%x tag%x other%x age%d cnt%d role%x walk%x stage%d ext%x sio%x town%d lv%d seed%x base%x stairs%x/%x\n",f,i,R(0x25f70),R(0x25f60),R(0x28a48),R(0x28a2c),R(0x25f98),R(0x25f94),R(0x28a4c),R(0x28a50),R(0x3ffe0),R(0x3ffe4),R(0x3ffe8)&65535,R(0x3ffe8)>>16,R(0x3ffec),R(0x3fff0),(R(0x3fff4)>>16)&255,R(0x3fff8)&65535,c->busRead16(c,0x4000128),R(0x25fac),R(0x29a98),R(0x29a9c),R(0x29aa0),c->busRead32(c,0x3007134),c->busRead32(c,0x3007138));
    char path[64];sprintf(path,"shots/%d-%d.rgb",f,i);FILE*p=fopen(path,"wb");fwrite(pic[i],1,sizeof(pic[i]),p);fclose(p);
  }
  yieldcpu();
 }
}
int main(){
 mLockstepInit(&wire.d);GBASIOLockstepInit(&wire);
 wire.d.wait=waitpeer;wire.d.signal=signalpeer;wire.d.addCycles=add;wire.d.useCycles=use;wire.d.unusedCycles=unused;wire.d.unload=unload;
 fprintf(stderr,"offset %zx %zx\n",offsetof(struct GBASIOLockstep,players),offsetof(struct GBASIOLockstepNode,id));
 for(int i=0;i<2;i++){
  struct mCore*c=m[i]=mCoreFind("QR68Sync.gba");c->init(c);mCoreInitConfig(c,NULL);c->setVideoBuffer(c,pic[i],240);mCoreLoadFile(c,"QR68Sync.gba");if(getenv("SAVES"))mCoreLoadSaveFile(c,i?"g.sav":"h.sav",0);c->reset(c);
  for(int j=0;j<2;j++)blip_set_rates(c->getAudioChannel(c,j),c->frequency(c),32768);
  GBASIOLockstepNodeCreate(&nodes[i]);GBASIOLockstepAttachNode(&wire,&nodes[i]);
  GBASIOSetDriver(&((struct GBA*)c->board)->sio,&nodes[i].d,SIO_MULTI);
  getcontext(&tasks[i]);tasks[i].uc_stack.ss_sp=stacks[i];tasks[i].uc_stack.ss_size=sizeof(stacks[i]);tasks[i].uc_link=&mainctx;makecontext(&tasks[i],(void(*)(void))player,1,i);
 }
 for(int step=0;step<5000000;step++){
  current=step&1;if(frame[current]<3080)swapcontext(&mainctx,&tasks[current]);
  if(frame[0]>=3080&&frame[1]>=3080)break;
 }
 fprintf(stderr,"end f%d/%d ready%d cycles%d phase%d\n",frame[0],frame[1],ready,left[1],wire.d.transferActive);
 return frame[0]!=3080||frame[1]!=3080;
}
