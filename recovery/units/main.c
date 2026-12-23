#include "assets.h"
/* HW_FLOOR (full-width GBA build only): hardware affine floor, hwfloor.inc. */
#if !defined(HW_FLOOR) || defined(HOST_TEST) || (defined(TERRAIN_XSTEP) && TERRAIN_XSTEP > 1)
#undef HW_FLOOR
#define HW_FLOOR 0
#endif
#ifndef CAMERA_OCCLUSION_HIDE
#define CAMERA_OCCLUSION_HIDE 0
#endif
#ifndef HW_WALL_STRIPS
#define HW_WALL_STRIPS 0
#endif
#ifndef HW_DOOR_HIDE
#define HW_DOOR_HIDE 0
#endif
#if HW_FLOOR
/* Colour 0 is transparent over the hardware floor: content black is 167. */
#define shades shadesSource
#include "shades.h"
#undef shades
static u8 shades[16][256];
#define CONTENT_BLACK 167
#else
#include "shades.h"
#define CONTENT_BLACK 0
#endif
#include "panel_assets.h"
#define dungeonCells baseDungeonCells
#define dungeonPieces baseDungeonPieces
#define dungeonFloor baseDungeonFloor
#include "dungeon_map.h"
#undef dungeonCells
#undef dungeonPieces
#undef dungeonFloor
#if HW_FLOOR && CAMPAIGN_NATIVE
#if COMBAT_ROWS
#include "build/combat_monsters.h"
#else
#include "campaign/monster_assets.h"
#endif
#else
#include "monster_assets.h"
#endif
#include "foot_contacts.h"
#include "sprite_bounds.h"
#include "ranged_assets.h"
#include "system_art.h"
#define VISIBILITY_RADIUS (VISIBILITY_TILES*256)
#define VISIBILITY_RADIUS_SQ (VISIBILITY_RADIUS*VISIBILITY_RADIUS)
#define AWARENESS_TILES 10
#define AWARENESS_RADIUS (AWARENESS_TILES*256)
#define AWARENESS_RADIUS_SQ (AWARENESS_RADIUS*AWARENESS_RADIUS)
#define REG(a) (*(volatile u16*)(a))
#ifdef HOST_TEST
#define FAST_DATA
#else
#define FAST_DATA __attribute__((section(".iwram_data"),aligned(4)))
#endif
static const u8 *dungeonCells FAST_DATA=baseDungeonCells;
static const u16 *dungeonPieces FAST_DATA=baseDungeonPieces;
static const u8 *dungeonFloor FAST_DATA=baseDungeonFloor;
#include "profiling.h"
#ifdef HOST_TEST
#define ROM_CODE __attribute__((noinline))
#else
#define ROM_CODE __attribute__((section(".romtext"),noinline))
#endif
/* Cold IWRAM code that the full-width build moves to ROM to make room. */
#if defined(TERRAIN_XSTEP) && TERRAIN_XSTEP > 1
#define FULL_WIDTH_ROM_CODE
#else
#define FULL_WIDTH_ROM_CODE ROM_CODE
#endif
#ifndef HOST_TEST
/* The main loop requests a page flip and the VBlank IRQ performs it, so the
 * next frame's update and off-screen terrain build overlap the VBlank wait.
 * Anything that writes the new back buffer calls waitFlip() first. */
static volatile u16 flipPending,flipDisplay;
static inline void waitFlip(void){while(flipPending){}}
#if HW_FLOOR
static void hwFlip(int page,int floorOn);
static void uiInventoryFlip(int floorOn);
static void hwVBlank(void);
/* Set when a page's bottom panel was redrawn: only then is it copied. */
static volatile u8 hwPanelDirty[2] FAST_DATA={1,1};
#define HW_PANEL_DIRTY(page) (hwPanelDirty[page]=1)
/* Drawing that reaches row 112 or below marks the page being drawn. */
#define HW_PANEL_TOUCH(bottom) do{if((bottom)>=112)hwPanelDirty[fb==hwPages[1]]=1;}while(0)
#else
#define HW_PANEL_DIRTY(page) ((void)0)
#define HW_PANEL_TOUCH(bottom) ((void)0)
#endif
#else
static inline void waitFlip(void){}
#define HW_PANEL_DIRTY(page) ((void)0)
#define HW_PANEL_TOUCH(bottom) ((void)0)
#endif
#include "audio.inc"
#ifdef HOST_TEST
static int recip[4096];
#else
#include "campaign/reciprocal.h"
#endif
static volatile u16 *fb;
static int px,pz,fx,fz,yaw,heading,travel,moving;
static int attackTime,attackActive,attackHit,flash,prevKeys,hits;
static int aNeedsRelease;
static int meleeLock,meleeSwingTarget;
static int chaseWaypointX,chaseWaypointZ,chaseWaypointActive;
static int campaignDifficulty,dungeonFloorNumber;
static int inTown;
enum { TOWN_VISIBILITY_TILES=8,TOWN_VISIBILITY_RADIUS=8*256,TOWN_VISIBILITY_RADIUS_SQ=8*256*8*256 };
#if HW_FLOOR && CAMPAIGN_NATIVE
#include "campaign/town_assets.h"
#include "campaign/town_collision.h"
#include "campaign/town_layout.inc"
#define TOWN_ENABLED 1
#else
#define TOWN_ENABLED 0
#endif
static ROM_CODE void drawTownGeometry(void);
static ROM_CODE void drawTownScenery(void);
static ROM_CODE void drawTownActors(void);
static int playerClass; /* 0 Warrior, 1 Rogue, 2 Sorcerer. */
static u8 equippedUpgrade[3];
enum {
 PLAYER_MAX_HP = 70,
 PLAYER_MAX_MANA = 300*64,
 MEDITATION_SECONDS = 150,
 MEDITATION_TIME = MEDITATION_SECONDS*16384,
 BLOCK_IMPACT_TIME = 2458,
 SHIELD_BLOCK_CHANCE = 50,
 FRENZY_TIME = 15*16384,
 FRENZY_HP_COST = (PLAYER_MAX_HP*50+50)/100,
 STAFF_ATTACK_FRAMES = 16,
 STAFF_IMPACT_FRAME = 12
};
#include "campaign/port_item_state.h"
#include "campaign/progress.h"
#include "campaign/quests.h"
static int shieldEquipped, blockImpact, blockCasterTest;
static unsigned campaignRecoveryTicks;
static unsigned frenzyTime;
static unsigned frenzyAttackHalfTick;
static unsigned meditationTime, meditationManaCarry;
static unsigned trapSpent, trapNotice;
#ifdef HOST_TEST
static int divi(int a,int b){return a/b;}
#else
static int divi(int a,int b){register int r0 __asm__("r0")=a;register int r1 __asm__("r1")=b;__asm__ volatile("swi 0x060000":"+r"(r0),"+r"(r1)::"r2","r3");return r0;}
#endif
static unsigned root(unsigned n){unsigned r=0,b=1u<<30;while(b>n)b>>=2;while(b){if(n>=r+b){n-=r+b;r=(r>>1)+b;}else r>>=1;b>>=2;}return r;}
static ROM_CODE void drawGroundCorpses(void);
static ROM_CODE void drawWorldProps(void);
static __attribute__((noinline,target("thumb"))) void buildSceneOcclusion(void);
static int sceneOcclusionReady;
/* Terrain culling uses farthest depth only while building the floor.
 * The fixed-view sprite pass can then reuse these 105 cells for minima. */
