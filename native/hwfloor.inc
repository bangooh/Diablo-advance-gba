/* Hardware floor (HW_FLOOR, full-width GBA build): video mode 1.
 *
 * BG2 is an affine background holding the floor: 16x16 dungeon cells around
 * the hero as a wrapping 64x64-tile map, one 8x8 tile per 64 world units.
 * An HBlank DMA reloads its affine parameters every scanline, so the
 * hardware draws the perspective floor ("mode 7") at no CPU cost. Each map
 * tile carries one of 15 light levels by its distance from the hero; tiles
 * beyond the light are black.
 *
 * BG0 is a 256-colour text background made of 600 unique tiles: the software
 * bitmap (walls, props, actors, HUD) drawn as before into an EWRAM page and
 * copied into tile order at the VBlank flip. Colour 0 is transparent, so
 * the floor shows wherever nothing was drawn; content uses 167 for black.
 * A window keeps the floor out of the HUD rows. */
typedef unsigned u32;
#if HW_DOOR_HIDE
static int nearDoorCut(int x,int z);
static int nearDoorCutSignature(void);
static int nearDoorCell,nearDoorAlongX,nearDoorMin,nearDoorMax;
static int hwPreparedCut,hwMapCut[2];
#endif
static void hwCorpsesFlip(int b);
#if HW_WALL_STRIPS
static void hwWallsFlip(void);
static void hwWallsBegin(void);
#endif
static int hwCorpseSignature(void);
static int hwCorpsesPrepare(int b);
#define HW_BG0_TILES ((volatile u32*)0x06004000)
#define HW_BG0_MAP ((volatile u16*)0x0600D800)
#define HW_BG2_TILES ((volatile u32*)0x06000000)
#define HW_BG2_MAP(i) ((volatile u32*)(0x0600E000+((i)<<12)))
#define HW_BLACK_TILE 240
#ifndef HW_LIGHT_STEP
#define HW_LIGHT_STEP 32
#endif
#define HW_DISPCNT_FIELD (1|0x40|0x100|0x400|0x1000|0x2000)
#define HW_DISPCNT_MENU (1|0x100)
#if !CAMPAIGN_NATIVE
static u16 hwPages[2][160*120] __attribute__((aligned(4)));
#endif
static u32 hwHdma[2][160][4] __attribute__((aligned(4)));
static u8 hwMap[64*64] __attribute__((aligned(4)));
static u8 hwLevel[400];
static int hwLightDistance;
/* Equipment scales the dungeon falloff. Geometry, town fog and targeting
 * still use their fixed visibility limits. Quarter levels also feed walls. */
static ROM_CODE void hwDungeonLevels(int radius){
 hwLightDistance=radius;
 for(int i=0;i<400;i++){int l=divi(root((i<<12)+2048)*60,radius);hwLevel[i]=l>63?63:l;}
}
#ifdef HW_DEBUG_TIMING
static volatile int hwLateCount,hwLateMax,hwFlipEndLine,hwFlipStartMax,hwFlipCycles;
#endif
static volatile int hwShown,hwNext,hwFloorOn;
static int hwCorpseBuffersLive FAST_DATA=2,hwPreparedCorpses FAST_DATA=-1,hwPreparedX FAST_DATA=-1,hwPreparedZ FAST_DATA,hwPreparedYaw FAST_DATA=-1;

