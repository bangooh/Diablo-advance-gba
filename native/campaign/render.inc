#include "region_art.h"
static ROM_CODE int campaignInflateTo(const u8*src,unsigned bytes,u8*dest,unsigned size);
/* Three lit faces share the now-idle Cathedral flood queue. Bytes may alias
 * any C object; no extra EWRAM is allocated for the texture cache. */
/* Dungeon originals live uncompressed in ROM. A per-face lookup table
 * shades only depth-visible texels; town keeps its existing lit cache. */
const u8 *wallRawShadeLut FAST_DATA;
static u8 campaignWallLut[16][256];
static unsigned campaignFaceKeys[3],campaignFaceCursor;
/* Town reads its piece map directly from ROM. Its unused dungeon piece-map
 * buffer holds five facade tiles; the idle flood queue holds three more. */
static unsigned townLowerKeys[8],townLowerAge[8],townLowerClock;
static ROM_CODE const u8 *campaignLitWall(unsigned piece,unsigned side,unsigned shade){
 if(inTown){
  const unsigned*f=townFaces[piece][side];
  unsigned key=0x10000000u+(f[0]<<4)+shade,slot;
  for(slot=0;slot<3;slot++)if(campaignFaceKeys[slot]==key)break;
  if(slot==3){slot=campaignFaceCursor++%3;u8*out=(u8*)connectQueue+slot*2560;
   campaignInflateTo(townBank+f[0],f[1]|32768,out,1280);
   for(int i=1279;i>=0;i--){unsigned p=out[i];out[i*2]=shades[shade][townWallPalette[p&15]];out[i*2+1]=shades[shade][townWallPalette[p>>4]];}
   campaignFaceKeys[slot]=key;
  }return (const u8*)connectQueue+slot*2560;
 }
 unsigned region=currentRegion(),id=0;
 if(region==2&&piece<559)id=campaignFaces2[piece][side];
 if(region==3&&piece<560)id=campaignFaces3[piece][side];
 if(region==4&&piece<456)id=campaignFaces4[piece][side];
#if SHARED_WALL_COLUMNS
 return campaignWallPixels+id*128;
#else
 return campaignWallPixels+campaignWallOffsets[id];
#endif
}
static ROM_CODE void initPanel(void);
static ROM_CODE void campaignResetImages(void);
static ROM_CODE void campaignFloorTiles(void){
#if HW_FLOOR && CAMPAIGN_NATIVE
 invalidateFloorColors();
#endif
 campaignResetImages();
 wallRawShadeLut=0;
 for(unsigned l=0;l<16;l++)for(unsigned i=0;i<256;i++){unsigned c=shades[l][i];campaignWallLut[l][i]=c?c:167;}
 const u8(*floor)[1024]=campaignArtFloor()<4?litFloor[0]:campaignArtFloor()<8?campaignFloor2:campaignArtFloor()<12?campaignFloor3:campaignFloor4;
 waitFlip();
 if(inTown)hwTownReset();
 for(int l=0;l<(inTown?0:15);l++)for(int t=0;t<16;t++)for(int r=0;r<8;r++){
  const u8*row=&floor[l][(((t>>2)*8+r)<<5)+(t&3)*8];
  volatile u32*d=HW_BG2_TILES+(l*16+t)*16+r*2;
  d[0]=row[0]|row[1]<<8|row[2]<<16|(u32)row[3]<<24;
  d[1]=row[4]|row[5]<<8|row[6]<<16|(u32)row[7]<<24;
 }
 for(int i=0;i<16;i++)HW_BG2_TILES[HW_BLACK_TILE*16+i]=0;
 for(unsigned i=0;i<3;i++)campaignFaceKeys[i]=0;
 for(unsigned i=0;i<8;i++){townLowerKeys[i]=0;townLowerAge[i]=0;}
 townLowerClock=0;
 hwMapX[0]=hwMapX[1]=hwMapZ[0]=hwMapZ[1]=-1;
 hwPreparedX=-1;
 initPanel();
}
