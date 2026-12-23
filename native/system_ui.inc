/* GBA port quick routes and layouts, adapted to the shoulder-view mode 4 buffer. */
static u8 quickSlots[4],activeQuickSlot;
static u8 exploredMap[800]; /* EWRAM: rarely touched */
static int spellPage,spellRow,menuCursor,questCursor,mapVisible,confirmAction;
static int lastMapCell,mapMoveX,mapMoveZ;
static int mapCacheValid;
static int pickerIndex;
static int questDetails,inventoryHeld,inventoryConfirm,campaignStatCursor;
static int systemBrightness,dpadRotation;
static unsigned systemUiTicks;
static const char *systemNotice;
static const u8 spellbookPages[4][7]={
 {SPELL_SKILL,SPELL_FIREBOLT,SPELL_CHARGED,SPELL_HOLY,SPELL_HEAL,SPELL_HEAL_OTHER,SPELL_INFERNO},
 {SPELL_RESURRECT,SPELL_FIREWALL,SPELL_TELEKINESIS,SPELL_LIGHTNING,SPELL_TOWN,SPELL_FLASH,SPELL_STONE},
 {SPELL_PHASING,SPELL_SHIELD,SPELL_ELEMENTAL,SPELL_FIREBALL,SPELL_WAVE,SPELL_CHAIN,SPELL_GUARDIAN},
 {SPELL_NOVA,SPELL_GOLEM,SPELL_TELEPORT,SPELL_APOCALYPSE,SPELL_BONE_SPIRIT,SPELL_BLOOD_STAR,0}
};
static const char *classSkills[]={"Frenzy","Arrow Barrage","Meditation"};
static const u8 classSkillSlots[]={FRENZY_SLOT,ROGUE_BARRAGE_SLOT,MEDITATION_SLOT};
static const char *systemMenuNames[]={"Save Game","Options","New Game","Load Game","Quit Diablo"};
static const char *systemOptionNames[]={"Music","Sound","Brightness","D-pad Rotation","Previous Menu"};
enum { OPTION_COUNT=sizeof systemOptionNames/sizeof *systemOptionNames };
static const char *const pickerDescriptions[SPELL_MAX+1]={
 [1]="Launch a bolt of fire",[2]="Restore your life",[3]="Strike foes with lightning",[4]="Blast nearby enemies",
 [6]="Create a wall of fire",[7]="Open a portal to town",[8]="Turn an enemy to stone",[9]="See monsters in the dark",
 [10]="Teleport a short distance",[11]="Use mana to absorb damage",[12]="Launch an exploding fireball",
 [13]="Summon a fire-breathing guardian",[14]="Strike several foes with lightning",[15]="Send a wave of flame",
 [18]="Blast nearby foes with lightning",[20]="Breathe a stream of fire",[21]="Summon a fighting golem",
 [23]="Teleport to a nearby location",[24]="Damage surrounding enemies",[29]="Send a seeking fire elemental",
 [30]="Release charged lightning bolts",[31]="Strike undead with holy power",[33]="Interact with distant objects",
 [35]="Launch a star of blood",[36]="Drain a third of enemy life"
};
/* Keep the selected action and its icon in sync across class changes and
 * legacy saves. Leave deliberately cleared slots empty. */
static ROM_CODE void syncQuickSpells(void){
 if(activeQuickSlot>=4)activeQuickSlot=0;
 unsigned skill=classSkillSlots[playerClass];
 for(int i=0;i<4;i++){
  unsigned slot=quickSlots[i];
  if(slot==255)continue;
  if(slot>=FRENZY_SLOT&&slot<=MEDITATION_SLOT)quickSlots[i]=skill;
  else if(slot>=SHIELD_LOADOUT_SLOT||!magicBookLevel(magicList[slot]))
   quickSlots[i]=i==activeQuickSlot?skill:255;
 }
 magicSelected=quickSlots[activeQuickSlot]==255?skill:quickSlots[activeQuickSlot];
 magicMessage=0;
}
#include "campaign/town_shop.inc"
#include "system_save.inc"

static ROM_CODE void resetSystemView(void){
 for(int i=0;i<800;i++)exploredMap[i]=0;
 for(int i=0;i<4;i++)quickSlots[i]=255;
 quickSlots[0]=magicSelected=classSkillSlots[playerClass];pickerIndex=0;
 activeQuickSlot=spellPage=spellRow=menuCursor=questCursor=mapVisible=0;
 systemUiTicks=0;systemNotice="";
 lastMapCell=-1;mapMoveX=mapMoveZ=0;mapCacheValid=0;
 inventoryHeld=-1;inventoryConfirm=0;
}
static int quickSpellAssigned(void){return activeQuickSlot<4&&quickSlots[activeQuickSlot]!=255;}
static ROM_CODE int spellListSlot(int spell){
 if(spell==SPELL_SKILL)return classSkillSlots[playerClass];
 for(int i=0;i<SHIELD_LOADOUT_SLOT;i++)if(magicList[i]==spell)return i;
 return -1;
}
static int spellBookId(void){return spellbookPages[spellPage][spellRow];}
static void rotateMovement(int *x,int *z){
 if(!dpadRotation)return;
 int dx=dpadRotation==1?*x+*z:*x-*z;
 int dz=dpadRotation==1?*z-*x:*z+*x;
 *x=(dx>0)-(dx<0);*z=(dz>0)-(dz<0);
}
enum { TITLE_MAIN,TITLE_HERO,TITLE_CLASS,TITLE_DIFFICULTY,TITLE_CREDITS,TITLE_LINK,TITLE_EXIT,TITLE_SPLASH,TITLE_GAME,TITLE_NEW_CONFIRM };
static int titlePage,titleSaved,titleClass;
static unsigned titleCreditScroll;
static int titleKeepHero,titleDifficulty;
static ROM_CODE void enterSystemPage(int page){
 quickPage=page;systemNotice="";
 if(page==INVENTORY){bagX=bagY=0;inventoryNotice="";inventoryHeld=-1;inventoryConfirm=0;}
 if(page==SYSTEM_MENU||page==SYSTEM_OPTIONS||page==SYSTEM_TITLE)menuCursor=0;
 if(page==SYSTEM_TITLE)titlePage=TITLE_MAIN;
 if(page==SPELL_BOOK)spellPage=spellRow=0;
 if(page==QUEST_LOG)questCursor=questDetails=0;
}
static ROM_CODE int pickerList(u8 list[SPELL_CHOICES]){
 int count=0;
 list[count++]=SPELL_SKILL;
 for(unsigned i=0;i<SHIELD_LOADOUT_SLOT;i++)if(magicBookLevel(magicList[i]))list[count++]=magicList[i];
 list[count++]=0;
 return count;
}
static int slotSpell(int slot){
 if((unsigned)slot<SHIELD_LOADOUT_SLOT)return magicList[slot];
 return slot>=FRENZY_SLOT&&slot<=MEDITATION_SLOT?SPELL_SKILL:0;
}
static ROM_CODE void openSpellPicker(void){
 u8 list[SPELL_CHOICES];
 int count=pickerList(list),selected=slotSpell(quickSlots[activeQuickSlot]);
 pickerIndex=0;
 for(int i=0;i<count;i++)if(list[i]==selected){pickerIndex=i;break;}
 systemNotice="";magicMenu=1;magicMessage=0;
}
static ROM_CODE void quickSpellInput(int pressed){
 if(pressed&2){quickPage=QUICK_MENU;magicMenu=0;return;}
 if(pressed&(256|512)){
  activeQuickSlot=(activeQuickSlot+((pressed&512)?3:1))&3;
  syncQuickSpells();openSpellPicker();
  return;
 }
 if(!pressed)return;
 u8 list[SPELL_CHOICES];
 int count=pickerList(list);
 systemNotice="";if((unsigned)pickerIndex>=(unsigned)count)pickerIndex=0;
 if((pressed&64)&&pickerIndex>=6)pickerIndex-=6;
 else if((pressed&16)&&pickerIndex+1<count)pickerIndex++;
 else if((pressed&128)&&pickerIndex+6<count)pickerIndex+=6;
 else if((pressed&32)&&pickerIndex>0)pickerIndex--;
 else if(pressed&1){
  int slot=spellListSlot(list[pickerIndex]);
  quickSlots[activeQuickSlot]=slot<0?255:slot;
  syncQuickSpells();
  systemNotice=slot<0?"Cleared":"Assigned";
 }
}
static ROM_CODE void systemOptionsInput(int pressed){
 if(pressed&64)menuCursor=(menuCursor+OPTION_COUNT-1)%OPTION_COUNT;
 if(pressed&128)menuCursor=(menuCursor+1)%OPTION_COUNT;
 int amount=(pressed&16)?1:(pressed&32)?-1:0;
 if(amount){
  if(menuCursor<2){
   unsigned *level=menuCursor==0?&musicVolume:&soundVolume;
   if(amount<0&&*level>0)*level=*level>5?5:0;
   if(amount>0&&*level<10)*level=*level<5?5:10;
#ifndef HOST_TEST
   audioApplyLevels();
#endif
  }else if(menuCursor==2){
   systemBrightness+=amount;
   if(systemBrightness<0)systemBrightness=0;
   if(systemBrightness>4)systemBrightness=4;
  }else if(menuCursor==3)dpadRotation=(dpadRotation+amount+3)%3;
 }
 if((pressed&1)&&menuCursor==OPTION_COUNT-1)enterSystemPage(SYSTEM_MENU);
}
static ROM_CODE void systemMenuInput(int pressed){
 if(pressed&64)menuCursor=(menuCursor+4)%5;
 if(pressed&128)menuCursor=(menuCursor+1)%5;
 if(!(pressed&1))return;
 switch(menuCursor){
 case 0: systemNotice=playerHealth<=0?"Cannot save while dead":saveCurrentGame()?"Game saved":"Save unavailable";break;
 case 1: enterSystemPage(SYSTEM_OPTIONS);break;
 case 2: case 3: case 4: confirmAction=menuCursor;enterSystemPage(SYSTEM_CONFIRM);break;
 }
}
/* Only roll a seed on explicit world creation. Before the first game rng
 * is still zero. Mix time at confirmation with the title frame count so
 * timer wrap alone does not repeat a map. Never sample either on load. */
