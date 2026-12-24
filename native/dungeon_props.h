/* World-space furniture and treads. Iso art is only the shape reference. */
enum { PROP_CHEST=1, PROP_COFFIN, PROP_BARREL, PROP_LAMP, PROP_SWITCH, PROP_CRATE, PROP_BONE_BOOK, PROP_BONE_TOME, PROP_BONE_LEVER, PROP_KING_LEVER, PROP_KING_CRUX1, PROP_KING_CRUX2, PROP_KING_CRUX3, PROP_VILE_BOOK, PROP_VILE_CIRCLE, PROP_VILE_ALTAR, PROP_LAZ_STAND, PROP_VILE_ENTRY, PROP_MUSHROOM_PATCH,
 PROP_SIGN_CHEST, PROP_BLIND_BOOK, PROP_VALOR_BOOK, PROP_VALOR_PEDESTAL,
 PROP_WARLORD_BOOK, PROP_WAR_ARMOR, PROP_WAR_WEAPON, PROP_ZHAR_SHELF,
 PROP_BLOOD_FOUNTAIN, PROP_PURIFYING_FOUNTAIN, PROP_MURKY_FOUNTAIN, PROP_TEAR_FOUNTAIN,
 PROP_BOOKSTAND, PROP_ARMOR_STAND, PROP_WEAPON_RACK };
/* Maximum number of instances per floor, independent of the kind IDs. */
enum { PROP_MAX=32 };
enum { PROP_ANIMATION=4096, CATHEDRAL_FLOORS=4, CAMPAIGN_FLOORS=20 };
typedef struct {short x,z;u8 kind,chestSize;u16 age;} WorldProp;
typedef struct {
 unsigned spent,trapSpent,doorCount,visited;
 u16 doors[24];
 u8 explored[200],dead[10];
 DungeonDrop drops[DROP_LIMIT];
} FloorRecord;
static WorldProp worldProps[PROP_MAX];
static int worldPropCount;
static unsigned spentProps,campaignSeed;
static FloorRecord floorRecords[CAMPAIGN_FLOORS];
static unsigned campaignArchiveBank,campaignArchiveMask;
static ROM_CODE int saveCurrentGame(void);
static ROM_CODE void restoreArchivedFloor(void);

static ROM_CODE void placeWorldProps(void);
static ROM_CODE int propBlocks(int x,int z,int radius);

#if HW_FLOOR && CAMPAIGN_NATIVE
static ROM_CODE void campaignRestoreFinale(void);
static ROM_CODE int approvedTownBlocks(int x,int z,int radius);
#endif
