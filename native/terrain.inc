#ifndef TERRAIN_XSTEP
#define TERRAIN_XSTEP 1
#endif
#ifndef TERRAIN_YSTEP
#define TERRAIN_YSTEP 1
#endif
/* Full-width builds draw the top TERRAIN_HALF_BAND rows (the far distance)
 * like the low build: one sample per pixel pair on even rows only, copied
 * down to the odd rows by expandTerrain. 0 (the current default) keeps full resolution. */
/* Barrels, chests and sarcophagi from the original art instead of polygons
 * (0: polygons). The sprite sarcophagus keeps the original's larger size. */
#ifndef PROP_SPRITES
#define PROP_SPRITES 1
#endif
#if PROP_SPRITES
#define COFFIN_HALF_X 100
#define COFFIN_HALF_Z 180
#else
#define COFFIN_HALF_X 56
#define COFFIN_HALF_Z 86
#endif
#if PROP_SPRITES
static void drawPropSprites(void);
#endif
/* Off for now: set to 48 to draw the top rows at half resolution. */
#ifndef TERRAIN_HALF_BAND
#define TERRAIN_HALF_BAND 0
#endif
/* Test aid: original-art props placed just ahead of the first start. */
#ifndef START_PROP_SHOWCASE
#define START_PROP_SHOWCASE 1
#endif
#if TERRAIN_HALF_BAND && (TERRAIN_XSTEP > 1 || TERRAIN_YSTEP > 1 || (TERRAIN_HALF_BAND & 1))
#error "TERRAIN_HALF_BAND needs a full-width build and an even row count"
#endif
/* Full-width builds draw the whole view at half resolution (the low build's
 * way) while the camera turns, when the view moves too fast to see it; a
 * still or walking view is rebuilt at full resolution. */
#ifndef TURN_HALF_RES
#if TERRAIN_XSTEP == 1 && TERRAIN_YSTEP == 1 && !defined(HOST_TEST)
#define TURN_HALF_RES 1
#else
#define TURN_HALF_RES 0
#endif
#endif
#if TURN_HALF_RES || TERRAIN_HALF_BAND
#define TERRAIN_HALF_ON 1
/* Rows drawn at half resolution in the terrain being built (even). */
static int terrainBand=TERRAIN_HALF_BAND;
#define HALF_BAND terrainBand
#else
#define TERRAIN_HALF_ON 0
#endif
/* Level-one terrain shared by player, AI and missiles. Door bits survive only
 * this run; opening a door invalidates both cached color and cached depth. */
#define WALL_HEIGHT 560
#ifndef TALL_DUNGEON_WALLS
#define TALL_DUNGEON_WALLS 0
#endif
#define DUNGEON_WALL_TOP (TALL_DUNGEON_WALLS?1120:WALL_HEIGHT)
#define DOOR_WIDTH 432
#define DOOR_HEIGHT 576
#define DOOR_LEAF_WIDTH 216
#ifndef WALL_TEXTURE_HALF
#define WALL_TEXTURE_HALF 0
#endif
#define WALL_TEXELS (2560 >> (2*WALL_TEXTURE_HALF))
#if HW_FLOOR && CAMPAIGN_NATIVE && defined(PACKED_MASONRY)
extern const u8 (*const masonryTextures[20])[WALL_TEXELS];
#else
extern const u8 masonryTextures[20][16][WALL_TEXELS];
#endif
#include "door_assets.h"
#if HW_FLOOR && CAMPAIGN_NATIVE
/* No extra arena: depth and the two display pages are disposable during load.
 * The save snapshot occupies floorCache, outside this storage. */
static union {
 struct {u16 depth[VIEW_HEIGHT*240];u16 pages[2][160*120];} render;
 u8 generation[2*VIEW_HEIGHT*240+2*2*160*120];
} campaignRenderStorage __attribute__((aligned(4)));
#define sceneDepth campaignRenderStorage.render.depth
#define hwPages campaignRenderStorage.render.pages
#else
static u16 sceneDepth[VIEW_HEIGHT*240] __attribute__((aligned(4)));
#endif
/* Half-height terrain fills only even depth rows on hardware; each odd row
 * would be a copy of the row above, so readers use the even row. */
/* Corpse art sampling block (1 = v0.90's per-pixel corpses). With half-width
 * terrain, coarser corpses are drawn with the floor before expandTerrain. */
#ifndef CORPSE_STEP
#define CORPSE_STEP 2
#endif
#if TERRAIN_XSTEP > 1 && TERRAIN_YSTEP == 2 && CORPSE_STEP > 1
#define CORPSE_HALF_RES 1
#endif
#if TERRAIN_XSTEP > 1 && TERRAIN_YSTEP == 2
#define DEPTH_ROW(y) (sceneDepth+((y)&~1)*240)
#else
#define DEPTH_ROW(y) (sceneDepth+(y)*240)
#endif
static u8 openDoors[800];
static int actorDepth,terrainVisible,floorOcclusion;
static u8 wallRowCovered[VIEW_HEIGHT];
/* Half-width terrain only: rows where any wall span ran (and so may have
 * written depth). Elsewhere the cleared depth row is known to be empty. */
static u8 wallRowTouched[VIEW_HEIGHT];
static int doorOpen(int i){return (openDoors[i>>3]>>(i&7))&1;}
#if HW_FLOOR && CAMPAIGN_NATIVE
#include "campaign/town_collision.inc"
#endif
static int cellOpen(int x,int z){
 if((unsigned)x>=80||(unsigned)z>=80)return 0;
 int i=z*80+x;if(inTown&&dungeonCells[i]==3)return 1;return dungeonCells[i]==1||nativeLampPiece(dungeonPieces[i])||(dungeonCells[i]==2&&doorOpen(i));
}
/* Projectile rays use a point, never a body radius. Keep this small hot
 * predicate in IWRAM without the actor/environment collision machinery. */
