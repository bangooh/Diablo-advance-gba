/* Repeated battle frames use the same immutable floor depth map. A cached
 * minimum can only prove that an entire clipped sprite is in front of the
 * terrain. Every uncertain or partially covered rectangle uses pixel Z. */
#if HW_FLOOR && CAMPAIGN_NATIVE && CAMERA_UPRIGHT_WALLS && TERRAIN_XSTEP==1 && TERRAIN_YSTEP==1
#define SPRITE_DEPTH_GRID 1
enum { DEPTH_BLOCKS_X=240/16, DEPTH_BLOCKS_Y=(VIEW_HEIGHT+15)/16 };
_Static_assert(VIEW_HEIGHT==112,"Sprite depth bands require seven 16-row groups");
static unsigned sceneMinRows,sceneDepthReuse;
extern void spriteDepthMinBand(const u16*,u16*);
static ROM_CODE void prepareSpriteDepth(void){
 /* Only after a repeated view. Distribute work across frames so a moving
  * player and a rotating camera never pay for a full screen scan. */
 unsigned n=sceneMinRows;
 if(n>=DEPTH_BLOCKS_Y)return;
 for(unsigned k=0;k<2&&n<DEPTH_BLOCKS_Y;k++,n++)
  spriteDepthMinBand(sceneDepth+16*240*n,sceneOcclusion+n*DEPTH_BLOCKS_X);
 sceneMinRows=n;
}
static ROM_CODE int spriteBehindTerrain(int x,int y,int endX,int endY,int z){
 if(!terrainVisible||!z)return 0;
 int b=(endY-1)>>4;
 if((unsigned)b>=sceneMinRows)return 1;
 int first=x>>4,last=(endX-1)>>4;
 for(int v=y>>4;v<=b;v++)
  for(int u=first;u<=last;u++)
   if(z>=sceneOcclusion[v*DEPTH_BLOCKS_X+u])return 1;
 return 0;
}
/* Explosions have large transparent margins. Keep one bit per tile
 * column so trimmed rows can still take the clear path individually. */
static ROM_CODE unsigned spellDepthMask(int x,int y,int endX,int endY,int z){
 if(!z||!terrainVisible)return 0;
 int b=(endY-1)>>4;
 if((unsigned)b>=sceneMinRows)return 0x7fff;
 unsigned mask=0;
 for(int v=y>>4;v<=b;v++)
  for(int u=x>>4;u<=(endX-1)>>4;u++)
   if(z>=sceneOcclusion[v*DEPTH_BLOCKS_X+u])mask|=1u<<u;
 return mask;
}
#else
#define SPRITE_DEPTH_GRID 0
#endif