static ROM_CODE unsigned newCampaignSeed(void){
 unsigned seed=rng^dungeonSeed^0x9e3779b9u;
#ifndef HOST_TEST
 seed^=(unsigned)REG(0x04000108)*0x85ebca6bu;
 seed^=(unsigned)systemUiTicks*0xc2b2ae35u;
#endif
 seed=item_seed(seed);
 return seed?seed:1;
}
static ROM_CODE void restartDungeonWithHero(void){
 Inventory savedInventory=townInventory;u8 savedBooks[37];for(unsigned i=0;i<37;i++)savedBooks[i]=townBookLevels[i];
 CampaignHero savedHeroes[3];for(unsigned c=0;c<3;c++)savedHeroes[c]=campaignHeroes[c];
 u8 potions[10];for(unsigned i=0;i<10;i++)potions[i]=belt[i];
 u8 upgrades[3]={equippedUpgrade[0],equippedUpgrade[1],equippedUpgrade[2]};
 u8 slots[4]={quickSlots[0],quickSlots[1],quickSlots[2],quickSlots[3]};
 int selected=activeQuickSlot,shield=shieldEquipped;
 unsigned gold=purse;
 dungeonSeed=campaignSeed=newCampaignSeed();campaignQuestInit(campaignSeed);dungeonFloorNumber=0;inTown=TOWN_ENABLED;
 campaignArchiveBank=campaignArchiveMask=0;
 for(int i=0;i<CAMPAIGN_FLOORS;i++)floorRecords[i]=(FloorRecord){0};
 reset();
 for(int i=0;i<10;i++)belt[i]=potions[i];
 for(int i=0;i<3;i++)equippedUpgrade[i]=upgrades[i];
 for(int i=0;i<4;i++)quickSlots[i]=slots[i];
 activeQuickSlot=selected;
 shieldEquipped=shield;purse=gold;townInventory=savedInventory;for(unsigned i=0;i<37;i++)townBookLevels[i]=savedBooks[i];townSyncEquipment();
 for(unsigned c=0;c<3;c++)campaignHeroes[c]=savedHeroes[c];
#if HW_FLOOR && CAMPAIGN_NATIVE
 campaignApplyHero();
#endif
 syncQuickSpells();
}
static ROM_CODE int townFreeDropRecord(void){
 u8 used[TOWN_ITEM_POOL]={0};
 for(unsigned i=0;i<DROP_LIMIT;i++){unsigned k=dungeonDrops[i].kind;if(k>=8&&k<8+TOWN_ITEM_POOL)used[k-8]=1;}
 if(!inTown)for(unsigned i=0;i<DROP_LIMIT;i++){unsigned k=townFloorDrops[i].kind;if(k>=8&&k<8+TOWN_ITEM_POOL)used[k-8]=1;}
 for(unsigned f=0;f<CAMPAIGN_FLOORS;f++)if(inTown||f!=(unsigned)dungeonFloorNumber)for(unsigned i=0;i<DROP_LIMIT;i++){unsigned k=floorRecords[f].drops[i].kind;if(k>=8&&k<8+TOWN_ITEM_POOL)used[k-8]=1;}
 for(unsigned i=0;i<TOWN_ITEM_POOL;i++)if(!used[i])return i;return -1;
}
static ROM_CODE void dropInventoryItem(int slot){
 if(slot<0||slot>=ITEM_SLOTS+10)return;Item it=slot<ITEM_SLOTS?townInventory.items[slot]:item_create(belt[slot-ITEM_SLOTS],1);if(it.kind>=ITEM_COUNT||(slot>=ITEM_SLOTS&&!belt[slot-ITEM_SLOTS]))return;
 for(int i=1;i<DROP_LIMIT;i++)if(!dungeonDrops[i].kind){
  int record=townFreeDropRecord();if(record<0){inventoryNotice="No drop space";return;}
  townDropItems[record]=it;dungeonDrops[i]=(DungeonDrop){px,pz,1,8+record};dungeonDropCount++;
  if(slot<ITEM_SLOTS){townInventory.items[slot]=(Item){.kind=ITEM_EMPTY};if(it.pos>=PORT_BAG_CELLS)campaignApplyHero();}
  else belt[slot-ITEM_SLOTS]=0;
  inventoryNotice="";return;
 }
 inventoryNotice="No drop space";
}
static ROM_CODE void inventoryMenuInput(int pressed){
 if(!pressed)return;
 if(inventoryConfirm){if(pressed&1){int slot=bagY==5?ITEM_SLOTS+bagX:townInventorySlot();if(inventoryConfirm==2)useInventorySelection();else dropInventoryItem(slot);inventoryConfirm=0;}return;}
 if((pressed&64)&&bagY>0)bagY--;if((pressed&128)&&bagY<5)bagY++;
 int max=bagY==4?6:9;if(bagX>max)bagX=max;if((pressed&16)&&bagX<max)bagX++;if((pressed&32)&&bagX>0)bagX--;
 int slot=townInventorySlot();
 if(inventoryHeld>=0){
  if(pressed&1){
   inventoryNotice="";
   if(inventoryHeld>=ITEM_SLOTS){unsigned from=inventoryHeld-ITEM_SLOTS;if(bagY==5){unsigned k=belt[bagX];belt[bagX]=belt[from];belt[from]=k;inventoryHeld=-1;}
    else if(bagY<4){
     Item it=item_create(belt[from],1);it.pos=bagY*10+bagX;
     for(unsigned i=0;i<ITEM_SLOTS;i++)if(townInventory.items[i].kind==ITEM_EMPTY){
      townInventory.items[i]=it;
      if(items_valid(&townInventory)){belt[from]=0;inventoryHeld=-1;return;}
      townInventory.items[i]=(Item){.kind=ITEM_EMPTY};break;
     }
     inventoryNotice="Not enough room";
    }else inventoryNotice="Cannot equip";
    return;
   }
   Item*it=&townInventory.items[inventoryHeld];unsigned old=it->pos;
   if(bagY==5){if(!townBeltCode(it->kind)){inventoryNotice="Potions only";return;}unsigned kind=belt[bagX];belt[bagX]=it->kind;*it=kind?item_create(kind,1):(Item){.kind=ITEM_EMPTY};if(kind)it->pos=old;inventoryHeld=-1;return;}
   if(bagY==4){
    if(old>=PORT_BAG_CELLS){inventoryHeld=-1;return;}
    if(item_defs[it->kind].slot>=EQUIP_COUNT){inventoryNotice="Cannot equip";return;}
    if(townUseItem(inventoryHeld))inventoryHeld=-1;return;
   }
   it->pos=bagY*10+bagX;
   if(!items_valid(&townInventory)){it->pos=old;inventoryNotice="Not enough room";return;}
   inventoryHeld=-1;
   if(old>=PORT_BAG_CELLS)campaignApplyHero();
  }return;
 }
 if((pressed&512)&&(slot>=0||(bagY==5&&belt[bagX])))inventoryConfirm=1;
 else if((pressed&256)&&(slot>=0||(bagY==5&&belt[bagX])))inventoryConfirm=2;
 else if(pressed&1){if(slot>=0)inventoryHeld=slot;else if(bagY==5&&belt[bagX])inventoryHeld=ITEM_SLOTS+bagX;}

}
/* Navigation and screen order follow the existing port's frontend. */
static ROM_CODE void titleInput(int pressed){
 if(titlePage==TITLE_CREDITS){
  if((pressed&64)&&titleCreditScroll)titleCreditScroll--;
  if((pressed&128)&&titleCreditScroll+10<FRONT_CREDIT_LINES)titleCreditScroll++;
  if(pressed&(1|2|8)){titlePage=TITLE_MAIN;menuCursor=2;}return;
 }
 unsigned count=titlePage==TITLE_MAIN?4:titlePage==TITLE_HERO?(titleSaved?2:1):
   (titlePage==TITLE_CLASS||titlePage==TITLE_DIFFICULTY||titlePage==TITLE_GAME)?3:1;
 if(pressed&64)menuCursor=(menuCursor+count-1)%count;
 if(pressed&128)menuCursor=(menuCursor+1)%count;
 if(pressed&2){
  if(titlePage==TITLE_NEW_CONFIRM)titlePage=TITLE_DIFFICULTY;
  else if(titlePage==TITLE_GAME)titlePage=TITLE_HERO;
  else if(titlePage==TITLE_DIFFICULTY)titlePage=titleKeepHero?TITLE_GAME:TITLE_CLASS;
  else if(titlePage==TITLE_CLASS)titlePage=TITLE_HERO;
  else titlePage=TITLE_MAIN;
  menuCursor=0;
  return;
 }
 if(!(pressed&(1|8)))return;
 switch(titlePage){
 case TITLE_MAIN:
  if(menuCursor==0){
   titleSaved=isFlash128K()&&lastSystemSlot()>=0;
   selectFlashBank(0);titlePage=TITLE_HERO;
  }else {titlePage=menuCursor==1?TITLE_LINK:menuCursor==2?TITLE_CREDITS:TITLE_EXIT;titleCreditScroll=0;}
  break;
 case TITLE_HERO:
  if(!menuCursor&&titleSaved)titlePage=TITLE_GAME;
  else {titleKeepHero=0;titlePage=TITLE_CLASS;}
  break;
 case TITLE_CLASS:titleClass=menuCursor;titlePage=TITLE_DIFFICULTY;break;
 case TITLE_GAME:
  if(menuCursor==0){if(loadCurrentGame())return;titleSaved=0;titlePage=TITLE_HERO;}
  else if(menuCursor==1){titleKeepHero=1;titlePage=TITLE_DIFFICULTY;}
  else titlePage=TITLE_HERO;
  break;
 case TITLE_DIFFICULTY:titleDifficulty=menuCursor;if(titleSaved){titlePage=TITLE_NEW_CONFIRM;break;}
 /* The port skips replacement confirmation when no saved hero exists. */
 case TITLE_NEW_CONFIRM:
  if(titleKeepHero){
   if(!loadCurrentGame()){titlePage=TITLE_HERO;break;}
   campaignDifficulty=titleDifficulty;quickPage=SYSTEM_TITLE;restartDungeonWithHero();enterSystemPage(FIELD);return;
  }
  campaignDifficulty=titleDifficulty;playerClass=titleClass;dungeonFloorNumber=0;inTown=TOWN_ENABLED;
  campaignSeed=dungeonSeed=newCampaignSeed();campaignQuestInit(campaignSeed);
  campaignArchiveBank=campaignArchiveMask=0;
 for(int i=0;i<CAMPAIGN_FLOORS;i++)floorRecords[i]=(FloorRecord){0};
  reset();enterSystemPage(FIELD);return;
 default:titlePage=TITLE_MAIN;break;
 }
 menuCursor=0;
}
static ROM_CODE int expeditionMenuInput(int keys){
 int pressed=keys&~prevKeys;
 if(quickPage==TOWN_NPC){systemUiTicks++;if(pressed&8){quickPage=FIELD;floorCached=0;}else townNpcInput(pressed);prevKeys=keys;moving=0;return 1;}
 if(quickPage==SYSTEM_TITLE){systemUiTicks++;titleInput(pressed);prevKeys=keys;moving=0;return 1;}
 if((pressed&8)&&!attackActive&&!barrageShotsLeft&&!meditationTime){
  if(magicMenu||quickPage!=FIELD){magicMenu=0;enterSystemPage(FIELD);}
  else enterSystemPage(QUICK_MENU);
  prevKeys=keys;moving=0;return 1;
 }
 if(magicMenu){quickSpellInput(pressed);prevKeys=keys;moving=0;return 1;}
 if(quickPage==FIELD)return 0;
 systemUiTicks++;
 if(pressed&2){
  if(quickPage==INVENTORY&&(inventoryHeld>=0||inventoryConfirm)){inventoryHeld=-1;inventoryConfirm=0;}
  else if(quickPage==QUEST_LOG&&questDetails)questDetails=0;
  else if(quickPage==SYSTEM_CONFIRM||quickPage==SYSTEM_OPTIONS)enterSystemPage(SYSTEM_MENU);
  else if(quickPage!=SYSTEM_TITLE)enterSystemPage(quickPage==QUICK_MENU?FIELD:QUICK_MENU);
 }else switch(quickPage){
 case QUICK_MENU:
  if(pressed&512)enterSystemPage(QUEST_LOG);
  else if(pressed&256)enterSystemPage(SPELL_BOOK);
  else if(pressed&64)enterSystemPage(SYSTEM_MENU);
  else if(pressed&32)enterSystemPage(CHARACTER);
  else if(pressed&16)enterSystemPage(INVENTORY);
  else if(pressed&128){mapVisible^=1;lastMapCell=-1;mapCacheValid=0;enterSystemPage(FIELD);}
  else if(pressed&4){enterSystemPage(FIELD);openSpellPicker();}
  break;
 case INVENTORY: inventoryMenuInput(pressed);break;
#if HW_FLOOR && CAMPAIGN_NATIVE
 case CHARACTER:
  if(pressed&64)campaignStatCursor=(campaignStatCursor+3)&3;
  if(pressed&128)campaignStatCursor=(campaignStatCursor+1)&3;
  if(pressed&1)campaignSpendStat(campaignStatCursor);
  break;
#endif
 case QUEST_LOG:
  if(!questDetails){int n=campaignQuestCount()+1;if(pressed&64)questCursor=(questCursor+n-1)%n;if(pressed&128)questCursor=(questCursor+1)%n;}
  if(pressed&1){
   if(questDetails)questDetails=0;
   else if(questCursor>=campaignQuestCount())enterSystemPage(QUICK_MENU);
   else questDetails=1;
  }
  break;
 case SPELL_BOOK:
  if(pressed&(16|32|256|512)){
   spellPage=(spellPage+((pressed&(32|512))?3:1))&3;
   spellRow=0;systemNotice="";
  }else if(pressed&(64|128)){
   for(int i=0;i<7;i++){
    spellRow=(spellRow+((pressed&64)?6:1))%7;
    if(spellbookPages[spellPage][spellRow])break;
   }
   systemNotice="";
  }else if(pressed&4){
   activeQuickSlot=(activeQuickSlot+1)&3;
   syncQuickSpells();systemNotice="";
  }else if(pressed&1){
   int id=spellBookId(),slot=spellListSlot(id);
   if(slot<0)systemNotice="Unavailable";
   else if(id!=SPELL_SKILL&&!magicBookLevel(id))systemNotice="Not learned";
   else{quickSlots[activeQuickSlot]=slot;syncQuickSpells();systemNotice="Assigned";}
  }
  break;
 case SYSTEM_MENU: systemMenuInput(pressed);break;
 case SYSTEM_OPTIONS: systemOptionsInput(pressed);break;
 case SYSTEM_CONFIRM:
  if(pressed&1){
   if(confirmAction==2){restartDungeonWithHero();enterSystemPage(FIELD);}
   else if(confirmAction==3){
    if(!loadCurrentGame()){enterSystemPage(SYSTEM_MENU);systemNotice="No saved game";}
   }else enterSystemPage(SYSTEM_TITLE);
  }
  break;
 }
 prevKeys=keys;moving=0;return 1;
}

