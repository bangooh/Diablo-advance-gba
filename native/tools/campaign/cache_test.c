#include <stdint.h>
int campaignFastDecode(uint8_t*,unsigned,const uint8_t*,unsigned);
int tinf_uncompress(void*,unsigned*,const void*,unsigned);
/* Deterministic actor load: six monsters rewritten to the same state before
 * every emulated frame (no terrain rebuild). Reports completed frames. */
#include <mgba/core/core.h>
#include <mgba/core/log.h>
#include <mgba/gba/core.h>
#include <mgba-util/vfs.h>
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <fcntl.h>
static color_t pixels[240*160];
static void quiet(struct mLogger*l,int c,enum mLogLevel level,const char*f,va_list a){}
static struct mLogger logger={quiet,0};
static unsigned sym(const char*file,const char*name){FILE*f=fopen(file,"r");char line[256];unsigned a;char t,n[128];while(fgets(line,256,f))if(sscanf(line,"%x %c %127s",&a,&t,n)==3&&!strcmp(n,name)){fclose(f);return a;}fprintf(stderr,"missing %s\n",name);exit(1);}
int main(int argc,char**argv){
 const char*S=argv[2];
 unsigned px=sym(S,"px"),pz=sym(S,"pz"),fx=sym(S,"fx"),fz=sym(S,"fz"),yaw=sym(S,"yaw"),heading=sym(S,"heading"),enemies=sym(S,"enemies"),hp=sym(S,"playerHealth"),rf=sym(S,"renderFrames"),fc=sym(S,"floorCached"),qp=sym(S,"quickPage");
 mLogSetDefaultLogger(&logger);
 struct mCore*c=GBACoreCreate();assert(c->init(c));mCoreConfigInit(&c->config,"ab");c->setVideoBuffer(c,pixels,240);assert(c->loadROM(c,VFileOpen(argv[1],O_RDONLY)));c->reset(c);
 c->setKeys(c,0);for(int i=0;i<120;i++)c->runFrame(c);
 unsigned warm=c->busRead32(c,sym(S,"campaignCacheWarm"));assert(warm>0);printf("floor preloaded frames=%u\n",warm);
 c->busWrite32(c,qp,0);
 for(int i=0;i<80;i++){unsigned m=enemies+40*i;for(int j=0;j<40;j+=4)c->busWrite32(c,m+j,0);c->busWrite8(c,m+38,1);}
 int x=10368,z=6784;unsigned begin=0;
 c->busWrite32(c,px,x);c->busWrite32(c,pz,z);c->busWrite32(c,fx,x*256);c->busWrite32(c,fz,z*256);c->busWrite32(c,yaw,0);c->busWrite32(c,heading,0);c->busWrite32(c,fc,0);
 for(int n=0;n<600+60;n++){
  if(n==60){}
  for(int i=0;i<6;i++){unsigned m=enemies+i*40;int mx=x+(i%3-1)*180,mz=z+300+(i/3)*200;
   c->busWrite32(c,m,mx);c->busWrite32(c,m+4,mz);c->busWrite32(c,m+8,mx);c->busWrite32(c,m+12,mz);c->busWrite32(c,m+16,mx);c->busWrite32(c,m+20,mz);
   c->busWrite16(c,m+24,30000);c->busWrite16(c,m+26,30000);c->busWrite8(c,m+28,i);c->busWrite8(c,m+29,0);c->busWrite8(c,m+30,(n/8+i)%8);c->busWrite8(c,m+31,0);
   c->busWrite8(c,m+32,128);c->busWrite8(c,m+33,20);c->busWrite8(c,m+34,0);c->busWrite8(c,m+35,0);c->busWrite8(c,m+36,0);c->busWrite8(c,m+37,0);c->busWrite8(c,m+38,0);c->busWrite8(c,m+39,0);}
  c->busWrite32(c,hp,70);
  if(n==60)begin=c->busRead32(c,rf);
  c->runFrame(c);
 }
 unsigned k=c->busRead32(c,rf)-begin;printf("pinned-combat fps=%.4f frames=%u\n",k*59.7275/600,k);
 unsigned hits=c->busRead32(c,sym(S,"campaignCacheHits")),misses=c->busRead32(c,sym(S,"campaignCacheMisses"));assert(hits>0&&misses>0);
 printf("cache hits=%u misses=%u\n",hits,misses);
 unsigned skipped=c->busRead32(c,sym(S,"campaignPinSkips")),fallbacks=c->busRead32(c,sym(S,"campaignPinFallbacks"));
 printf("pin protected ranges skipped=%u capacity fallbacks=%u\n",skipped,fallbacks);assert(!fallbacks);
 unsigned entries=sym(S,"campaignImages"),arena=sym(S,"campaignRenderStorage")+112*240*2+38400;
 unsigned bank=sym(S,"monsterPixels"),frames=sym(S,"monsterFrames"),lengths=sym(S,"campaignFrameBytes"),checked=0;
 for(unsigned i=0;i<64;i++){
  unsigned at=entries+i*12,source=c->busRead32(c,at);if(!source)continue;
  unsigned offset=c->busRead16(c,at+4),size=c->busRead16(c,at+6),tag=c->busRead16(c,at+8);assert(offset+size<=38400);
  for(unsigned j=i+1;j<64;j++)if(c->busRead32(c,entries+j*12)){
   unsigned b=c->busRead16(c,entries+j*12+4),n=c->busRead16(c,entries+j*12+6);assert(offset+size<=b||b+n<=offset);
  }
  if(tag)continue;
  for(unsigned f=0;f<17192;f++)if(bank+c->busRead32(c,frames+16*f)==source){
   unsigned len=c->busRead16(c,lengths+2*f),n=len&32767;uint8_t packed[32768],decoded[38400];
   for(unsigned j=0;j<n;j++)packed[j]=c->busRead8(c,source+j);
   unsigned actual=size;assert((len&32768?campaignFastDecode(decoded,size,packed,n):tinf_uncompress(decoded,&actual,packed,n))==0&&actual==size);
   for(unsigned j=0;j<size;j++)assert(decoded[j]==c->busRead8(c,arena+offset+j));checked++;break;
  }
 }
 assert(checked>0);printf("PASS %u cached raw frames byte-exact; arena entries disjoint\n",checked);
 return 0;
}
