#define TRAVEL_HELPERS_ONLY 1
#include "travel_test.c"
int main(int argc,char**argv){assert(argc==3);S=argv[2];mLogSetDefaultLogger(&logger);c=GBACoreCreate();assert(c->init(c));mCoreConfigInit(&c->config,"town-floor");c->setVideoBuffer(c,pixels,240);assert(c->loadROM(c,VFileOpen(argv[1],O_RDONLY)));c->reset(c);rendered(2);key(8);for(int i=0;i<4;i++)key(1);rendered(3);run(4);
 unsigned sum[2]={0},seen[256]={0},unique=0,nonblack=0;
 for(int j=0;j<2;j++)for(int i=0;i<1024;i++){
  unsigned index=c->busRead8(c,0x6000000+(j?14:1)*1024+i),v=c->busRead16(c,0x5000000+index*2);
  sum[j]+=(v&31)+((v>>5)&31)+((v>>10)&31);
  if(j){seen[index]=1;nonblack+=v!=0;}
 }
 for(int i=0;i<256;i++)unique+=seen[i];assert(unique>2&&nonblack>900&&sum[1]<sum[0]);
 unsigned map=sym(S,"hwMap"),count=0;for(int i=0;i<4096;i++){unsigned tile=c->busRead8(c,map+i);count+=tile>=224&&tile<240;}
 assert(count>0);printf("PASS dark floor retains %u colours, %u nonblack pixels; brightness %u -> %u; %u footprint tiles\n",unique,nonblack,sum[0],sum[1],count);c->deinit(c);
}
