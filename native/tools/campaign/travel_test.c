#define main unused_rebuild_main
#include "../perf/rebuild_cycles.c"
#undef main
static struct mCore*c;static const char*S;
static unsigned readv(const char*n){return !strcmp(n,"floorCached")?c->busRead8(c,sym(S,n)):c->busRead32(c,sym(S,n));}
static void writev(const char*n,unsigned v){if(!strcmp(n,"floorCached"))c->busWrite8(c,sym(S,n),v);else c->busWrite32(c,sym(S,n),v);}
static void run(unsigned n){while(n--)c->runFrame(c);}
static void rendered(unsigned n){unsigned start=readv("renderFrames");for(unsigned t=0;t<6000&&readv("renderFrames")-start<n;t++)c->runFrame(c);assert(readv("renderFrames")-start>=n);}
static void key(unsigned k){c->setKeys(c,0);rendered(2);c->setKeys(c,k);rendered(2);c->setKeys(c,0);rendered(2);}
static unsigned mapHash(void){unsigned cells=readv("dungeonCells"),pieces=readv("dungeonPieces"),h=2166136261u;for(unsigned i=0;i<6400;i++)h=(h^c->busRead8(c,cells+i)^((unsigned)c->busRead16(c,pieces+2*i)<<8))*16777619u;return h;}
static void empty(void){unsigned p=sym(S,"enemies");for(int i=0;i<80;i++){c->busWrite16(c,p+i*40+24,0);c->busWrite8(c,p+i*40+38,0);}}
static void screenshot(unsigned floor,const char*dir){printf("screen%u mode%x frames%u hp%u pos%u,%u fb%x cache%u flip%u\n",floor,c->busRead16(c,0x4000000),readv("renderFrames"),readv("playerHealth"),readv("px"),readv("pz"),readv("fb"),readv("floorCached"),readv("flipPending"));char file[1024];snprintf(file,sizeof file,"%s/floor%02u.ppm",dir,floor);FILE*f=fopen(file,"wb");assert(f);fprintf(f,"P6\n240 160\n255\n");for(unsigned i=0;i<240*160;i++){unsigned p=pixels[i];fputc(p&255,f);fputc(p>>8&255,f);fputc(p>>16&255,f);}fclose(f);}
static void travel(int upward){
 unsigned old=readv("dungeonFloorNumber"),target=old+(upward?-1:1);empty();
 int x=upward?readv("dungeonSpawnX"):(int)readv("dungeonDownX")*256+128;
 int z=upward?readv("dungeonSpawnZ"):(int)readv("dungeonDownZ")*256+128;
 writev("px",x);writev("pz",z);writev("fx",x*256);writev("fz",z*256);writev("floorCached",0);writev("quickPage",0);writev("meleeLock",-1);writev("aNeedsRelease",0);writev("playerHealth",70);c->setKeys(c,0);run(30);
 unsigned guard=sym(S,"__iwram_end")+8;for(int j=0;j<64;j+=4)c->busWrite32(c,guard+j,0xcafe1234);
 unsigned render=readv("renderFrames");c->setKeys(c,1);
 unsigned vb;for(vb=0;vb<3000;vb++){c->runFrame(c);if(readv("dungeonFloorNumber")==target&&readv("builtDungeonFloor")==target&&readv("renderFrames")>=render+2)break;}
 c->setKeys(c,0);run(40);if(vb>=3000)fprintf(stderr,"target%u actual%u built%u frames%u prior%u px%u pz%u down%u,%u\n",target,readv("dungeonFloorNumber"),readv("builtDungeonFloor"),readv("renderFrames"),render,readv("px"),readv("pz"),readv("dungeonDownX"),readv("dungeonDownZ"));if(vb>=3000){unsigned p=readv("pickupNotice");char m[80]={0};for(unsigned k=0;k<79;k++){m[k]=c->busRead8(c,p+k);if(!m[k])break;}fprintf(stderr,"notice %s archivebank%u mask%x quests15 %u attack%u release%u prev%u hp%u page%u lock%d\n",m,readv("campaignArchiveBank"),readv("campaignArchiveMask"),c->busRead8(c,sym(S,"campaignQuests")+15),readv("attackActive"),readv("aNeedsRelease"),readv("prevKeys"),readv("playerHealth"),readv("quickPage"),(int)readv("meleeLock"));}assert(readv("dungeonFloorNumber")==target&&vb<3000);
 unsigned cx=readv("px")>>8,cz=readv("pz")>>8;assert(cx<80&&cz<80);assert(c->busRead8(c,readv("dungeonCells")+cz*80+cx));
 for(int j=0;j<64;j+=4)if(c->busRead32(c,guard+j)!=0xcafe1234){fprintf(stderr,"STACK GUARD floor%u offset%d value%x\n",target+1,j,c->busRead32(c,guard+j));break;}
 if(readv("campaignInflateFailures")){unsigned a=sym(S,"campaignInflateFault");fprintf(stderr,"INFLATE floor%u failures%u",target+1,readv("campaignInflateFailures"));for(int k=0;k<6;k++)fprintf(stderr," %x",c->busRead32(c,a+4*k));fprintf(stderr,"\n");}
 printf("PASS floor%u -> floor%u %u VBlanks\n",old+1,target+1,vb);fflush(stdout);
}
#ifndef TRAVEL_HELPERS_ONLY
int main(int argc,char**argv){assert(argc==4);S=argv[2];mLogSetDefaultLogger(&logger);c=GBACoreCreate();assert(c->init(c));mCoreConfigInit(&c->config,"travel16");c->setVideoBuffer(c,pixels,240);assert(c->loadROM(c,VFileOpen(argv[1],O_RDONLY)));c->reset(c);rendered(2);writev("quickPage",0);unsigned hashes[16];hashes[0]=mapHash();
 for(unsigned floor=2;floor<=16;floor++){travel(0);hashes[floor-1]=mapHash();empty();run(90);if(floor==5||floor==9||floor==13||floor==16)screenshot(floor,argv[3]);}
 for(int floor=15;floor>=1;floor--){travel(1);assert(hashes[floor-1]==mapHash());}
 puts("PASS all15 descending and15 ascending staircase transitions, deterministic revisit maps and legal arrival cells");c->deinit(c);
}

#endif
