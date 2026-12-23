#define TRAVEL_HELPERS_ONLY 1
#include "travel_test.c"
static void pose(int x,int z,int yaw){x=(x-8)*256+128;z=(87-z)*256+128;writev("px",x);writev("pz",z);writev("fx",x*256);writev("fz",z*256);writev("yaw",yaw);writev("floorCached",0);writev("quickPage",0);writev("aNeedsRelease",0);writev("meleeLock",-1);rendered(3);run(3);}
/* The north side can put a closed door within A-button range. */
static void position(int x,int z){
 writev("px",x);writev("pz",z);writev("fx",x*256);writev("fz",z*256);
 writev("floorCached",0);writev("aNeedsRelease",0);writev("meleeLock",-1);
}
#include "prop_approach.h"
int main(int argc,char**argv){
 assert(argc==4);S=argv[2];mLogSetDefaultLogger(&logger);c=GBACoreCreate();assert(c->init(c));mCoreConfigInit(&c->config,"water-well");c->setVideoBuffer(c,pixels,240);assert(c->loadROM(c,VFileOpen(argv[1],O_RDONLY)));c->reset(c);rendered(2);key(8);for(int i=0;i<4;i++)key(1);assert(readv("inTown"));
 unsigned cells=readv("dungeonCells"),mask=sym(S,"townWaterCells"),water=0;
 for(int i=0;i<6400;i++)if(c->busRead8(c,mask+i)){water++;assert(!c->busRead8(c,cells+i));}
 const int bridges[][2]={{66,12},{72,46},{24,68}};for(int i=0;i<3;i++)for(int z=0;z<2;z++)for(int x=0;x<2;x++)assert(!!c->busRead8(c,cells+(87-bridges[i][1]-z)*80+bridges[i][0]+x-8)==(z==1));
 for(int z=61;z<=65;z++)for(int x=60;x<=64;x++)assert(c->busRead8(c,cells+(87-z)*80+x-8));
 for(int z=16;z<18;z++)for(int x=52;x<54;x++)assert(!c->busRead8(c,cells+z*80+x));
 printf("PASS %u water cells blocked, 6 wooden bridge cells passable, 6 side-water cells blocked, smith porch clear, well collision retained\n",water);fflush(stdout);
 const int poses[][3]={{25,32,0},{32,24,192},{72,50,0},{69,46,64},{66,16,0},{24,72,0},{61,74,0},{64,71,192},{61,68,128},{58,71,64},{80,23,0},{62,66,0}};
 for(unsigned i=0;i<sizeof poses/sizeof poses[0];i++){pose(poses[i][0],poses[i][1],poses[i][2]);screenshot(i,argv[3]);}
 pose(72,50,0);writev("mapVisible",1);
 for(int d=0;d<8;d++){writev("yaw",d*32);writev("floorCached",0);rendered(3);run(3);unsigned marked=0;for(int y=2;y<66;y++)for(int x=174;x<239;x++)if(c->busRead8(c,0x6004000+((y>>3)*30+(x>>3))*64+(y&7)*8+(x&7))==252)marked++;assert(marked);printf("PASS bridge minimap yaw%d marker pixels%u\n",d*45,marked);screenshot(20+d,argv[3]);}
 writev("mapVisible",0);
 const int nature[][3]={{14,56,0},{14,53,64},{20,60,0},{28,65,0}};
 for(unsigned i=0;i<4;i++){pose(nature[i][0],nature[i][1],nature[i][2]);unsigned start=readv("renderFrames");run(120);printf("PERF nature%u rendered%u over120VBlanks\n",i,readv("renderFrames")-start);screenshot(30+i,argv[3]);}
 pose(62,67,0);c->setKeys(c,64);for(int t=0;t<600&&(int)readv("pz")<6100;t++)run(1);c->setKeys(c,0);rendered(3);key(1);printf("smith page%u npc%u\n",readv("quickPage"),readv("townNpc"));assert(readv("quickPage")==10&&readv("townNpc")==0);puts("PASS walking to Griswold and opening dialogue");
 key(2);pose(25,29,0);key(1);assert(!readv("inTown"));empty();unsigned props=sym(S,"worldProps"),n=readv("worldPropCount"),opened=0;
 for(unsigned i=0;i<n;i++){unsigned kind=c->busRead8(c,props+i*8+4);if(kind!=1&&kind!=3&&kind!=6)continue;propApproach(props+i*8);assert(readv("spentProps")&(1u<<i));opened|=1u<<kind;}
 assert((opened&((1u<<1)|(1u<<3)|(1u<<6)))==((1u<<1)|(1u<<3)|(1u<<6)));unsigned spent=readv("spentProps");travel(0);travel(1);assert(readv("spentProps")==spent);puts("PASS chest, barrel and crate interactions and spent-state persistence");
 /* This fixture checks travel/cache persistence; the vile integration fixture
  * exercises Lazarus combat and the gate. Satisfy that prerequisite here. */
 for(int floor=2;floor<=16;floor++){if(floor==5)c->busWrite8(c,sym(S,"campaignQuests")+23,3);if(floor==14&&c->busRead16(c,sym(S,"campaignWarlordOrigin"))){
  for(unsigned k=0;k<readv("worldPropCount");k++)if(c->busRead8(c,props+8*k+4)==24){propApproach(props+8*k);break;}
  assert(c->busRead8(c,sym(S,"campaignQuests")+27));puts("PASS opened Warlord book");
 }if(floor==16){unsigned q=sym(S,"campaignQuests");c->busWrite8(c,q+15,3);c->busWrite8(c,q+31,7);}travel(0);empty();}
 for(int floor=15;floor>=1;floor--)travel(1);
 puts("PASS all 16 floors after town and cache regression");
 assert(!readv("campaignInflateFailures"));c->deinit(c);
}