static __attribute__((noinline)) int terrainPointFits(int x,int z){
#ifdef OPEN_ARENA_TEST
 return x>=64&&z>=64&&x<=80*256-64&&z<=80*256-64;
#else
 int tx=x>>8,tz=z>>8;
 if((unsigned)tx>=80||(unsigned)tz>=80)return 0;
 int i=tz*80+tx;
#if HW_FLOOR && CAMPAIGN_NATIVE
 if(inTown&&dungeonCells[i]==3)return !townFineBlocks(x,z,0);
#endif
 if(dungeonCells[i]==2){
  int across=(doorAlongX(i)?x:z)&255;
  if(across<128-DOOR_LEAF_WIDTH/2||across>128+DOOR_LEAF_WIDTH/2)return 0;
 }
 return dungeonCells[i]==1||nativeLampPiece(dungeonPieces[i])||(dungeonCells[i]==2&&doorOpen(i));
#endif
}
static FULL_WIDTH_ROM_CODE int terrainFits(int x,int z,int radius){
#ifdef OPEN_ARENA_TEST
 return x>=64&&z>=64&&x<=80*256-64&&z<=80*256-64;
#else
#if HW_FLOOR && CAMPAIGN_NATIVE
 if(inTown&&townFineBlocks(x,z,radius))return 0;
#endif
 if(radius&&environmentBlocks(x,z,radius))return 0;
 int tx=x>>8,tz=z>>8;
 if((unsigned)tx<80&&(unsigned)tz<80&&dungeonCells[tz*80+tx]==2){
  int across=((doorAlongX(tz*80+tx))?x:z)&255;
  if(across<128-DOOR_LEAF_WIDTH/2+radius||across>128+DOOR_LEAF_WIDTH/2-radius)return 0;
 }
 if(!radius)return cellOpen(tx,tz);
 return cellOpen((x-radius)>>8,(z-radius)>>8)&&cellOpen((x+radius)>>8,(z-radius)>>8)
  &&cellOpen((x-radius)>>8,(z+radius)>>8)&&cellOpen((x+radius)>>8,(z+radius)>>8);
#endif
}
static int terrainPath(int ax,int az,int bx,int bz,int radius){
 int dx=bx-ax,dz=bz-az,len=dx<0?-dx:dx,zz=dz<0?-dz:dz;if(zz>len)len=zz;
 int steps=(len+31)>>5;if(!steps)steps=1;
 /* Exact truncating integer DDA: two divisions per segment, not per sample. */
 int sx=divi(dx,steps),sz=divi(dz,steps),rx=dx-sx*steps,rz=dz-sz*steps;
 int signx=rx<0?-1:1,signz=rz<0?-1:1;rx*=signx;rz*=signz;int ex=0,ez=0;
 for(int i=1;i<=steps;i++){
  ax+=sx;az+=sz;ex+=rx;ez+=rz;
  if(ex>=steps){ex-=steps;ax+=signx;}if(ez>=steps){ez-=steps;az+=signz;}
  if(!(radius?terrainFits(ax,az,radius):terrainPointFits(ax,az)))return 0;
 }
 return 1;
}
static int canStand(int x,int z){return terrainFits(x,z,40);}
static __attribute__((noinline)) int clearShot(int ax,int az,int bx,int bz){return terrainPath(ax,az,bx,bz,0);}
static ROM_CODE void drawWalls(int sn,int cs);
static ROM_CODE int useDoor(void);
static ROM_CODE int tryDoorToggle(int cell);

#if CAMERA_OCCLUSION_HIDE
/* Rendering-only footprint mask. Never changes dungeonCells or collision. */
typedef unsigned CameraMaskWord __attribute__((may_alias));
static u8 cameraHiddenCells[800] __attribute__((aligned(4)));
static unsigned cameraMaskHash,cameraHiddenWalls,cameraHiddenObjects;
static ROM_CODE void cameraHideBegin(void){
 CameraMaskWord*words=(CameraMaskWord*)cameraHiddenCells;
 for(unsigned i=0;i<sizeof cameraHiddenCells/4;i++)words[i]=0;
 cameraHiddenWalls=cameraHiddenObjects=0;
}
static ROM_CODE void cameraHideMark(int x,int z){if((unsigned)x<80&&(unsigned)z<80){int c=z*80+x;cameraHiddenCells[c>>3]|=1<<(c&7);}}
static ROM_CODE int cameraHideCell(int x,int z){if((unsigned)x>=80||(unsigned)z>=80)return 0;int c=z*80+x;return cameraHiddenCells[c>>3]>>(c&7)&1;}
static ROM_CODE void cameraHideCommit(void){
 /* Four zero bytes of FNV-1a are just four multiplies modulo 2^32.
  * Only a few cells in this 80x80 mask are hidden in any one view. */
 const CameraMaskWord*words=(const CameraMaskWord*)cameraHiddenCells;
 const unsigned prime=16777619u;
 unsigned h=2166136261u;
 for(unsigned i=0;i<sizeof cameraHiddenCells/4;i++){
  if(!words[i])h*=prime*prime*prime*prime;
  else for(int k=0;k<4;k++)h=(h^cameraHiddenCells[i*4+k])*prime;
 }
 cameraMaskHash=h;
}
#endif