static inline void uiPixel(int x,int y,int color){
 if((unsigned)x>=240||(unsigned)y>=160)return;
 HW_PANEL_TOUCH(y);
#if HW_FLOOR
 /* Software menu pages are EWRAM, where byte stores are legal. */
 ((volatile u8*)fb)[y*240+x]=(u8)color;
#else
 volatile u16 *dst=fb+y*120+(x>>1);int shift=(x&1)*8;
 *dst=(*dst&~(255u<<shift))|((unsigned)color<<shift);
#endif
}
static ROM_CODE void uiFill(int x,int y,int w,int h,int color){
 if(x<0){w+=x;x=0;}if(y<0){h+=y;y=0;}
 if(x+w>240)w=240-x;if(y+h>160)h=160-y;if(w<=0||h<=0)return;
 HW_PANEL_TOUCH(y+h-1);
 unsigned c=(u8)color,word=c*0x01010101u;
 for(int yy=y;yy<y+h;yy++){
#if HW_FLOOR
  volatile u8*d=(volatile u8*)fb+yy*240+x;int n=w;
  while(n&&((unsigned)d&3)){*d++=c;n--;}
  volatile unsigned*out=(volatile unsigned*)d;
  while(n>=4){*out++=word;n-=4;}
  d=(volatile u8*)out;while(n--)*d++=c;
#else
  for(int xx=x;xx<x+w;xx++)uiPixel(xx,yy,c);
#endif
 }
}
static ROM_CODE void uiBorder(int x,int y,int w,int h,int c){
 uiFill(x,y,w,1,c);uiFill(x,y+h-1,w,1,c);
 uiFill(x,y+1,1,h-2,c);uiFill(x+w-1,y+1,1,h-2,c);
}
static ROM_CODE void uiBitmap(int x,int y,int w,int h,const u8 *image,int transparent){
 for(int yy=0;yy<h;yy++)for(int xx=0;xx<w;xx++){
  int c=*image++;
  if(c||!transparent)uiPixel(x+xx,y+yy,c);
 }
}
static ROM_CODE void uiCopyPixels(void*dest,const void*source,unsigned bytes){
#if HW_FLOOR && !defined(HOST_TEST)
 if(!(((unsigned)dest|(unsigned)source|bytes)&1)){
  *(volatile unsigned*)0x40000d4=(unsigned)source;
  *(volatile unsigned*)0x40000d8=(unsigned)dest;
  *(volatile unsigned*)0x40000dc=0x80000000u|(bytes/2);return;
 }
#endif
 u8*d=dest;const u8*s=source;while(bytes--)*d++=*s++;
}
static ROM_CODE void uiSolidBitmap(int x,int y,int w,int h,const u8 *image){
 HW_PANEL_TOUCH(y+h-1);
 for(int row=0;row<h;row++)uiCopyPixels((u8*)fb+(y+row)*240+x,image+row*w,w);
}
#include "campaign/port_items/generated/port_ui_art.h"
static ROM_CODE int uiGlyphWidth(unsigned char c,int *left){
 const u8 *glyph=uiFont+((c>=32&&c<128)?c-32:95)*8;
 unsigned bits=0;
 for(int y=0;y<7;y++)bits|=glyph[y];
 *left=0;
 if(!bits)return 3;
 int right=7;
 while(!(bits&(128>>*left)))(*left)++;
 while(!(bits&(128>>(right-1))))right--;
 return right-*left;
}
static ROM_CODE int uiTextWidth(const char *s){
 int width=0,left;
 for(;*s;s++)width+=uiGlyphWidth(*s,&left)+1;
 return width?width-1:0;
}
static ROM_CODE unsigned uiShade(unsigned color,unsigned scale){
 unsigned c=portShellPalette[color],r=(c&31)*scale/8,g=(c>>5&31)*scale/8,b=(c>>10&31)*scale/8,best=~0u,at=240;r=r>31?31:r;g=g>31?31:g;b=b>31?31:b;
 for(unsigned i=240;i<248;i++){unsigned v=portShellPalette[i];int dr=(v&31)-r,dg=(v>>5&31)-g,db=(v>>10&31)-b;unsigned d=dr*dr+dg*dg+db*db;if(d<best){best=d;at=i;}}return at;
}
static ROM_CODE void uiText(int x,int y,const char *s,int color,int shadowColor){
 unsigned light=quickPage==SYSTEM_TITLE?color:uiShade(color,10),dark=quickPage==SYSTEM_TITLE?color:uiShade(color,5);
 for(;*s;s++){unsigned char c=*s;const u8 *glyph=uiFont+((c>=32&&c<128)?c-32:95)*8;int left,width=uiGlyphWidth(c,&left);
 for(unsigned pass=0;pass<2;pass++)for(int yy=0;yy<7;yy++)for(int xx=0;xx<width;xx++){unsigned bit=128>>(xx+left);if(glyph[yy]&bit){unsigned above=yy?glyph[yy-1]:0,below=glyph[yy+1];if(pass||shadowColor>=0)uiPixel(x+xx+!pass,y+yy+!pass,!pass?shadowColor:!(above&bit)?light:!(below&bit)?dark:color);}}x+=width+1;}
}
static ROM_CODE unsigned uiTinyBits(unsigned ch,unsigned y){
 if(ch>='a'&&ch<='z')ch-=32;if(ch=='(')return y==0||y==4?1:2;if(ch==')')return y==0||y==4?4:2;if(ch=='-')return y==2?7:0;if(ch=='/')return y<2?1:y==2?2:4;if(ch=='.')return y==4?2:0;if(ch==',')return y==3?2:y==4?4:0;if(ch=='%'){static const u8 bits[5]={5,1,2,4,5};return bits[y];}unsigned i=ch>='A'&&ch<='Z'?ch-'A'+12:ch>='0'&&ch<='9'?ch-'0'+1:ch==':'?11:0;return portTinyFont[i*5+y];
}
static ROM_CODE void uiTinyText(int x,int y,const char*s,unsigned color){unsigned light=uiShade(color,10),dark=uiShade(color,5);for(;*s;s++,x+=4)for(unsigned pass=0;pass<2;pass++)for(unsigned yy=0;yy<5;yy++)for(unsigned xx=0;xx<3;xx++){unsigned bit=4>>xx;if(uiTinyBits(*s,yy)&bit){unsigned above=yy?uiTinyBits(*s,yy-1):0,below=yy<4?uiTinyBits(*s,yy+1):0;uiPixel(x+xx+!pass,y+yy+!pass,!pass?0:!(above&bit)?light:!(below&bit)?dark:color);}}}
static ROM_CODE void uiTinyNumber(int x,int y,unsigned value,unsigned color){char s[12],reverse[12];unsigned n=0;do{reverse[n++]=(char)('0'+value%10);value/=10;}while(value);for(unsigned i=0;i<n;i++)s[i]=reverse[n-i-1];s[n]=0;uiTinyText(x,y,s,color);}
static ROM_CODE void uiNativeFrame(int x,int y,unsigned w,unsigned h){uiFill(x,y,w,h,0);for(unsigned yy=0;yy<h;yy++)for(unsigned xx=0;xx<w;xx++)if(xx<3||xx>=w-3||yy<3||yy>=h-3){unsigned sx=xx<3?xx:xx>=w-3?120-(w-xx):3+(xx-3)%114,sy=yy<3?yy:yy>=h-3?128-(h-yy):3+(yy-3)%122;uiPixel(x+xx,y+yy,portShellBorder[sy*120+sx]);}}
static ROM_CODE void uiCenter(int y,const char *text,int color){
 uiText(120-uiTextWidth(text)/2,y,text,color,UI_SHADOW);
}
static ROM_CODE void shortcutLabel(int x,int y,const char *label,const char *key){int width=uiTextWidth(label),len=0;while(key[len])len++;int left=x-(width+4+4*len-1)/2;uiText(left,y,label,UI_ACTION,UI_SHADOW);uiTinyText(left+width+4,y+1,key,UI_GRAY);}
static ROM_CODE void uiCursorAt(int x,int y){
 uiBitmap(x,y,10,10,uiCursor+100*((systemUiTicks/4)&7),1);
}
static ROM_CODE void uiSelection(const char *s,int y){
 int width=uiTextWidth(s);
 uiCursorAt(120-width/2-13,y-1);uiCursorAt(120+width/2+3,y-1);
}
static ROM_CODE void uiPanel(int art){
 uiSolidBitmap(8,8,224,144,uiPanels+art*224*144);
}
static ROM_CODE void drawQuickShortcuts(void){
 uiBorder(8,8,224,144,UI_GOLD);uiBorder(9,9,222,142,UI_EDGE);
 uiCenter(19,"Shortcuts",UI_GOLD);
 shortcutLabel(58,43,"Quest","(L)");
 shortcutLabel(184,43,"SPELL","(R)");
 shortcutLabel(120,63,"MENU","(UP)");
 shortcutLabel(66,83,"Character","(LEFT)");
 shortcutLabel(182,83,"Inventory","(RIGHT)");
 shortcutLabel(120,103,"MAP","(DOWN)");
 shortcutLabel(66,123,"Quick spell","(SELECT)");
}
static const u8 bagArtX[11]={126,137,148,159,169,180,191,202,213,224,235};
static const u8 bagArtY[5]={81,92,102,113,123};
static ROM_CODE void drawBagIcon(int art,int x,int y,int w,int h){
 const SystemIcon *icon=&uiIcons[art];
 int dx=x+(w-icon->w)/2,dy=y+(h-icon->h)/2;
 uiFill(x,y,w,h,INV_BLACK);
 uiBitmap(dx,dy,icon->w,icon->h,uiItems+icon->offset,1);
}
#include "campaign/town_shop_draw.inc"

