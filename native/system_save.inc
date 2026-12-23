/* Keep two validated snapshots. The commit byte is written last, so a failed
 * write leaves the previous slot available. Transient attacks/effects reset. */
typedef struct {DungeonDrop townDrops[DROP_LIMIT];Inventory inventory;SmithStock stocks[VENDOR_COUNT];PremiumRows premium;Item drops[TOWN_ITEM_POOL];u8 books[37],wirt;u16 reserved;unsigned seed;} TownItemSave;
typedef struct {
 unsigned version,generation;
 int x,z,yaw,heading,cls,hp,mana,spell,level,kills,shield;
 unsigned random,gold;
 u8 doors[sizeof openDoors];
 Enemy monsters[MONSTER_COUNT];
 u8 belt[10],upgrades[3],slots[4],slot;
 DungeonDrop drops[DROP_LIMIT];
 unsigned dropCount,trapSpent;
 int questComplete;
 u8 map[800];
 u8 brightness,rotation,legacyMapLayout,audioLevels; /* Audio settings occupy the former padding byte. */
 unsigned dungeonSeed,campaignSeed;
 unsigned packedFloor,props;
 FloorRecord floors[CAMPAIGN_FLOORS];
 CampaignHero heroes[3];
 TownItemSave townItems;
 CampaignQuests quests;
 unsigned archiveMask,archiveHashes[CAMPAIGN_FLOORS];
 unsigned checksum;
} __attribute__((may_alias)) SystemSave;
enum {
 SYSTEM_SAVE_VERSION=0x4451383e, SYSTEM_SAVE_COMMIT=0xa7,
 FLASH_BANK_BYTES=65536, FLASH_SECTOR_BYTES=4096
};
_Static_assert(sizeof(SystemSave)+1<=FLASH_BANK_BYTES,"save slot capacity");
#ifdef HOST_TEST
static u8 systemFlash[2*FLASH_BANK_BYTES];
static unsigned flashBank;
static int flashWriteBudget=-1;
static void selectFlashBank(unsigned n){flashBank=n;}
static u8 readFlash(unsigned address){return systemFlash[flashBank*FLASH_BANK_BYTES+address];}
static int canWriteFlash(void){
 if(!flashWriteBudget)return 0;
 if(flashWriteBudget>0)flashWriteBudget--;
 return 1;
}
static int eraseFlashSector(unsigned address){
 if(!canWriteFlash())return 0;
 for(unsigned i=0;i<FLASH_SECTOR_BYTES;i++)systemFlash[flashBank*FLASH_BANK_BYTES+address+i]=255;
 return 1;
}
static int programFlashByte(unsigned address,u8 value){
 if(!canWriteFlash())return 0;
 systemFlash[flashBank*FLASH_BANK_BYTES+address]&=value;
 return readFlash(address)==value;
}
static int isFlash128K(void){return 1;}
#else
__attribute__((used,section(".rodata.systemsave"))) static const char systemFlashId[]="FLASH1M_V103";
#define FLASH_BYTES ((volatile u8*)0x0e000000)
static inline void flashCommand(u8 command){
 FLASH_BYTES[0x5555]=0xaa;FLASH_BYTES[0x2aaa]=0x55;FLASH_BYTES[0x5555]=command;
}
static void selectFlashBank(unsigned bank){flashCommand(0xb0);FLASH_BYTES[0]=bank;}
static inline u8 readFlash(unsigned address){return FLASH_BYTES[address];}
static unsigned readFlashId(void){
 flashCommand(0x90);
 unsigned id=readFlash(0)|(readFlash(1)<<8);
 flashCommand(0xf0);
 return id;
}
static int isFlash128K(void){
 unsigned id=readFlashId();
 /* mGBA auto-detection initially reports Flash512. Bank 1 promotes it
  * to Flash1M. A physical 64 KiB device still fails the second ID check. */
 if(id==0x1b32){
  selectFlashBank(1);
  id=readFlashId();
  if(id==0x09c2||id==0x1362)selectFlashBank(0);
 }
 return id==0x09c2||id==0x1362;
}
/* These routines use IWRAM and the game's existing 16384 Hz timer. */
static __attribute__((noinline)) int waitFlashByte(unsigned address,u8 value,unsigned timeout){
 u16 start=REG(0x04000108);
 do{
  if(readFlash(address)==value&&readFlash(address)==value)return 1;
 }while((u16)(REG(0x04000108)-start)<timeout);
 flashCommand(0xf0);
 return 0;
}
static __attribute__((noinline)) int eraseFlashSector(unsigned address){
 flashCommand(0x80);
 FLASH_BYTES[0x5555]=0xaa;FLASH_BYTES[0x2aaa]=0x55;FLASH_BYTES[address]=0x30;
 return waitFlashByte(address,255,32768);
}
static __attribute__((noinline)) int programFlashByte(unsigned address,u8 value){
 flashCommand(0xa0);FLASH_BYTES[address]=value;
 return waitFlashByte(address,value,820);
}
#endif
/* Saving/loading owns the terrain cache until the operation completes.
 * Generation uses other scratch, never floorCache. may_alias is required for
 * this aligned cache-backed view; both GCC and the GBA Clang compiler support it. */
