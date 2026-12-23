#include <mgba/flags.h>
#include <mgba/core/core.h>
#include <mgba/core/blip_buf.h>
#include <mgba/internal/gba/gba.h>
#include <mgba/internal/gba/sio/lockstep.h>
#include <ucontext.h>
#include "link.h"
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
static int use(struct mLockstep*l,int id,int n){left[id]-=n;while(!kick&&left[id]<=0&&frame[0]<1250)yieldcpu();kick=0;return left[id]>0?left[id]:1;}
static int unused(struct mLockstep*l,int id){return left[id];}
static void unload(struct mLockstep*l,int id){left[id]=0;}
static LinkState readstate(int i){
 LinkState s;for(int j=0;j<sizeof(s);j++)((unsigned char*)&s)[j]=m[i]->busRead8(m[i],STATE_ADDR+j);return s;
}
static void player(int i){
 struct mCore*c=m[i];short buf[2048];
 for(int f=0;f<1250;f++){
  int k=f>=160&&f<172?8:f>=212&&f<226?128:f>=256+(i&&getenv("LATE")?84:0)&&f<270+(i&&getenv("LATE")?84:0)?1:f>=500&&f<710?(i?64:16):0;
  if(getenv("RETRY")&&f>=463&&f<478)k=4;
  if(getenv("BACK")&&i){if(f>=472&&f<488)k=2;else if(f>=762&&f<780)k=1;else if(f>=876&&f<951)k=64;else if(f>=488&&f<762)k=0;}
  c->setKeys(c,k);c->runFrame(c);
  for(int j=0;j<2;j++)blip_read_samples(c->getAudioChannel(c,j),buf,2048,0);
  frame[i]=f+1;
  if(f>=260&&f%50==0){
    fprintf(stderr,"pend %u gap %u tx %x IF %x send %x recv %x %x age %d ",c->busRead32(c,0x202f700),c->busRead32(c,0x202f708),readstate(i).tx_index,c->busRead16(c,0x4000202),c->busRead16(c,0x400012a),c->busRead16(c,0x4000120),c->busRead16(c,0x4000122),readstate(i).age[0]);
    LinkState s=readstate(i);fprintf(stderr,"%d %d sio=%04x role=%d peers=%x packets=%d err=%d connected=%d xy=%04x/%04x\n",i,f,c->busRead16(c,0x4000128),s.role,s.members,s.packets,s.errors,s.connected,s.positions[0],s.positions[1]);
  }
  if(f==1180){FILE*p=fopen(i?"guest.rgb":"host.rgb","wb");fwrite(pic[i],1,sizeof(pic[i]),p);fclose(p);}
  yieldcpu();
 }
}
int main(){
 mLockstepInit(&wire.d);GBASIOLockstepInit(&wire);
 wire.d.wait=waitpeer;wire.d.signal=signalpeer;wire.d.addCycles=add;wire.d.useCycles=use;wire.d.unusedCycles=unused;wire.d.unload=unload;
 fprintf(stderr,"offset %zx %zx\n",offsetof(struct GBASIOLockstep,players),offsetof(struct GBASIOLockstepNode,id));
 for(int i=0;i<2;i++){
  struct mCore*c=m[i]=mCoreFind("QR65Link.gba");c->init(c);mCoreInitConfig(c,NULL);c->setVideoBuffer(c,pic[i],240);mCoreLoadFile(c,"QR65Link.gba");c->reset(c);
  for(int j=0;j<2;j++)blip_set_rates(c->getAudioChannel(c,j),c->frequency(c),32768);
  GBASIOLockstepNodeCreate(&nodes[i]);GBASIOLockstepAttachNode(&wire,&nodes[i]);
  GBASIOSetDriver(&((struct GBA*)c->board)->sio,&nodes[i].d,SIO_MULTI);
  getcontext(&tasks[i]);tasks[i].uc_stack.ss_sp=stacks[i];tasks[i].uc_stack.ss_size=sizeof(stacks[i]);tasks[i].uc_link=&mainctx;makecontext(&tasks[i],(void(*)(void))player,1,i);
 }
 for(int step=0;step<5000000;step++){
  current=step&1;if(frame[current]<1250)swapcontext(&mainctx,&tasks[current]);
  if(frame[0]>=1250&&frame[1]>=1250)break;
 }
 fprintf(stderr,"end f%d/%d ready%d cycles%d phase%d\n",frame[0],frame[1],ready,left[1],wire.d.transferActive);
 LinkState a=readstate(0),b=readstate(1);
 return !(a.connected&&b.connected&&a.role==0&&b.role==1&&a.positions[0]==b.positions[0]&&a.positions[1]==b.positions[1]&&(a.positions[0]&255)>4&&(b.positions[1]>>8)<6);
}