static const u8 portEquipX[7]={170,138,213,197,126,213,170};
static const u8 portEquipY[7]={1,65,65,12,28,28,28};
static const u8 portEquipW[7]={21,11,11,11,21,21,21};
static const u8 portEquipH[7]={21,10,10,10,31,31,31};
static ROM_CODE void portInfoText(int x,int y,const char*s,unsigned color){
 for(;*s;s++,x+=8){unsigned ch=(u8)*s;if(ch>='a'&&ch<='z')ch-=32;if(ch>=128)ch='?';for(unsigned pass=0;pass<2;pass++)for(unsigned yy=0;yy<5;yy++)for(unsigned xx=0;xx<5;xx++)if(portInfoFont[ch*5+yy]&(128>>xx))uiPixel(x+xx+(pass?1:2),y+yy+(pass?1:2),pass?portInks[color]:175);}
}
static ROM_CODE void portSmallText(int x,int y,const char*s,unsigned color,unsigned tiny){
 unsigned light=portShade(color,10),dark=portShade(color,5),width=tiny==2?5:3;
 for(;*s;s++,x+=width+1){unsigned ch=(u8)*s;if(ch<32||ch>=128)ch='?';unsigned glyph[7]={0};for(unsigned gy=0;gy<5;gy++)glyph[gy+1]=tiny==2?portInfoFont[ch*5+gy]:quick_tiny_bits(ch,gy);
 for(unsigned pass=0;pass<2;pass++)for(unsigned gy=0;gy<5;gy++)for(unsigned gx=0;gx<width;gx++){unsigned bit=(tiny==1?4:128)>>gx;if(glyph[gy+1]&bit)uiPixel(x+gx+!pass,y+gy+!pass,!pass?0:!(glyph[gy]&bit)?light:!(glyph[gy+2]&bit)?dark:color);}}
}
/* Original belt OBJ tiles retain their exact 16-color palette. The menu
 * borrows corpse VRAM; invalidate its cache before returning to the world. */
