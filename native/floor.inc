/* Exact original floor samples; terrain color/depth cached at a fixed camera. */
#include "floor_assets.h"
#include "floor_rotations.h"
#include "terrain_assets.h"
#ifdef HOST_TEST
static u8 floorLight[VIEW_HEIGHT][240];
#endif
#include "floor_lit_assets.h"
static const u8 emptyFloor[16*1024]={0};
/* Exact projected offsets depend on yaw, not player movement. */
#if HW_FLOOR
#define FLOOR_SAMPLE_CAPACITY 1 /* the hardware draws the floor */
#else
#define FLOOR_SAMPLE_CAPACITY FLOOR_ROTATION_SAMPLES
#endif
#ifdef FLOOR_FAST_BANK
#include "fast_floor_rotations.h"
#else
static unsigned floorOffsets[FLOOR_SAMPLE_CAPACITY];
#endif
static unsigned short floorOffsetRow[VIEW_HEIGHT];
static int floorGeometryYaw;
#define FLOOR_GRID_MARGIN (VISIBILITY_TILES+1)
static const u8*floorGrid[16*16] FAST_DATA;
static int floorGridX,floorGridZ;
extern const u8 floorPackedLight[];
/* bright0..bright1: the row's span lit brighter than FLOOR_DETAIL_SHADE.
 * Full-width rows sample one texel per pixel pair outside it (far and dark
 * floor); 16 keeps every pixel. */
#ifndef FLOOR_DETAIL_SHADE
#define FLOOR_DETAIL_SHADE 6
#endif
typedef struct { int start,end,fw,side,step,bright0,bright1; } FloorRow;
static FloorRow floorRows[VIEW_HEIGHT];
static int floorFirst,floorLast;
static u16 floorCache[VIEW_HEIGHT*120] __attribute__((aligned(4)));
static int floorCached,floorX,floorZ,floorYaw,floorWaterQuestState;
static int corpseFloorDirty;
static ROM_CODE void initFloor(void){
 floorFirst=VIEW_HEIGHT;floorLast=0;floorCached=0;
 unsigned offset=0;floorGeometryYaw=-1;floorGridX=floorGridZ=-1000;
 for(int y=0;y<VIEW_HEIGHT;y++){
  u8 light[240];for(int x=0;x<240;x++)light[x]=15;
  int lightY=GROUND_Y-y,denom=planeDenominator(lightY);
  if(denom>0){int fw=planeForward(lightY,0,denom);if(fw<VISIBILITY_RADIUS){
   int depth=cameraDepthUnclamped(fw,0),side=cameraScreenRay(-CAMERA_CENTER_X*depth*256),ds=cameraScreenRay(depth*256);
   for(int x=0;x<240;x++,side+=ds){int sx=side>>8;unsigned d=root(sx*sx+fw*fw);light[x]=d>=VISIBILITY_RADIUS?15:divi(d*15,VISIBILITY_RADIUS);}
  }}
#ifdef HOST_TEST
  for(int x=0;x<240;x++)floorLight[y][x]=light[x];
#endif
  FloorRow*r=&floorRows[y];r->start=r->end=0;int a=240,b=0;
  for(int x=0;x<240;x++)if(light[x]<15){if(x<a)a=x;b=x+1;}
  if(a>=b)continue;
  r->start=a&~1;r->end=(b+1)&~1;
  {int c=240,e=0;for(int x=0;x<240;x++)if(light[x]<FLOOR_DETAIL_SHADE){if(x<c)c=x;e=x+1;}
   if(c>=e)c=e=r->start;
   c&=~1;e=(e+1)&~1;if(c<r->start)c=r->start;if(e>r->end)e=r->end;if(e<c)e=c;
   r->bright0=c;r->bright1=e;}
  floorOffsetRow[y]=offset;offset+=r->end-r->start;
#if defined(PROFILE_TIMERS) && !defined(HOST_TEST)
  profileFloorPixels+=r->end-r->start;
#endif
  int Y=GROUND_Y-y;r->fw=planeForward(Y,0,planeDenominator(Y));
  int depth=cameraDepthUnclamped(r->fw,0);r->side=cameraScreenRay(-CAMERA_CENTER_X*depth*256);r->step=cameraScreenRay(depth*256);
  if(y<floorFirst)floorFirst=y;floorLast=y+1;
 }
}
#ifndef FLOOR_FAST_BANK
/* One loop per quarter turn: the switch is hoisted out of the 20k-sample
 * loop. Bank entries hold 2*floor(n/256)+(fraction!=0); negating before the
 * shift keeps floor rounding. */
