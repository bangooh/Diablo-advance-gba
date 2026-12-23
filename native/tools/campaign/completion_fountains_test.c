/* Link against mGBA and campaign/port_items/{core,shop}.c.
 * Test the two appended slots on generated floors. No prop/quest flags or
 * item types are injected. Disable the sign and warlord locks for this run.
 * Controls: ROM, symbols, screenshot directory, optional campaign seed. */
#define TRAVEL_HELPERS_ONLY 1
#include "travel_test.c"
#include "../../campaign/port_items/src/adapter.h"
#include <stddef.h>
enum { BLOOD=28,PURIFYING,MURKY,TEARS,BOOKSTAND,ARMOR,WEAPON };
static unsigned props,heroes,drops,pool;
static const char*shots;
static unsigned b(unsigned a){return c->busRead8(c,a);}
static unsigned h(unsigned a){return c->busRead16(c,a);}
static void position(int x,int z){
 writev("px",x);writev("pz",z);writev("fx",x*256);writev("fz",z*256);
 writev("yaw",0);writev("heading",0);writev("floorCached",0);writev("quickPage",0);
 writev("aNeedsRelease",0);writev("meleeLock",-1);writev("playerHealth",70);
}
static unsigned signature(void){
 unsigned hash=1;
 for(int i=0;i<readv("worldPropCount");i++)for(int j=0;j<5;j++)hash=(hash^b(props+8*i+j))*16777619u;
 return hash;
}
static unsigned seen,occupied[15],hashes[15];
static void inspect(unsigned f){
 int count=readv("worldPropCount");assert(count<=32);empty();
 printf("floor %d count %d\n",f+1,count);
 for(int i=0;i<count;i++){
  unsigned p=props+i*8,x=h(p),z=h(p+2),k=b(p+4),bit=1u<<i;
  if(k<BLOOD)continue;
  assert(k<=WEAPON&&!(readv("spentProps")&bit));
  assert(abs((int)(x>>8)-(int)readv("dungeonDownX"))>5||abs((int)(z>>8)-(int)readv("dungeonDownZ"))>5);
  for(int j=0;j<count;j++)if(j!=i){
   int dx=x-h(props+j*8),dz=z-h(props+j*8+2);assert(dx*dx+dz*dz>=768*768);
  }
  for(int m=-1;m<=1;m++)for(int n=-1;n<=1;n++)
   assert(b(readv("dungeonCells")+((z>>8)+m)*80+(x>>8)+n)==1);
  for(int j=0;j<16;j++)if(b(drops+8*j+6))assert(h(drops+8*j)!=x||h(drops+8*j+2)!=z);
  printf("prop %u at %u,%u id%u\n",k,x>>8,z>>8,i);
  position(x-160,z-195);rendered(3);
  int first=!(seen&(1u<<(k-BLOOD)));
  if(first&&k<=TEARS){
   position(x,z-278);writev("dpadRotation",0);c->setKeys(c,64);rendered(10);c->setKeys(c,0);rendered(2);
   int distance=z-readv("pz"),radius=(k==PURIFYING||k==MURKY)?204:152;
   printf("collision kind%u distance%d radius%d\n",k,distance,radius);
   assert(readv("px")==x&&distance>=radius&&distance<255);
   position(x-256,z-221);c->setKeys(c,64);
   for(int n=0;n<45&&readv("pz")<=z;n++)rendered(1);
   c->setKeys(c,0);rendered(2);
   assert(readv("px")==x-256&&readv("pz")>z);
   position(x-160,z-195);rendered(3);
  }
  if(first)screenshot(k,shots);
  if(first&&getenv("FURNITURE_VIEWS")){
   for(unsigned view=0;view<8;view++){
    writev("yaw",32*view);writev("floorCached",0);rendered(3);screenshot(k*10+view,shots);
   }
   position(x,z+((k==PURIFYING||k==MURKY)?207:k<=TEARS?155:100));rendered(3);
   screenshot(600+k,shots);
   if(!getenv("NO_HIDE")){
    unsigned cell=(z>>8)*80+(x>>8);
    printf("hide kind%u mask%u\n",k,b(sym(S,"cameraHiddenCells")+(cell>>3))>>(cell&7)&1);
   }
   position(x-160,z-195);rendered(3);
  }
  if(k==BLOOD){
   unsigned hp=h(sym(S,"townEffects")+offsetof(ItemEffects,max_hp));
   writev("playerHealth",hp-2);key(1);assert(readv("playerHealth")==hp-1);
   key(1);assert(readv("playerHealth")==hp&&!(readv("spentProps")&bit));
   key(1);assert(readv("playerHealth")==hp);
  }else if(k==PURIFYING){
   writev("magicMana",77);key(1);assert(readv("magicMana")==141);
   key(1);assert(readv("magicMana")==205&&!(readv("spentProps")&bit));
   unsigned mp=64*h(sym(S,"townEffects")+offsetof(ItemEffects,max_mana));writev("magicMana",mp-20);key(1);assert(readv("magicMana")==mp);
  }else if(k==MURKY){
   key(1);unsigned t=1584;for(int j=0;j<2*(1+f/4);j++)t+=t>>3;
   assert(readv("magicInfra")<=t&&readv("magicInfra")>t-50);
  }else if(k==TEARS){
   int old[4],total=0,diff=0;
   for(int j=0;j<4;j++)old[j]=b(heroes+8+j);
   key(1);
   for(int j=0;j<4;j++){int v=b(heroes+8+j)-old[j];total+=v;diff+=abs(v);}
   assert(total==0&&diff==2);
  }else{
   unsigned saved=readv("dungeonDropCount");
   if(!saved){
    for(int j=1;j<15;j++){c->busWrite16(c,drops+8*j,32);c->busWrite16(c,drops+8*j+2,32);c->busWrite8(c,drops+8*j+6,1);}
    writev("dungeonDropCount",14);key(1);assert(!(readv("spentProps")&bit)&&readv("dungeonDropCount")==14);
    for(int j=1;j<15;j++)c->busWrite8(c,drops+8*j+6,0);
    writev("dungeonDropCount",0);
   }
   unsigned slot=1;while(slot<16&&b(drops+8*slot+6))slot++;assert(slot<16);
   key(1);assert(readv("dungeonDropCount")==saved+1);
   unsigned id=b(drops+slot*8+6);assert(id>=8);
   Item it;for(int j=0;j<sizeof it;j++)((unsigned char*)&it)[j]=b(pool+(id-8)*sizeof it+j);
   assert(item_valid(&it));const BaseItemDef*base=item_base(it.kind);
   if(k==BOOKSTAND)assert(item_is_spell(&it)||it.kind==ITEM_SCROLL_IDENTIFY);
   if(k==ARMOR)assert(base->type==(f<5?6:f<9?8:9));
   if(k==WEAPON)assert(base->type>=1&&base->type<=4);
   printf("reward kind %u type %d spell %u\n",it.kind,base->type,item_spell(&it));
  }
  if(k>=MURKY)assert(readv("spentProps")&bit);
  if(first)screenshot(k+10,shots);
  seen|=1u<<(k-BLOOD);
 }
 hashes[f]=signature();occupied[f]=readv("spentProps");
}
int main(int argc,char**argv){
 assert(argc==4||argc==5);S=argv[2];shots=argv[3];setbuf(stdout,NULL);
 mLogSetDefaultLogger(&logger);c=GBACoreCreate();assert(c->init(c));mCoreConfigInit(&c->config,"completion-fountains");
 c->setVideoBuffer(c,pixels,240);assert(c->loadROM(c,VFileOpen(argv[1],O_RDONLY)));c->reset(c);rendered(2);
 key(8);for(int i=0;i<4;i++)key(1);assert(readv("inTown"));
 unsigned seed=argc==5?strtoul(argv[4],NULL,0):0x2968255fu;
 int legacy=getenv("OLD_FLAGS")?atoi(getenv("OLD_FLAGS")):-1;
 if(legacy>=0)c->busWrite8(c,sym(S,"questWorldVersion"),legacy);
 else assert(b(sym(S,"questWorldVersion"))==3);
 writev("dungeonSeed",seed);writev("campaignSeed",seed);unsigned q=sym(S,"campaignQuests");
 /* Different ROM layouts can alter the new-game timing seed. Match the
  * quest group as well as the terrain seed when comparing older worlds. */
 if(legacy>=0){
  const char*states="0111110111000111";
  for(unsigned j=0;j<16;j++){c->busWrite8(c,q+j,states[j]-'0');c->busWrite8(c,q+16+j,!j?2:0);}
 }
 c->busWrite8(c,q+7,0);c->busWrite8(c,q+11,0);
 props=sym(S,"worldProps");heroes=sym(S,"campaignHeroes");drops=sym(S,"dungeonDrops");pool=sym(S,"townDropItems");
 position(readv("dungeonDownX")*256+128,readv("dungeonDownZ")*256+128);key(1);
 assert(!readv("inTown")&&readv("dungeonFloorNumber")==0);if(legacy>=0){
  for(unsigned f=0;f<15;f++){
   if(f)travel(0);
   printf("legacy%d floor%u propHash=%08x mapHash=%08x count%u\n",legacy,f+1,signature(),mapHash(),readv("worldPropCount"));
   for(int j=0;j<readv("worldPropCount");j++)assert(b(props+8*j+4)<BLOOD);
  }
  c->deinit(c);return 0;
 }
 inspect(0);
 writev("quickPage",5);writev("menuCursor",0);key(1);run(600);
 writev("spentProps",0);writev("quickPage",8);writev("confirmAction",3);key(1);run(120);
 assert(signature()==hashes[0]&&occupied[0]==readv("spentProps"));puts("PASS F1 object state after Flash reload");
 for(unsigned f=1;f<15;f++){travel(0);inspect(f);}
 printf("PASS A-use and placement, kinds mask %x\n",seen);
 for(int f=13;f>=0;f--){
  travel(1);assert(signature()==hashes[f]);assert(readv("spentProps")==occupied[f]);
 }
 assert(!readv("campaignInflateFailures"));puts("PASS all revisited object IDs, positions and spent bits");c->deinit(c);
}