static ROM_CODE void uiInventoryFlip(int floorOn){
#if HW_FLOOR
 static int active;volatile u16*oam=(volatile u16*)0x07000000;
 if(floorOn||quickPage!=INVENTORY||magicMenu){if(active){for(unsigned i=8;i<19;i++)oam[i*4]=0x200;active=0;}return;}
 if(!active){hwPreparedX=-1;hwPreparedCorpses=~0;for(unsigned i=0;i<HW_CORPSE_SLOTS;i++)hwCorpseSlots[i].enemy=-1;for(unsigned i=0;i<368;i++)((volatile u16*)0x06010000)[i]=portBeltTiles[i];active=1;}
 static const u8 gains[]={20,26,32,37,42};for(unsigned i=0;i<16;i++){unsigned c=portBeltPalette[i],gain=gains[systemBrightness],r=(c&31)*gain/32,g=(c>>5&31)*gain/32,b=(c>>10&31)*gain/32;((volatile u16*)0x050002a0)[i]=(r>31?31:r)|((g>31?31:g)<<5)|((b>31?31:b)<<10);}
 for(unsigned i=0;i<128;i++)oam[i*4]=0x200;
 unsigned y=info_count?150-info_count*8:152;
 for(unsigned i=0;i<10;i++){unsigned code=townBeltCode(belt[i]);if(inventoryHeld==(int)(ITEM_SLOTS+i))code=0;oam[(8+i)*4]=y;oam[(8+i)*4+1]=80+i*8;oam[(8+i)*4+2]=(5<<12)+(i==9?11:0)+code;}
 if(bagY==5){oam[18*4]=y-3;oam[18*4+1]=80+bagX*8;oam[18*4+2]=(5<<12)+22;}
 REG(0x04000000)|=0x1040;
#else
 (void)floorOn;
#endif
}
static ROM_CODE unsigned uiRevisionBytes(unsigned h,const void*data,unsigned n){
 const u8*p=data;while(n--)h=(h^*p++)*16777619u;return h;
}
static unsigned uiInventoryBaseKey;
static int uiInventoryBaseValid;
static unsigned uiInventoryDetailKey;
static int uiInventoryDetailValid;
static unsigned uiInventoryLeftKey;
static int uiInventoryLeftValid;
static ROM_CODE void drawInventoryPage(void){
 int selected=inventoryHeld>=0?inventoryHeld:bagY==5?(belt[bagX]?ITEM_SLOTS+bagX:-1):townInventorySlot();Item bottle={.kind=selected>=ITEM_SLOTS?belt[selected-ITEM_SLOTS]:ITEM_EMPTY};const Item*selectedItem=selected<0?0:selected<ITEM_SLOTS?&townInventory.items[selected]:&bottle;info_reset();if(selectedItem)info_item(selectedItem,1);
 unsigned height=info_count==5?120:128;
 char details[24][24];unsigned detail_count=0,names=0,tiny=2;
 if(!inventoryConfirm&&selected>=0&&selected<ITEM_SLOTS&&item_unique(&townInventory.items[selected])){detail_count=inventory_unique_format(&townInventory.items[selected],details,17,&names);if(detail_count>(height-26)/7){tiny=1;detail_count=inventory_unique_format(&townInventory.items[selected],details,22,&names);}}
 unsigned shape[]={playerClass,purse,height,(unsigned)inventoryHeld};
 unsigned baseKey=uiRevisionBytes(2166136261u,&townInventory,sizeof townInventory);
 baseKey=uiRevisionBytes(baseKey,shape,sizeof shape);
 Item selectedArt=selectedItem?*selectedItem:(Item){.kind=ITEM_EMPTY};selectedArt.pos=0;
 unsigned detailKey=uiRevisionBytes(baseKey,&selectedArt,sizeof selectedArt);
 detailKey=uiRevisionBytes(detailKey,&inventoryConfirm,sizeof inventoryConfirm);
 detailKey=uiRevisionBytes(detailKey,&townEffects,sizeof townEffects);
 if(inventoryNotice)for(const char*p=inventoryNotice;*p;p++)detailKey=(detailKey^(u8)*p)*16777619u;
 unsigned leftState[]={playerClass,height,inventoryConfirm,detail_count};
 unsigned leftKey=uiRevisionBytes(2166136261u,leftState,sizeof leftState);
 if(detail_count)leftKey=uiRevisionBytes(leftKey,&selectedArt,sizeof selectedArt);
 if(inventoryNotice)for(const char*p=inventoryNotice;*p;p++)leftKey=(leftKey^(u8)*p)*16777619u;


#if HW_FLOOR && CAMPAIGN_NATIVE
 volatile u16*target=fb;
 if(!uiInventoryBaseValid||uiInventoryBaseKey!=baseKey){
  campaignResetImages();fb=hwPages[1];
#endif
 uiFill(0,0,240,160,127);
 for(unsigned y=0;y<height;y++){unsigned sy=y<3?y:y>=height-3?128-(height-y):3+(y-3)%122;uiCopyPixels((u8*)fb+y*240,portInventoryBorder+sy*120,120);}
 for(unsigned y=0;y<128;y++)for(unsigned x=0;x<128;x++){unsigned v=portInventoryPanels[playerClass*16384+y*128+x];if(v)uiPixel(112+x,y,v);}
 for(unsigned i=0;i<ITEM_SLOTS;i++){
  const Item*it=&townInventory.items[i];if(it->kind>=ITEM_COUNT||i==(unsigned)inventoryHeld)continue;
  if(it->pos>=40){unsigned e=it->pos-40;drawPortIcon(it,portEquipX[e],portEquipY[e],portEquipW[e],portEquipH[e]);}
  else{unsigned x=it->pos%10,y=it->pos/10,w=item_width(it),h=item_height(it);drawPortIcon(it,bagArtX[x],bagArtY[y],bagArtX[x+w]-bagArtX[x],bagArtY[y+h]-bagArtY[y]);}
 }
 for(unsigned y=0;y<12;y++)for(unsigned x=0;x<59;x++){unsigned sx=x<2?25+x:x>=57?36+x-57:30;uiPixel(152+x,64+y,portInventoryPanels[playerClass*16384+(64+y)*128+sx]);}
 uiFill(154,66,55,8,127);for(unsigned y=0;y<7;y++)for(unsigned x=0;x<7;x++){unsigned v=portIconPixels[(y*10/7)*10+x*10/7];if(v)uiPixel(155+x,67+y,portUiRemap[v]);}
 char amount[12];amount[info_uint(amount,purse)]=0;unsigned length=0;while(amount[length])length++;for(unsigned i=0;i<length;i++)for(unsigned y=0;y<5;y++)for(unsigned x=0;x<3;x++)if(quick_tiny_bits(amount[i],y)&(4>>x))uiPixel(208-length*4+i*4+x,68+y,255);
 if(info_count==5){for(unsigned y=0;y<3;y++)for(unsigned x=8;x<128;x++)uiPixel(112+x,117+y,portInventoryPanels[playerClass*16384+(125+y)*128+x]);uiFill(112,120,128,8,127);}

#if HW_FLOOR && CAMPAIGN_NATIVE
  fb=target;uiInventoryBaseKey=baseKey;uiInventoryBaseValid=1;uiInventoryDetailValid=uiInventoryLeftValid=0;
 }
 if(!uiInventoryDetailValid||uiInventoryDetailKey!=detailKey){
  fb=hwPages[1];
  /* Only the left text canvas and lower information strip change on selection. */
  if(!uiInventoryLeftValid||uiInventoryLeftKey!=leftKey){
  for(unsigned y=0;y<height;y++){unsigned sy=y<3?y:y>=height-3?128-(height-y):3+(y-3)%122;uiCopyPixels((u8*)fb+y*240,portInventoryBorder+sy*120,120);}
 portText(60-uiTextWidth("Inventory")/2,5,"Inventory",252,0);
 if(inventoryConfirm){const char*question=inventoryConfirm==1?"Drop this item?":"Use this item?";portText(60-uiTextWidth(question)/2,32,question,171,0);portText(60-uiTextWidth("B: cancel  A: Ok")/2,96,"B: cancel  A: Ok",171,0);}
 else if(detail_count){for(unsigned i=0;i<detail_count;i++){unsigned len=0;while(details[i][len])len++;portSmallText(60-(len*(tiny==2?6:4)-1)/2,23+i*(tiny==2?7:6),details[i],i<names?252:171,tiny);}}
 else{portText(5,48,"L: drop",171,0);portText(65,48,"R: use",171,0);portText(5,72,"B: cancel",171,0);portText(65,72,"A: Pick up",171,0);if(inventoryNotice&&*inventoryNotice)portText(8,108,inventoryNotice,252,0);}
   uiInventoryLeftValid=1;uiInventoryLeftKey=leftKey;
  }
  uiFill(0,height,240,160-height,127);
  if(height==120)for(unsigned y=0;y<3;y++)uiCopyPixels((u8*)fb+(117+y)*240+120,portInventoryPanels+playerClass*16384+(125+y)*128+8,120);
 for(unsigned row=0;row<info_count;row++){unsigned n=0;while(info_lines[row][n])n++;int x=(4+(22-n)/2)*8;portInfoText(x,(20-info_count+row)*8,info_lines[row],info_line_color(row));}


  fb=target;uiInventoryDetailKey=detailKey;uiInventoryDetailValid=1;
 }
 uiCopyPixels((void*)fb,hwPages[1],38400);HW_PANEL_DIRTY(0);
#endif
 unsigned outline=inventoryConfirm?138:145;
 if(bagY==4&&bagX<7){unsigned e=bagX;uiBorder(portEquipX[e],portEquipY[e],portEquipW[e],portEquipH[e],outline);}
 else if(bagY<4){unsigned w=1,h=1,x=bagX,y=bagY;if(selected>=0){const Item*it=selectedItem;w=item_width(it);h=item_height(it);if(inventoryHeld<0){x=it->pos%10;y=it->pos/10;}else if(x+w<=10&&y+h<=4)drawPortIcon(it,bagArtX[x],bagArtY[y],bagArtX[x+w]-bagArtX[x],bagArtY[y+h]-bagArtY[y]);}if(x+w>10)w=10-x;if(y+h>4)h=4-y;uiBorder(bagArtX[x],bagArtY[y],bagArtX[x+w]-bagArtX[x],bagArtY[y+h]-bagArtY[y],outline);}
 if(info_count==5){ for(unsigned row=0;row<info_count;row++){unsigned n=0;while(info_lines[row][n])n++;int x=(4+(22-n)/2)*8;portInfoText(x,(20-info_count+row)*8,info_lines[row],info_line_color(row));}
 }
}
#include "campaign/quest_log.inc"

