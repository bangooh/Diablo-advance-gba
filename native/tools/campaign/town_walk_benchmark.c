#define TRAVEL_HELPERS_ONLY 1
#include "travel_test.c"
static void pose(int x,int z,int angle){x=(x-8)*256+128;z=(87-z)*256+128;writev("px",x);writev("pz",z);writev("fx",x*256);writev("fz",z*256);writev("yaw",angle);writev("floorCached",0);rendered(4);run(3);}
int main(int argc,char**argv){assert(argc==4);S=argv[2];mLogSetDefaultLogger(&logger);c=GBACoreCreate();assert(c->init(c));mCoreConfigInit(&c->config,"town-walk");c->setVideoBuffer(c,pixels,240);assert(c->loadROM(c,VFileOpen(argv[1],O_RDONLY)));c->reset(c);rendered(2);key(8);for(int i=0;i<4;i++)key(1);assert(readv("inTown"));
 const int poses[][3]={{75,68,0},{14,56,0},{40,58,64},{78,68,0},{72,50,0},{61,74,0}};
 for(unsigned p=0;p<6;p++){
 pose(poses[p][0],poses[p][1],poses[p][2]);char path[1024];snprintf(path,sizeof path,"%s/terrain%u.bin",argv[3],p);FILE*f=fopen(path,"wb");assert(f);unsigned fc=sym(S,"floorCache");for(unsigned i=0;i<112*240;i++)fputc(c->busRead8(c,fc+i),f);fclose(f);
 unsigned start=readv("renderFrames"),sx=readv("px"),sz=readv("pz"),moved=0,lastx=sx,lastz=sz;c->setKeys(c,64);
 for(int n=0;n<120;n++){run(1);unsigned x=readv("px"),z=readv("pz");if(x!=lastx||z!=lastz)moved++;lastx=x;lastz=z;}
 c->setKeys(c,0);unsigned frames=readv("renderFrames")-start;printf("pose%u rendered%u fps%.2f moved_vblanks%u delta%ld,%ld\n",p,frames,frames*59.7275/120,moved,(long)lastx-sx,(long)lastz-sz);rendered(3);
 }
 assert(!readv("campaignInflateFailures"));c->deinit(c);
}
