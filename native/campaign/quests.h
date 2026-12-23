/* Native quest IDs and random groups from pinned quests.c. */
typedef struct {u8 state[16],stage[16];u16 visited;u8 bannerTold,kingTold;u16 returnX,returnZ;u8 boneGates,kingGates,vileGates;u16 rewardX,rewardZ,portalX,portalZ;u8 portalFloor;} CampaignQuests;
static CampaignQuests campaignQuests;
static u16 campaignAnvilCell,campaignWaterEntry,campaignBoneOrigin,campaignKingOrigin;
static u8 campaignRegionRequest;
/* The low two bits of TownItemSave.reserved already hold the well state.
 * Bit 2 enables native quest rooms. Bit 3 appends extra furnishings.
 * Keep bit 2 set on new worlds so an older room-aware reader still
 * recognises its map layout. Existing saves keep their original flags. */
static u8 questWorldVersion;
static u16 campaignRelicOrigin,campaignWarlordOrigin,campaignButcherOrigin,campaignBannerOrigin;
static int questNativeRooms(void){return questWorldVersion&1;}
static int questWounded(void){return campaignQuests.state[6]==1||campaignQuests.state[6]==2;}
static ROM_CODE void questActors(void);
static ROM_CODE void questAfterRestore(void);
static ROM_CODE void questProps(void);
static ROM_CODE int questReserved(int x,int z);
static ROM_CODE int questTalk(void);
static ROM_CODE int questUse(int index);
static ROM_CODE void questRebuildRoom(void);
static void addWorldProp(int x,int z,int kind);
static ROM_CODE void campaignWaterPopulation(void);
static ROM_CODE void campaignBonePopulation(void);
static ROM_CODE void campaignPrepareBone(void);
static ROM_CODE void campaignPrepareKing(void);
static ROM_CODE void campaignKingPopulation(void);
static ROM_CODE void campaignQuestRewards(void);
static ROM_CODE void campaignPrepareVile(void);
static ROM_CODE void campaignVilePopulation(void);
static ROM_CODE void campaignQuestStep(void);
static ROM_CODE int campaignQuestProtected(int);
static ROM_CODE int campaignPortalCreate(int,int);
static ROM_CODE void campaignRestorePortal(void);
static ROM_CODE void campaignQuestKilled(int);
static ROM_CODE void campaignQuestInit(unsigned);
static ROM_CODE void campaignQuestEnter(void);
static ROM_CODE int campaignQuestContact(unsigned);
static ROM_CODE int campaignQuestCount(void);
static ROM_CODE int campaignQuestAt(unsigned);
static ROM_CODE int townFreeDropRecord(void);
