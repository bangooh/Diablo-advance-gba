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
static int use(struct mLockstep*l,int id,int n){left[id]-=n;while(!kick&&left[id]<=0&&frame[0]<980)yieldcpu();kick=0;return left[id]>0?left[id]:1;}
static int unused(struct mLockstep*l,int id){return left[id];}
static void unload(struct mLockstep*l,int id){left[id]=0;}
static void player(int i){
 struct mCore*c=m[i];short buf[2048];
 for(int f=0;f<980;f++){
  int k=f>=160&&f<172?8:f>=212&&f<226?128:f>=256&&f<270?1:f>=360&&f<376&&!i?1:0;
  if(f>=640&&f<667)k=i?128:16;
  if(f>=720&&f<754&&!i)k=256;
  if(f>=820&&f<856&&i)k=512;
  if(getenv("EXIT")&&f>=905&&f<925&&!i)k=12;
  if(getenv("TURN")&&!i&&f>=500&&f<802)k=256;
  if(getenv("VIDEO")&&f==0)remove(i?"p2.raw":"p1.raw");
  c->setKeys(c,k);c->runFrame(c);
  for(int j=0;j<2;j++)blip_read_samples(c->getAudioChannel(c,j),buf,2048,0);
  if(getenv("VIDEO")&&f>=300){FILE*v=fopen(i?"p2.raw":"p1.raw","ab");fwrite(pic[i],1,sizeof(pic[i]),v);fclose(v);}
  frame[i]=f+1;
  if(f>=260&&f%20==0){
#define R(a) c->busRead32(c,0x2000000+(a))
    fprintf(stderr,"%d %d m%d p%d hp%d class%d xy%x/%x yaw%x dir%x tag%x other%x age%d cnt%d role%x walk%x angles%x facing%x sio%x\n",f,i,R(0x25f70),R(0x25f60),R(0x28a48),R(0x28a2c),R(0x25f98),R(0x25f94),R(0x28a4c),R(0x28a50),R(0x3ffe0),R(0x3ffe4),R(0x3ffe8)&65535,R(0x3ffe8)>>16,R(0x3ffec),R(0x3fff0),R(0x3fff4)>>16,R(0x3fff8)&65535,c->busRead16(c,0x4000128));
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
  struct mCore*c=m[i]=mCoreFind("QR66Town.gba");c->init(c);mCoreInitConfig(c,NULL);c->setVideoBuffer(c,pic[i],240);mCoreLoadFile(c,"QR66Town.gba");if(getenv("SAVES"))mCoreLoadSaveFile(c,i?"g.sav":"h.sav",0);c->reset(c);
  for(int j=0;j<2;j++)blip_set_rates(c->getAudioChannel(c,j),c->frequency(c),32768);
  GBASIOLockstepNodeCreate(&nodes[i]);GBASIOLockstepAttachNode(&wire,&nodes[i]);
  GBASIOSetDriver(&((struct GBA*)c->board)->sio,&nodes[i].d,SIO_MULTI);
  getcontext(&tasks[i]);tasks[i].uc_stack.ss_sp=stacks[i];tasks[i].uc_stack.ss_size=sizeof(stacks[i]);tasks[i].uc_link=&mainctx;makecontext(&tasks[i],(void(*)(void))player,1,i);
 }
 for(int step=0;step<5000000;step++){
  current=step&1;if(frame[current]<980)swapcontext(&mainctx,&tasks[current]);
  if(frame[0]>=980&&frame[1]>=980)break;
 }
 fprintf(stderr,"end f%d/%d ready%d cycles%d phase%d\n",frame[0],frame[1],ready,left[1],wire.d.transferActive);
 return frame[0]!=980||frame[1]!=980;
}
