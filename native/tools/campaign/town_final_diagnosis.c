#define TRAVEL_HELPERS_ONLY 1
#include "travel_test.c"
static const char*names[]={"update","AI","terrain_total","terrain_copy","sort","corpse","shadow","live","player","monster","HUD","wait","walls","props","ground","glow","scenery","NPC","hardware_floor","decode","facades","map","wall_raster","scenery_decode"};
static void place(int x,int z,int angle){x=(x-8)*256+128;z=(87-z)*256+128;writev("px",x);writev("pz",z);writev("fx",x*256);writev("fz",z*256);writev("yaw",angle);writev("floorCached",0);rendered(4);run(3);}
static void checkVRAM(unsigned off){unsigned keys=sym(S,"hwTownKeys")+64*readv("hwShown"),base=sym(S,"townBank")+off;unsigned mismatch=0;for(unsigned slot=0;slot<64;slot++){unsigned p=c->busRead8(c,keys+slot);if(p==255)continue;for(unsigned i=0;i<256;i++)mismatch+=c->busRead8(c,0x6000000+slot*256+i)!=c->busRead8(c,base+p*256+i);}printf("vram_mismatch_bytes=%u\n",mismatch);}
int main(int argc,char**argv){assert(argc==5);S=argv[2];mLogSetDefaultLogger(&logger);c=GBACoreCreate();assert(c->init(c));mCoreConfigInit(&c->config,"town-diagnosis");c->setVideoBuffer(c,pixels,240);assert(c->loadROM(c,VFileOpen(argv[1],O_RDONLY)));c->reset(c);rendered(2);key(8);for(int i=0;i<4;i++)key(1);assert(readv("inTown"));
 const int poses[][3]={{75,68,0},{35,25,192},{33,18,0},{57,83,0},{61,74,0},{78,68,0},{14,56,0},{18,32,0}};
 unsigned cy=sym(S,"profileCycles"),calls=sym(S,"profileCalls");
 for(unsigned pose=0;pose<8;pose++)for(unsigned skip=0;skip<2;skip++){
  writev("townDiagSkipScenery",skip);place(poses[pose][0],poses[pose][1],poses[pose][2]);checkVRAM(strtoul(argv[4],0,0));screenshot(pose*2+skip,argv[3]);
  for(unsigned mode=0;mode<3;mode++){
   for(unsigned j=0;j<24;j++){c->busWrite32(c,cy+4*j,0);c->busWrite32(c,calls+4*j,0);}writev("townDiagDraws",0);writev("townDiagDecodedBytes",0);
   unsigned f=readv("renderFrames"),vb=c->frameCounter(c);int x=readv("px"),z=readv("pz");
   if(mode==0)run(120);
   else for(unsigned n=0;n<24;n++){
    if(mode==1){writev("px",x+(n%2?16:0));writev("fx",(x+(n%2?16:0))*256);}
    else writev("yaw",poses[pose][2]+(n%2?8:0));
    writev("floorCached",0);rendered(1);
   }
   unsigned frames=readv("renderFrames")-f,vbs=c->frameCounter(c)-vb;
   printf("RESULT pose=%u skip=%u mode=%u frames=%u vblanks=%u fps=%.2f draws=%u decoded=%u\n",pose,skip,mode,frames,vbs,frames*59.7275/vbs,readv("townDiagDraws"),readv("townDiagDecodedBytes"));
   for(unsigned j=0;j<24;j++){unsigned n=c->busRead32(c,calls+4*j),ticks=c->busRead32(c,cy+4*j);if(n)printf("  %s calls=%u cycles=%u cycles_per_frame=%.0f\n",names[j],n,ticks,(double)ticks/frames);}
   writev("px",x);writev("pz",z);writev("fx",x*256);writev("fz",z*256);writev("yaw",poses[pose][2]);writev("floorCached",0);rendered(3);
  }
 }
 assert(!readv("campaignInflateFailures"));c->deinit(c);
}
