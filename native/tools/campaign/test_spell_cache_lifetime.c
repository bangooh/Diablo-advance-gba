#include <stdint.h>
#include <assert.h>
#include <stdio.h>
typedef uint8_t u8;typedef uint16_t u16;
#define ROM_CODE
#include "../../magic_defs.h"
#include "../../magic_assets.h"
#include "../../campaign/magic_codec.h"
const u8 magicPixels[3000000]={0};
#define MONSTER_COUNT 4
#define MAGIC_BOLTS 4
#define MAGIC_EFFECTS 4
#define MAGIC_NOVAS 4
#define CAMPAIGN_CACHE_ENTRIES 64
#define CAMPAIGN_AI_SUCC 1
#define CAMPAIGN_AI_COUNSLR 2
#define CAMPAIGN_AI_DIABLO 3
typedef struct {const u8*source;unsigned offset,length;}CampaignImageEntry;
static CampaignImageEntry campaignImages[64];
static unsigned campaignImageCursor;
static unsigned campaignCacheFit(unsigned at,unsigned length){return at;}
static struct {int spell;}magicBolts[4],magicEffects[4];
static struct {int age;}magicNovas[4];
static struct {int health,type;}enemies[4];
static struct {int ai;}monsterTypes[128];
static int magicCasting,magicCastId,magicShield,magicPortal;
static u8 quickSlots[4]={3,25},activeQuickSlot;

static const u8*campaignMagicImage(const MagicFrame*f){return magicPixels;}
#include "../../campaign/spell_cache_lifetime.inc"
static void setup(void){campaignImages[0].source=magicPixels+campaignMagicOffsets[magicClips[ART_BLUEXFR].first];activeQuickSlot=0;campaignUpdateSpellCache();}
int main(void){
 setup();magicEffects[0].spell=SPELL_FLASH;activeQuickSlot=1;campaignUpdateSpellCache();assert(campaignImages[0].source);magicEffects[0].spell=0;campaignUpdateSpellCache();assert(!campaignImages[0].source);
 setup();enemies[0].health=1;enemies[0].type=6;monsterTypes[6].ai=CAMPAIGN_AI_COUNSLR;activeQuickSlot=1;campaignUpdateSpellCache();assert(campaignImages[0].source);enemies[0].health=0;campaignUpdateSpellCache();assert(!campaignImages[0].source);
 setup();magicBolts[0].spell=SPELL_FLASH;activeQuickSlot=1;campaignUpdateSpellCache();assert(campaignImages[0].source);activeQuickSlot=0;magicBolts[0].spell=0;campaignUpdateSpellCache();assert(campaignImages[0].source);
 campaignPrepareFloorSpells();assert(campaignPreviousSpell==-1);
 puts("PASS active effect, projectile, enemy sharing, reselection and deferred eviction");
}