static ROM_CODE void hwFloorInit(void){
 REG(0x4000008)=0x80|(1<<2)|(27<<8);           /* BG0: 8bpp, chars 1, map 27 */
 REG(0x400000C)=(HW_WALL_STRIPS?2:1)|(0<<2)|(28<<8)|0x2000|0x8000; /* BG2: prio 1, map 28, wrap, 64x64 */
 REG(0x4000040)=240;REG(0x4000044)=VIEW_HEIGHT;  /* WIN0: the 3D view */
 REG(0x4000048)=0x15;REG(0x400004A)=0x01;        /* floor, corpses inside only */
 for(int ty=0;ty<32;ty++)for(int tx=0;tx<32;tx++)
  HW_BG0_MAP[ty*32+tx]=tx<30&&ty<20?ty*30+tx:0;
 /* Floor tiles: light level l, tile t of the 32x32 cell texture -> l*16+t. */
 for(int l=0;l<15;l++)for(int t=0;t<16;t++)for(int r=0;r<8;r++){
  const u8*row=&litFloor[0][l][(((t>>2)*8+r)<<5)+(t&3)*8];
  volatile u32*d=HW_BG2_TILES+(l*16+t)*16+r*2;
  d[0]=row[0]|row[1]<<8|row[2]<<16|(u32)row[3]<<24;
  d[1]=row[4]|row[5]<<8|row[6]<<16|(u32)row[7]<<24;
 }
 for(int i=0;i<16;i++)HW_BG2_TILES[HW_BLACK_TILE*16+i]=0;
 for(int i=0;i<1024;i++)HW_BG2_MAP(0)[i]=HW_BG2_MAP(1)[i]=0xF0F0F0F0u;
 /* Light in quarter levels; tiles dither between neighbouring levels. */
 hwDungeonLevels(VISIBILITY_RADIUS);
 for(int b=0;b<2;b++)for(int y=0;y<160;y++)for(int k=0;k<4;k++)hwHdma[b][y][k]=0;
 fb=hwPages[0];
 REG(0x4000000)=HW_DISPCNT_MENU;
}

#if CAMPAIGN_NATIVE
#include "campaign/town_floor_bands.h"
#include "build/town-floor-shading.h"
#include "campaign/town_floor_cache.inc"
#ifdef PROFILE_TIMERS
static volatile unsigned townDiagNoFog,townDiagCacheOverflow;
#endif
static __attribute__((noinline)) void hwBuildTownMap(int x,int z,volatile u32*dst){
 /* Every in-map cell is written once (band 0 is fog); the patterns used
  * are recorded on the way for hwTownPlan instead of a second scan. */
 u8 needed[TOWN_FLOOR_VARIANTS];for(int i=0;i<TOWN_FLOOR_VARIANTS;i++)needed[i]=0;
 int tx0=(x>>7)-32,tz0=(z>>7)-32;
 unsigned phase=(((z&127)>>5)*4+((x&127)>>5))*64;
 for(int dz=0;dz<64;dz++){
  int tz=tz0+dz,cz=tz>>1;
  if((unsigned)cz>=80){for(int dx=0;dx<64;dx++)hwMap[((tz&63)<<6)+((tx0+dx)&63)]=TOWN_EMPTY_PATTERN;continue;}
  const u8*runs=townBandRuns+townBandOffsets[phase+dz];u8*row=hwMap+((tz&63)<<6);
  const u8*patterns=townFloorPatterns+cz*80,*cells=dungeonCells+cz*80;
  int dx=0;
  do{
   int end=*runs++,band=*runs++;
   /* Two map tiles share one town cell (cx=tx>>1): an even tile with its
    * odd neighbour in the same run is written as one halfword. */
   if(!band){
    while(dx<end){
     const int tx=tx0+dx,two=!(tx&1)&&dx+1<end;
     const int value=(unsigned)(tx>>1)>=80?TOWN_EMPTY_PATTERN:(needed[TOWN_FOG_PATTERN]=1,TOWN_FOG_PATTERN);
     if(two){*(u16*)(row+(tx&63))=value*0x101;dx+=2;}else{row[tx&63]=value;dx++;}
    }
    continue;
   }
   while(dx<end){
    const int tx=tx0+dx,cx=tx>>1,two=!(tx&1)&&dx+1<end;
    int variant;
    if((unsigned)cx>=80)variant=TOWN_EMPTY_PATTERN;
    else{
     /* The high bit marks a building footprint, including the cathedral. */
     const int tile=patterns[cx],pattern=tile&127;
     if(band>=3){
#ifdef PROFILE_TIMERS
      if(townDiagNoFog)variant=pattern;else
#endif
      variant=townFogVariants[band-3][pattern];
     }
     else if((tile&128)&&!cells[cx])variant=TOWN_DARK_PATTERN;
     else variant=band==2?townFarVariants[pattern]:pattern;
     needed[variant]=1;
    }
    if(two){*(u16*)(row+(tx&63))=variant*0x101;dx+=2;}else{row[tx&63]=variant;dx++;}
   }
  }while(dx<64);
 }
 if(!hwTownPlan(hwShown^1,hwMap,needed,dst)){
#ifdef PROFILE_TIMERS
  townDiagCacheOverflow++;
#endif
  /* Never publish truncated tile IDs if a future asset set exceeds capacity. */
  for(int i=0;i<1024;i++)dst[i]=0xF0F0F0F0u;
 }
}
#endif
/* Dungeon lit map: the hwBuildMap tile loop with the dungeon constants,
 * the cell tests once per cell and the row's dither and bits hoisted. */