static ROM_CODE void uiStringValue(int x,int y,int w,const char*text){unsigned len=0;while(text[len])len++;uiFill(x,y,w,10,0);uiBorder(x,y,w,10,UI_GOLD);uiTinyText(x+(w-(len*4-1))/2,y+2,text,UI_WHITE);}
static ROM_CODE void uiValue(int x,int y,int w,unsigned value){char text[12];text[info_uint(text,value)]=0;uiStringValue(x,y,w,text);}
static ROM_CODE void uiRangeValue(int x,int y,int w,unsigned lo,unsigned hi){char text[24];unsigned n=info_uint(text,lo);text[n++]='/';n+=info_uint(text+n,hi);text[n]=0;uiStringValue(x,y,w,text);}
static ROM_CODE void drawCharacterPage(void){
 static const char *labels[]={"Strength","Magic","Dexterity","Vitality"};
 static const char *classes[]={"Warrior","Rogue","Sorcerer"};
 static const u8 base[3][4]={{30,10,20,25},{20,15,30,20},{15,35,15,20}};
 uiPanel(0);
 uiFill(16,14,208,13,0);
 uiText(22,17,"Character",UI_GOLD,UI_SHADOW);
 const char *cls=classes[playerClass];
 uiText(222-uiTextWidth(cls),17,cls,UI_WHITE,UI_SHADOW);
 uiTinyText(19,34,"LEVEL",UI_WHITE);uiValue(51,31,25,magicHeroLevel);
 unsigned xp=0;
 for(int i=0;i<MONSTER_COUNT;i++)if(enemies[i].state==DEATH)xp+=monsterTypes[enemies[i].type].xp;
#if HW_FLOOR && CAMPAIGN_NATIVE
 const CampaignHero*h=&campaignHeroes[playerClass];xp=h->experience;
#endif
 uiTinyText(126,34,"EXPERIENCE",UI_WHITE);uiValue(171,31,50,xp);
 uiTinyText(126,46,"NEXT LEVEL",UI_WHITE);uiValue(171,43,50,campaignExperience[magicHeroLevel<50?magicHeroLevel:50]);
 uiTinyText(126,58,"GOLD",UI_WHITE);uiValue(171,55,50,purse);
 uiTinyText(68,48,"BASE",UI_GOLD);uiTinyText(94,48,"NOW",UI_GOLD);
 for(int i=0;i<4;i++){
  int y=58+13*i;
  uiTinyText(19,y,labels[i],UI_WHITE);
#if HW_FLOOR && CAMPAIGN_NATIVE
  uiValue(64,y-2,23,h->stats[i]);uiValue(90,y-2,23,townEffects.stats[i]);
  if(i==campaignStatCursor)uiBorder(17,y-3,97,12,UI_GOLD);if(h->points&&playerHealth>0)uiBitmap(114,y-2,10,10,portStatPlus,0);
#else
  uiValue(64,y-2,23,base[playerClass][i]);uiValue(90,y-2,23,base[playerClass][i]);
#endif
 }
 uiTinyText(19,110,"POINTS",UI_WHITE);uiValue(64,107,49,
#if HW_FLOOR && CAMPAIGN_NATIVE
 h->points
#else
 0
#endif
 );
 uiTinyText(19,123,"LIFE",UI_WHITE);uiRangeValue(51,120,62,playerHealth,PLAYER_MAX_HP);
 uiTinyText(19,136,"MANA",UI_WHITE);uiRangeValue(51,133,62,magicMana/64,townEffects.max_mana);
 static const char *right[]={"ARMOR CLASS","TO HIT","DAMAGE","RESIST MAGIC","RESIST FIRE","RESIST LIGHT"};
 for(int i=0;i<6;i++){
  int y=72+i*13;
  uiTinyText(124,y,right[i],UI_WHITE);char value[24];unsigned n=0;
  if(i==2){n=info_uint(value,townWeaponDamage(0,playerClass==1));value[n++]='-';n+=info_uint(value+n,townWeaponDamage(townEffects.weapon_high-townEffects.weapon_low,playerClass==1));}
  else{unsigned v=i==0?townEffects.armor:i==1?50+townEffects.stats[2]/2+townEffects.to_hit:townEffects.resist[i==3?2:i==4?0:1];n=info_uint(value,v);if(i>=3)value[n++]='%';}value[n]=0;uiStringValue(175,y-2,46,value);
 }
}
static ROM_CODE void drawSpellIcon(int id,int x,int y,int size){
 static const u8 skillIcons[]={26,28,27};
 if(id==SPELL_SKILL)id=skillIcons[playerClass];
 const u8 *icon=uiSpellIcons+(id>0&&id<=SPELL_MAX?id:0)*24*24;
 if(size==24){uiBitmap(x,y,size,size,icon,0);return;}
 for(int yy=0;yy<size;yy++)for(int xx=0;xx<size;xx++)
  uiPixel(x+xx,y+yy,icon[(yy*24/size)*24+xx*24/size]);
}
static ROM_CODE void drawSpellBook(void){
 uiNativeFrame(8,8,224,144);
 uiText(16,12,"Spells",UI_GOLD,UI_SHADOW);
 uiTinyText(60,13,"B: BACK",UI_WHITE);
 uiTinyText(99,13,*systemNotice?systemNotice:"A: ASSIGN",*systemNotice?UI_GOLD:UI_WHITE);
 uiTinyText(157,13,"SELECT: SLOT",UI_WHITE);uiTinyNumber(209,13,activeQuickSlot+1,UI_GOLD);
 for(int i=0;i<7;i++){
  int id=spellbookPages[spellPage][i],y=23+i*16,slot=spellListSlot(id);
  uiBorder(16,y,16,16,UI_GRAY);
  if(!id)continue;
  drawSpellIcon(id,17,y+1,14);
  const char *name=id==SPELL_SKILL?classSkills[playerClass]:spell_defs[id].name;
  int known=id==SPELL_SKILL||magicBookLevel(id);
  uiText(37,y+1,name,known?UI_ACTION:UI_GRAY,UI_SHADOW);
  if(id==SPELL_SKILL)uiTinyText(37,y+9,"SKILL",UI_WHITE);
  else if(slot<0||!known)uiTinyText(37,y+9,spell_defs[id].book?"NOT LEARNED":"ITEM ONLY",UI_GRAY);
  else{
   int power=magicEffectiveLevel(id);
   uiTinyText(37,y+9,"LV",UI_WHITE);uiTinyNumber(49,y+9,power,UI_WHITE);
   uiTinyText(65,y+9,"MANA",UI_WHITE);uiTinyNumber(85,y+9,magicCost(id,power,playerClass)/64,UI_WHITE);
   int reason=magicUnavailable(id);
   if(reason)uiTinyText(108,y+9,reason==2?"CANNOT CAST HERE":reason==3?"NO ALLY":"DISABLED",UI_GRAY);
  }
  if(i==spellRow)uiBorder(15,y,215,16,UI_GOLD);
 }
 for(int i=0;i<4;i++){
  int x=16+i*53;
  uiFill(x,137,51,12,UI_EDGE);uiBorder(x,137,51,12,i==spellPage?UI_GOLD:UI_GRAY);
  uiTinyNumber(x+23,140,i+1,UI_ACTION);
 }

}
static ROM_CODE void drawQuickSpellPicker(void){
 u8 list[SPELL_CHOICES];
 int count=pickerList(list),selected=(unsigned)pickerIndex<(unsigned)count?pickerIndex:0;
 int spell=list[selected],first=selected/12*12;
 uiBorder(8,8,224,144,UI_GOLD);
 uiCenter(12,"Quick spell slot",UI_GOLD);
 for(int i=0;i<4;i++){
  int x=60+i*32;
  drawSpellIcon(slotSpell(quickSlots[i]),x,22,24);
  if(i==activeQuickSlot){uiBorder(x,22,24,24,UI_GOLD);uiBorder(x+1,23,22,22,UI_GOLD);}
 }
 uiCenter(55,"Learned spells",UI_GOLD);
 for(int i=first;i<count&&i<first+12;i++){
  int index=i-first,x=28+index%6*32,y=65+index/6*25;
  drawSpellIcon(list[i],x,y,24);
  if(i==selected){uiBorder(x,y,24,24,UI_GOLD);uiBorder(x+1,y+1,22,22,UI_GOLD);}
 }
 if(count>12){
  uiFill(220,65,1,49,UI_GRAY);
  int pages=(count+11)/12,thumb=49/pages;
  int offset=(49-thumb)*(first/12)/(pages-1);
  uiFill(219,65+offset,3,thumb,UI_GOLD);
 }
 uiCenter(116,!spell?"Clear":spell==SPELL_SKILL?classSkills[playerClass]:spell_defs[spell].name,UI_ACTION);
 const char *description=!spell?"CLEAR THE SELECTED QUICK SLOT":spell==SPELL_SKILL?"CLASS SKILL":pickerDescriptions[spell];
 if(description){int length=0;while(description[length])length++;uiTinyText(120-length*2,126,description,UI_WHITE);}
 uiTinyText(16,136,"L/R: SELECT QUICK SLOT",UI_WHITE);uiTinyText(176,136,"B: CLOSE",UI_WHITE);
 uiTinyText(16,145,"A: ASSIGN SPELL TO SELECTED SLOT",UI_WHITE);
 if(*systemNotice)uiTinyText(176,145,systemNotice,UI_GOLD);
}
static ROM_CODE void drawSystemMenu(void){
 uiPanel(2);
 uiBorder(8,8,224,144,UI_GOLD);
 for(int i=0;i<5;i++){
  int y=47+i*11;
  uiCenter(y,systemMenuNames[i],UI_ACTION);
  if(i==menuCursor){uiCursorAt(43,y-1);uiCursorAt(187,y-1);}
 }
 uiTinyText(16,104,"L/R: ROTATE CAMERA",UI_WHITE);
 uiTinyText(16,120,"DPAD: MOVE",UI_WHITE);uiTinyText(128,120,"A: ATTACK, PICK UP",UI_WHITE);
 uiTinyText(128,130,"B: CAST, CANCEL",UI_WHITE);
 uiTinyText(16,144,"SELECT: CLASS",UI_WHITE);uiTinyText(128,144,"START: SHORTCUTS",UI_WHITE);
 if(*systemNotice)uiCenter(108,systemNotice,UI_GOLD);
}
static ROM_CODE void drawSystemOptions(void){
 static const char *rotation[]={"Original","CCW-45degree","CW-45degree"};
 uiPanel(2);
 uiBorder(8,8,224,144,UI_GOLD);
 for(int i=0;i<OPTION_COUNT;i++){
  int y=46+i*15;
  uiText(39,y,systemOptionNames[i],UI_ACTION,UI_SHADOW);
  if(i==menuCursor){uiCursorAt(22,y-1);uiCursorAt(215,y-1);}
  if(i<2){
   unsigned level=i==0?musicVolume:soundVolume;
   char value[16];if(i==0&&!level)uiText(181,y,"Off",UI_GOLD,UI_SHADOW);else{unsigned n=info_uint(value,level);value[n++]='/';value[n++]='1';value[n++]='0';value[n]=0;uiText(181,y,value,UI_GOLD,UI_SHADOW);}
  }
  if(i==2){char value[4]={(char)('1'+systemBrightness),'/','5',0};uiText(181,y,value,UI_GOLD,UI_SHADOW);}
  if(i==3){unsigned n=0;while(rotation[dpadRotation][n])n++;uiTinyText(210-(n*4-1),y+1,rotation[dpadRotation],UI_GOLD);}
 }
 uiTinyText(16,139,"DPAD: ADJUST  B: BACK  A: SELECT",UI_WHITE);
}
/* Cache the port's diamond-grid contour samples in world space. Draw them
 * in the nearest of the camera's eight top-down orientations. */
