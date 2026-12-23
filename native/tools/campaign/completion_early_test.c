/* Run on an isolated mGBA instance. Travel and interactions use A. The
 * fixture moves the hero between contacts, isolates actors, lowers combat HP
 * and temporarily fills drop slots. It never writes a quest flag or item. */
#define TRAVEL_HELPERS_ONLY 1
#include "travel_test.c"
#include "../../campaign/port_items/src/adapter.h"
#include "../../campaign/port_items/generated/town_dialogue.h"
typedef uint8_t u8;
typedef uint16_t u16;
#include "../../campaign/monster_roster.h"
#include "../../campaign/quest_early_assets.h"

static const char *screens;
static unsigned quests,props,heroBag,drops,pool,actors,boss;
static unsigned state(unsigned q){return c->busRead8(c,quests+q);}
static unsigned stage(unsigned q){return c->busRead8(c,quests+16+q);}
static int floorNo(void){return readv("inTown")?0:(int)readv("dungeonFloorNumber")+1;}
static void pose(int x,int z){
 writev("px",x);writev("pz",z);writev("fx",x*256);writev("fz",z*256);
 writev("floorCached",0);writev("quickPage",0);writev("aNeedsRelease",0);
 writev("attackActive",0);writev("meleeLock",-1);writev("playerHealth",70);
}
static void approach(int x,int z){
 static const int dx[]={-1,1,0,0},dz[]={0,0,-1,1},yaw[]={64,192,0,128};
 unsigned cells=readv("dungeonCells");
 for(unsigned d=0;d<4;d++)if(c->busRead8(c,cells+((z>>8)+dz[d])*80+(x>>8)+dx[d])==1){
  pose(x+205*dx[d],z+205*dz[d]);writev("yaw",yaw[d]);writev("heading",yaw[d]);return;
 }
 assert(!"no adjacent ground");
}
static void contact(int npc){
 unsigned p=sym(S,"townNpcs")+npc*8;
 pose(c->busRead16(c,p)*256+348,c->busRead16(c,p+2)*256+128);key(1);
}
static void isolate(void){
 for(unsigned i=0;i<79;i++){
  unsigned a=actors+40*i;
  c->busWrite16(c,a+24,0);c->busWrite8(c,a+38,0);
  c->busWrite32(c,a,0);c->busWrite32(c,a+4,0);
 }
}
static void photo(unsigned id,unsigned yaw){
 writev("yaw",yaw);writev("floorCached",0);rendered(3);
 if(screens)screenshot(id,screens);
}
static void notice(const char*expected){
 unsigned p=readv("pickupNotice");assert(p);
 for(unsigned j=0;j<=strlen(expected);j++)assert(c->busRead8(c,p+j)==expected[j]);
}
static void go(int dest){
 while(floorNo()!=dest){
  int from=floorNo(),up=from>dest;
  if(from)isolate();
  pose(up?readv("dungeonSpawnX"):readv("dungeonDownX")*256+128,
       up?readv("dungeonSpawnZ"):readv("dungeonDownZ")*256+128);
  key(1);assert(floorNo()==from+(up?-1:1));assert(!readv("campaignInflateFailures"));
 }
}
static void saveGame(void){
 writev("quickPage",5);writev("menuCursor",0);key(1);run(550);
 char text[32];unsigned p=readv("systemNotice");
 for(unsigned j=0;j<sizeof text;j++)text[j]=c->busRead8(c,p+j);
 assert(!strncmp(text,"Game saved",sizeof text));writev("quickPage",0);
}
static void loadGame(void){
 writev("quickPage",8);writev("confirmAction",3);key(1);run(100);
 assert(!readv("quickPage")&&!readv("campaignInflateFailures"));
}
static unsigned bagCount(unsigned kind){
 unsigned n=0;
 for(unsigned i=0;i<ITEM_SLOTS;i++)n+=c->busRead8(c,heroBag+i*16+4)==kind;
 return n;
}
static unsigned ground(unsigned kind,unsigned enchant){
 unsigned found=0;
 for(unsigned i=1;i<16;i++){
  unsigned p=drops+i*8,k=c->busRead8(c,p+6);
  if(k<8)continue;
  unsigned item=pool+(k-8)*16;
  if(c->busRead8(c,item+4)==kind){assert(!found&&c->busRead16(c,item+10)==enchant);found=p;}
 }
 return found;
}
static void take(unsigned kind,unsigned enchant){
 unsigned p=ground(kind,enchant);assert(p&&!bagCount(kind));
 pose(c->busRead16(c,p),c->busRead16(c,p+2));key(1);
 assert(bagCount(kind)==1&&!ground(kind,enchant));
}
static void fillGround(int full){
 for(unsigned i=1;i<16;i++){
  unsigned p=drops+8*i;
  assert(c->busRead8(c,p+6)==(full?0:1));
  c->busWrite16(c,p,32);c->busWrite16(c,p+2,32);c->busWrite16(c,p+4,3);
  c->busWrite8(c,p+6,full?1:0);
 }
 writev("dungeonDropCount",full?15:0);
}
static int reachable(unsigned cell){
 unsigned cells=readv("dungeonCells"),start=(readv("dungeonSpawnZ")>>8)*80+(readv("dungeonSpawnX")>>8);
 unsigned queue[6400]={start},head=0,tail=1;u8 seen[6400]={0};seen[start]=1;
 static const int step[]={1,-1,80,-80};
 while(head<tail){
  int n=queue[head++];if(n==(int)cell)return 1;
  for(int j=0;j<4;j++){
   unsigned v=n+step[j];
   if(v>=6400||seen[v]||(j<2&&v/80!=(unsigned)n/80)||!c->busRead8(c,cells+v))continue;
   seen[v]=1;queue[tail++]=v;
  }
 }
 return 0;
}
static void fight(void){
 assert(c->busRead16(c,boss+24)>0);c->busWrite16(c,boss+24,1);c->busWrite8(c,boss+33,240);
 approach(c->busRead32(c,boss),c->busRead32(c,boss+4));c->setKeys(c,0);rendered(2);
 c->setKeys(c,1);for(int t=0;t<2500&&c->busRead16(c,boss+24);t++){writev("playerHealth",70);run(1);}
 c->setKeys(c,0);rendered(3);assert(!c->busRead16(c,boss+24));
}
static void butcher(void){
 contact(2);assert(state(6)==2&&readv("townSpeechId")==TOWN_TEXT_BUTCH9&&readv("townMenuMode")==4);
 if(screens)screenshot(106,screens);
 key(1);assert(!readv("quickPage"));contact(2);key(2);assert(!readv("quickPage"));
 go(2);isolate();
 unsigned origin=c->busRead16(c,sym(S,"campaignButcherOrigin"));
 assert(origin&&reachable(origin+4*80+4));assert(c->busRead8(c,boss+28)==CAMPAIGN_MONSTER_THE_BUTCHER);
 unsigned door=origin+7*80+10;assert(c->busRead8(c,readv("dungeonCells")+door)==2);
 pose((door%80+1)*256+128,(door/80)*256+128);writev("yaw",192);writev("heading",192);key(1);
 assert(c->busRead8(c,sym(S,"openDoors")+(door>>3))&(1u<<(door&7)));
 /* Walk west through the opened door and into sight of the boss. */
 c->setKeys(c,64);
 for(unsigned t=0;t<350&&readv("px")>=door%80*256-512;t++)run(1);
 c->setKeys(c,0);rendered(2);
 assert(readv("px")<door%80*256&&stage(6)==1);
 notice("AHH, FRESH MEAT!");photo(107,126);
 fillGround(1);fight();assert(state(6)==3&&stage(6)==129&&!ground(ITEM_CLEAVER,0x4001));
 saveGame();loadGame();assert(stage(6)==129&&readv("dungeonDropCount")==15);
 fillGround(0);run(140);assert(stage(6)==2&&ground(ITEM_CLEAVER,0x4001));
 saveGame();loadGame();take(ITEM_CLEAVER,0x4001);run(120);
 assert(!ground(ITEM_CLEAVER,0x4001));go(0);contact(2);assert(!readv("quickPage"));
 puts("PASS wounded townsman, opened and crossed RND6 door, boss kill, deferred unique Cleaver, Flash retry and one-time pickup");
}
static void signQuest(void){
 contact(1);assert(stage(7)==0);go(3);go(0);contact(1);
 assert(state(7)==2&&stage(7)==1&&readv("townSpeechId")==town_dialogue_notice[11]);
 go(4);
 unsigned origin=c->busRead16(c,sym(S,"campaignBannerOrigin"));
 unsigned chest=0;
 for(;chest<readv("worldPropCount");chest++)if(c->busRead8(c,props+chest*8+4)==20)break;
 assert(chest<readv("worldPropCount")&&origin&&reachable(origin+12*80+8));
 assert(c->busRead8(c,boss+28)==CAMPAIGN_MONSTER_SNOTSPILL);
 for(unsigned j=0;j<sizeof banner_guards/3;j++)assert(c->busRead8(c,actors+j*40+28)==banner_guards[j][2]);
 isolate();
 unsigned down=readv("dungeonDownZ")*80+readv("dungeonDownX");assert(!reachable(down));
 unsigned p=props+chest*8;
 approach(c->busRead16(c,p),c->busRead16(c,p+2));key(1);
 assert(!(readv("spentProps")&(1u<<chest))&&stage(7)==1&&!ground(ITEM_TAVERN_SIGN,0));
 notice("CHEST LOCKED");
 unsigned closed=mapHash(),hp=c->busRead16(c,boss+24);
 approach(c->busRead32(c,boss),c->busRead32(c,boss+4));key(1);
 notice("BRING ME THE TAVERN SIGN");photo(108,112);
 unsigned partial=mapHash();assert(state(7)==2&&stage(7)==2&&partial!=closed&&reachable(origin+3*80+10));
 assert(c->busRead16(c,boss+24)==hp&&!reachable(down));

 approach(c->busRead16(c,p),c->busRead16(c,p+2));fillGround(1);key(1);
 assert(!(readv("spentProps")&(1u<<chest))&&!ground(ITEM_TAVERN_SIGN,0));
 fillGround(0);key(1);assert(readv("spentProps")&(1u<<chest));
 photo(109,16);
 take(ITEM_TAVERN_SIGN,0);
 saveGame();
 approach(c->busRead32(c,boss),c->busRead32(c,boss+4));key(1);
 unsigned opened=mapHash();assert(reachable(down));
 assert(state(7)==3&&stage(7)==4&&opened!=partial&&!bagCount(ITEM_TAVERN_SIGN));
 fight();assert(!ground(ITEM_HARLEQUIN_CREST,0x4006)&&!bagCount(ITEM_HARLEQUIN_CREST));
 puts("PASS Banner2 guards, chest lock, gated stairs, request, blocked chest retry, Snotspill branch opens room and turns hostile");
 /* Rewind the decision via the game's Flash loader before trying Ogden. */
 loadGame();assert(state(7)==2&&stage(7)==2&&mapHash()==partial&&bagCount(ITEM_TAVERN_SIGN)==1);
 go(0);fillGround(1);contact(1);assert(state(7)==2&&stage(7)==2&&bagCount(ITEM_TAVERN_SIGN)==1);
 fillGround(0);contact(1);
 assert(state(7)==3&&stage(7)==3&&readv("townSpeechId")==town_dialogue_notice[12]&&!bagCount(ITEM_TAVERN_SIGN));
 if(screens)screenshot(110,screens);
 saveGame();loadGame();take(ITEM_HARLEQUIN_CREST,0x4006);contact(1);
 assert(!ground(ITEM_HARLEQUIN_CREST,0x4006)&&bagCount(ITEM_HARLEQUIN_CREST)==1);
 go(4);assert(mapHash()==opened&&reachable(down)&&(readv("spentProps")&(1u<<chest)));
 assert(c->busRead8(c,boss+28)==CAMPAIGN_MONSTER_SNOTSPILL);fight();
 puts("PASS Ogden branch retains sign on full ground, unique Crest survives Flash and Snotspill turns hostile");
}
int main(int argc,char**argv){
 setbuf(stdout,NULL);assert(argc==3||argc==4);S=argv[2];if(argc==4)screens=argv[3];mLogSetDefaultLogger(&logger);
 c=GBACoreCreate();assert(c->init(c));mCoreConfigInit(&c->config,"completion-early");
 c->setVideoBuffer(c,pixels,240);assert(c->loadROM(c,VFileOpen(argv[1],O_RDONLY)));
 c->reset(c);rendered(2);key(8);for(unsigned i=0;i<4;i++)key(1);assert(readv("inTown"));
 quests=sym(S,"campaignQuests");props=sym(S,"worldProps");heroBag=sym(S,"townInventory");
 drops=sym(S,"dungeonDrops");pool=sym(S,"townDropItems");actors=sym(S,"enemies");boss=actors+79*40;
 /* Select the campaign group that contains both quests by generating worlds. */
 for(unsigned i=0;i<40&&(!state(6)||!state(7));i++){
  writev("quickPage",8);writev("confirmAction",2);key(1);
 }
 assert(state(6)==1&&state(7)==1);
 printf("Early quest seed %08x\n",readv("campaignSeed"));
 butcher();signQuest();assert(!readv("campaignInflateFailures"));c->deinit(c);
}
