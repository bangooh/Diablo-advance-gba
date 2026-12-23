/* Port inventory is authoritative; this ROM accepts only its native item save format. */
#include "port_items/src/adapter.h"
static Inventory townInventory;
static SmithStock townStocks[VENDOR_COUNT];
static PremiumRows townPremium;
enum { TOWN_ITEM_POOL=64 };
static Item townDropItems[TOWN_ITEM_POOL];
static u8 townBookLevels[37],townWirtPaid;
static unsigned townShopSeed;
static ROM_CODE unsigned townWeaponDamage(unsigned roll,int bow);
static ROM_CODE int townArmor(void);
static ROM_CODE void townMeleeHit(int,unsigned);
static ROM_CODE void townWeaponHit(int,unsigned,unsigned,unsigned);
static ROM_CODE unsigned townElementRoll(unsigned,int,unsigned);
static ROM_CODE void townKnockback(int,int,int);
static ROM_CODE void townItemTick(void);
static ROM_CODE void townSyncEquipment(void);

static int townPendingSlot;static unsigned townPendingSeed;
static ROM_CODE int townCastValid(void);
static ROM_CODE void townCastCommit(void);

static ItemEffects townEffects;
static u8 armorTier;
static ROM_CODE void townWear(unsigned event);
static ROM_CODE int townMagicDamage(int damage,unsigned spell);