#define FLOOR_GEOMETRY_LOOP(DX,DZ) \
 for(int y=0;y<VIEW_HEIGHT;y+=TERRAIN_YSTEP){\
  int first=floorOffsetRow[y],count=floorRows[y].end-floorRows[y].start;\
  const unsigned*src=in+first;unsigned*dst=floorOffsets+first;\
  for(int x=0;x<count;x+=TERRAIN_XSTEP){\
   unsigned p=src[x];int a=(short)p,b=(int)p>>16;\
   dst[x]=(unsigned short)(DX)|((unsigned)(unsigned short)(DZ)<<16);\
  }\
 }
static FULL_WIDTH_ROM_CODE __attribute__((noinline)) void updateFloorGeometry(void){
 const unsigned*in=floorRotations+(yaw&63)*FLOOR_ROTATION_SAMPLES;
 switch(yaw>>6){
 case 0:FLOOR_GEOMETRY_LOOP(a>>1,b>>1);break;
 case 1:FLOOR_GEOMETRY_LOOP(b>>1,(-a)>>1);break;
 case 2:FLOOR_GEOMETRY_LOOP((-a)>>1,(-b)>>1);break;
 default:FLOOR_GEOMETRY_LOOP((-b)>>1,a>>1);break;
 }
#undef FLOOR_GEOMETRY_LOOP
 floorGeometryYaw=yaw;
}
#endif
static void updateFloorGrid(void){
 int gx=(px>>8)-FLOOR_GRID_MARGIN,gz=(pz>>8)-FLOOR_GRID_MARGIN;
 if(gx==floorGridX&&gz==floorGridZ)return;
 for(int z=0;z<16;z++)for(int x=0;x<16;x++){
  int tx=gx+x,tz=gz+z;const u8*material=emptyFloor;
  if((unsigned)tx<80&&(unsigned)tz<80&&(dungeonCells[tz*80+tx]||nativeLampPiece(dungeonPieces[tz*80+tx]))){
   int index=tz*80+tx,v=dungeonFloorVariant(index),piece=dungeonPieces[index];
   /* Rebuilt treads replace the source's perspective-baked floor details. */
   if((piece>=106&&piece<=143)||(piece>=270&&piece<=277))v=((tx&1)<<1)|(tz&1);
   material=v<4?&litFloor[HW_FLOOR?0:v][0][0]:&specialFloor[v-4][0][0];
  }
  floorGrid[z*16+x]=material;
 }
 floorGridX=gx;floorGridZ=gz;
}
static inline unsigned floorOriginalOffset(int y,int x){
 const FloorRow*r=&floorRows[y];int sx=(r->side+r->step*x)>>8;
 int sn=sine[yaw],cs=sine[(yaw+64)&255];
 int wx=(sx*cs+r->fw*sn)>>8,wz=(r->fw*cs-sx*sn)>>8;
 return (unsigned short)wx|((unsigned)(unsigned short)wz<<16);
}
static inline unsigned floorOffsetAt(int y,int x){
#ifdef FLOOR_FAST_BANK
 return floorRotations[yaw*FAST_FLOOR_SAMPLES+fastFloorRow[y]+((x-floorRows[y].start)>>1)];
#else
 return floorOffsets[floorOffsetRow[y]+x-floorRows[y].start];
#endif
}
static inline int floorTexel(unsigned position,int ox,int oz,int shade){
 int wx=ox+(short)position,wz=oz+(short)(position>>16);
 const u8*material=floorGrid[((wz>>8)<<4)+(wx>>8)];
 return material[(shade<<10)|(((wz>>3)&31)<<5)|((wx>>3)&31)];
}
/* Floor rows a wall touched: per-pixel depth test. With half set, both
 * pixels of a pair show the first pixel's texel (far, dark floor). */