_Static_assert(sizeof(SystemSave)<=sizeof floorCache,"save scratch exceeds terrain cache");
#define systemSnapshot (*(SystemSave*)(void*)floorCache)
static ROM_CODE void beginSaveScratch(void){waitFlip();floorCached=0;}

#include "campaign/floor_archive.inc"

static ROM_CODE unsigned snapshotHash(unsigned length){
 const u8 *bytes=(const u8*)&systemSnapshot;
 unsigned hash=2166136261u;
 for(unsigned i=0;i<length;i++)hash=(hash^bytes[i])*16777619u;
 return hash;
}
static unsigned systemSaveChecksum(void){return snapshotHash(sizeof(SystemSave)-sizeof(unsigned));}
static ROM_CODE int readSystemSlot(int slot){
 beginSaveScratch();
 selectFlashBank(slot);
 if(readFlash(0)!=SYSTEM_SAVE_COMMIT)return 0;
 u8 *bytes=(u8*)&systemSnapshot;
 for(unsigned i=0;i<sizeof systemSnapshot;i++)bytes[i]=readFlash(1+i);
 int valid=systemSnapshot.version==SYSTEM_SAVE_VERSION&&systemSnapshot.checksum==systemSaveChecksum();
 if(!valid||(unsigned)systemSnapshot.cls>=3)return 0;
 if(systemSnapshot.archiveMask&~((1u<<CAMPAIGN_FLOORS)-1))return 0;
 for(unsigned f=0;f<CAMPAIGN_FLOORS;f++)if((systemSnapshot.archiveMask&(1u<<f))&&archiveHashFlash(f)!=systemSnapshot.archiveHashes[f])return 0;
 for(unsigned q=0;q<16;q++)if(systemSnapshot.quests.state[q]>3)return 0;
 for(unsigned c=0;c<3;c++)if(systemSnapshot.heroes[c].reserved>=64||systemSnapshot.heroes[c].drainFraction>=16)return 0;
 if(systemSnapshot.quests.portalFloor>CAMPAIGN_FLOORS||systemSnapshot.quests.portalX>=80*256||systemSnapshot.quests.portalZ>=80*256)return 0;
 if(systemSnapshot.quests.vileGates>15||systemSnapshot.quests.kingGates>7||systemSnapshot.quests.boneGates>3||systemSnapshot.quests.returnX>=80*256||systemSnapshot.quests.returnZ>=80*256)return 0;
 for(unsigned i=0;i<10;i++)if(systemSnapshot.belt[i]&&!townBeltCode(systemSnapshot.belt[i]))return 0;
 if(!items_valid(&systemSnapshot.townItems.inventory)||systemSnapshot.gold>GOLD_LIMIT||systemSnapshot.townItems.wirt>1)return 0;
 for(unsigned i=0;i<VENDOR_COUNT;i++)if(!vendor_valid(i,&systemSnapshot.townItems.stocks[i]))return 0;
 if(!premium_valid(&systemSnapshot.townItems.stocks[1],&systemSnapshot.townItems.premium))return 0;
 for(unsigned i=0;i<37;i++)if(systemSnapshot.townItems.books[i]>15)return 0;
 for(unsigned i=0;i<DROP_LIMIT;i++){unsigned kind=systemSnapshot.drops[i].kind;if(kind>=8&&(kind-8>=TOWN_ITEM_POOL||!item_valid(&systemSnapshot.townItems.drops[kind-8])))return 0;}

 for(unsigned f=0;f<CAMPAIGN_FLOORS;f++)for(unsigned i=0;i<DROP_LIMIT;i++){unsigned k=systemSnapshot.floors[f].drops[i].kind;if(k>=8&&(k-8>=TOWN_ITEM_POOL||!item_valid(&systemSnapshot.townItems.drops[k-8])))return 0;}
 for(unsigned c=0;c<3;c++){
  const CampaignHero*h=&systemSnapshot.heroes[c];
  if(h->level<1||h->level>50||h->points>245||h->completion>3||h->hpQ6<64||h->hpQ6>=64000||h->manaQ6>=64000)return 0;
  if(h->experience<campaignExperience[h->level-1]||(h->level<50&&h->experience>=campaignExperience[h->level]))return 0;
  for(unsigned k=0;k<4;k++)if(h->stats[k]>campaignLimits[c][k])return 0;
 }
 for(unsigned i=0;i<MONSTER_COUNT;i++)if(systemSnapshot.monsters[i].type>=sizeof monsterTypes/sizeof monsterTypes[0]||systemSnapshot.monsters[i].state>SPECIAL)return 0;
 if((systemSnapshot.packedFloor&31)>=CAMPAIGN_FLOORS||((systemSnapshot.packedFloor>>5)&3)>2||(systemSnapshot.packedFloor&~0x17fu))return 0;
 return valid
  &&(unsigned)systemSnapshot.cls<3&&(unsigned)systemSnapshot.spell<SKILL_SLOT_COUNT
  &&systemSnapshot.slot<4&&systemSnapshot.rotation<3&&systemSnapshot.brightness<5&&systemSnapshot.legacyMapLayout<2
  &&(unsigned)systemSnapshot.x<80*256&&(unsigned)systemSnapshot.z<80*256;
}
static ROM_CODE int lastSystemSlot(void){
 int first=readSystemSlot(0);
 int alive=first&&systemSnapshot.hp>0;
 unsigned generation=first?systemSnapshot.generation:0;
 /* Prefer a playable save. Preserve the newest legacy death if it is all we have. */
 if(readSystemSlot(1)){
  int otherAlive=systemSnapshot.hp>0;
  if(!first||otherAlive>alive||(otherAlive==alive&&(int)(systemSnapshot.generation-generation)>0))return 1;
 }
 return first&&readSystemSlot(0)?0:-1;
}
static ROM_CODE int writeSystemSlot(unsigned slot){
#ifndef HOST_TEST
 u16 ime=REG(0x04000208);
 REG(0x04000208)=0;
 audioSuspend();
#endif
 selectFlashBank(slot);
 int ok=1;
 for(unsigned address=0;ok&&address<ARCHIVE_END;address+=FLASH_SECTOR_BYTES)
  ok=eraseFlashSector(address);
 const u8 *bytes=(const u8*)&systemSnapshot;
 for(unsigned i=0;ok&&i<sizeof systemSnapshot;i++)
  if(bytes[i]!=255||readFlash(i+1)!=255)ok=programFlashByte(i+1,bytes[i]);
 for(unsigned i=0;ok&&i<sizeof systemSnapshot;i++)ok=readFlash(i+1)==bytes[i];
 if(ok)ok=archiveWrite(slot);
 if(ok)ok=programFlashByte(0,SYSTEM_SAVE_COMMIT);
 selectFlashBank(0);
#ifndef HOST_TEST
 audioResume();
 REG(0x04000208)=ime;
#endif
 return ok;
}
static ROM_CODE int saveCurrentGame(void){
 if(playerHealth<=0||!isFlash128K())return 0;
 int old=lastSystemSlot();
 unsigned generation=old<0?1:systemSnapshot.generation+1;
 unsigned mask=0,hashes[CAMPAIGN_FLOORS]={0};
 archiveCopySource=archiveOverride=0;
 if(old>=0&&campaignArchiveBank&&systemSnapshot.campaignSeed==campaignSeed){
  mask=systemSnapshot.archiveMask;archiveCopySource=old+1;
  for(unsigned f=0;f<CAMPAIGN_FLOORS;f++)hashes[f]=systemSnapshot.archiveHashes[f];
 }
 if(!inTown){archiveCapture();archiveOverride=dungeonFloorNumber+1;mask|=1u<<dungeonFloorNumber;hashes[dungeonFloorNumber]=archiveHashBytes(archiveScratch,ARCHIVE_FLOOR_BYTES);}
 u8 *clear=(u8*)&systemSnapshot;
 for(unsigned i=0;i<sizeof systemSnapshot;i++)clear[i]=0;
 SystemSave *s=&systemSnapshot;
 s->quests=campaignQuests;s->archiveMask=mask;
 for(unsigned f=0;f<CAMPAIGN_FLOORS;f++)s->archiveHashes[f]=hashes[f];
 s->version=SYSTEM_SAVE_VERSION;s->generation=generation;
 s->x=px;s->z=pz;s->yaw=yaw;s->heading=heading;s->cls=playerClass;
 s->hp=playerHealth;s->mana=magicMana;s->spell=magicSelected;s->level=1;
 s->kills=kills;s->shield=shieldEquipped;s->random=rng;s->gold=purse;
 s->dropCount=dungeonDropCount;s->trapSpent=trapSpent;s->questComplete=patrolComplete;
 s->slot=activeQuickSlot;s->rotation=dpadRotation;s->brightness=systemBrightness;
 for(int i=0;i<800;i++){s->doors[i]=openDoors[i];s->map[i]=exploredMap[i];}
 for(int i=0;i<MONSTER_COUNT;i++)s->monsters[i]=enemies[i];
 for(int i=0;i<10;i++)s->belt[i]=belt[i];
 for(int i=0;i<3;i++)s->upgrades[i]=equippedUpgrade[i];
 for(int i=0;i<4;i++)s->slots[i]=quickSlots[i];
 for(int i=0;i<DROP_LIMIT;i++)s->drops[i]=dungeonDrops[i];
 s->audioLevels=1+musicVolume+11*soundVolume;
 s->dungeonSeed=dungeonSeed;s->campaignSeed=campaignSeed;
 s->packedFloor=dungeonFloorNumber|(campaignDifficulty<<5)|(inTown?0x100:0);s->props=spentProps;
 for(int i=0;i<CAMPAIGN_FLOORS;i++)s->floors[i]=floorRecords[i];
 for(unsigned c=0;c<3;c++){
  s->heroes[c]=campaignHeroes[c];
  if(!s->heroes[c].level){s->heroes[c]=(CampaignHero){.hpQ6=(c==0?70:c==1?45:30)*64,.manaQ6=c==0?640:c==1?1440:4480,.level=1};for(unsigned k=0;k<4;k++)s->heroes[c].stats[k]=campaignInitial[c][k];}
 }
 for(unsigned i=0;i<DROP_LIMIT;i++)s->townItems.townDrops[i]=townFloorDrops[i];
 s->townItems.reserved=(campaignWaterQuestState&3)|(questWorldVersion<<2);
 s->townItems.inventory=townInventory;s->townItems.premium=townPremium;s->townItems.seed=townShopSeed;s->townItems.wirt=townWirtPaid;
 for(unsigned i=0;i<VENDOR_COUNT;i++)s->townItems.stocks[i]=townStocks[i];
 for(unsigned i=0;i<TOWN_ITEM_POOL;i++)s->townItems.drops[i]=townDropItems[i];
 for(unsigned i=0;i<37;i++)s->townItems.books[i]=townBookLevels[i];
 s->checksum=systemSaveChecksum();
 unsigned target=old==0?1:0;int ok=writeSystemSlot(target);
 if(ok){campaignArchiveBank=target+1;campaignArchiveMask=mask;}
#if HW_FLOOR && CAMPAIGN_NATIVE
 campaignResetImages();
#endif
 return ok;
}
static ROM_CODE void rememberFloor(void);
static ROM_CODE void revisitFloor(void);
static ROM_CODE int loadCurrentGame(void){
 if(!isFlash128K())return 0;
 int slot=lastSystemSlot();
 selectFlashBank(0);
 if(slot<0)return 0;
 const SystemSave *s=&systemSnapshot;
 campaignArchiveBank=slot+1;campaignArchiveMask=s->archiveMask;
 campaignQuests=s->quests;
 questWorldVersion=(s->townItems.reserved>>2)&3;
 if(!questWorldVersion&&!campaignQuests.state[6])campaignQuests.state[6]=item_seed(s->campaignSeed^0x51524731u)%3!=0;
 dungeonSeed=s->dungeonSeed;campaignSeed=s->campaignSeed;
 dungeonFloorNumber=s->packedFloor&31;campaignDifficulty=(s->packedFloor>>5)&3;inTown=(s->packedFloor&0x100)!=0;builtDungeonFloor=-2;
 for(int i=0;i<CAMPAIGN_FLOORS;i++)floorRecords[i]=s->floors[i];
 reset();spentProps=s->props;trapSpent=s->trapSpent;
 for(int i=0;i<800;i++){openDoors[i]=s->doors[i];exploredMap[i]=s->map[i];}
 for(int i=0;i<MONSTER_COUNT;i++)enemies[i]=s->monsters[i];
 for(int i=0;i<DROP_LIMIT;i++)dungeonDrops[i]=s->drops[i];
 dungeonDropCount=s->dropCount;
 int recover=s->hp<=0;
 int returnToTown=recover&&TOWN_ENABLED&&!inTown;
 if(returnToTown){
  /* A manual save may predate rememberFloor(). Keep the active floor and its
   * Flash archive, then spawn safely in town without writing either bank. */
  rememberFloor();
  inTown=1;dungeonFloorNumber=0;dungeonSeed=campaignSeed;
  reset();
 }
 if(!recover){px=s->x;pz=s->z;fx=px*256;fz=pz*256;yaw=s->yaw;heading=s->heading;}
 campaignWaterQuestState=s->townItems.reserved&3;
 playerClass=s->cls;playerHealth=s->hp;magicMana=s->mana;magicSelected=s->spell;magicLevel=1;
 for(unsigned c=0;c<3;c++)campaignHeroes[c]=s->heroes[c];
#if HW_FLOOR && CAMPAIGN_NATIVE
 campaignApplyHero();
#endif
 kills=s->kills;shieldEquipped=s->shield;rng=s->random;purse=s->gold;
 patrolComplete=s->questComplete;
 activeQuickSlot=s->slot;dpadRotation=s->rotation;systemBrightness=s->brightness;
 unsigned music=5,sound=5;
 if(s->audioLevels&&s->audioLevels<=121){music=(s->audioLevels-1)%11;sound=(s->audioLevels-1)/11;}
 musicVolume=music;soundVolume=sound;
#ifndef HOST_TEST
 audioApplyLevels();
#endif
#if HW_FLOOR && CAMPAIGN_NATIVE
 campaignRestoreFinale();
 campaignWarmMonsters();
 campaignPrepareMonsterColors();
#endif
 for(int i=0;i<10;i++)belt[i]=s->belt[i];
 for(int i=0;i<3;i++)equippedUpgrade[i]=s->upgrades[i];
 for(int i=0;i<4;i++)quickSlots[i]=s->slots[i];
 for(unsigned i=0;i<DROP_LIMIT;i++)townFloorDrops[i]=s->townItems.townDrops[i];
 if(returnToTown)revisitFloor();
 townInventory=s->townItems.inventory;townPremium=s->townItems.premium;townShopSeed=s->townItems.seed;townWirtPaid=s->townItems.wirt;
 for(unsigned i=0;i<VENDOR_COUNT;i++)townStocks[i]=s->townItems.stocks[i];
 for(unsigned i=0;i<TOWN_ITEM_POOL;i++)townDropItems[i]=s->townItems.drops[i];
 for(unsigned i=0;i<37;i++)townBookLevels[i]=s->townItems.books[i];
 townSyncEquipment();playerHealth=recover?PLAYER_MAX_HP:s->hp;magicMana=s->mana;campaignApplyHero();
 syncQuickSpells();floorCached=0;
 if(!inTown)questAfterRestore();
 if(recover)showPickup(inTown?"REVIVED IN TOWN":"REVIVED");
 return 1;
}
