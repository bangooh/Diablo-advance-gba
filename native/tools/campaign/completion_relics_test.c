/* Link with libmgba. Run TEST ROM SYMBOLS FRAME_DIR [legacy].
 * The fixture enables both quests, clears monsters and moves beside props.
 * All interactions, item pickup, map changes and commits use ROM code. */
#define TRAVEL_HELPERS_ONLY 1
#include "travel_test.c"
#include "../../campaign/port_items/src/adapter.h"
typedef uint8_t u8;
#include "../../campaign/quest_relic_assets.h"
enum { BLIND_BOOK=21, VALOR_BOOK=22, PEDESTAL=23 };
static unsigned quests,props,drops,pool,inv,legacy;
static unsigned state(unsigned q){return c->busRead8(c,quests+q);}
static unsigned stage(unsigned q){return c->busRead8(c,quests+16+q);}
static unsigned origin(void){return c->busRead16(c,sym(S,"campaignRelicOrigin"));}
static void pos(unsigned x,unsigned z){
 writev("px",x);writev("pz",z);writev("fx",x*256);writev("fz",z*256);
 writev("floorCached",0);writev("quickPage",0);writev("attackActive",0);
 writev("aNeedsRelease",0);writev("meleeLock",-1);writev("playerHealth",70);
}
static unsigned cell(unsigned a){return (c->busRead16(c,a)>>8)+(c->busRead16(c,a+2)>>8)*80;}
static unsigned prop(unsigned id){
 for(unsigned i=0;i<readv("worldPropCount");i++)if(c->busRead8(c,props+i*8+4)==id)return props+i*8;
 fprintf(stderr,"missing prop %u floor%u count%u\n",id,readv("dungeonFloorNumber")+1,readv("worldPropCount"));exit(1);
}
static unsigned count(unsigned kind){
 unsigned n=0;for(unsigned i=0;i<ITEM_SLOTS;i++)n+=c->busRead8(c,inv+i*sizeof(Item)+4)==kind;return n;
}
static unsigned ground(unsigned kind,unsigned at){
 for(unsigned i=1;i<16;i++){
  unsigned a=drops+i*8,id=c->busRead8(c,a+6);
  if(id<8||id>=72||(!legacy&&at&&cell(a)!=at))continue;
  if(c->busRead8(c,pool+(id-8)*sizeof(Item)+4)==kind)return a;
 }
 return 0;
}
static void flood(unsigned char *reach){
 unsigned queue[6400],first=0,last=0,grid=readv("dungeonCells");int delta[]={-1,1,-80,80};
 unsigned start=(readv("dungeonSpawnX")>>8)+(readv("dungeonSpawnZ")>>8)*80;
 memset(reach,0,6400);reach[start]=1;queue[last++]=start;
 while(first<last){
  unsigned from=queue[first++];
  for(unsigned j=0;j<4;j++){
   unsigned n=from+delta[j];if(n>=6400||reach[n]||!c->busRead8(c,grid+n))continue;
   if((from%80==0&&j==0)||(from%80==79&&j==1))continue;
   reach[n]=1;queue[last++]=n;
  }
 }
}
static void byProp(unsigned id){
 unsigned target=cell(prop(id));unsigned char reach[6400];flood(reach);
 int step[]={-1,1,-80,80};
 for(unsigned j=0;j<4;j++){
  unsigned n=target+step[j];
  if(n>=6400||!reach[n]||c->busRead8(c,readv("dungeonCells")+n)!=1)continue;
  int near=0;for(int i=1;i<16;i++)if(c->busRead8(c,drops+8*i+6)){
   int dx=(int)(n%80)-(int)(cell(drops+8*i)%80),dz=(int)(n/80)-(int)(cell(drops+8*i)/80);
   if(dx*dx+dz*dz<2)near=1;
  }
  if(near)continue;
  empty();pos(n%80*256+128,n/80*256+128);return;
 }
 fprintf(stderr,"no reachable adjacent cell for %u at %u\n",id,target);exit(1);
}
static void use(unsigned id){byProp(id);key(1);}
static void viewProp(unsigned id,unsigned frame,const char*dir){
 byProp(id);
 unsigned target=cell(prop(id)),x=readv("px")>>8,z=readv("pz")>>8;
 unsigned angle=x<target%80?32:x>target%80?224:z<target/80?224:96;
 writev("yaw",angle);writev("floorCached",0);run(150);rendered(3);screenshot(frame,dir);
}
static void saveReload(unsigned q){
 unsigned old=state(q),st=stage(q),h=mapHash(),n=readv("dungeonDropCount"),bank=readv("campaignArchiveBank");
 writev("quickPage",5);writev("menuCursor",0);key(1);run(90);
 assert(readv("campaignArchiveBank")!=bank);
 c->busWrite8(c,quests+q,0);writev("quickPage",8);writev("confirmAction",3);key(1);run(50);
 assert(state(q)==old&&stage(q)==st&&mapHash()==h&&readv("dungeonDropCount")==n);
 assert(c->busRead8(c,sym(S,"questWorldVersion"))==(legacy?0:3));
}
static void fillDrops(int first){
 for(int i=first;i<16;i++){unsigned a=drops+i*8;c->busWrite32(c,a,0);c->busWrite16(c,a+4,2);c->busWrite8(c,a+6,1);}
 writev("dungeonDropCount",16-first);
}
static void clearDrops(void){for(int i=1;i<16;i++)c->busWrite8(c,drops+8*i+6,0);writev("dungeonDropCount",0);}
static void pickup(unsigned kind,unsigned at,unsigned q){
 unsigned a=ground(kind,at);assert(a);unsigned char reach[6400];flood(reach);assert(reach[cell(a)]);
 pos(c->busRead16(c,a),c->busRead16(c,a+2));empty();
 if(q){
  unsigned item=pool+(c->busRead8(c,a+6)-8)*sizeof(Item);
  assert(c->busRead16(c,item+10)==(q==8?0x4004:0x4008));
  Inventory before,full;
  for(unsigned i=0;i<sizeof before;i++)((unsigned char*)&before)[i]=c->busRead8(c,inv+i);
  for(unsigned i=0;i<ITEM_SLOTS;i++)full.items[i]=(Item){.kind=i<40?ITEM_HEAL:ITEM_EMPTY,.pos=i,.seed=50+i};
  for(unsigned i=0;i<sizeof full;i++)c->busWrite8(c,inv+i,((unsigned char*)&full)[i]);
  key(1);assert(state(q)==2&&ground(kind,at)==a&&!count(kind));
  for(unsigned i=0;i<sizeof before;i++)c->busWrite8(c,inv+i,((unsigned char*)&before)[i]);
 }
 key(1);assert(!c->busRead8(c,a+6)&&count(kind)==1);
 if(q)assert(state(q)==3);
}
static void guards(unsigned floor){
 if(legacy)return;
 const u8 (*guard)[2]=floor==5?relic_valor_guards:relic_blind_guards;
 unsigned n=floor==5?12:18,type=floor==5?64:37,base=origin(),es=sym(S,"enemies");
 for(unsigned i=0;i<n;i++){
  unsigned a=es+i*40,at=base+guard[i][1]*80+guard[i][0];
  assert(c->busRead16(c,a+24)&&c->busRead8(c,a+28)==type);
  assert((c->busRead32(c,a)>>8)==at%80&&(c->busRead32(c,a+4)>>8)==at/80);
 }
 printf("PASS floor%u authored guards %u, correct species and cells\n",floor,n);
}
static void valor(const char*dir){
 guards(5);
 unsigned o=origin(),book=prop(VALOR_BOOK),base=prop(PEDESTAL);assert(state(9)==1&&!stage(9));
 if(!legacy)assert(o&&cell(book)==o+24*80+9&&cell(base)==o+16*80+9);
 use(PEDESTAL);assert(!stage(9));
 fillDrops(3);use(VALOR_BOOK);assert(!stage(9)&&readv("dungeonDropCount")==13&&!ground(ITEM_BLOOD_STONE,0));clearDrops();
 viewProp(VALOR_BOOK,51,dir);key(1);
 assert(stage(9)==1&&state(9)==2&&readv("dungeonDropCount")==3);
 puts("PASS Valor book, premature pedestal and partial-drop rollback");
 unsigned offsets[]={17*80+9,10*80+3,10*80+15};
 for(unsigned i=0;i<3;i++){
  if(!legacy){
   unsigned char reach[6400];flood(reach);
   for(unsigned j=i;j<3;j++)assert(ground(ITEM_BLOOD_STONE,o+offsets[j])&&reach[o+offsets[j]]==(i==j));
   assert(!reach[o+3*80+9]);
  }
  pickup(ITEM_BLOOD_STONE,o+offsets[i],0);
  if(i==2){fillDrops(1);use(PEDESTAL);assert(stage(9)==3&&count(ITEM_BLOOD_STONE)==1);clearDrops();}
  unsigned old=mapHash();if(i==0)viewProp(PEDESTAL,52,dir);use(PEDESTAL);
  assert(stage(9)==i+2&&!count(ITEM_BLOOD_STONE)&&state(9)==2);
  assert((mapHash()==old)==legacy);
  if(i==2)viewProp(PEDESTAL,53,dir);
  if(i==0||i==2)saveReload(9);
 }
 puts(legacy?"PASS legacy Valor three deposits, terrain unchanged, full floor preserves final stone":"PASS Valor three deposits, three gates, full floor preserves final stone, Flash restores stage");
 assert(readv("dungeonDropCount")==1);pickup(ITEM_ARKAINES_VALOR,o+3*80+9,9);
 saveReload(9);assert(!readv("dungeonDropCount")&&count(ITEM_ARKAINES_VALOR)==1);
 puts("PASS Arkaine's Valor completion delayed until inventory insertion and retained after reload");
}
static void blind(const char*dir){
 guards(7);
 unsigned o=origin(),before=mapHash();assert(state(8)==1&&!stage(8));
 if(!legacy){unsigned char reach[6400];flood(reach);assert(o&&!reach[o+5*80+5]);}
 fillDrops(1);use(BLIND_BOOK);assert(!stage(8)&&mapHash()==before);clearDrops();
 viewProp(BLIND_BOOK,71,dir);key(1);
 assert(state(8)==2&&stage(8)==1&&readv("dungeonDropCount")==1);
 assert((mapHash()==before)==legacy);saveReload(8);
 pickup(ITEM_OPTIC_AMULET_0,o+5*80+5,8);saveReload(8);
 assert(count(ITEM_OPTIC_AMULET_0)==1&&!readv("dungeonDropCount"));
 puts(legacy?"PASS legacy Blind terrain unchanged, Optic Amulet completion on pickup only":"PASS Blind full floor blocked, book opens room, Optic Amulet completion on pickup only");
}
int main(int argc,char**argv){
 assert(argc==4||argc==5);S=argv[2];legacy=argc==5;setbuf(stdout,NULL);
 mLogSetDefaultLogger(&logger);c=GBACoreCreate();assert(c->init(c));mCoreConfigInit(&c->config,"relics");c->setVideoBuffer(c,pixels,240);
 assert(c->loadROM(c,VFileOpen(argv[1],O_RDONLY)));c->reset(c);rendered(2);key(8);for(unsigned i=0;i<4;i++)key(1);
 quests=sym(S,"campaignQuests");props=sym(S,"worldProps");drops=sym(S,"dungeonDrops");pool=sym(S,"townDropItems");inv=sym(S,"townInventory");
 if(legacy)c->busWrite8(c,sym(S,"questWorldVersion"),0);
 c->busWrite8(c,quests+7,0);c->busWrite8(c,quests+8,1);c->busWrite8(c,quests+9,1);c->busWrite8(c,quests,0);
 writev("campaignSeed",0x2968255f);writev("dungeonSeed",0x2968255f);
 pos(readv("dungeonDownX")*256+128,readv("dungeonDownZ")*256+128);key(1);assert(!readv("inTown"));
 for(unsigned i=0;i<4;i++)travel(0);
 valor(argv[3]);travel(0);travel(0);blind(argv[3]);travel(1);travel(1);
 assert(state(9)==3&&state(8)==3&&count(ITEM_ARKAINES_VALOR)==1&&count(ITEM_OPTIC_AMULET_0)==1);
 assert(!ground(ITEM_ARKAINES_VALOR,0)&&!ground(ITEM_BLOOD_STONE,0)&&!readv("campaignInflateFailures"));
 puts("PASS both relics retained across floor travel without duplicated drops");
 c->deinit(c);
}