#if CAMERA_OCCLUSION_HIDE
/* Four dungeon palettes combined: 80% of the previous cutaway brightness,
 * about 56% of normal. Door cells retain their original lighting below. */
static const u8 cameraDarkLevel[64]={27,27,28,29,29,30,30,30,31,31,31,31,33,34,34,36,36,36,37,37,38,38,39,41,41,41,42,42,42,43,44,44,46,46,46,46,46,46,47,48,48,48,50,50,50,52,52,52,53,53,54,55,56,57,57,58,58,58,59,59,60,61,62,63};
#endif
static ROM_CODE __attribute__((noinline,target("thumb"))) void hwBuildDungeonMap(int x,int z){
 static const u8 dither[2][2]={{0,2},{3,1}};
 const int tx0=(x>>6)-20,tz0=(z>>6)-20,lamps=campaignArtFloor()<4;
#if HW_DOOR_HIDE
 /* nearDoorCut and nativeLampPiece written out: Thumb code cannot inline
  * the ARM originals. */
 const int door=nearDoorCell>=0,alongX=nearDoorAlongX;
 const int line=alongX?nearDoorCell/80:nearDoorCell%80,lo=nearDoorMin,hi=nearDoorMax;
#endif
 for(int tz=tz0;tz<tz0+41;tz++){
  const int cz=tz>>2,ez=(tz<<6)+32-z;
  if((unsigned)cz>=80)continue;
  const int ez2=ez*ez;
  if(ez2>=VISIBILITY_RADIUS_SQ)continue;
  u8*row=hwMap+((tz&63)<<6);
  const u8*cells=dungeonCells+cz*80;const u16*pieces=dungeonPieces+cz*80;
  const u8*dith=dither[tz&1];const int rowBits=(tz&3)<<2;
  /* The lit circle is convex: trim the row to the tiles with d<400 and
   * to the 80-cell map, so the tile loop needs neither test. */
  int txs=tx0,txe=tx0+40,ex=(tx0<<6)+32-x,exe=(txe<<6)+32-x;
  while(txs<=txe&&ex*ex+ez2>=400*4096){txs++;ex+=64;}
  while(txe>=txs&&exe*exe+ez2>=400*4096){txe--;exe-=64;}
  if(txs<0){ex-=txs*64;txs=0;}
  if(txe>319)txe=319;
  for(int cx=txs>>2;cx<=txe>>2;cx++){
   const int kind=cells[cx];
   const int solid=!(kind||(lamps&&pieces[cx]==270));
#if CAMERA_OCCLUSION_HIDE
   /* The cutaway hides the frame, but the threshold keeps the normal
    * floor light so it remains distinct from the walls on either side. */
   const int cell=cz*80+cx;
   const int hidden=kind!=2&&((cameraHiddenCells[cell>>3]>>(cell&7))&1);
#else
   const int hidden=0;
#endif
   int t=cx*4,te=t+3;
   if(t<txs)t=txs;
   if(te>txe)te=txe;
#if HW_DOOR_HIDE
   if(solid&&!(door&&(alongX?cz==line&&cx>=lo&&cx<=hi:cx==line&&cz>=lo&&cz<=hi))){ex+=(te-t+1)*64;continue;}
#else
   if(solid&&!hidden){ex+=(te-t+1)*64;continue;}
#endif
   for(;t<=te;t++,ex+=64){
    const unsigned d=(unsigned)(ex*ex+ez2)>>12;
    int level=hwLevel[d];
#if CAMERA_OCCLUSION_HIDE
    if(hidden)level=cameraDarkLevel[level>63?63:level];
#endif
    int l=(level+dith[t&1])>>2;
    if(solid&&!hidden){l+=2;if(l>14)l=14;}
    if(l<15)row[t&63]=l*16+rowBits+(t&3);
   }
  }
 }
}
/* Lit map for the hero at (x,z): 41x41 tiles around the hero, black
 * elsewhere. Levels use the tile centre's distance. */