static __attribute__((noinline)) void drawMaskedFloorRow(volatile u16*out,const unsigned*offset,
 const u8*light,const u16*depth,int ox,int oz,int pairs,int half){
 typedef unsigned FloorDepthPair __attribute__((may_alias));
 for(;pairs>0;pairs--,out++,offset+=2,light++,depth+=2){
  unsigned pair=*(const FloorDepthPair*)depth;
  int a=(pair&65535)==65535,b=(pair>>16)==65535;
  if(!(a|b))continue;
  int lo=a||half?floorTexel(offset[0],ox,oz,*light&15):0;
  int hi=half?lo:b?floorTexel(offset[1],ox,oz,*light>>4):0;
  if(a&&b)*out=lo|(hi<<8);
  else if(a)*out=lo|(*out&0xff00);
  else *out=(*out&255)|(hi<<8);
 }
}
#if TERRAIN_XSTEP > 1
/* Half-width floor rows: one sample per pixel pair, stored doubled. Leaf
 * functions so the texel addressing stays in registers. */
static __attribute__((noinline)) void drawHalfFloor(volatile u16*o,const unsigned*offset,
 const u8*light,int ox,int oz,int n,int stride){
 for(;n>0;n--,o+=TERRAIN_XSTEP>>1,offset+=stride,light+=TERRAIN_XSTEP>>1)
  *o=floorTexel(*offset,ox,oz,*light&15)*0x101;
}
static __attribute__((noinline)) void drawHalfFloorMasked(volatile u16*o,const unsigned*offset,
 const u8*light,const u16*d,int ox,int oz,int n,int stride){
 for(;n>0;n--,d+=TERRAIN_XSTEP,o+=TERRAIN_XSTEP>>1,offset+=stride,light+=TERRAIN_XSTEP>>1)
  if(*d==65535)*o=floorTexel(*offset,ox,oz,*light&15)*0x101;
}
#endif
#if TERRAIN_XSTEP == 1 && !defined(FLOOR_FAST_BANK)
/* While the camera keeps turning, rebuilding the 20k-entry offset table every
 * frame costs more than it saves: rows read the 64-angle bank directly and
 * apply the quarter turn per sample. Once the yaw holds still the table is
 * rebuilt and the cheaper table rows take over. */
#define FLOOR_DIRECT 1
#define FLOOR_DIRECT_TEXEL(p,shade,q,c) do{int a_=(short)(p),b_=(int)(p)>>16,wx_,wz_;\
 switch(q){case 0:wx_=a_>>1;wz_=b_>>1;break;case 1:wx_=b_>>1;wz_=(-a_)>>1;break;\
 case 2:wx_=(-a_)>>1;wz_=(-b_)>>1;break;default:wx_=(-b_)>>1;wz_=a_>>1;break;}\
 wx_+=ox;wz_+=oz;c=floorGrid[((wz_>>8)<<4)+(wx_>>8)][((shade)<<10)|(((wz_>>3)&31)<<5)|((wx_>>3)&31)];}while(0)
#define FLOOR_DIRECT_ROWS(q) \
static __attribute__((noinline)) void drawFloorDirect##q(volatile u16*out,const unsigned*in,const u8*light,int ox,int oz,int pairs,int half){\
 for(;pairs>0;pairs--,in+=2){int shade=*light++,a,b;\
  FLOOR_DIRECT_TEXEL(in[0],shade&15,q,a);if(half)b=a;else FLOOR_DIRECT_TEXEL(in[1],shade>>4,q,b);*out++=a|(b<<8);}}
