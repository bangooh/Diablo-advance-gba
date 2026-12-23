/* Drive the real quest UI with synthetic rosters (all 16 quests cannot
 * coexist in a normal seed). Check visible glyphs, not only cursor state. */
#define TRAVEL_HELPERS_ONLY 1
#include "travel_test.c"
#include <stddef.h>
#include "../../campaign/port_items/src/items.h"
typedef uint8_t u8;typedef uint16_t u16;
#define ROM_CODE
#include "../../campaign/quests.h"

static unsigned book,font;
static char titles[16][48];
static const unsigned stages[16]={1,2,1,2,1,0,0,1,1,1,1,1,1,1,1,2};
static const char *const floors[16]={
 "Floor 5","Floor 9","Floor 4","Floor 8","Floor 15","Floor 16","Floor 2","Floor 4",
 "Floor 7","Floor 5","Floor 10","Floor 13","Floor 3","Floor 2","Floor 6","Floor 15"
};
static void checkText(int y,const char *s){
 unsigned char mask[7][194]={{0}};
 int width=0;
 for(const char *p=s;*p;p++){
  unsigned glyph=font+((unsigned)*p-32)*8;
  int bits=0,left=0,right=7;
  for(int j=0;j<7;j++)bits|=c->busRead8(c,glyph+j);
  if(!bits){width+=4;continue;}
  while(!(bits&(128>>left)))left++;
  while(!(bits&(128>>(right-1))))right--;
  assert(width+right-left<=194);
  for(int j=0;j<7;j++)for(int i=left;i<right;i++)
   mask[j][width+i-left]=!!(c->busRead8(c,glyph+j)&(128>>i));
  width+=right-left+1;
 }
 width--;
 for(int j=0;j<7;j++)for(int i=0;i<width;i++){
  int x=120-width/2+i;
  if(!!(pixels[(y+j)*240+x]&0xffffff)!=mask[j][i]){
   fprintf(stderr,"Expected '%s' at y%d, mismatch (%d,%d), cursor %u\n",s,y,x,y+j,readv("questCursor"));
   abort();
  }
 }
}
static void roster(unsigned n){
 for(unsigned i=0;i<16;i++){
  c->busWrite8(c,book+i,i<n?2:1);
  c->busWrite8(c,book+16+i,i<n?stages[i]:0);
 }
}
static void expect(unsigned cursor,unsigned details){
 assert(readv("quickPage")==3&&readv("questCursor")==cursor&&readv("questDetails")==details);
}
static void detail(unsigned q,unsigned state,unsigned stage,const char *where,const char *action,int y){
 c->busWrite8(c,book+q,state);c->busWrite8(c,book+16+q,stage);
 key(1);expect(q,1);checkText(20,titles[q]);checkText(36,state==3?"Complete":"Active");
 checkText(56,where);checkText(y,action);key(2);expect(q,0);
}
int main(int argc,char **argv){
 assert(argc==4);S=argv[2];mLogSetDefaultLogger(&logger);c=GBACoreCreate();
 assert(c->init(c));mCoreConfigInit(&c->config,"completion-log");c->setVideoBuffer(c,pixels,240);
 assert(c->loadROM(c,VFileOpen(argv[1],O_RDONLY)));c->reset(c);rendered(2);
 key(8);for(int i=0;i<4;i++)key(1);assert(readv("inTown"));
 book=sym(S,"campaignQuests");font=sym(S,"uiFont");
 unsigned names=sym(S,"town_dialogue_quest_names");
 for(unsigned i=0;i<16;i++){
  unsigned p=c->busRead32(c,names+i*4);
  for(unsigned j=0;j<sizeof titles[i]-1;j++)if(!(titles[i][j]=c->busRead8(c,p+j)))break;
 }
 key(8);roster(0);key(512);expect(0,0);checkText(65,"No active quests");
 key(64);key(128);expect(0,0);key(1);assert(readv("quickPage")==1);
 for(unsigned n=5;n<=15;n+=5){
  roster(n);key(512);checkText(42,titles[0]);key(64);expect(n,0);
  for(int j=0;j<5;j++)checkText(42+15*j,titles[n-5+j]);
  key(128);expect(0,0);key(2);assert(readv("quickPage")==1);
 }
 puts("PASS empty log, Close row and wraparound for 5, 10 and 15 entries");
 roster(16);key(512);
 for(unsigned i=0;i<16;i++){
  expect(i,0);
  int first=i<2?0:i>13?11:(int)i-2;
  for(int j=0;j<5;j++)checkText(42+15*j,titles[first+j]);
  if(i==13)screenshot(60,argv[3]);
  key(1);expect(i,1);checkText(20,titles[i]);checkText(36,"Active");checkText(56,floors[i]);
  if(i==1||i==15)screenshot(61+i,argv[3]);
  key(128);expect(i,1);key(i%2?1:2);expect(i,0);key(128);
 }
 expect(16,0);checkText(102,titles[15]);key(128);expect(0,0);
 for(unsigned i=0;i<16;i++)assert(c->busRead8(c,book+i)==2&&c->busRead8(c,book+16+i)==stages[i]);
 puts("PASS all 16 titles and objectives, scrolling, A/B and unchanged quest progress");

 detail(0,2,1,"Floor 5","Find the Magic Rock",77);
 unsigned item=sym(S,"townInventory")+offsetof(Item,kind),old=c->busRead8(c,item);
 c->busWrite8(c,item,ITEM_MAGIC_ROCK);detail(0,2,1,"Town","Give the rock to Griswold.",84);
 c->busWrite8(c,item,old);key(128);
 detail(1,2,4,"Dungeon","Slay a monster and",77);
 c->busWrite8(c,item,ITEM_BRAIN);detail(1,2,5,"Town","Bring the brain to Pepin.",84);
 c->busWrite8(c,item,old);key(128);
 detail(2,2,1,"Floor 4","Leave his sight, then",77);
 detail(2,2,7,"Floor 4","Defeat Gharbad.",84);
 detail(2,3,136,"Floor 4","Make room on the ground",77);
 for(unsigned i=2;i<5;i++)key(128);
 unsigned savedFloor=readv("dungeonFloorNumber"),savedProps=readv("spentProps");
 writev("inTown",0);writev("dungeonFloorNumber",15);writev("spentProps",7);
 detail(5,2,0,"Floor 16","Pull the last lever.",84);
 writev("spentProps",15);detail(5,2,0,"Floor 16","Defeat Diablo.",84);
 writev("spentProps",savedProps);key(128);
 detail(6,2,1,"Floor 2","Defeat the Butcher.",84);
 detail(6,3,129,"Floor 2","Make room on the ground",77);
 for(unsigned i=6;i<12;i++)key(128);
 writev("dungeonFloorNumber",18);c->busWrite8(c,book+offsetof(CampaignQuests,kingGates),3);
 detail(12,2,1,"Leoric's Tomb","Break the three crosses.",84);
 writev("inTown",1);writev("dungeonFloorNumber",savedFloor);key(128);
 detail(13,3,2,"Town","Return to Pepin",77);
 detail(13,3,3,"Floor 2","The water runs clear.",84);
 key(128);writev("inTown",0);writev("dungeonFloorNumber",17);
 c->busWrite8(c,book+offsetof(CampaignQuests,boneGates),3);
 detail(14,2,1,"Chamber of Bone","Read the ancient tome.",84);
 key(128);writev("dungeonFloorNumber",19);
 c->busWrite8(c,book+offsetof(CampaignQuests,vileGates),3);
 detail(15,2,2,"Unholy Altar","Step into the central circle.",84);
 writev("inTown",1);writev("dungeonFloorNumber",savedFloor);
 detail(15,3,7,"Town","Tell Cain of Lazarus' fall.",84);
 detail(15,3,8,"Floor 15","Lazarus has fallen.",84);
 key(2);assert(readv("quickPage")==1);key(2);assert(readv("quickPage")==0);
 puts("PASS carried items, changing objectives, pending rewards and completed hand-ins");
 c->deinit(c);
}