#include "map_arrow_art.h"
enum { MAP_BOX_X=174, MAP_BOX_Y=2, MAP_BOX_SIZE=64, MAP_X=206, MAP_Y=34 };
/* The source window must also cover the corners of a rotated 64px box. */
enum { MAP_VIEW_RADIUS=48, MAP_SAMPLE_RADIUS=50, MAP_SAMPLE_SIZE=2*MAP_SAMPLE_RADIUS };
static u16 mapContourPixels[MAP_SAMPLE_SIZE*MAP_SAMPLE_SIZE/2];
static int mapContourCount, mapOriginP, mapOriginQ;
static int mapSeen(int x,int z){
 if((unsigned)x>=80||(unsigned)z>=80)return 0;
 int cell=(z&~1)*80+(x&~1),at=cell>>3,bit=cell&7;
 return ((exploredMap[at]|exploredMap[at+10])>>bit)&3;
}
static int mapPassage(int x,int z){
 if((unsigned)x>=80||(unsigned)z>=80)return 0;
#if HW_FLOOR && CAMPAIGN_NATIVE
 if(inTown&&dungeonCells[z*80+x]==3)return !townFineBlocks(x*256+128,z*256+128,0);
#endif
 return dungeonCells[z*80+x]!=0;
}
/* This contour helper only runs when rebuilding the minimap. */
static ROM_CODE int mapGap(int x,int z){
 if((unsigned)x>=80||(unsigned)z>=80)return 0;
 if(dungeonCells[z*80+x]==2)return 1;
 if(absi(x-dungeonDownX)>1||absi(z-dungeonDownZ)>1||!mapPassage(x,z))return 0;
 return !mapPassage(x-1,z)+!mapPassage(x+1,z)+!mapPassage(x,z-1)+!mapPassage(x,z+1)>=3;
}
enum { MAP_EDGE_X=1, MAP_EDGE_Z=2, MAP_EDGE_LEFT=4, MAP_EDGE_UP=8 };
enum { MAP_LINK_X=1<<13, MAP_LINK_Z=1<<14, MAP_TURN=1<<15 };
static ROM_CODE int mapCornerRaw(int x,int z){
 int u=mapSeen(x-1,z-1),v=mapSeen(x,z-1),w=mapSeen(x-1,z),y=mapSeen(x,z);
 if(!(u||v||w||y))return 0;
 int a=mapPassage(x-1,z-1),b=mapPassage(x,z-1),c=mapPassage(x-1,z),d=mapPassage(x,z);
 if(a==b&&b==c&&c==d)return 0;
 if(mapGap(x-1,z-1)||mapGap(x,z-1)||mapGap(x-1,z)||mapGap(x,z))return 0;
 int east=b!=d&&(v||y),south=c!=d&&(w||y);
 int west=a!=c&&(u||w),north=a!=b&&(u||v);
 return (east?MAP_EDGE_X:0)|(south?MAP_EDGE_Z:0)|
        (west?MAP_EDGE_LEFT:0)|(north?MAP_EDGE_UP:0);
}
/* A contour corner is reused by adjacent links. Cache it within each rebuild
 * instead of repeating passage, exploration and doorway checks. */
static u16 mapCornerKeys[128];
static u8 mapCornerEdges[128];
static ROM_CODE int mapCorner(int x,int z){
 if((unsigned)x>80||(unsigned)z>80)return 0;
 unsigned key=z*81+x,slot=key&127;
 if(mapCornerKeys[slot]==key)return mapCornerEdges[slot];
 int edges=mapCornerRaw(x,z);mapCornerKeys[slot]=key;mapCornerEdges[slot]=edges;return edges;
}
static ROM_CODE void rebuildMapContours(int p,int q){
 mapContourCount=0;
 for(int i=0;i<128;i++)mapCornerKeys[i]=65535;
 /* Unexplored cells cannot emit contours. Bound the scan using the compact
  * exploration bits instead of visiting the entire 100x100 sample square. */
 int minP=1000,maxP=-1000,minQ=1000,maxQ=-1000;
 for(int at=0;at<800;at++)if(exploredMap[at]){
  int z=(at*8/80)&~1;
  for(int bit=0;bit<8;bit+=2)if(exploredMap[at]&(3<<bit)){
   int x=(at*8+bit)%80,a=x-z,b=x+z;
   if(a-2<minP)minP=a-2;if(a+2>maxP)maxP=a+2;
   if(b<minQ)minQ=b;if(b+4>maxQ)maxQ=b+4;
  }
 }
 int y0=minQ>q?minQ-q:0,y1=maxQ-q+1;if(y1>MAP_SAMPLE_SIZE)y1=MAP_SAMPLE_SIZE;
 int x0=minP>p?minP-p:0,x1=maxP-p+1;if(x1>MAP_SAMPLE_SIZE)x1=MAP_SAMPLE_SIZE;
 for(int y=y0;y<y1;y++){
  int qq=q+y;
  for(int x=x0+((x0+p+qq)&1);x<x1;x+=2){
   int pp=p+x;
   int wx=(pp+qq)>>1,wz=(qq-pp)>>1,edges=mapCorner(wx,wz);
   if(!edges)continue;
   int east=(edges&MAP_EDGE_X)&&mapCorner(wx+1,wz);
   int south=(edges&MAP_EDGE_Z)&&mapCorner(wx,wz+1);
   int turn=(edges&(MAP_EDGE_X|MAP_EDGE_LEFT))&&(edges&(MAP_EDGE_Z|MAP_EDGE_UP))&&
       (east||((edges&MAP_EDGE_LEFT)&&mapCorner(wx-1,wz)))&&
       (south||((edges&MAP_EDGE_UP)&&mapCorner(wx,wz-1)));
   /* A row stores every second x sample. Recover its parity on drawing. */
   mapContourPixels[mapContourCount++]=(turn?MAP_TURN:0)|
      (south?MAP_LINK_Z:0)|(east?MAP_LINK_X:0)|(y<<6)|(x>>1);
  }
 }
 mapOriginP=p;mapOriginQ=q;mapCacheValid=1;
}
static void mapContourDot(int x,int y,int phase){
 if(phase>=0&&((x+y+phase)&1))return;
 if((unsigned)(x+MAP_BOX_SIZE/2)<MAP_BOX_SIZE&&(unsigned)(y+MAP_BOX_SIZE/2)<MAP_BOX_SIZE)
  writePixel(MAP_X+x,MAP_Y+y,23);
}
static void mapContourLink(int x,int y,int fx,int fy,int dx,int dy,int phase){
 int nx=(fx+dx)>>16,ny=(fy+dy)>>16;
 /* At half-diagonal zoom a cardinal edge can round to a two-pixel step. */
 if(absi(nx-x)>1||absi(ny-y)>1)mapContourDot((x+nx)>>1,(y+ny)>>1,phase);
}
/* Field-only marker colours use unused entries above the panel palette. */
enum { MAP_BRIDGE=252, MAP_NPC_GREEN=253, MAP_ENTRANCE_ORANGE=254 };
static ROM_CODE void mapLandmark(int tx,int tz,int rightP,int rightQ,int scrollX,int scrollY,int color){
 int p=tx-tz,q=tx+tz+1;
 int x=(p*rightP+q*rightQ+32768-scrollX)>>16;
 int y=(p*rightQ-q*rightP+32768-scrollY)>>16;
 for(int dy=-1;dy<=1;dy++)for(int dx=-1;dx<=1;dx++){
  if(dx&&dy)continue;
  if((unsigned)(x+dx+MAP_BOX_SIZE/2)<MAP_BOX_SIZE&&(unsigned)(y+dy+MAP_BOX_SIZE/2)<MAP_BOX_SIZE)
   writePixel(MAP_X+x+dx,MAP_Y+y+dy,color);
 }
}
static ROM_CODE void drawSystemMap(void){
 if(!mapVisible)return;
 int cx=px>>8,cz=pz>>8,centerP=cx-cz,centerQ=cx+cz+1;
 int p=centerP-MAP_SAMPLE_RADIUS,q=centerQ-MAP_SAMPLE_RADIUS;
 /* Margin includes endpoint links and sub-tile rounding at box corners. */
 if(!mapCacheValid||absi(p-mapOriginP)>MAP_SAMPLE_RADIUS-MAP_VIEW_RADIUS||
    absi(q-mapOriginQ)>MAP_SAMPLE_RADIUS-MAP_VIEW_RADIUS)rebuildMapContours(p,q);
 int mapYaw=(yaw+16)&224;
 int sn=sine[mapYaw],cs=sine[(mapYaw+64)&255];
 /* Invert the diamond basis (p=x-z,q=x+z), then rotate into the view.
  * 181/256 keeps the old map scale (sqrt(2) pixels per world tile). */
 int rightP=(cs+sn)*181,rightQ=(cs-sn)*181;
 /* Round the world projection first, then scroll it by whole pixels.
  * Anchor the dot phase to that same projected world grid. */
 /* Track the current sub-tile position, keeping dots on integer screen pixels. */
 int centerX=(int)(((long long)(px-pz)*rightP+(long long)(px+pz)*rightQ)>>8)+32768;
 int centerY=(int)(((long long)(px-pz)*rightQ-(long long)(px+pz)*rightP)>>8)+32768;
 int phase=(mapYaw&32)?-1:(((centerX>>16)+(centerY>>16))&1);
 int scrollX=(centerX>>16)*65536,scrollY=(centerY>>16)*65536;
 for(int i=0;i<mapContourCount;i++){
  unsigned packed=mapContourPixels[i];
  int row=(packed>>6)&127;
  int pp=mapOriginP+2*(packed&63)+((mapOriginP+mapOriginQ+row)&1);
  int qq=mapOriginQ+row;
  int fx=pp*rightP+qq*rightQ+32768-scrollX;
  int fy=pp*rightQ-qq*rightP+32768-scrollY;
  int x=fx>>16,y=fy>>16;
  mapContourDot(x,y,(packed&MAP_TURN)?-1:phase);
  if(packed&MAP_LINK_X)mapContourLink(x,y,fx,fy,rightP+rightQ,rightQ-rightP,phase);
  if(packed&MAP_LINK_Z)mapContourLink(x,y,fx,fy,rightQ-rightP,-rightP-rightQ,phase);
 }
#if HW_FLOOR && CAMPAIGN_NATIVE
 if(inTown){
  for(unsigned i=0;i<sizeof townBridgeCells/sizeof townBridgeCells[0];i++)mapLandmark(townBridgeCells[i][0],townBridgeCells[i][1],rightP,rightQ,scrollX,scrollY,MAP_BRIDGE);
  for(unsigned i=0;i<9;i++)if(i!=2||questWounded())mapLandmark(townNpcs[i][0],townNpcs[i][1],rightP,rightQ,scrollX,scrollY,MAP_NPC_GREEN);
  mapLandmark(dungeonDownX,dungeonDownZ,rightP,rightQ,scrollX,scrollY,MAP_ENTRANCE_ORANGE);
 }
#endif
 int dx=mapMoveX,dz=mapMoveZ;
 if(!(dx||dz)){dx=sine[heading];dz=sine[(heading+64)&255];}
 int arrowDir=direction(dx*cs-dz*sn,dx*sn+dz*cs);
 const u8 *arrow=map_arrows+((4+(arrowDir>>5))&7)*32;
 for(int y=0;y<8;y++)for(int x=0;x<8;x++)
  if(arrow[y*4+x/2]&(15<<((x&1)*4)))writePixel(MAP_X+x-3,MAP_Y+y-3,13);
}
static int mapLineOfSight(int x,int z,int tx,int tz){
 int dx=absi(tx-x),dz=absi(tz-z),sx=x<tx?1:-1,sz=z<tz?1:-1,error=dx-dz;
 while(x!=tx||z!=tz){
  int nx=x,nz=z,e=2*error;
  if(e>-dz){error-=dz;nx+=sx;}
  if(e<dx){error+=dx;nz+=sz;}
  if(nx!=x&&nz!=z&&(!mapPassage(nx,z)||!mapPassage(x,nz)))return 0;
  if(nx==tx&&nz==tz)return 1;
  if(!mapPassage(nx,nz))return 0;
  x=nx;z=nz;
 }
 return 1;
}
static ROM_CODE void updateSystemMap(void){
 int x=px>>8,z=pz>>8,from=z*80+x;
 if(from==lastMapCell)return;
 lastMapCell=from;
 for(int tz=z-7;tz<=z+7;tz++)for(int tx=x-7;tx<=x+7;tx++){
  if((unsigned)tx>=80||(unsigned)tz>=80||mapSeen(tx,tz)||!mapLineOfSight(x,z,tx,tz))continue;
  int cell=(tz&~1)*80+(tx&~1),at=cell>>3,mask=3<<(cell&7);
  exploredMap[at]|=mask;exploredMap[at+10]|=mask;mapCacheValid=0;
 }
}
#if HW_FLOOR && CAMPAIGN_NATIVE
#include "campaign/frontend.inc"
#endif
static ROM_CODE void drawTitle(void){
#if HW_FLOOR && CAMPAIGN_NATIVE
 drawNativeTitle();
#else
 uiPanel(2);uiCenter(76,"DIABLO",UI_GOLD);
#endif
}