FLOOR_DIRECT_ROWS(0)
FLOOR_DIRECT_ROWS(1)
FLOOR_DIRECT_ROWS(2)
FLOOR_DIRECT_ROWS(3)
typedef void FloorDirectRow(volatile u16*,const unsigned*,const u8*,int,int,int,int);
static FloorDirectRow*const floorDirectRows[4]={drawFloorDirect0,drawFloorDirect1,drawFloorDirect2,drawFloorDirect3};
static __attribute__((noinline)) void drawFloorDirectMasked(volatile u16*out,const unsigned*in,const u8*light,
 const u16*depth,int ox,int oz,int pairs,int q,int half){
 typedef unsigned FloorDepthPair __attribute__((may_alias));
 for(;pairs>0;pairs--,out++,light++,depth+=2,in+=2){
  unsigned pair=*(const FloorDepthPair*)depth;
  int a=(pair&65535)==65535,b=(pair>>16)==65535,lo=0,hi=0;
  if(!(a|b))continue;
  if(a||half)FLOOR_DIRECT_TEXEL(in[0],*light&15,q,lo);
  if(half)hi=lo;else if(b)FLOOR_DIRECT_TEXEL(in[1],*light>>4,q,hi);
  if(a&&b)*out=lo|(hi<<8);
  else if(a)*out=lo|(*out&0xff00);
  else *out=(*out&255)|(hi<<8);
 }
}
static int floorLastYaw FAST_DATA=-1;
#endif
/* Full-width row from the offset table; a leaf so it keeps its registers. */
static __attribute__((noinline)) void drawFloorTableRow(volatile u16*out,const unsigned*offset,const u8*light,
 int ox,int oz,int pairs,int half){
 if(half){
  for(;pairs>0;pairs--,offset+=2)*out++=floorTexel(*offset,ox,oz,*light++&15)*0x101;
  return;
 }
 for(;pairs>0;pairs--){
  unsigned q=*offset++;int wx=ox+(short)q,wz=oz+(short)(q>>16),shade=*light++;
  const u8*mat=floorGrid[((wz>>8)<<4)+(wx>>8)];
  int a=mat[((shade&15)<<10)|(((wz>>3)&31)<<5)|((wx>>3)&31)];
  q=*offset++;wx=ox+(short)q;wz=oz+(short)(q>>16);
  mat=floorGrid[((wz>>8)<<4)+(wx>>8)];
  int b=mat[((shade>>4)<<10)|(((wz>>3)&31)<<5)|((wx>>3)&31)];
  *out++=a|(b<<8);
 }
}
static __attribute__((noinline)) void drawFloor(void){
#ifdef FLOOR_DIRECT
 /* Turning: the yaw differs from the previous rebuild as well as the table. */
 int direct=floorGeometryYaw!=yaw&&floorLastYaw!=yaw;floorLastYaw=yaw;
 if(floorGeometryYaw!=yaw&&!direct)updateFloorGeometry();
 const unsigned*bank=floorRotations+(yaw&63)*FLOOR_ROTATION_SAMPLES;
 const int quarter=yaw>>6;FloorDirectRow*directRow=floorDirectRows[quarter];
#elif !defined(FLOOR_FAST_BANK)
 if(floorGeometryYaw!=yaw)updateFloorGeometry();
#endif
 updateFloorGrid();int ox=(px&255)+FLOOR_GRID_MARGIN*256,oz=(pz&255)+FLOOR_GRID_MARGIN*256;
#if TERRAIN_HALF_ON
 int y=floorFirst<HALF_BAND?(floorFirst+1)&~1:floorFirst;
 for(;y<floorLast;y+=y<HALF_BAND?2:1){
#else
 for(int y=(floorFirst+TERRAIN_YSTEP-1)&~(TERRAIN_YSTEP-1);y<floorLast;y+=TERRAIN_YSTEP){
#endif
  const FloorRow*r=&floorRows[y];
#ifdef FLOOR_FAST_BANK
  const unsigned*offset=&floorRotations[yaw*FAST_FLOOR_SAMPLES+fastFloorRow[y]];
#else
  const unsigned*offset=&floorOffsets[floorOffsetRow[y]];
#endif
  const u8*light=&floorPackedLight[floorOffsetRow[y]>>1];
  volatile u16*out=fb+y*120+(r->start>>1);
#if TERRAIN_XSTEP > 1
  {
   /* One sample per pixel pair, stored doubled for expandTerrain. Depth is
    * consulted only on rows that a wall span touched. */
#ifdef FLOOR_FAST_BANK
   enum { OFFSET_STRIDE=1 };
#else
   enum { OFFSET_STRIDE=TERRAIN_XSTEP };
#endif
   int n=(r->end-r->start+TERRAIN_XSTEP-1)/TERRAIN_XSTEP;
   volatile u16*o=fb+y*120+(r->start>>1);
   if(floorOcclusion&&wallRowTouched[y])
    drawHalfFloorMasked(o,offset,light,sceneDepth+y*240+r->start,ox,oz,n,OFFSET_STRIDE);
   else drawHalfFloor(o,offset,light,ox,oz,n,OFFSET_STRIDE);
  }
  continue;
#endif
  /* Dark left part, bright middle, dark right part. */
  const int segment[4]={r->start,r->bright0,r->bright1,r->end};
  const int masked=floorOcclusion&&wallRowCovered[y];
#if TERRAIN_HALF_ON
  /* The far band samples once per pixel pair across the whole row. */
  const int band=y<HALF_BAND;
  for(int k=band?3:0;k<4;k++){
   int s0=k==3?r->start:segment[k],s1=k==3?r->end:segment[k+1];
   int pairs=(s1-s0)>>1,half=k!=1,i=s0-r->start;
   if(k==3&&!band)break;
#else
  for(int k=0;k<3;k++){
   int s0=segment[k],pairs=(segment[k+1]-s0)>>1,half=k!=1,i=s0-r->start;
#endif
   if(pairs<=0)continue;
   const u16*depth=sceneDepth+y*240+s0;
#ifdef FLOOR_DIRECT
   if(direct){
    const unsigned*in=bank+floorOffsetRow[y]+i;
    if(masked)drawFloorDirectMasked(out+(i>>1),in,light+(i>>1),depth,ox,oz,pairs,quarter,half);
    else directRow(out+(i>>1),in,light+(i>>1),ox,oz,pairs,half);
    continue;
   }
#endif
   if(masked)drawMaskedFloorRow(out+(i>>1),offset+i,light+(i>>1),depth,ox,oz,pairs,half);
   else drawFloorTableRow(out+(i>>1),offset+i,light+(i>>1),ox,oz,pairs,half);
  }
 }
}
#ifndef HOST_TEST
/* DMA3 in 1 KB pieces: a long DMA stalls the CPU and holds off the VBlank
 * interrupt, which must restart the floor's per-line DMA before line 0. */
static void dmaWords(const volatile void*src,volatile void*dst,int words,int fill){
 for(int at=0;at<words;at+=256){
  int n=words-at<256?words-at:256;
  *(volatile unsigned*)0x40000D4=fill?(unsigned)src:(unsigned)src+at*4;
  *(volatile unsigned*)0x40000D8=(unsigned)dst+at*4;
  *(volatile unsigned*)0x40000DC=(fill?0x85000000u:0x84000000u)+n;
 }
}
#endif
static void clearTerrainCache(void){
#ifdef HOST_TEST
 for(int i=0;i<VIEW_HEIGHT*120;i++)floorCache[i]=0;
#elif TERRAIN_XSTEP > 1 && TERRAIN_YSTEP == 2
 /* Odd rows are copied from the even row above by expandTerrain. */
 volatile unsigned zero=0;
 for(int y=0;y<VIEW_HEIGHT;y+=2){
  *(volatile unsigned*)0x40000D4=(unsigned)&zero;
  *(volatile unsigned*)0x40000D8=(unsigned)(floorCache+y*120);
  *(volatile unsigned*)0x40000DC=0x85000000u+60;
 }
#else
 volatile unsigned zero=0;
 dmaWords(&zero,floorCache,VIEW_HEIGHT*240/4,1);
#endif
}
static void clearTerrainDepth(void){
#ifdef HOST_TEST
 for(int i=0;i<VIEW_HEIGHT*240;i++)sceneDepth[i]=65535;
#elif TERRAIN_XSTEP > 1 && TERRAIN_YSTEP == 2
 volatile unsigned far=0xffffffffu;
 for(int y=0;y<VIEW_HEIGHT;y+=2){
  *(volatile unsigned*)0x40000D4=(unsigned)&far;
  *(volatile unsigned*)0x40000D8=(unsigned)(sceneDepth+y*240);
  *(volatile unsigned*)0x40000DC=0x85000000u+120;
 }
#else
 volatile unsigned far=0xffffffffu;
 dmaWords(&far,sceneDepth,VIEW_HEIGHT*240/2,1);
#endif
}
/* Resolve only terrain to full size; actors and HUD are drawn afterwards.
 * Half-width samples were already stored doubled, so only rows remain. */
static __attribute__((noinline)) void expandTerrain(void){
#if TERRAIN_HALF_ON
 for(int y=0;y<HALF_BAND;y+=2){
  u16*out=floorCache+y*120;u16*depth=sceneDepth+y*240;
  wallRowCovered[y+1]=wallRowCovered[y];
#ifdef HOST_TEST
  for(int x=0;x<120;x++)out[120+x]=out[x];
  for(int x=0;x<240;x++)depth[240+x]=depth[x];
#else
  *(volatile unsigned*)0x40000D4=(unsigned)out;
  *(volatile unsigned*)0x40000D8=(unsigned)(out+120);
  *(volatile unsigned*)0x40000DC=0x84000000u+60;
  *(volatile unsigned*)0x40000D4=(unsigned)depth;
  *(volatile unsigned*)0x40000D8=(unsigned)(depth+240);
  *(volatile unsigned*)0x40000DC=0x84000000u+120;
#endif
 }
#elif TERRAIN_XSTEP > 1 && TERRAIN_YSTEP == 2
 for(int y=0;y<VIEW_HEIGHT;y+=2){
  u16*out=floorCache+y*120;unsigned*depth=(unsigned*)(sceneDepth+y*240);
  wallRowCovered[y+1]=wallRowCovered[y];
#ifdef HOST_TEST
  /* Hardware leaves odd depth rows stale; HOST_POISON_ODD_DEPTH proves no
   * reader depends on them (all go through DEPTH_ROW). */
#ifdef HOST_POISON_ODD_DEPTH
  for(int x=0;x<120;x++){out[120+x]=out[x];depth[120+x]=0x12345678u;}
#else
  for(int x=0;x<120;x++){out[120+x]=out[x];depth[120+x]=depth[x];}
#endif
#else
  *(volatile unsigned*)0x40000D4=(unsigned)out;
  *(volatile unsigned*)0x40000D8=(unsigned)(out+120);
  *(volatile unsigned*)0x40000DC=0x84000000u+60;
  (void)depth; /* Odd depth rows are read through DEPTH_ROW instead. */
#endif
 }
#endif
}
#if TURN_HALF_RES
static unsigned logicTicks; /* 20 Hz, monsters.inc */
#endif
#include "campaign/sprite_depth.inc"
static void restoreFloor(void){
 int changed=floorX!=px||floorZ!=pz||floorYaw!=yaw;
#if defined(PROFILE_TIMERS) && !defined(HOST_TEST)
 /* Diagnostic-only causal test; bit 0 freezes the existing floor bitmap. */
 if(profileFlags&1)changed=0;
#endif
#if TURN_HALF_RES
 /* Turning: half resolution, kept until yaw has held still for 2-3 logic
  * ticks (100-150 ms) so frames between yaw steps do not flip to full
  * resolution; then one rebuild at full resolution. */
 static int floorBand=TERRAIN_HALF_BAND;static unsigned turnTick FAST_DATA=0x80000000u;
 if(inTown&&floorWaterQuestState!=(int)campaignWaterQuestState){floorCached=0;floorWaterQuestState=campaignWaterQuestState;}
 if(floorCached&&floorYaw!=yaw)turnTick=logicTicks;
 const int band=logicTicks-turnTick<=2?VIEW_HEIGHT:TERRAIN_HALF_BAND;
 if(band!=floorBand)changed=1;
#endif
 if(!floorCached||changed||corpseFloorDirty){
  PROFILE_BEGIN(FLOOR_BUILD);
#if TURN_HALF_RES
  terrainBand=floorBand=band;
#endif
  volatile u16*saved=fb;fb=floorCache;
  actorDepth=0;
#ifndef OPEN_ARENA_TEST
  clearTerrainCache();
#if CAMERA_OCCLUSION_HIDE
  cameraHideBegin();
#endif
#if HW_WALL_STRIPS
  hwWallsBegin();
#endif
  clearTerrainDepth();
#if SPRITE_DEPTH_GRID
  sceneMinRows=sceneDepthReuse=0;
#endif
  terrainVisible=0;
  for(int y=0;y<VIEW_HEIGHT;y++)wallRowCovered[y]=wallRowTouched[y]=0;
  sceneOcclusionReady=0;
  /* Both town and dungeon floors are drawn by BG2. */
  PROFILE_BEGIN(WALLS);drawWalls(sine[yaw],sine[(yaw+64)&255]);PROFILE_END(WALLS);
  if(inTown){PROFILE_BEGIN(SCENERY);drawTownScenery();PROFILE_END(SCENERY);}
  sceneOcclusionReady=terrainVisible?2:0;
  PROFILE_BEGIN(PROPS);drawWorldProps();PROFILE_END(PROPS);
  sceneOcclusionReady=0;
  floorOcclusion=terrainVisible;
#endif
#if !HW_FLOOR
  PROFILE_BEGIN(GROUND);drawFloor();PROFILE_END(GROUND);
#endif
#if PROP_SPRITES && !defined(OPEN_ARENA_TEST)
  {PROFILE_BEGIN(PROPS);drawPropSprites();PROFILE_END(PROPS);}
#endif
#ifdef CORPSE_HALF_RES
  PROFILE_BEGIN(CORPSE);drawGroundCorpses();PROFILE_END(CORPSE);
  expandTerrain();
#else
  expandTerrain();
#if !HW_FLOOR /* corpses are sprites there (hw_corpses.inc) */
  PROFILE_BEGIN(CORPSE);drawGroundCorpses();PROFILE_END(CORPSE);
#endif
#endif

#if CAMERA_OCCLUSION_HIDE
  cameraHideCommit();
#endif
  floorOcclusion=0;
  corpseFloorDirty=0;fb=saved;floorX=px;floorZ=pz;floorYaw=yaw;floorCached=1;
  PROFILE_END(FLOOR_BUILD);
 }
 PROFILE_BEGIN(FLOOR_COPY);
#ifdef HOST_TEST
 for(int i=0;i<VIEW_HEIGHT*120;i++)fb[i]=floorCache[i];
#else
 /* The new back buffer may still be on screen until the VBlank flip. */
 waitFlip();
 /* The prototype uses no audio DMA; DMA3 can copy the unchanged floor. */
 dmaWords(floorCache,fb,VIEW_HEIGHT*240/4,0);
#endif
 PROFILE_END(FLOOR_COPY);
}