static void hwBuildMap(int x,int z,volatile u32*dst){
#if CAMPAIGN_NATIVE
 if(inTown){hwBuildTownMap(x,z,dst);return;}
#endif
 static const u8 dither[2][2]={{0,2},{3,1}};
 u32*m32=(u32*)hwMap;
#ifndef HOST_TEST
 {volatile u32 fill=inTown?(TOWN_FOG_PATTERN*4)*0x01010101u:0xF0F0F0F0u;dmaWords(&fill,m32,1024,1);}
#else
 for(int i=0;i<1024;i++)m32[i]=inTown?(TOWN_FOG_PATTERN*4)*0x01010101u:0xF0F0F0F0u;
#endif
 if(!inTown){hwBuildDungeonMap(x,z);goto copy;}
 const int radius=inTown?32:20,size=inTown?64:41;
 const int shift=inTown?7:6,cellShift=inTown?1:2;
 const int tx0=(x>>shift)-radius,tz0=(z>>shift)-radius;
 for(int dz=0;dz<size;dz++){
  int tz=tz0+dz,cz=tz>>cellShift,ez=(tz<<shift)+(1<<(shift-1))-z;
  if((unsigned)cz>=80)continue;
  u8*row=hwMap+((tz&63)<<6);const int ez2=ez*ez;
  if(ez2>=(inTown?4096*4096:VISIBILITY_RADIUS_SQ))continue;
  const u8*cells=dungeonCells+cz*80;const u16*pieces=dungeonPieces+cz*80;
  int ex=(tx0<<shift)+(1<<(shift-1))-x;
  for(int dx=0;dx<size;dx++,ex+=(1<<shift)){
   int tx=tx0+dx,cx=tx>>cellShift;
   unsigned d=(unsigned)(ex*ex+ez2)>>12;
   if((!inTown&&d>=400)||(unsigned)cx>=80)continue;
#if CAMPAIGN_NATIVE
   if(inTown){
    int ds=ex*ex+ez2;if(ds<4096*4096){int tile=townFloorPatterns[cz*80+cx],pattern=tile&127;
     int variant=(tile&128)&&!cells[cx]?TOWN_DARK_PATTERN:(ds>1024*1024?townFarVariants[pattern]:pattern);
     if(ds>2048*2048){int fog=ds>3072*3072?3:ds>2560*2560?2:ds>2304*2304?1:0;variant=townFogVariants[fog][pattern];}
     row[tx&63]=variant*4+((tz&1)<<1)+(tx&1);
    }continue;
   }
#endif
   int solid=!(cells[cx]||nativeLampPiece(pieces[cx]));
#if HW_DOOR_HIDE
   if(solid&&!nearDoorCut(cx,cz))continue;
#else
   if(solid)continue;
#endif
   int l=(hwLevel[d]+dither[tz&1][tx&1])>>2;
   if(solid){l+=2;if(l>14)l=14;}
   if(l<15)row[tx&63]=l*16+((tz&3)<<2)+(tx&3);
  }
 }
copy:
#ifndef HOST_TEST
 dmaWords(m32,dst,1024,0);
#else
 for(int i=0;i<1024;i++)dst[i]=m32[i];
#endif
}
/* Camera-dependent floor: per-row affine parameters and, when the hero has
 * moved 32 units, the lit map, into the buffer not on screen. Call only
 * when no flip is pending. */
static int hwMapX[2] FAST_DATA={-1,-1},hwMapZ[2] FAST_DATA={-1,-1};
/* Town affine rows and dungeon wall coverage never coexist. Reset the
 * town depth tag whenever the dungeon uses this storage. */
