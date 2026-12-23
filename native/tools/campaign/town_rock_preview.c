#define TRAVEL_HELPERS_ONLY 1
#include "travel_test.c"
static void rockPose(int x,int z,int angle){x=(x-8)*256+128;z=(87-z)*256+128;writev("px",x);writev("pz",z);writev("fx",x*256);writev("fz",z*256);writev("yaw",angle);writev("floorCached",0);rendered(4);run(3);}
int main(int argc,char**argv){
 assert(argc==4);S=argv[2];mLogSetDefaultLogger(&logger);c=GBACoreCreate();assert(c->init(c));mCoreConfigInit(&c->config,"rock-preview");c->setVideoBuffer(c,pixels,240);assert(c->loadROM(c,VFileOpen(argv[1],O_RDONLY)));c->reset(c);rendered(2);key(8);for(int i=0;i<4;i++)key(1);assert(readv("inTown"));
 const int centres[][2]={{30,41},{40,55},{18,63}};
 const int views[][3]={{0,3,0},{-3,0,64},{0,-3,128},{3,0,192}};
 for(unsigned i=0;i<3;i++)for(unsigned j=0;j<4;j++){rockPose(centres[i][0]+views[j][0],centres[i][1]+views[j][1],views[j][2]);screenshot(i*4+j,argv[3]);}
 assert(!readv("campaignInflateFailures"));c->deinit(c);puts("PASS 12 boulder views without decode failures");
}
