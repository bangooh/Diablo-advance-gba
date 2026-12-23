#define TRAVEL_HELPERS_ONLY 1
#include "travel_test.c"
static void position(int x,int z){writev("px",x);writev("pz",z);writev("fx",x*256);writev("fz",z*256);writev("floorCached",0);writev("quickPage",0);writev("aNeedsRelease",0);writev("attackActive",0);writev("meleeLock",-1);writev("playerHealth",70);}
static void go(int up,unsigned expected,int town){unsigned es=sym(S,"enemies");for(unsigned i=readv("inTown")?0:1;i<80;i++){c->busWrite16(c,es+i*40+24,0);c->busWrite8(c,es+i*40+38,1);}position(up?readv("dungeonSpawnX"):readv("dungeonDownX")*256+128,up?readv("dungeonSpawnZ"):readv("dungeonDownZ")*256+128);key(1);printf("go up%d expected%u actual%u town%u archive%u pos%u,%u\n",up,expected,readv("dungeonFloorNumber"),readv("inTown"),readv("campaignArchiveMask"),readv("px"),readv("pz"));fflush(stdout);assert(readv("inTown")==town);assert(readv("dungeonFloorNumber")==expected);}
static void stamp(unsigned x,unsigned z,unsigned hp){
 unsigned e=sym(S,"enemies");for(unsigned j=0;j<40;j++)c->busWrite8(c,e+j,0);
 c->busWrite32(c,e,x);c->busWrite32(c,e+4,z);c->busWrite32(c,e+8,x);c->busWrite32(c,e+12,z);c->busWrite32(c,e+16,x);c->busWrite32(c,e+20,z);
 c->busWrite16(c,e+24,hp);c->busWrite16(c,e+26,12345);c->busWrite8(c,e+28,6);c->busWrite8(c,e+32,96);c->busWrite8(c,e+33,240);
 unsigned doors=sym(S,"openDoors");for(unsigned i=0;i<800;i++)c->busWrite8(c,doors+i,(i*37+19)&255);
 unsigned drops=sym(S,"dungeonDrops");for(unsigned j=0;j<8;j++)c->busWrite8(c,drops+8+j,0);c->busWrite16(c,drops+8,x);c->busWrite16(c,drops+10,z);c->busWrite16(c,drops+12,37);c->busWrite8(c,drops+14,1);writev("dungeonDropCount",1);
}
static void check(unsigned x,unsigned z,unsigned hp){unsigned e=sym(S,"enemies");assert(c->busRead32(c,e)==x&&c->busRead32(c,e+4)==z);assert(c->busRead16(c,e+24)==hp&&c->busRead16(c,e+26)==12345);assert(c->busRead8(c,e+28)==6&&c->busRead8(c,e+32)==96);unsigned doors=sym(S,"openDoors");for(unsigned i=0;i<800;i++)assert(c->busRead8(c,doors+i)==((i*37+19)&255));unsigned drops=sym(S,"dungeonDrops");assert(c->busRead16(c,drops+8)==x&&c->busRead16(c,drops+10)==z&&c->busRead16(c,drops+12)==37&&c->busRead8(c,drops+14)==1);}
static void save(void){writev("quickPage",5);writev("menuCursor",0);key(1);run(100);unsigned p=readv("systemNotice");char s[64]={0};for(unsigned i=0;i<63;i++){s[i]=c->busRead8(c,p+i);if(!s[i])break;}assert(!strcmp(s,"Game saved"));writev("quickPage",0);}
static void load(void){writev("quickPage",8);writev("confirmAction",3);key(1);run(60);}
int main(int argc,char**argv){assert(argc==4);S=argv[2];mLogSetDefaultLogger(&logger);c=GBACoreCreate();assert(c->init(c));mCoreConfigInit(&c->config,"region-archive");c->setVideoBuffer(c,pixels,240);assert(c->loadROM(c,VFileOpen(argv[1],O_RDONLY)));c->reset(c);rendered(2);key(8);for(unsigned i=0;i<4;i++)key(1);go(0,0,0);
 /* A legal cell deliberately far from both stairs keeps AI idle for exact checks. */
 unsigned cells=readv("dungeonCells"),x=0,z=0;for(unsigned n=0;n<6400&&!x;n++)if(c->busRead8(c,cells+n)==1){int xx=(n%80)*256+128,zz=(n/80)*256+128;int ux=xx-readv("dungeonSpawnX"),uz=zz-readv("dungeonSpawnZ"),dx=xx-(readv("dungeonDownX")*256+128),dz=zz-(readv("dungeonDownZ")*256+128);if(ux*ux+uz*uz>4000*4000&&dx*dx+dz*dz>4000*4000){x=xx;z=zz;}}assert(x);
 stamp(x,z,4321);go(0,1,0);assert(readv("campaignArchiveMask")&1);puts("PASS outgoing first-floor state committed before transition");
 go(1,0,0);check(x,z,4321);puts("PASS wounded monster position/HP/maxHP/heading, all800 door bytes and ground item restore after floor1->2->1");
 go(1,0,1);save();load();assert(readv("inTown"));go(0,0,0);check(x,z,4321);puts("PASS floor1->town, Flash save/load, return preserves archived floor");
 /* A manual save with every slot populated checks upper Flash capacity. */
 for(unsigned f=0;f<20;f++){writev("dungeonFloorNumber",f);save();assert(readv("campaignArchiveMask")&(1u<<f));}
 assert(readv("campaignArchiveMask")==0xfffff);save();load();assert(readv("campaignArchiveMask")==0xfffff);puts("PASS twenty archived regions survive alternating-bank commits and load");
 unsigned failedBank=readv("campaignArchiveBank"),layout=sym(S,"archiveLayout"),offset=c->busRead32(c,layout+4);
 c->busWrite8(c,0x0e005555,0xaa);c->busWrite8(c,0x0e002aaa,0x55);c->busWrite8(c,0x0e005555,0xb0);c->busWrite8(c,0x0e000000,failedBank-1);
 c->busWrite8(c,0x0e005555,0xaa);c->busWrite8(c,0x0e002aaa,0x55);c->busWrite8(c,0x0e005555,0xa0);c->busWrite8(c,0x0e000000+offset,0);run(5);
 load();assert(readv("campaignArchiveBank")!=failedBank&&readv("campaignArchiveMask")==0xfffff);
 printf("PASS corrupt newest archive rejected; prior committed bank restored; metadata%u archive-end%u/65536 bytes\n",c->busRead32(c,layout),c->busRead32(c,layout+12));
 assert(!readv("campaignInflateFailures"));c->deinit(c);
}