static union {
 int townRows[VIEW_HEIGHT][3];
 unsigned cover[240];
} hwProjection;
#define hwTownRows hwProjection.townRows
static int hwTownRowsDepth=-1;
static void hwFloorPrepare(void){
#if CAMERA_OCCLUSION_HIDE
 static unsigned preparedMask;
 if(preparedMask!=cameraMaskHash){hwPreparedX=-1;hwMapX[0]=hwMapX[1]=-1;preparedMask=cameraMaskHash;}
#endif
 int corpses=hwCorpseSignature();
#if HW_DOOR_HIDE
 int cut=nearDoorCutSignature();
 if(cut!=hwPreparedCut){hwPreparedX=-1;hwPreparedCut=cut;}
#endif
 if(px==hwPreparedX&&pz==hwPreparedZ&&yaw==hwPreparedYaw&&corpses==hwPreparedCorpses)return;
 int b=hwShown^1;hwPreparedCorpses=corpses;
 /* With no corpses, only until both sprite buffers are cleared. A corpse
  * still waiting for a free sprite block asks for another pass. */
 if(corpses||hwCorpseBuffersLive){
  if(hwCorpsesPrepare(b))hwPreparedCorpses=~corpses;
  hwCorpseBuffersLive=corpses?2:hwCorpseBuffersLive-1;
 }
 if(inTown&&hwTownRowsDepth!=CAMERA_ACTIVE_DEPTH){
  for(int y=0;y<VIEW_HEIGHT;y++){
   int rise=GROUND_Y-y,den=planeDenominator(rise),fw=den>0?planeForward(rise,0,den):TOWN_VISIBILITY_RADIUS+512;
   int depth=cameraDepthUnclamped(fw,0);
   hwTownRows[y][0]=fw;hwTownRows[y][1]=cameraScreenRay(-CAMERA_CENTER_X*depth*256);hwTownRows[y][2]=cameraScreenRay(depth*256);
  }
  hwTownRowsDepth=CAMERA_ACTIVE_DEPTH;
 }
 const int sn=sine[yaw],cs=sine[(yaw+64)&255];
 u32(*t)[4]=hwHdma[b];
 const u32 blackX=inTown?(u32)((((px>>7)-32)*2048)+128):(u32)((px+2048)*32),blackZ=inTown?(u32)((((pz>>7)-32)*2048)+128):(u32)((pz+2048)*32);
 for(int y=0;y<VIEW_HEIGHT;y++){
  const FloorRow*r=&floorRows[y];FloorRow townRow;
  if(inTown){
   townRow=(FloorRow){.start=0,.end=240,.fw=hwTownRows[y][0],.side=hwTownRows[y][1],.step=hwTownRows[y][2]};r=&townRow;
  }
  /* Rows that see no lit floor (or step too far for 8.8 parameters) sample
   * the black half of the wrapped map. */
  if(r->start==r->end||r->fw>(inTown?4096:VISIBILITY_RADIUS)+256){t[y][0]=t[y][1]=0;t[y][2]=blackX;t[y][3]=blackZ;continue;}
  int pa=(r->step*cs)>>(inTown?12:11),pc=-((r->step*sn)>>(inTown?12:11));
  int sc=(r->side>>4)*cs>>4,ss=(r->side>>4)*sn>>4;
  t[y][0]=(u16)pa;t[y][1]=(u16)pc;
  t[y][2]=(u32)(px*32+((sc+r->fw*sn)>>3));
  t[y][3]=(u32)(pz*32+((r->fw*cs-ss)>>3));
  if(inTown){t[y][2]>>=1;t[y][3]>>=1;}
 }
 /* The lit map follows the hero in HW_LIGHT_STEP steps; dithered quarter
  * levels spread each step's changes over many tiles. */
 int lx=(px&~(HW_LIGHT_STEP-1))+HW_LIGHT_STEP/2,lz=(pz&~(HW_LIGHT_STEP-1))+HW_LIGHT_STEP/2;
 if(hwMapX[b]!=lx||hwMapZ[b]!=lz
#if HW_DOOR_HIDE
 ||hwMapCut[b]!=cut
#endif
 ){
#if HW_DOOR_HIDE
 hwMapCut[b]=cut;
#endif
PROFILE_BEGIN(MAP);
if(inTown&&hwMapX[b^1]==lx&&hwMapZ[b^1]==lz){
#ifndef HOST_TEST
 dmaWords(HW_BG2_MAP(b^1),HW_BG2_MAP(b),1024,0);
#else
 for(int i=0;i<1024;i++)HW_BG2_MAP(b)[i]=HW_BG2_MAP(b^1)[i];
#endif
#if CAMPAIGN_NATIVE
 for(int i=0;i<64;i++)hwTownKeys[b][i]=hwTownKeys[b^1][i];
#endif
}else if(!inTown&&hwMapX[b^1]==lx&&hwMapZ[b^1]==lz
#if HW_DOOR_HIDE
 &&hwMapCut[b^1]==cut
#endif
){
 /* The other page already holds this dungeon map (same light step and
  * door cut): both pages follow the hero, so each step built it twice. */
#ifndef HOST_TEST
 dmaWords(HW_BG2_MAP(b^1),HW_BG2_MAP(b),1024,0);
#else
 for(int i=0;i<1024;i++)HW_BG2_MAP(b)[i]=HW_BG2_MAP(b^1)[i];
#endif
}else hwBuildMap(lx,lz,HW_BG2_MAP(b));
PROFILE_END(MAP);hwMapX[b]=lx;hwMapZ[b]=lz;}
 hwNext=b;hwPreparedX=px;hwPreparedZ=pz;hwPreparedYaw=yaw;
}

