#define TRAVEL_HELPERS_ONLY 1
#include "travel_test.c"
static void bench(int id){
 unsigned vb=c->frameCounter(c);
 rendered(90);
 unsigned n=c->frameCounter(c)-vb;
 printf("BENCH %d %u %.2f\n",id,n,90*59.7275/n);
}
int main(int argc,char**argv){
 assert(argc==4);S=argv[2];mLogSetDefaultLogger(&logger);c=GBACoreCreate();assert(c->init(c));mCoreConfigInit(&c->config,"door-detail");c->setVideoBuffer(c,pixels,240);assert(c->loadROM(c,VFileOpen(argv[1],O_RDONLY)));c->reset(c);rendered(3);key(8);for(int i=0;i<4;i++)key(1);
 writev("px",readv("dungeonDownX")*256+128);writev("pz",readv("dungeonDownZ")*256+128);writev("fx",readv("px")*256);writev("fz",readv("pz")*256);writev("floorCached",0);key(1);assert(!readv("inTown"));empty();
 for(int i=0;i<80;i++){unsigned a=sym(S,"enemies")+i*40;c->busWrite32(c,a,0);c->busWrite32(c,a+4,0);c->busWrite8(c,a+38,1);}

 unsigned cells=readv("dungeonCells"),pieces=readv("dungeonPieces");
 for(unsigned i=0;i<6400;i++){c->busWrite8(c,cells+i,1);c->busWrite16(c,pieces+i*2,0);}
 c->busWrite8(c,cells+40*80+40,2);c->busWrite16(c,pieces+(40*80+40)*2,46);
 writev("worldPropCount",0);writev("dungeonDropCount",0);
 for(unsigned i=0;i<800;i++)c->busWrite8(c,sym(S,"openDoors")+i,0);
 int center=40*256+128,cell=40*80+40;
 unsigned bits=sym(S,"cameraHiddenCells");
 for(int i=-4;i<=4;i++)if(i)c->busWrite8(c,cells+cell+i,0);
 for(int j=0;j<4;j++){
  c->busWrite8(c,sym(S,"openDoors")+cell/8,(j&1)<<(cell&7));
  int x=center,z=center-(j<2?230:360);
  writev("px",x);writev("pz",z);writev("fx",x*256);writev("fz",z*256);writev("yaw",0);writev("heading",0);writev("floorCached",0);rendered(6);run(2);screenshot(j,argv[3]);bench(j);
 }
 int steps[]={0,208,209,224,256,288,384,385,448};
 for(int k=0;k<9;k++){
  int x=center+steps[k],z=center+240;
  writev("px",x);writev("pz",z);writev("fx",x*256);writev("fz",z*256);writev("yaw",0);writev("heading",0);writev("floorCached",0);
  rendered(6);run(2);screenshot(50+k,argv[3]);bench(50+k);
  printf("RUN %d ",steps[k]);
  for(int i=cell-3;i<=cell+3;i++)printf("%d",(c->busRead8(c,bits+i/8)>>(i&7))&1);
  puts("");
 }
 for(int m=0;m<3;m++){
  unsigned vb=c->frameCounter(c);
  for(int i=0;i<180;i++){
   int t=i%60;if(t>=30)t=59-t;
   int x=center+(m==0?0:m==1?t*16:256),z=center+(m==0?t*24-348:240);
   writev("px",x);writev("pz",z);writev("fx",x*256);writev("fz",z*256);writev("yaw",m==2?(t*4+200)%256:0);writev("floorCached",0);rendered(1);
  }
  unsigned n=c->frameCounter(c)-vb;
  printf("MOVE %d %u %.2f\n",m,n,180*59.7275/n);
 }
 const int pose[][2]={{385,0},{-385,0},{512,0},{768,0},{1024,0},{512,32},{512,128},{512,0}};
 for(unsigned k=0;k<sizeof pose/sizeof pose[0];k++){
  int x=center+pose[k][0],z=center+240;
  writev("px",x);writev("pz",z);writev("fx",x*256);writev("fz",z*256);
  writev("yaw",pose[k][1]);writev("heading",pose[k][1]);writev("floorCached",0);
  rendered(6);run(2);screenshot(60+k,argv[3]);
  printf("SIGHT %d %d ",pose[k][0],pose[k][1]);
  for(int i=cell-4;i<=cell+4;i++)printf("%d",(c->busRead8(c,bits+i/8)>>(i&7))&1);
  puts("");
 }
 for(int i=-4;i<=4;i++)c->busWrite8(c,cells+cell+i,1);
 for(int j=0;j<2;j++){
  int wall=cell+(j?-1:1);
  for(int i=0;i<4;i++)c->busWrite8(c,cells+wall+(j?-i:i),0);
  for(int k=0;k<=10;k++){
   int off=8+8*k,x=center+(j?-1:1)*(128-off),z=center+240;
   writev("px",x);writev("pz",z);writev("fx",x*256);writev("fz",z*256);writev("yaw",0);writev("heading",0);writev("floorCached",0);
   rendered(5);run(2);screenshot(10+j*20+k,argv[3]);
   if(k==7)bench(10+j*20+k);
   printf("EDGE %d %d %d\n",j,off,c->busRead8(c,bits+wall/8)>>(wall&7)&1);
  }
  for(int i=0;i<4;i++)c->busWrite8(c,cells+wall+(j?-i:i),1);
 }
 assert(!readv("campaignInflateFailures"));c->deinit(c);
}