/* Same revision-based redraw policy as the port's quick_draw().
 * Retain the pixels in each software page; scene/loading writes invalidate it. */
static unsigned uiMenuKeys[2];
static u8 uiMenuValid[2];
static volatile unsigned uiMenuRedraws;
static ROM_CODE void uiInvalidateMenu(void){uiMenuValid[0]=uiMenuValid[1]=0;uiInventoryBaseValid=0;}
static ROM_CODE unsigned uiMenuRevision(void){
 const unsigned state[]={quickPage,magicMenu,playerClass,menuCursor,bagX,bagY,
 inventoryHeld,inventoryConfirm,campaignStatCursor,questCursor,questDetails,
 spellPage,spellRow,pickerIndex,magicSelected,townEffects.spell_bonus,townEffects.special_flags,
 magicHeroLevel,magicStat,magicMana,playerHealth,purse,kills,patrolComplete,
 activeQuickSlot,confirmAction,systemBrightness,dpadRotation,musicVolume,soundVolume,
 townNpc,townMenuMode,townChoice,townAction,townSlot,townResult,townSpeechRow,
 townQuotePrice,townQuoteHash,townSpeechId};
 unsigned h=uiRevisionBytes(2166136261u,state,sizeof state);
 h=uiRevisionBytes(h,quickSlots,sizeof quickSlots);
 if(quickPage==INVENTORY||quickPage==CHARACTER||quickPage==TOWN_NPC){
  h=uiRevisionBytes(h,&townInventory,sizeof townInventory);
  h=uiRevisionBytes(h,&townEffects,sizeof townEffects);
  h=uiRevisionBytes(h,&campaignHeroes[playerClass],sizeof campaignHeroes[0]);
  h=uiRevisionBytes(h,belt,sizeof belt);
 }
 if(quickPage==TOWN_NPC){
  h=uiRevisionBytes(h,townStocks,sizeof townStocks);
  h=uiRevisionBytes(h,&townPremium,sizeof townPremium);
 }
 h=uiRevisionBytes(h,townBookLevels,sizeof townBookLevels);
 if(inventoryNotice)for(const char*p=inventoryNotice;*p;p++)h=(h^(u8)*p)*16777619u;
 if(systemNotice)for(const char*p=systemNotice;*p;p++)h=(h^(u8)*p)*16777619u;
 if(quickPage==QUEST_LOG||quickPage==SPELL_BOOK||quickPage==SYSTEM_MENU||quickPage==SYSTEM_OPTIONS)
  h^=((systemUiTicks/4)&7)*0x9e3779b9u; /* Preserve the port cursor animation. */
 return h;
}
static ROM_CODE void drawSystemView(void){
#if HW_FLOOR && CAMPAIGN_NATIVE
 if(quickPage!=FIELD||magicMenu){
  unsigned page=fb==hwPages[1];
  if(quickPage==SYSTEM_TITLE){uiInvalidateMenu();}
  else{
   unsigned revision=uiMenuRevision();
   if(uiMenuValid[page]&&uiMenuKeys[page]==revision)return;
   uiMenuKeys[page]=revision;uiMenuValid[page]=1;uiMenuRedraws++;
  }
 }
#endif
 if(quickPage==FIELD&&!magicMenu){
  drawSystemMap();
  if(!magicMessage&&pickupNoticeTime){
   uiFill(8,0,224,9,0);
   magicText(13,2,pickupNotice,7);
  }
  return;
 }
 if(magicMenu||(quickPage!=INVENTORY&&quickPage!=TOWN_NPC))uiFill(0,0,240,160,0);
 if(magicMenu){drawQuickSpellPicker();return;}
 switch(quickPage){
 case QUICK_MENU: drawQuickShortcuts();break;
 case INVENTORY: drawInventoryPage();break;
 case QUEST_LOG: drawQuestPage();break;
 case SPELL_BOOK: drawSpellBook();break;
 case CHARACTER: drawCharacterPage();break;
 case SYSTEM_MENU: drawSystemMenu();break;
 case SYSTEM_OPTIONS: drawSystemOptions();break;
 case SYSTEM_CONFIRM:
  uiPanel(2);
  uiCenter(62,confirmAction==2?"Start New Game?":confirmAction==3?"Load Saved Game?":"Return to Title?",UI_GOLD);
   if(confirmAction==2){
    uiCenter(91,"Keep hero and items",UI_WHITE);
    uiCenter(104,"Restart the dungeon",UI_WHITE);
   }else uiCenter(94,"Unsaved progress will be lost",UI_WHITE);
   uiCenter(139,"B: cancel  A: Ok",UI_WHITE);
  break;
 case SYSTEM_TITLE:drawTitle();break;
 case TOWN_NPC:drawTownNpc();break;
 }
}
#ifndef HOST_TEST
static ROM_CODE void publishSystemPalette(void){
 static int current;
 static const u8 gains[]={20,26,32,37,42};
 int ui=quickPage==SYSTEM_TITLE?4:(quickPage==INVENTORY||quickPage==TOWN_NPC)?2:quickPage!=FIELD||magicMenu?1:inTown?3:0;
 int mode=ui*5+systemBrightness+1;
 /* Loading publishes its own palette; always restore on requested flips. */
 current=mode;
 volatile u16 *out=(volatile u16*)0x5000000;
 for(int i=0;i<256;i++){
  unsigned value=ui==2?portUiPalette[i]:ui==4?systemPalette[i]:ui==1?portShellPalette[i]:i<168?palette[i]:panelPalette[i-168];
#if HW_FLOOR && CAMPAIGN_NATIVE
  if(ui==3&&i<168)value=townPalette[i];
  if(ui==4)value=titlePage==TITLE_CREDITS&&i==252?0x7fff:nativeFrontPalette[i];
#endif
  if(ui==3){
   if(i==MAP_BRIDGE)value=27|(24<<5)|(15<<10);
   if(i==MAP_NPC_GREEN)value=4|(29<<5)|(7<<10);
   if(i==MAP_ENTRANCE_ORANGE)value=31|(17<<5)|(1<<10);
  }
  if(systemBrightness!=2&&ui!=4){
   unsigned gain=gains[systemBrightness];
   unsigned r=(value&31)*gain>>5,g=(value>>5&31)*gain>>5,b=(value>>10&31)*gain>>5;
   value=(r>31?31:r)|((g>31?31:g)<<5)|((b>31?31:b)<<10);
  }
  out[i]=value;
#if HW_FLOOR
  out[256+i]=value; /* corpse sprites share the palette */
#endif
 }
}
#endif