/* EWRAM page -> BG0 tiles: each 8-pixel run of a bitmap row is one tile row. */
void hwCopyRowAsm(const void*src,volatile void*dst);
static __attribute__((noinline)) void hwCopyRows(const u16*page,int ty0,int ty1){
 for(int y=ty0*8;y<ty1*8;y++)hwCopyRowAsm(page+y*120,HW_BG0_TILES+(y>>3)*30*16+(y&7)*2);
}
/* At VBlank: show a finished page and its floor. */
static void hwVBlank(void);
/* The floor switches first, so the per-line DMA restarts before line 0;
 * then the copy, top rows first, mostly inside VBlank. */
static void hwFlip(int page,int floorOn){
#ifdef HW_DEBUG_NOFLOOR
 floorOn=0;
#endif
#if CAMPAIGN_NATIVE
 if(inTown&&floorOn)hwTownUpload(hwNext);
#endif
 hwShown=hwNext;hwFloorOn=floorOn;
 hwCorpsesFlip(hwShown);
#if HW_WALL_STRIPS
 hwWallsFlip();
#endif
 REG(0x400000C)=(HW_WALL_STRIPS?2:1)|((28+2*hwShown)<<8)|0x2000|0x8000;
 REG(0x4000000)=floorOn?HW_DISPCNT_FIELD:HW_DISPCNT_MENU;
 hwVBlank();
#ifdef HW_DEBUG_TIMING
 {int line=REG(0x4000006);int rel=line>=160?line-160:line+68;if(rel>hwFlipStartMax)hwFlipStartMax=rel;REG(0x400010E)=0;REG(0x400010C)=0;REG(0x400010E)=0x81;}
#endif
 /* The bottom panel (tile rows 14-19) only when this page redrew it, and
  * in full around menus and every 32 flips in case anything else drew. */
 static int fullCopies FAST_DATA=4,flips FAST_DATA;
 if(!floorOn)fullCopies=4;
 int rows=14;
 if(fullCopies||hwPanelDirty[page]||!(++flips&31)){rows=20;if(fullCopies)fullCopies--;hwPanelDirty[page]=0;}
 hwCopyRows(hwPages[page],0,rows);
 uiInventoryFlip(floorOn);
#ifdef HW_DEBUG_TIMING
 {int t=REG(0x400010C);if(t>hwFlipCycles)hwFlipCycles=t;}
#endif
#ifdef HW_DEBUG_TIMING
 {int line=REG(0x4000006);if(line<160&&line>hwFlipEndLine)hwFlipEndLine=line;}
#endif
}
/* Every VBlank: restart the per-line affine DMA from line 0. */
static void hwVBlank(void){
#ifdef HW_DEBUG_TIMING
 {int line=REG(0x4000006);if(line<160){hwLateCount++;if(line>hwLateMax)hwLateMax=line;}}
#endif
 const u32*t=hwHdma[hwShown][0];
 *(volatile u32*)0x40000B8=0;
 *(volatile u32*)0x4000020=t[0];*(volatile u32*)0x4000024=t[1];
 *(volatile u32*)0x4000028=t[2];*(volatile u32*)0x400002C=t[3];
 *(volatile u32*)0x40000B0=(u32)(t+4);
 *(volatile u32*)0x40000B4=0x4000020;
 *(volatile u32*)0x40000B8=4|((u32)(0x8000|0x2000|0x400|0x200|0x60)<<16);
}