static u16 sceneOcclusion[15*7];
#include "camera.h"
static ROM_CODE int environmentBlocks(int x,int z,int radius);
#if HW_FLOOR && CAMPAIGN_NATIVE
#include "campaign/native_map.h"
#endif
static int campaignArtFloor(void){return dungeonFloorNumber==16?8:dungeonFloorNumber==17?4:dungeonFloorNumber>=18?0:dungeonFloorNumber;}
static int currentRegion(void){return campaignArtFloor()/4+1;}
static int doorAlongX(int cell){
#if HW_FLOOR && CAMPAIGN_NATIVE
 if(campaignArtFloor()>=4)return campaignDoorOrientation(currentRegion(),dungeonPieces[cell])==2;
#endif
 return dungeonPieces[cell]==46;
}
static int nativeLampPiece(int piece){return !inTown&&campaignArtFloor()<4&&piece==270;}
#include "terrain.inc"
static int dungeonFloorVariant(int index);
#if HW_WALL_STRIPS
static void hwWallsBegin(void);
#endif
#include "floor.inc"
#if HW_FLOOR
#include "hwfloor.inc"
#endif
static ROM_CODE void campaignLoadingBegin(void);
static ROM_CODE void campaignLoadingStep(unsigned,const char*);
static ROM_CODE void campaignLoadingEnd(void);
#if HW_FLOOR && CAMPAIGN_NATIVE
static ROM_CODE void campaignPrepareMonsterColors(void);
#endif
#include "dungeon_generation.inc"
#if HW_FLOOR && CAMPAIGN_NATIVE
#include "campaign/runtime.inc"
#include "campaign/render.inc"
#include "campaign/monster_decode.inc"
#else
#define rangedImage(sp) (rangedPixels+(sp)->offset)
#endif
#include "environment_layout.inc"
static int magicEnemyFrozen(int i);
static ROM_CODE int magicEnemyDestination(int i,int*x,int*z);
static ROM_CODE int magicEnemyStrike(int i,int damage);
static ROM_CODE void damageHero(int damage,int fromX,int fromZ);
static ROM_CODE void damageHeroElement(int damage,int fromX,int fromZ);
static ROM_CODE int damageHeroApply(int damage,int fromX,int fromZ,int physical);
#if HW_FLOOR && CAMPAIGN_NATIVE
static ROM_CODE int campaignWeaponFrame(unsigned count);
#endif
static int enemyTestCast(int x,int z,int targetX,int targetZ,int damage);
static ROM_CODE void drawMagicCaster(int shadowOnly);
static ROM_CODE void recordDungeonKill(int index);
static ROM_CODE int propBlocks(int x,int z,int radius);
static ROM_CODE int playerCanTarget(int i,int distanceSquared);
#include "monsters.inc"
#include "projectiles.inc"
#include "magic.inc"
#if HW_FLOOR && CAMPAIGN_NATIVE
#include "campaign/hostile.inc"
#include "campaign/progress.inc"
#include "campaign/item_combat.inc"
#include "campaign/attack_timing.inc"
#endif
static int magicEnemyFrozen(int i){return stoneTicks[i]!=0||campaignQuestProtected(i);}
static ROM_CODE int magicEnemyDestination(int i,int*x,int*z){int t=magicGolemTarget(enemies[i].x,enemies[i].z,distanceSq(enemies[i].x,enemies[i].z,px,pz));if(t<0)return 0;*x=magicEffects[t].x;*z=magicEffects[t].z;return 1;}
static ROM_CODE int magicEnemyStrike(int i,int damage){
 Enemy *enemy=&enemies[i];
 int target=magicGolemTarget(enemy->x,enemy->z,distanceSq(enemy->x,enemy->z,px,pz));
 if(target>=0&&distanceSq(enemy->x,enemy->z,magicEffects[target].x,magicEffects[target].z)<360*360){
  magicEffects[target].hp-=damage;flash=2200;return 1;
 }
 if(damageHeroApply(damage,enemy->x-px,enemy->z-pz,1)){
#if HW_FLOOR && CAMPAIGN_NATIVE
  CampaignHero*h=&campaignHeroes[playerClass];
  if(enemy->type==CAMPAIGN_MONSTER_BLACK_DEATH&&h->hpQ6>64){h->hpQ6-=64;campaignApplyHero();}
  if(townEffects.special_flags&ITEM_THORNS)hurtEnemy(i,(1+item_seed(logicTicks^((i+1)*0x4a71u))%3)*64);
#endif
 }
 return 1;
}
#if HW_FLOOR && CAMPAIGN_NATIVE
static ROM_CODE void campaignStartRecovery(int block){
 /* Damage and shield durability are handled by the caller. */
 if(campaignRecoveryTicks||attackActive)return;
 campaignRecoveryTicks=campaignRecoveryDuration(block);
 blockImpact=block?(int)campaignRecoveryTicks:0;
 /* Reset pending actions only when starting a new recovery. */
 attackActive=attackTime=attackHit=magicCasting=townPendingSlot=0;
 meleeSwingTarget=-1;
 if(barrageShotsLeft)finishBarrage();
}
#endif
static ROM_CODE int damageHeroApply(int damage,int fromX,int fromZ,int physical){
 if(playerHealth<=0||damage<=0)return 0;
 meditationTime=0;
#if HW_FLOOR && CAMPAIGN_NATIVE
 if(shieldEquipped&&!campaignRecoveryTicks&&!moving&&!magicCasting&&
    (townEffects.usable&(1u<<EQUIP_SHIELD))&&!(townEffects.weapon_flags&ITEM_BOW)){
#else
 if(!playerClass&&shieldEquipped){
#endif
  int forward=fromX*sine[heading]+fromZ*sine[(heading+64)&255];
  int side=fromX*sine[(heading+64)&255]-fromZ*sine[heading];
  if(forward>0&&absi(side)<=forward&&randomN(100)<SHIELD_BLOCK_CHANCE){
#if HW_FLOOR && CAMPAIGN_NATIVE
   campaignStartRecovery(1);
#else
   blockImpact=BLOCK_IMPACT_TIME;
#endif
   townWear(2);
   return 0;
  }
 }
 if(physical){
  damage+=townEffects.damage_taken;if(damage<1)damage=1;
#if HW_FLOOR && CAMPAIGN_NATIVE
  if(damage>=campaignHeroes[playerClass].level)campaignStartRecovery(0);
#endif
 }
 townWear(3);int dealt=magicAbsorb(damage);
#if !defined(QUARTER_R32_TEST) || !QUARTER_R32_TEST
 playerHealth-=dealt;
#endif
 if(dealt)audioPlay(playerClass==1?AUDIO_HURT_ROGUE:playerClass==2?AUDIO_HURT_SORCERER:AUDIO_HURT,AUDIO_COMBAT);
 if(playerHealth<=0){playerHealth=0;campaignRecoveryTicks=blockImpact=0;frenzyTime=0;}
 flash=2200;return 1;
}
#if HW_FLOOR && CAMPAIGN_NATIVE
static ROM_CODE void campaignRhinoImpact(int i){
 Enemy*m=&enemies[i];const MonsterType*t=&monsterTypes[m->type];
 unsigned lo=campaignMonsterChargeMin[m->type],hi=campaignMonsterChargeMax[m->type],power=lo+randomN(hi-lo+1);
 if(campaignDifficulty==1)power=2*(power+2);else if(campaignDifficulty==2)power=4*power+6;
 int tx=px,tz=pz,golem=magicEnemyDestination(i,&tx,&tz),chance=t->hit+2*(t->level-1)+30-townArmor()-townEffects.stats[2]/5;if(chance<15)chance=15;
 if((int)randomN(100)<chance)magicEnemyStrike(i,power);
 if(!golem&&playerHealth>0){int x=px+sine[m->heading],z=pz+sine[(m->heading+64)&255];
  if(!occupied(x,z,i)&&!propBlocks(x,z,40)&&terrainPath(px,pz,x,z,40)){px=x;pz=z;fx=x*256;fz=z*256;}
  attackActive=attackTime=attackHit=magicCasting=0;meleeLock=meleeSwingTarget=-1;
 }
}
#endif
static ROM_CODE void damageHero(int damage,int fromX,int fromZ){damageHeroApply(damage,fromX,fromZ,1);}
static ROM_CODE void damageHeroElement(int damage,int fromX,int fromZ){damageHeroApply(damage,fromX,fromZ,0);}
static void beginFrenzy(void){
 if(playerHealth<=0)return;
 if(playerHealth<=FRENZY_HP_COST){magicMessage=5;return;}
 magicMessage=0;
#if !defined(QUARTER_R32_TEST) || !QUARTER_R32_TEST
 playerHealth-=FRENZY_HP_COST;
#endif
 frenzyTime=FRENZY_TIME;
}
static ROM_CODE void beginMeditation(void){
 if(playerHealth<=0)return;
 if(magicMana>=PLAYER_MAX_MANA){magicMessage=9;return;}
 magicMessage=0;
 meditationTime=MEDITATION_TIME;
 meditationManaCarry=0;
}
static ROM_CODE void advanceMeditation(unsigned dt){
 if(!meditationTime)return;
 unsigned elapsed=meditationTime<dt?meditationTime:dt;
 meditationTime-=elapsed;
 unsigned units=meditationManaCarry+elapsed*PLAYER_MAX_MANA;
 int recovered=divi(units,MEDITATION_TIME);
 meditationManaCarry=units-recovered*MEDITATION_TIME;
 magicMana+=recovered;
 if(magicMana>=PLAYER_MAX_MANA){
  magicMana=PLAYER_MAX_MANA;
  meditationTime=0;
 }
}
static ROM_CODE void beginBarrage(void){
 if(playerHealth<=0)return;
 if(playerHealth<=BARRAGE_HP_COST){magicMessage=5;return;}
 int target=aimRanged();
 if(target<0){magicMessage=4;return;}
#if !defined(QUARTER_R32_TEST) || !QUARTER_R32_TEST
 playerHealth-=BARRAGE_HP_COST;
#endif
 magicMessage=0;
 barrageTarget=target;barrageShotsLeft=BARRAGE_ARROWS;barrageUntilShot=BARRAGE_RELEASE;
}
/* Original test layouts on walkable L1 cells. */
static const short legacyTrapTiles[][2]={{40,26},{43,30},{38,35}};
static short trapTiles[3][2] FAST_DATA={{40,26},{43,30},{38,35}};
enum {
 TRAP_COUNT=sizeof(trapTiles)/sizeof(*trapTiles),
 TRAP_DISARM_RANGE=256,
 TRAP_TRIGGER_RANGE=90,
 TRAP_DAMAGE=8,
 TRAP_RED=162
};
static ROM_CODE void placeDungeonTraps(void){
 if(inTown||dungeonFloorNumber>=16){for(int i=0;i<TRAP_COUNT;i++)trapTiles[i][0]=trapTiles[i][1]=-100;return;}
 if(!dungeonSeed){
  for(int i=0;i<TRAP_COUNT;i++){trapTiles[i][0]=legacyTrapTiles[i][0];trapTiles[i][1]=legacyTrapTiles[i][1];}
  return;
 }
 int count=0,sx=dungeonSpawnX>>8,sz=dungeonSpawnZ>>8;
 unsigned seed=dungeonSeed;
 int offset=rnd(&seed)%6400;
 for(int n=0;n<6400&&count<TRAP_COUNT;n++){
  int at=(n+offset)%6400,x=at%80,z=at/80;
  int ds=(x-sx)*(x-sx)+(z-sz)*(z-sz);
  if(ds<25||ds>121||dungeonCells[at]!=1||(questNativeRooms()&&questReserved(x,z)))continue;
  trapTiles[count][0]=x;trapTiles[count++][1]=z;
 }
 for(int i=count;i<TRAP_COUNT;i++)trapTiles[i][0]=trapTiles[i][1]=-100;
}
static ROM_CODE void updateTraps(unsigned dt){
 trapNotice=trapNotice>dt?trapNotice-dt:0;
 if(playerHealth<=0)return;
 for(int i=0;i<TRAP_COUNT;i++){
  if((trapSpent&(1u<<i))||trapTiles[i][0]<0)continue;
  int x=trapTiles[i][0]*256+128,z=trapTiles[i][1]*256+128;
  int distance=distanceSq(px,pz,x,z);
  if(playerClass==1){
   if(distance<=TRAP_DISARM_RANGE*TRAP_DISARM_RANGE&&clearShot(px,pz,x,z)){
    trapSpent|=1u<<i;
    trapNotice=16384;
   }
  }else if(distance<=TRAP_TRIGGER_RANGE*TRAP_TRIGGER_RANGE&&clearShot(px,pz,x,z)){
   trapSpent|=1u<<i;
   damageHero((townEffects.special_flags&ITEM_HALF_TRAP)?TRAP_DAMAGE/2:TRAP_DAMAGE,0,0);
   audioPlay(AUDIO_TRAP,AUDIO_WORLD);
  }
 }
}
typedef struct {int x,y,d;} Point;
static Point project(int x,int y,int z){
 int dx=x-px,dz=z-pz,s=sine[yaw&255],c=sine[(yaw+64)&255];
 int side=(dx*c-dz*s)>>8,fw=(dx*s+dz*c)>>8,d=cameraDepth(fw,y);
 if(inTown){
  int den=CAMERA_ACTIVE_DEPTH*CAMERA_PITCH_UNIT+fw*CAMERA_PITCH_Z-y*CAMERA_PITCH_Y;
  if(den<64*CAMERA_PITCH_UNIT)den=64*CAMERA_PITCH_UNIT;
  int rise=fw*CAMERA_PITCH_Y+y*CAMERA_PITCH_Z;
  Point p={CAMERA_CENTER_X+cameraTownOffset(side*CAMERA_PITCH_UNIT,den),
           GROUND_Y-cameraTownOffset(rise,den),d};return p;
 }
 int inv=d==1?65536:d<4096?recip[d]:divi(65536,d);
 Point p={CAMERA_CENTER_X+cameraScreenOffsetRecip(side,inv),
          GROUND_Y-cameraScreenOffsetRecip(cameraRise(fw,y),inv),d};return p;
}
static int spriteScale(int depth){return divi(49*CAMERA_FOCAL*256,10*CAMERA_FOCAL_UNIT*depth);}
/* A vertical actor becomes nearer towards its head under the pitched camera.
 * Compare the wall depth on the same screen ray, not the actor's foot depth. */
static int actorDepthNumerator;
static void setActorDepth(int depth){
 actorDepth=depth;
#if !CAMERA_UPRIGHT_WALLS
 int forward=divi((depth-CAMERA_ACTIVE_DEPTH)*CAMERA_PITCH_UNIT,CAMERA_PITCH_Z);
 actorDepthNumerator=CAMERA_FOCAL*CAMERA_PITCH_Z*depth
  +forward*(CAMERA_FOCAL*CAMERA_PITCH_Y*CAMERA_PITCH_Y/CAMERA_PITCH_UNIT);
#endif
}
#include "actor_row_reciprocal.h"
static int actorRowDepth(int y){
#if CAMERA_UPRIGHT_WALLS
 return actorDepth;
#else
 int den=CAMERA_FOCAL*CAMERA_PITCH_Z+CAMERA_PITCH_Y*(GROUND_Y-y)*CAMERA_FOCAL_UNIT;
 if((unsigned)y>=VIEW_HEIGHT)return divi(actorDepthNumerator,den);
 unsigned n=actorDepthNumerator<0?0u-(unsigned)actorDepthNumerator:(unsigned)actorDepthNumerator;
 unsigned q=(unsigned)(((unsigned long long)n*actorRowReciprocal[y])>>32);
 if(n-q*(unsigned)den>=(unsigned)den)q++;
 return actorDepthNumerator<0?-(int)q:(int)q;
#endif
}
static void writePixel(int x,int y,int col){
#if HW_FLOOR
 /* HW floor renders into EWRAM pages/cache, where byte stores are supported.
  * Direct VRAM Mode 4 retains its required halfword read/modify/write path. */
 ((volatile u8*)fb)[y*240+x]=(u8)col;
#else
 volatile u16*p=fb+y*120+(x>>1);if(x&1)*p=(*p&255)|(col<<8);else *p=(*p&65280)|col;
#endif
}
static void pixel(int x,int y,int col){
 if((unsigned)x>=240||(unsigned)y>=VIEW_HEIGHT)return;
 if(actorDepth&&terrainVisible&&actorRowDepth(y)>=DEPTH_ROW(y)[x])return;
 writePixel(x,y,col);
}
#if CAMERA_UPRIGHT_WALLS
static __attribute__((noinline)) void span(
#else
static void span(
#endif
int y,int x,int end,int col){
 if((unsigned)y>=VIEW_HEIGHT)return;if(x<0)x=0;if(end>240)end=240;if(x>=end)return;
 if(actorDepth&&terrainVisible){int depth=actorRowDepth(y);for(;x<end;x++)if(depth<DEPTH_ROW(y)[x])writePixel(x,y,col);return;}
 volatile u16*out=fb+y*120+(x>>1);
 if(x&1){*out=(*out&255)|(col<<8);out++;x++;}
 int pair=col|(col<<8);for(;x+1<end;x+=2)*out++=pair;
 if(x<end)*out=(*out&65280)|col;
}
static Point footPoint(int left,int top,int w,int h,int sw,int sh,int x,int y){
 Point p={left+divi((2*x+1)*w,2*sw),top+divi((y+1)*h+sh-1,sh)-1,0};return p;
}
static void contactShadow(Point foot,int radius){
 if(radius<3)radius=3;
 /* Top edge overlaps the planted foot; never leave an empty row in between. */
 span(foot.y,foot.x-radius+1,foot.x+radius,CONTENT_BLACK);
 span(foot.y+1,foot.x-radius,foot.x+radius+1,CONTENT_BLACK);
 span(foot.y+2,foot.x-radius+2,foot.x+radius-1,CONTENT_BLACK);
}
/* Actor painter order plus the cached terrain depth buffer. */
#include "walls.inc"
#include "lit_monster_tints.h"
static const u8*spriteTint;
#if HW_FLOOR && CAMPAIGN_NATIVE
static const u8*spriteSourcePalette;
static unsigned spriteSourceEscape;
#if SHARED_WALL_COLUMNS
static u8 spriteComposedPalette[256];
#else
static u8 spriteComposedPalette[256];
#endif
#endif
#if SHARED_WALL_COLUMNS
/* Build-time checks cap direct-row monsters and magic at 149 pixels.
 * Wider dense images can be sampled normally without trimming. */
static u16 spriteLimits[150] FAST_DATA;
#else
static u16 spriteLimits[256] FAST_DATA;
#endif
static int spriteBandFirst,spriteBandBegin,spriteBandEnd;
static const u16*spriteRomOffsets;
#if HW_FLOOR && !defined(HOST_TEST)
extern void spriteSpanAsm(volatile u8*,const u16*,const u8*,const u8*,int,int,int,int);
extern void spriteActorSpanAsm(volatile u8*,const u16*,const u8*,const u8*,int,int,int,int);
#define SPRITE_SPAN_ASM 1
#else
#define SPRITE_SPAN_ASM 0
#endif
static void blitBounded(const u8*pixels,int sw,int sh,int left,int top,int w,int h,int shade,int white,const u16*bounds){
 if(w<1||h<1||left>=240||left+w<=0||top>=VIEW_HEIGHT||top+h<=0)return;
 int xs=left<0?-left:0,xe=left+w>240?240-left:w;
 int ys=top<0?-top:0,ye=top+h>VIEW_HEIGHT?VIEW_HEIGHT-top:h;
 if(spriteBandEnd){if(ys<spriteBandBegin)ys=spriteBandBegin;if(ye>spriteBandEnd)ye=spriteBandEnd;}
 int stepx=divi(sw*65536,w),stepy=divi(sh*65536,h),sy=ys*stepy;
 int bandFirst=spriteBandFirst;
#if SPRITE_DEPTH_GRID
 int pixelZ=sceneMinRows?spriteBehindTerrain(left+xs,top+ys,left+xe,top+ye,actorDepth):actorDepth&&terrainVisible;
#else
 int pixelZ=actorDepth&&terrainVisible;
#endif
 const u8*lut=spriteTint?spriteTint:shades[shade];int flashColor=lut[7];
#if HW_FLOOR && CAMPAIGN_NATIVE
 if(spriteSourcePalette&&!spriteTint&&spriteSourceEscape==255&&(unsigned)shade<15&&!inTown&&
    (spriteSourcePalette==floorPaletteKeys[0]||spriteSourcePalette==floorPaletteKeys[1])){
  lut=(const u8*)connectQueue+((spriteSourcePalette==floorPaletteKeys[0]?0:15)+shade)*256;
 }else if(spriteSourcePalette){
  /* The tint/shade tables and source palettes are constant once the game
   * runs: recompose only when the combination changes. */
  static const u8*composedLut,*composedSource;static unsigned composedEscape;/* null lut: first call composes */
  if(lut!=composedLut||spriteSourcePalette!=composedSource||spriteSourceEscape!=composedEscape){
   for(unsigned i=0;i<255;i++)spriteComposedPalette[i]=lut[spriteSourcePalette[i==spriteSourceEscape?255:i]];
   composedLut=lut;composedSource=spriteSourcePalette;composedEscape=spriteSourceEscape;
  }
  lut=spriteComposedPalette;
 }
#endif
#if SHARED_WALL_COLUMNS
 if(sw>=150)bounds=0;
#endif
 if(bounds){
  int dest=0,sample=0;
  for(int source=0;source<=sw;source++){
   while(sample<(source<<16)){sample+=stepx;dest++;}
   spriteLimits[source]=dest;
  }
 }
 for(int yy=ys;yy<ye;yy++,sy+=stepy){
  const u8*row=pixels+(spriteRomOffsets?spriteRomOffsets[(sy>>16)-bandFirst]-(bounds[(sy>>16)-bandFirst]&255):((sy>>16)-bandFirst)*sw);int begin=xs,end=xe;
  if(bounds){
   unsigned range=bounds[(sy>>16)-bandFirst];int a=spriteLimits[range&255],b=spriteLimits[range>>8];
   if(a>begin)begin=a;if(b<end)end=b;
  }
  if(begin>=end)continue;
  int sx=begin*stepx,x=left+begin,stop=left+end;
  int y=top+yy;
#if SPRITE_SPAN_ASM
  if(!white){
   const u16*depth=pixelZ?DEPTH_ROW(y)+x:0;
   spriteActorSpanAsm((volatile u8*)fb+y*240+x,depth,row,lut,sx,stepx,stop-x,depth?actorRowDepth(y):0);
   continue;
  }
#endif
  volatile u16*out=fb+y*120+(x>>1);
  if(actorDepth&&terrainVisible){
   const u16*depth=DEPTH_ROW(y)+x;
   int z=actorRowDepth(y);
   if(x&1){
    int a=row[sx>>16];sx+=stepx;
    if(a!=255&&z<*depth)*out=(*out&255)|((white?flashColor:lut[a])<<8);
    x++;depth++;out++;
   }
   for(;x+1<stop;x+=2,depth+=2,out++){
    int a=row[sx>>16];sx+=stepx;
    int b=row[sx>>16];sx+=stepx;
    if(a!=255&&z<depth[0]){
     int lo=white?flashColor:lut[a];
     *out=lo|(b!=255&&z<depth[1]?((white?flashColor:lut[b])<<8):(*out&65280));
    }else if(b!=255&&z<depth[1])*out=(*out&255)|((white?flashColor:lut[b])<<8);
   }
   if(x<stop){
    int a=row[sx>>16];
    if(a!=255&&z<*depth)*out=(*out&65280)|(white?flashColor:lut[a]);
   }
   continue;
  }
  if(x&1){int v=row[sx>>16];sx+=stepx;if(v!=255)*out=(*out&255)|((white?flashColor:lut[v])<<8);out++;x++;}
  for(;x+1<stop;x+=2){
   int a=row[sx>>16];sx+=stepx;int b=row[sx>>16];sx+=stepx;
   if(a!=255){
    int ca=white?flashColor:lut[a];
    if(b!=255)*out=ca|((white?flashColor:lut[b])<<8);else *out=(*out&65280)|ca;
   }else if(b!=255)*out=(*out&255)|((white?flashColor:lut[b])<<8);
   out++;
  }
  if(x<stop){int v=row[sx>>16];if(v!=255)*out=(*out&65280)|(white?flashColor:lut[v]);}
 }
}
#if HW_FLOOR && CAMPAIGN_NATIVE
static ROM_CODE void blitMonsterStrips(const MonsterFrame*,int,int,int,int,int,int);
static ROM_CODE void blitMonsterFrame(const MonsterFrame*sp,int left,int top,int w,int h,int shade,int white){
 unsigned bytes=campaignFrameBytes[sp-monsterFrames];
 if(!bytes){blitMonsterStrips(sp,left,top,w,h,shade,white);return;}
 const u8*source=monsterPixels+sp->offset;
 if((bytes&32768)&&source[0]==32){
  spriteRomOffsets=(const u16*)(source+8+2*sp->h);
  blitBounded(source,sp->w,sp->h,left,top,w,h,shade,white,(const u16*)(source+8));
  spriteRomOffsets=0;
 }else{
  const u8*pixels=monsterRawImage(sp);
  const u16*bounds=(bytes&32768)?(const u16*)(pixels+((sp->w*sp->h+1)&~1u)):0;
  blitBounded(pixels,sp->w,sp->h,left,top,w,h,shade,white,bounds);
 }
}
static ROM_CODE void blitMonsterStrips(const MonsterFrame*sp,int left,int top,int w,int h,int shade,int white){
 if(w<1||h<1||left>=240||left+w<=0||top>=VIEW_HEIGHT||top+h<=0)return;
 int step=divi(sp->h*65536,h),begin=top<0?-top:0,end=top+h>VIEW_HEIGHT?VIEW_HEIGHT-top:h;
 while(begin<end){
  unsigned band=((begin*step)>>16)/32;
  int stop=divi(((band+1)*32*65536)+step-1,step);if(stop>end)stop=end;
  const CampaignStrip*strip=(const CampaignStrip*)(monsterPixels+sp->offset)+band;
  const u8*source=monsterPixels+strip->offset;
  int direct=(strip->bytes&32768)&&source[0]==32;
  const u8*pixels=direct?source:monsterStripImage(sp,band);
  const u16*bounds=direct?(const u16*)(source+8):(const u16*)(pixels+((sp->w*strip->rows+1)&~1u));
  spriteRomOffsets=direct?(const u16*)(source+8+2*strip->rows):0;
  spriteBandFirst=band*32;spriteBandBegin=begin;spriteBandEnd=stop;
  blitBounded(pixels,sp->w,sp->h,left,top,w,h,shade,white,bounds);begin=stop;
 }
 spriteBandFirst=spriteBandBegin=spriteBandEnd=0;spriteRomOffsets=0;
}
#endif
#ifdef HOST_TEST
static void blit(const u8*p,int sw,int sh,int left,int top,int w,int h,int shade,int white){blitBounded(p,sw,sh,left,top,w,h,shade,white,0);}
#endif
static ROM_CODE void drawBlockEffect(Point p,int height){
 int dir=(heading-yaw)&255;
 int guardX=p.x+(sine[dir]*14>>8),guardY=p.y-height*3/5-(sine[(dir+64)&255]*5>>8);
 int color=7;
 for(int j=-8;j<=8;j++){
  int edge=7-absi(j)/3;
  pixel(guardX-edge,guardY+j,color);
  pixel(guardX+edge,guardY+j,color);
 }
 span(guardY-8,guardX-4,guardX+5,color);
 span(guardY+8,guardX-4,guardX+5,color);
}
#if HW_FLOOR && CAMPAIGN_NATIVE
#include "campaign/armor_render.inc"
#endif
/* The camera tracks the hero at fixed depth. Keep every pose (including
 * drawMagicCaster) at native scale to avoid doubling rows on weapon edges. */
static ROM_CODE void drawPlayer(int shadowOnly){
 if(magicCasting){drawMagicCaster(shadowOnly);return;}
 int pd=(4+((heading-yaw+16)&255)/32)&7;
 if(playerClass){
  int attacking=attackActive||barrageShotsLeft;
  int st=attacking?2:moving?1:0;
  const HeroClip*clip=attacking&&playerClass==2?&sorcererStaffClip:&heroClips[playerClass-1][st];
  int frame=attacking?(playerClass==2?divi(attackTime*20,16384):rangedFrame()):moving?(travel*clip->count/4096)%clip->count:(logicTicks/4)%clip->count;
#if HW_FLOOR && CAMPAIGN_NATIVE
  if(attacking&&!barrageShotsLeft)frame=campaignWeaponFrame(clip->count);
#endif
  const RangedFrame*sp=&rangedFrames[clip->first+pd*clip->count+frame];Point p=project(px,0,pz);
  const int scale=256,w=sp->w,h=sp->h;
  int left=p.x-((sp->ax*scale)>>8),top=p.y-((sp->ay*scale)>>8);
  if(shadowOnly){contactShadow(footPoint(left,top,w,h,sp->w,sp->h,sp->footx,sp->footy),divi(9*scale,256));return;}
  PROFILE_BEGIN(PLAYER);
#if HW_FLOOR && CAMPAIGN_NATIVE
  if(armorTier)drawArmorPose(p,playerClass,st,pd*clip->count+frame,flash>0||playerHealth==0);
  else
#endif
  blitBounded(rangedImage(sp),sp->w,sp->h,left,top,w,h,0,flash>0||playerHealth==0,rangedBounds+sp->bounds);
  if(blockImpact)drawBlockEffect(p,h);
  PROFILE_END(PLAYER);return;
 }
#if HW_FLOOR && CAMPAIGN_NATIVE
 unsigned action=attackActive?2:moving?1:0;
 unsigned pose=attackActive?pd*ATTACK_FRAMES+campaignWeaponFrame(ATTACK_FRAMES):
  moving?pd*WALK_FRAMES+(travel*WALK_FRAMES/4096)%WALK_FRAMES:
         pd*PLAYER_FRAMES+(logicTicks/4)%PLAYER_FRAMES;
 Point p=project(px,0,pz);
 if(shadowOnly){
  const FootContact*foot=attackActive?&attackFeet[pose]:moving?&walkFeet[pose]:&playerFeet[pose];
  contactShadow(footPoint(p.x-61,p.y-96,122,99,122,99,foot->x,foot->y),9);return;
 }
 PROFILE_BEGIN(PLAYER);
 drawArmorPose(p,0,action,pose,flash>0||playerHealth==0);
 if(blockImpact)drawBlockEffect(p,99);
 PROFILE_END(PLAYER);
#else
 int index;const Sprite*sp;const FootContact*foot;const u16*bounds;
 if(attackActive){
  int frame=attackTime*ATTACK_FRAMES/10500;
#if HW_FLOOR && CAMPAIGN_NATIVE
  frame=campaignWeaponFrame(ATTACK_FRAMES);
#endif
  index=pd*ATTACK_FRAMES+frame;sp=&attack[index];foot=&attackFeet[index];bounds=attackBounds[index];
 }
 else if(moving){index=pd*WALK_FRAMES+(travel*WALK_FRAMES/4096)%WALK_FRAMES;sp=&walk[index];foot=&walkFeet[index];bounds=walkBounds[index];}
 else{index=pd*PLAYER_FRAMES+(logicTicks/4)%PLAYER_FRAMES;sp=&player[index];foot=&playerFeet[index];bounds=playerBounds[index];}
 Point p=project(px,0,pz);int h=sp->h,w=sp->w;
 int left=p.x-w/2,top=p.y-sp->ground;
 if(shadowOnly){contactShadow(footPoint(left,top,w,h,sp->w,sp->h,foot->x,foot->y),divi(9*w,sp->w));return;}
 PROFILE_BEGIN(PLAYER);
 blitBounded(sp->p,sp->w,sp->h,left,top,w,h,0,flash>0||playerHealth==0,bounds);
 if(blockImpact)drawBlockEffect(p,h);
 PROFILE_END(PLAYER);
#endif
}
static __attribute__((noinline)) void drawCorpse(Enemy*m);
typedef struct { const MonsterFrame *frame; int left,top,w,h,scale; } MonsterSprite;
static void monsterSprite(const Enemy*m,Point p,MonsterSprite*out){
 const MonsterAnim*a=&monsterTypes[m->type].anim[m->state];
 int dir=(4+((m->heading-yaw+16)&255)/32)&7;
 const MonsterFrame*sp=&monsterFrames[a->first+dir*a->count+m->frame];
 int scale=spriteScale(p.d);
 *out=(MonsterSprite){sp,p.x-((sp->ax*scale)>>8),p.y-((sp->ay*scale)>>8),
  (sp->w*scale)>>8,(sp->h*scale)>>8,scale};
}
static int monsterOnScreen(const MonsterSprite*s){
 return s->w>0&&s->h>0&&s->left<240&&s->left+s->w>0&&s->top<VIEW_HEIGHT&&s->top+s->h>0;
}
static ROM_CODE int playerCanTarget(int i,int distanceSquared){
 const Enemy*m=&enemies[i];
 if(m->health<=0||m->corpse||campaignQuestProtected(i)||distanceSquared>=VISIBILITY_RADIUS_SQ||campaignHidden(m)
#if HW_FLOOR && CAMPAIGN_NATIVE
    ||counselRelocating(m)
#endif
 )return 0;
 MonsterSprite sprite;
 monsterSprite(m,project(m->x,0,m->z),&sprite);
 return monsterOnScreen(&sprite)&&clearShot(px,pz,m->x,m->z);
}
static int monsterShade(int distanceSquared,int targeted){
 int shade=dungeonShade(distanceSquared);
 if(shade>14)shade=14;
 return shade-(targeted&&shade>0&&shade<14);
}
#ifdef CAMPAIGN_UNIQUES
static ROM_CODE int uniqueFadeShade(const Enemy*m,int shade){
 /* Non-Hidden bodies have a gesture instead of an authored dissolve.
  * Reuse the normal light ramp. Reverse playback also reverses the ramp. */
 if(m->state==SPECIAL&&m->type>=UNIQUE_FIRST&&m->type<MEMBER_FIRST&&campaignSneak(m)&&
    (unsigned)(CAMPAIGN_BASE(m->type)-CAMPAIGN_MONSTER_HIDDEN)>3){
  int last=monsterTypes[m->type].anim[SPECIAL].count-1;
  if(last>0)shade+=divi((14-shade)*(last-m->frame),last);
 }
 return shade;
}
#endif
#ifndef CAMPAIGN_BASE
#define CAMPAIGN_BASE(k) (k)
#endif
static const u8 shadowScale[105]={[0 ... 53]=100,[54]=75,[55 ... 63]=100,[64 ... 87]=75,[88 ... 95]=100,[96]=75,[97 ... 102]=100,[103 ... 104]=75};
static void drawMonster(int i,int shadowOnly,int targeted){
 Enemy*m=&enemies[i];
 if(m->corpse){if(!shadowOnly)drawCorpse(m);return;}
 Point p=project(m->x,0,m->z);
 MonsterSprite sprite;
 monsterSprite(m,p,&sprite);
 if(!monsterOnScreen(&sprite))return;
 const MonsterFrame*sp=sprite.frame;
 int left=sprite.left,top=sprite.top,w=sprite.w,h=sprite.h,scale=sprite.scale;
 if(shadowOnly){if(m->health>0)contactShadow(footPoint(left,top,w,h,sp->w,sp->h,sp->footx,sp->footy),divi(7*scale*shadowScale[CAMPAIGN_BASE(m->type)],25600));return;}
 renderedMonsters++;
 int shade=monsterShade(distanceSq(m->x,m->z,px,pz),targeted);
#ifdef CAMPAIGN_UNIQUES
 if(m->state==SPECIAL)shade=uniqueFadeShade(m,shade);
#endif
 PROFILE_BEGIN(MONSTER);
 spriteTint=stoneTicks[i]?litStoneColors[shade]:(magicInfra||(townEffects.special_flags&ITEM_INFRA))?litInfraColors[shade]:0;
#if HW_FLOOR && CAMPAIGN_NATIVE
 spriteSourcePalette=m->type>=6?campaignMonsterLut[m->type]:0;
 spriteSourceEscape=campaignFrameEscape[sp-monsterFrames];
 blitMonsterFrame(sp,left,top,w,h,shade,m->flash);
#else
 blitBounded(monsterPixels+sp->offset,sp->w,sp->h,left,top,w,h,shade,m->flash,monsterRowBounds+monsterBoundsOffset[sp-monsterFrames]);
#endif
 spriteTint=0;
#if HW_FLOOR && CAMPAIGN_NATIVE
 spriteSourcePalette=0;
#endif
 if(targeted&&m->health>0){
  int width=m->health>=m->maxHealth?18:divi(18*m->health,m->maxHealth);
  if(width<1)width=1;
  for(int y=top-3;y<=top-2;y++)span(y,p.x-9,p.x-9+width,shades[shade][8]);
 }
 PROFILE_END(MONSTER);
}
#include "corpses.inc"
#if HW_FLOOR
#include "hw_corpses.inc"
#endif
#include "fireflight.inc"
#include "magic_render.inc"
static int quickSpellAssigned(void);
#include "magic_ui.inc"
#include "expedition.inc"
static ROM_CODE void reset(void);
#ifndef HOST_TEST
static ROM_CODE void initPanel(void);
#endif
#include "dungeon_props.h"
#include "system_ui.inc"
#if HW_FLOOR && CAMPAIGN_NATIVE
#include "campaign/spell_cache_lifetime.inc"
#endif
#include "campaign/loading.inc"
#include "campaign/quests.inc"
#include "dungeon_props.inc"
#include "campaign/town_geometry.inc"
#include "campaign/town_render.inc"
static void drawProjectile(int i){
 const Projectile*p=&projectiles[i];int dir=(8+((p->heading-yaw+8)&255)/16)&15;
 int frame=p->kind==BOLT_ARROW?ARROW_FIRST+dir:p->kind==BOLT_FIRE?FIRE_FIRST+dir*14+(p->age*20/16384)%14:IMPACT_FIRST+p->age*20/16384;
 if(p->kind==BOLT_FIRE){drawFireFlight(p,frame);return;}
 const RangedFrame*sp=&rangedFrames[frame];Point point=project(p->x/256,p->height,p->z/256);
 int scale=spriteScale(point.d);
 int w=(sp->w*scale)>>8,h=(sp->h*scale)>>8;
 int shade=p->kind==BOLT_ARROW?divi(root(distanceSq(p->x/256,p->z/256,px,pz))*15,VISIBILITY_RADIUS):0;
 blitBounded(rangedImage(sp),sp->w,sp->h,point.x-((sp->ax*scale)>>8),point.y-((sp->ay*scale)>>8),w,h,shade,0,rangedBounds+sp->bounds);
}
static ROM_CODE void drawTraps(void){
 if(playerClass!=1||playerHealth<=0)return;
 for(int i=0;i<TRAP_COUNT;i++){
  if((trapSpent&(1u<<i))||trapTiles[i][0]<0)continue;
  int x=trapTiles[i][0]*256+128,z=trapTiles[i][1]*256+128;
  if(distanceSq(px,pz,x,z)>=VISIBILITY_RADIUS_SQ||!clearShot(px,pz,x,z))continue;
  Point p=project(x,0,z);
  setActorDepth(p.d);
  for(int row=-3;row<=3;row++){
   int edge=7-2*absi(row);
   pixel(p.x-edge,p.y+row,TRAP_RED);
   pixel(p.x+edge,p.y+row,TRAP_RED);
  }
  span(p.y,p.x-2,p.x+3,TRAP_RED);
 }
 actorDepth=0;
}
static ROM_CODE void drawMeditationDust(int front){
 if(!meditationTime)return;
 unsigned clock=(MEDITATION_TIME-meditationTime)>>7;
 for(unsigned i=0;i<24;i++){
  int rise=(clock+i*37)&127;
  int angle=(i*73+clock*2+rise)&255;
  if((sine[(angle-yaw+64)&255]<0)!=front)continue;
  /* Spread around the torso, then narrow near the head. */
  int spread=rise<64?rise:128-rise;
  int radius=48+(i&3)*11+spread/3;
  int x=px+((sine[angle]*radius)>>8);
  int z=pz+((sine[(angle+64)&255]*radius)>>8);
  Point p=project(x,12+rise*5/2,z);
  if(terrainVisible)setActorDepth(project(x,0,z).d);
  int color=rise<16||rise>=116?28:rise<90?15:21;
  pixel(p.x,p.y,color);
  if((i&3)==0&&rise>=20&&rise<106)pixel(p.x+1,p.y+1,23);
 }
 setActorDepth(CAMERA_ACTIVE_DEPTH);
}
static ROM_CODE int chaseTarget(int steer,const short *order,int count){
 int nearest=-1,best=VISIBILITY_RADIUS_SQ;
 for(int j=0;j<count;j++){
  int i=order?order[j]:j;
  if(i<0)continue;
  const Enemy*m=&enemies[i];
  if(m->health<=0)continue;
  int dx=m->x-px,dz=m->z-pz,d=dx*dx+dz*dz;
  if(d>=best)continue;
  if(steer){
   int f=dx*sine[heading]+dz*sine[(heading+64)&255];
   int side=dx*sine[(heading+64)&255]-dz*sine[heading];
   if(f<=0||absi(side)>f)continue;
  }
  if(playerCanTarget(i,d)){nearest=i;best=d;}
 }
 return nearest;
}
static ROM_CODE int combatHighlight(const short *order,int count){
 if(playerHealth<=0||meditationTime||barrageRecovery)return -1;
 if(barrageShotsLeft){
  const Enemy*m=&enemies[barrageTarget];
  return playerCanTarget(barrageTarget,distanceSq(px,pz,m->x,m->z))?barrageTarget:-1;
 }
 if(magicCasting)return magicTarget(px,pz,VISIBILITY_RADIUS,1);
 if(playerClass!=1){
  if(meleeLock>=0&&playerCanTarget(meleeLock,distanceSq(px,pz,enemies[meleeLock].x,enemies[meleeLock].z)))return meleeLock;
  return chaseTarget(0,order,count);
 }
 int target=-1,best=VISIBILITY_RADIUS_SQ;
 for(int j=0;j<count;j++){
  int i=order[j];
  if(i<0)continue;
  const Enemy*m=&enemies[i];
  if(m->health<=0)continue;
  int dx=m->x-px,dz=m->z-pz,d=dx*dx+dz*dz;
  if(d>best||(d==best&&(target<0||i>=target)))continue;
  if(rangedCone(dx,dz)&&playerCanTarget(i,d)){
   best=d;target=i;
  }
 }
 return target;
}
static void drawScene(void){
 #if HW_FLOOR && CAMPAIGN_NATIVE
 campaignUpdateSpellCache();
 #endif
 /* Native L1 walls and doors share the cached floor/depth scene. */
 renderedMonsters=0;restoreFloor();
 if(inTown){if(dungeonDropCount)drawDungeonDrops();PROFILE_BEGIN(TOWN_ACTORS);drawTownActors();PROFILE_END(TOWN_ACTORS);return;}
#if HW_FLOOR && CAMPAIGN_NATIVE
 campaignBeginPins();
#endif
 PROFILE_BEGIN(SORT);
 static short order[MONSTER_COUNT+PROJECTILE_COUNT+MAGIC_VIEWS+1];
 static u16 depth[MONSTER_COUNT+PROJECTILE_COUNT+MAGIC_VIEWS+1];int count=1;
 order[0]=-1;depth[0]=CAMERA_ACTIVE_DEPTH;
 for(int i=0;i<MONSTER_COUNT;i++){
  Enemy*m=&enemies[i];
  if(m->corpse||(m->health<=0&&m->state!=DEATH)||distanceSq(m->x,m->z,px,pz)>=VISIBILITY_RADIUS_SQ||campaignHidden(m)||!clearShot(px,pz,m->x,m->z))continue;
#if HW_FLOOR && CAMPAIGN_NATIVE
  const MonsterAnim*a=&monsterTypes[m->type].anim[m->state];
  unsigned dir=(4+((m->heading-yaw+16)&255)/32)&7;
  const MonsterFrame*f=&monsterFrames[a->first+dir*a->count+m->frame];
  if(campaignFrameBytes[f-monsterFrames])campaignPinFrame(f,0,0);
  else{MonsterSprite sprite;monsterSprite(m,project(m->x,0,m->z),&sprite);
  if(monsterOnScreen(&sprite)){
   int begin=sprite.top<0?-sprite.top:0,end=sprite.top+sprite.h>VIEW_HEIGHT?VIEW_HEIGHT-sprite.top:sprite.h;
   int step=divi(f->h*65536,sprite.h);
   campaignPinFrame(f,(begin*step)>>16,((end-1)*step)>>16);
  }}
#endif
  int d=project(m->x,0,m->z).d,j=count++;
  while(j>0&&depth[j-1]<d){order[j]=order[j-1];depth[j]=depth[j-1];j--;}
  order[j]=i;depth[j]=d;
 }
 int highlighted=count>1?combatHighlight(order,count):-1;
 for(int i=0;i<PROJECTILE_COUNT;i++){
  Projectile*p=&projectiles[i];if(!p->active||distanceSq(p->x/256,p->z/256,px,pz)>=VISIBILITY_RADIUS_SQ)continue;
  int d=project(p->x/256,0,p->z/256).d,j=count++;
  while(j>0&&depth[j-1]<d){order[j]=order[j-1];depth[j]=depth[j-1];j--;}
  order[j]=MONSTER_COUNT+i;depth[j]=d;
 }
 for(int i=0;i<MAGIC_VIEWS;i++){int x,z;if(!magicView(i,&x,&z)||distanceSq(x,z,px,pz)>=VISIBILITY_RADIUS_SQ)continue;int d=project(x,0,z).d,j=count++;while(j>0&&depth[j-1]<d){order[j]=order[j-1];depth[j]=depth[j-1];j--;}order[j]=MONSTER_COUNT+PROJECTILE_COUNT+i;depth[j]=d;}
 PROFILE_END(SORT);
#if SPRITE_DEPTH_GRID
 if(count>=5&&terrainVisible&&sceneMinRows<DEPTH_BLOCKS_Y){
  if(sceneDepthReuse)prepareSpriteDepth();
  else sceneDepthReuse=1;
 }
#endif
 drawLampFlames();drawTraps();if(dungeonDropCount)drawDungeonDrops();
 /* Completed corpses are already included in the cached floor bitmap. */
 PROFILE_BEGIN(SHADOW);
 for(int i=0;i<count;i++){setActorDepth(depth[i]);if(order[i]<0)drawPlayer(1);else if(order[i]<MONSTER_COUNT&&!enemies[order[i]].corpse)drawMonster(order[i],1,0);}
 PROFILE_END(SHADOW);
 PROFILE_BEGIN(LIVE);
 for(int i=0;i<count;i++){
  setActorDepth(depth[i]);
  if(order[i]<0){
   drawMeditationDust(0);
   drawPlayer(0);
   drawMeditationDust(1);
  }else if(order[i]>=MONSTER_COUNT+PROJECTILE_COUNT)drawMagic(order[i]-MONSTER_COUNT-PROJECTILE_COUNT);
  else if(order[i]>=MONSTER_COUNT)drawProjectile(order[i]-MONSTER_COUNT);
  else if(!enemies[order[i]].corpse)drawMonster(order[i],0,order[i]==highlighted&&enemies[order[i]].health>0);
 }
 PROFILE_END(LIVE);actorDepth=0;
#ifdef CAMPAIGN_UNIQUES
 if((unsigned)highlighted<MONSTER_COUNT){
  unsigned t=enemies[highlighted].type;
  if(t>=UNIQUE_FIRST&&t<MEMBER_FIRST&&enemies[highlighted].health>0)
   magicText(4,11,uniqueNames[t-UNIQUE_FIRST],7);
 }
#endif
#if HW_FLOOR && CAMPAIGN_NATIVE
 campaignEndPins();
#endif
}
static ROM_CODE void reset(void){if(!campaignQuests.state[5])campaignQuestInit(campaignSeed);campaignLoadingBegin();selectDungeon();campaignLoadingStep(55,inTown?"Preparing town":"Placing monsters");px=dungeonSpawnX;pz=dungeonSpawnZ;fx=px*256;fz=pz*256;travel=moving=0;yaw=heading=inTown?224:0;attackTime=attackActive=attackHit=flash=prevKeys=hits=aNeedsRelease=0;meleeLock=meleeSwingTarget=-1;chaseWaypointActive=0;shieldEquipped=1;blockImpact=blockCasterTest=0;frenzyTime=frenzyAttackHalfTick=meditationTime=meditationManaCarry=trapSpent=trapNotice=0;for(int i=0;i<800;i++)openDoors[i]=0;placeWorldProps();initMonsters();
#if HW_FLOOR && CAMPAIGN_NATIVE
 /* Travel warms once after restoring the destination. A fresh reset has no archive. */
 if(!inTown)campaignWarmMonsters();
#endif
 resetProjectiles();magicReset();magicTownTransition=campaignPortalCreate;campaignRestorePortal();resetExpedition();resetSystemView();placeDungeonTraps();campaignLoadingEnd();}
static FULL_WIDTH_ROM_CODE int canStandFrom(int x,int z,int fromX,int fromZ){
#if HW_FLOOR && CAMPAIGN_NATIVE
 if(inTown)for(unsigned i=0;i<9;i++){if(i==2&&!questWounded())continue;int tx=townNpcs[i][0]*256+128,tz=townNpcs[i][1]*256+128;int next=distanceSq(x,z,tx,tz);if(next<135*135&&next<distanceSq(fromX,fromZ,tx,tz))return 0;}
#endif
 if(!terrainPath(fromX,fromZ,x,z,40)||(propBlocks(x,z,40)&&!propBlocks(fromX,fromZ,40)))return 0;
 for(int i=0;i<MONSTER_COUNT;i++)if(enemies[i].health>0){
  Enemy*m=&enemies[i];int next=distanceSq(x,z,m->x,m->z);
  if(next<135*135){
   int previous=distanceSq(fromX,fromZ,m->x,m->z);
   /* A pre-existing overlap must not trap the player. Only retreat is legal. */
   if(previous>=135*135||next<previous)return 0;
  }
 }
 return 1;
}
static ROM_CODE int slideAroundMonster(int nx,int nz,int oldx,int oldz){
 int x=oldx>>8,z=oldz>>8,vx=nx-oldx,vz=nz-oldz;
 for(int i=0;i<MONSTER_COUNT;i++)if(enemies[i].health>0){
  Enemy*m=&enemies[i];int dx=x-m->x,dz=z-m->z,d=dx*dx+dz*dz;
  if(!d||distanceSq(nx>>8,nz>>8,m->x,m->z)>=135*135)continue;
  int dot=vx*dx+vz*dz;if(dot>=0)continue;
  /* Remove only inward motion. Keep the tangent, then check every actor. */
  int tx=oldx+vx-divi(dx*dot,d),tz=oldz+vz-divi(dz*dot,d);
  if((tx!=oldx||tz!=oldz)&&canStandFrom(tx>>8,tz>>8,x,z)){fx=tx;fz=tz;return 1;}
 }
 return 0;
}
static ROM_CODE void advanceCombatStep(unsigned dt,unsigned magicElapsed){
 updateProjectiles(dt);
 magicAdvance(magicElapsed);
 logicRemainder+=dt*20;while(logicRemainder>=16384){logicRemainder-=16384;monstersTick();updateDungeonDrops();}
}
static ROM_CODE void advanceCombat(unsigned dt,unsigned magicElapsed){
 checkBarrageTarget();
 if(!barrageShotsLeft){advanceCombatStep(dt,magicElapsed);return;}
 if(dt<(unsigned)barrageUntilShot){
  barrageUntilShot-=dt;
  advanceCombatStep(dt,magicElapsed);
  checkBarrageTarget();
  return;
 }
 /* Existing shots and spell effects get their hit checks before the next
  * arrow can spawn. This covers a kill on the same frame as a scheduled shot. */
 unsigned untilShot=barrageUntilShot;
 advanceCombatStep(untilShot,untilShot);
 checkBarrageTarget();
 if(barrageShotsLeft){barrageUntilShot=0;shootBarrageArrow();}
 unsigned remaining=dt-untilShot;
 if(barrageShotsLeft&&barrageUntilShot)barrageUntilShot-=remaining;
 if(barrageRecovery)barrageRecovery-=remaining;
 if(remaining)advanceCombatStep(remaining,remaining);
 checkBarrageTarget();
}
static int inputHeading(int dx,int dz){
 int relative=dz>0?(dx>0?32:dx<0?-32:0):dz<0?(dx>0?96:dx<0?-96:128):(dx>0?64:-64);
 return (yaw+relative)&255;
}
static ROM_CODE void movePlayer(unsigned dt,int vx,int vz,int facing){
 if(!(vx||vz)||!dt)return;
 int oldx=fx,oldz=fz,nx=oldx+vx*(int)dt/64,nz=oldz+vz*(int)dt/64;
 /* Test the actual diagonal first; use axis sliding only if it is blocked. */
 if(canStandFrom(nx>>8,nz>>8,oldx>>8,oldz>>8)){fx=nx;fz=nz;}
 else if(!slideAroundMonster(nx,nz,oldx,oldz)){
  if(canStandFrom(nx>>8,oldz>>8,oldx>>8,oldz>>8))fx=nx;
  if(canStandFrom(fx>>8,nz>>8,fx>>8,oldz>>8))fz=nz;
 }
 int ax=(fx-oldx)/16,az=(fz-oldz)/16;unsigned distance=root(ax*ax+az*az);moving=distance>0;
 if(moving){
  travel=(travel+distance)%1048576;heading=facing;mapMoveX=ax;mapMoveZ=az;
 }
 px=fx>>8;pz=fz>>8;
}
/* If the direct chase step hits a jamb or another actor, find a reachable
 * tile center from which the committed target is within strike range. */
static ROM_CODE int findChaseWaypoint(const Enemy*m){
 enum { SIDE=13, CENTER=SIDE*6+6 };
 u8 first[SIDE*SIDE],queue[SIDE*SIDE];
 for(int i=0;i<SIDE*SIDE;i++)first[i]=255;
 int baseX=(px>>8)-6,baseZ=(pz>>8)-6,head=0,tail=1;
 queue[0]=CENTER;first[CENTER]=CENTER;
 static const signed char steps[4][2]={{0,1},{1,0},{0,-1},{-1,0}};
 while(head<tail){
  int cell=queue[head++],ix=cell%SIDE,iz=cell/SIDE;
  int x=cell==CENTER?px:(baseX+ix)*256+128;
  int z=cell==CENTER?pz:(baseZ+iz)*256+128;
  if(cell!=CENTER&&distanceSq(x,z,m->x,m->z)<MELEE_RANGE_SQ&&clearShot(x,z,m->x,m->z)){
   int hop=first[cell];
   chaseWaypointX=(baseX+hop%SIDE)*256+128;chaseWaypointZ=(baseZ+hop/SIDE)*256+128;
   return 1;
  }
  for(int k=0;k<4;k++){
   int xx=ix+steps[k][0],zz=iz+steps[k][1];
   if((unsigned)xx>=SIDE||(unsigned)zz>=SIDE)continue;
   int next=zz*SIDE+xx;
   if(first[next]!=255||!canStandFrom((baseX+xx)*256+128,(baseZ+zz)*256+128,x,z))continue;
   first[next]=cell==CENTER?next:first[cell];
   queue[tail++]=next;
  }
 }
 return 0;
}
static ROM_CODE void chaseEnemy(unsigned dt,const Enemy*m){
 if(!dt)return;
 int tx=m->x-px,tz=m->z-pz,length=root(tx*tx+tz*tz);
 int vx=divi(tx*256,length),vz=divi(tz*256,length);
 if(chaseWaypointActive&&distanceSq(px,pz,chaseWaypointX,chaseWaypointZ)<16*16)chaseWaypointActive=0;
 if(!chaseWaypointActive&&!canStandFrom((fx+vx*(int)dt/64)>>8,(fz+vz*(int)dt/64)>>8,px,pz))
  chaseWaypointActive=findChaseWaypoint(m);
 if(chaseWaypointActive){
  tx=chaseWaypointX-px;tz=chaseWaypointZ-pz;
  length=root(tx*tx+tz*tz);
  if(length>0){
   vx=divi(tx*256,length);vz=divi(tz*256,length);
   if(length*64<(int)dt)dt=length*64;
  }
 }
 movePlayer(dt,vx,vz,heading);
 if(!moving)chaseWaypointActive=0;
}
static ROM_CODE void update(unsigned dt,int keys){
 if(!(keys&1)){aNeedsRelease=0;meleeLock=-1;chaseWaypointActive=0;}
 /* Consume the old field reset chord. New Game requires menu confirmation. */
 if((keys&12)==12&&quickPage==FIELD&&!magicMenu)prevKeys|=12;
 if(meditationTime&&((keys&~prevKeys)||(keys&0xf0))){
  meditationTime=0;
  /* A or B ends the channel with that press, even when the skill is still selected. */
  prevKeys|=keys&3;
  aNeedsRelease=keys&1;
 }
 if((quickPage!=FIELD||magicMenu||((keys&~prevKeys)&8))&&expeditionMenuInput(keys)){aNeedsRelease=keys&1;return;}
 if(pickupNoticeTime)pickupNoticeTime=pickupNoticeTime>dt?pickupNoticeTime-dt:0;
 if(meditationTime){
  prevKeys=keys;moving=0;
  if(flash>0){flash-=dt;if(flash<0)flash=0;}
  updateTraps(dt);
  advanceCombat(dt,dt);
  advanceMeditation(dt);
  return;
 }
 unsigned magicElapsed=dt;
 if(barrageRecovery)barrageRecovery=barrageRecovery>dt?barrageRecovery-dt:0;
 checkBarrageTarget();
 if(flash>0){flash-=dt;if(flash<0)flash=0;}
 if(blockImpact){blockImpact-=(int)dt;if(blockImpact<0)blockImpact=0;}
 if(campaignRecoveryTicks)campaignRecoveryTicks=campaignRecoveryTicks>dt?campaignRecoveryTicks-dt:0;
 if((keys&4)&&!(prevKeys&4)&&!campaignRecoveryTicks&&!attackActive&&!barrageShotsLeft&&!barrageRecovery){
  playerClass=(playerClass+1)%3;meleeLock=meleeSwingTarget=-1;travel=0;frenzyTime=0;blockImpact=0;
#if HW_FLOOR && CAMPAIGN_NATIVE
  campaignApplyHero();
#endif
  syncQuickSpells();
 }
 int pressed=keys&~prevKeys;
 if(!campaignRecoveryTicks&&(pressed&2)&&quickSlots[activeQuickSlot]!=255&&
    (!inTown||(unsigned)magicSelected<SHIELD_LOADOUT_SLOT)){
  if(!barrageShotsLeft&&!barrageRecovery){
   if(!playerClass&&magicSelected==FRENZY_SLOT)beginFrenzy();
   else if(!attackActive){
    if(playerClass==1&&magicSelected==ROGUE_BARRAGE_SLOT)beginBarrage();
    else if(playerClass==2&&magicSelected==MEDITATION_SLOT)beginMeditation();
    else magicBegin();
   }
  }
 }
 unsigned frenzyElapsed=frenzyTime<dt?frenzyTime:dt;
 frenzyTime-=frenzyElapsed;
 prevKeys=keys;moving=0;
 int dx=0,dz=0,turn=0,chasing=0;
 if(playerHealth>0&&!meditationTime){
  int rot=((keys&256)?1:0)-((keys&512)?1:0);
  turn=rot*(int)((dt+128)/256);
  if(turn){
   yaw=(yaw+turn)&255;
   if(!barrageShotsLeft)heading=(heading+turn)&255;
  }
  dx=((keys&16)?1:0)-((keys&32)?1:0);
  dz=((keys&64)?1:0)-((keys&128)?1:0);
  rotateMovement(&dx,&dz);
  if((dx||dz)&&(attackActive||(keys&1)))heading=inputHeading(dx,dz);
  if(attackActive&&(turn||dx||dz))meleeSwingTarget=-1;
 }
 if(meleeLock>=0&&!playerCanTarget(meleeLock,distanceSq(px,pz,enemies[meleeLock].x,enemies[meleeLock].z))){
  meleeLock=-1;chaseWaypointActive=0;aNeedsRelease=1;
 }
 if(!(pressed&2)&&(keys&1)&&!aNeedsRelease&&!campaignRecoveryTicks&&!attackActive&&!barrageShotsLeft&&!meditationTime&&playerHealth>0){
  if(playerClass!=1&&(pressed&(1|0xf0))){
   int target=chaseTarget(dx||dz,0,MONSTER_COUNT);
   if(target!=meleeLock)chaseWaypointActive=0;
   meleeLock=target;
  }
  /* Door and pickup actions consume the rest of a fresh A hold. */
  if((pressed&1)&&!inTown&&((meleeLock<0&&takeNearbyDrop())||questTalk())){
   meleeLock=-1;chaseWaypointActive=0;aNeedsRelease=1;
  }else if((pressed&1)&&meleeLock<0&&(inTown?useTown():useDoor()||openNearbyProp()||(findRangedTarget(0)<0&&useStairs())))aNeedsRelease=1;
  else if(!inTown&&!barrageRecovery){
   if(meleeLock>=0){
    const Enemy*m=&enemies[meleeLock];
    int tx=m->x-px,tz=m->z-pz,d=tx*tx+tz*tz;
    heading=direction(tx,tz);
    if(d>=MELEE_RANGE_SQ){
     chaseEnemy(dt,m);
     chasing=1;
    }
   }
   if(!chasing){
    magicCasting=0;attackActive=1;attackTime=attackHit=0;meleeSwingTarget=meleeLock;
#if HW_FLOOR && CAMPAIGN_NATIVE
    campaignBeginAttack();
#endif
    frenzyAttackHalfTick=0;
    if(playerClass==1)aimRanged();
   }
  }
 }
 if(attackActive){
  attackTime+=dt;
  if(!playerClass&&!magicCasting){
   /* Carry odd ticks so the +50% rate is independent of frame pacing. */
   unsigned halfTicks=frenzyElapsed+frenzyAttackHalfTick;
   attackTime+=halfTicks/2;
   frenzyAttackHalfTick=halfTicks%2;
  }
  int weaponRelease=playerClass==0?4500:playerClass==1?(6*16384+19)/20:((STAFF_IMPACT_FRAME-1)*16384+19)/20;
  int weaponDuration=playerClass==0?10500:playerClass==1?9831:(STAFF_ATTACK_FRAMES*16384+19)/20;
#if HW_FLOOR && CAMPAIGN_NATIVE
  weaponRelease=campaignAttackRelease();weaponDuration=campaignAttackDuration();
#endif
  int release=magicCasting?divi((magicCastClass==0?14:magicCastClass==1?12:8)*16384+19,20):weaponRelease;
  if(!attackHit&&attackTime>=release){attackHit=1;if(magicCasting){unsigned pre=dt-(attackTime-release);magicAdvance(pre);magicElapsed-=pre;magicRelease();}else if(playerClass==1){
   if(heading!=attackAimHeading||(attackAimTarget>=0&&
       !playerCanTarget(attackAimTarget,distanceSq(px,pz,enemies[attackAimTarget].x,enemies[attackAimTarget].z))))aimRanged();
   fireRanged(attackTime-release);
  }else {audioPlay(AUDIO_SWING,AUDIO_COMBAT);strike();}}
  if(attackTime>=(magicCasting?divi(magicCastFrames()*16384+19,20):weaponDuration)){attackActive=0;attackTime=0;magicCasting=0;}
 }else if(!chasing&&playerHealth>0&&!campaignRecoveryTicks&&!barrageShotsLeft&&!meditationTime){
  int cs=sine[(yaw+64)&255],sn=sine[yaw],scale=dx&&dz?181:256;
  int vx=((dx*cs+dz*sn)*scale)>>8,vz=((dz*cs-dx*sn)*scale)>>8;
  movePlayer(dt,vx,vz,inputHeading(dx,dz));
 }
 /* Exact 20-Hz accumulator for the 16,384-Hz hardware timer. */
 updateTraps(dt);
 tickWorldProps(dt);
 advanceCombat(dt,magicElapsed);
 advanceMeditation(dt);
}
#include "panel.inc"
#ifndef HOST_TEST
/* Faster memory where the hardware allows it (as Tomb Raider GBA does):
 * ROM first access in 2 waits instead of 3, and EWRAM in 1 wait instead of
 * 2 through the undocumented internal memory control register. Each is
 * verified by reading back known data and reverted when it fails (GBA
 * Micro, DS, slow flash carts). Runs from IWRAM while ROM timing changes. */
#ifndef MEMORY_BOOST
#define MEMORY_BOOST 1
#endif
#define BOOST_WORDS 64
static const unsigned boostRomMagic[BOOST_WORDS]={
#define B4(i) 0x9E3779B9u*(i+1),0x9E3779B9u*(i+2),0x9E3779B9u*(i+3),0x9E3779B9u*(i+4)
 B4(0),B4(4),B4(8),B4(12),B4(16),B4(20),B4(24),B4(28),B4(32),B4(36),B4(40),B4(44),B4(48),B4(52),B4(56),B4(60)
#undef B4
};
static int boostedRom,boostedEwram;
static __attribute__((noinline)) void boostMemory(void){
 const volatile unsigned*rom=boostRomMagic;
 REG(0x4000204)=0x431B;  /* WS0: N=2, S=1, prefetch */
 int ok=1;
 for(int i=0;i<BOOST_WORDS;i++)if(rom[i]!=0x9E3779B9u*(i+1))ok=0;
 for(int i=0,j=BOOST_WORDS-1;i<BOOST_WORDS;i++,j--)if(rom[i]!=0x9E3779B9u*(i+1)||rom[j]!=0x9E3779B9u*(j+1))ok=0;
 if(!ok)REG(0x4000204)=0x4317;
 boostedRom=ok;
 *(volatile unsigned*)0x4000800=0x0E000020u;
 volatile unsigned*mem=(volatile unsigned*)sceneDepth;
 for(int i=0;i<BOOST_WORDS;i++)mem[i]=0x5A5A0000u+i*0x01010101u;
 ok=1;for(int i=0;i<BOOST_WORDS;i++)if(mem[i]!=0x5A5A0000u+i*0x01010101u)ok=0;
 if(!ok)*(volatile unsigned*)0x4000800=0x0D000020u;
 boostedEwram=ok;
}
ROM_CODE int main(void){
 REG(0x4000204)=0x4317;REG(0x4000000)=0x0444;REG(0x4000020)=256;REG(0x4000026)=256;
#if MEMORY_BOOST
 boostMemory();
#endif
 for(int i=0;i<256;i++)((volatile u16*)0x5000000)[i]=palette[i];
#if HW_FLOOR
 for(int l=0;l<16;l++)for(int i=0;i<256;i++){int c=shadesSource[l][i];shades[l][i]=c?c:CONTENT_BLACK;}
 hwFloorInit();hwCorpseInit();
 for(int i=0;i<256;i++)((volatile u16*)0x5000200)[i]=palette[i];
#endif
 /* Reciprocal table is immutable ROM data. */
#if HW_FLOOR && CAMPAIGN_GENERATOR_TEST
 testCampaignGenerator();
#endif
#if CAMPAIGN_CODEC_TEST
 campaignTestCodec();for(;;){}
#endif
 initFloor();initPanel();systemBrightness=2;if(!TOWN_ENABLED)reset();enterSystemPage(SYSTEM_TITLE);if(TOWN_ENABLED)titlePage=TITLE_SPLASH;PROFILE_INIT();REG(0x4000108)=0;REG(0x400010a)=0x83;unsigned last=REG(0x4000108);int page=0,wasMenu[2]={0},paletteMode=2;unsigned loadingSeen=campaignLoadingStarts;
 audioInit();
 REG(0x4000004)|=8;REG(0x4000200)|=1;
 for(;;){
  int keys=~REG(0x4000130)&1023;unsigned now=REG(0x4000108),dt=(now-last)&65535;last=now;if(dt>4096)dt=4096;
  PROFILE_BEGIN(UPDATE);update(dt,keys);if(effectDuration)audioUpdate();PROFILE_END(UPDATE);
  if(loadingSeen!=campaignLoadingStarts){loadingSeen=campaignLoadingStarts;paletteMode=-1;last=REG(0x4000108);}
#if HW_FLOOR
  fb=hwPages[page];
#else
  fb=(volatile u16*)(0x6000000+(page?0xA000:0));
#endif
  int inMenu=quickPage!=FIELD||magicMenu;
  if(inMenu||wasMenu[page])waitFlip();
#if HW_FLOOR && CAMPAIGN_NATIVE
  static int inventoryTier;
  if(quickPage==INVENTORY&&!inventoryTier)inventoryTier=1+armorTier;
#endif
  if(!inMenu){
   uiInvalidateMenu();
#if HW_FLOOR && CAMPAIGN_NATIVE
   if(inventoryTier){
    if(inventoryTier!=1+armorTier){warmEquippedArmor();last=REG(0x4000108);}
    inventoryTier=0;
   }
#endif
   if(wasMenu[page]){
    magicHudValid[page]=0;
    for(int i=0;i<48*120;i++)fb[112*120+i]=panelPixels[6*120+i];
    lifeCached[page]=manaCached[page]=classCached[page]=-1;
   }
   if((pz>>8)*80+(px>>8)!=lastMapCell)updateSystemMap();
   drawScene();waitFlip();
#if HW_FLOOR
   PROFILE_BEGIN(HW_FLOOR);hwFloorPrepare();PROFILE_END(HW_FLOOR);
#endif

   PROFILE_BEGIN(HUD);hud(page);magicHud();PROFILE_END(HUD);
  }
  if(inMenu||mapVisible||pickupNoticeTime)drawSystemView();
#if HW_FLOOR && CAMPAIGN_NATIVE
  if(campaignEndingTicks>=141&&!inMenu){
   uiFill(12,32,216,65,0);uiCenter(42,"DIABLO DEFEATED",UI_GOLD);
   uiCenter(62,"The Lord of Terror has fallen.",UI_WHITE);
   uiCenter(80,"Start: save or return to menu",UI_WHITE);
  }
#endif
  wasMenu[page]=inMenu;
  PROFILE_BEGIN(WAIT);
  int newPalette=(inMenu&&quickPage==SYSTEM_TITLE&&titlePage==TITLE_CREDITS?100:0)+systemBrightness+(inMenu?(quickPage==SYSTEM_TITLE?20:(quickPage==INVENTORY||quickPage==TOWN_NPC)?10:5):inTown?15:0);
  if(newPalette!=paletteMode){
   /* Palette changes stay synchronous with their page flip. */
   waitFlip();
   while(REG(0x4000006)>=160){}while(REG(0x4000006)<160){}
   publishSystemPalette();paletteMode=newPalette;
#if HW_FLOOR
   hwFlip(page,!inMenu);
  }else{flipDisplay=page|((!inMenu)<<1);flipPending=1;}
#else
   REG(0x4000000)=0x0444|(page?16:0);
  }else{flipDisplay=0x0444|(page?16:0);flipPending=1;}
#endif
#if !(HW_FLOOR && CAMPAIGN_NATIVE)
  page^=1;
#endif
  renderFrames++;
  PROFILE_END(WAIT);PROFILE_FRAME();
 }
}
#endif
