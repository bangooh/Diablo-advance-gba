/* Native map adapter; generation storage is borrowed only while rendering is paused. */
#include "native_map.h"
#include "../reference/campaign16/src/worldgen.h"
#include "../reference/campaign16/src/world_rooms.h"
uint8_t *dungeon_workspace;
uint8_t game_cave_policy;
_Static_assert(sizeof campaignRenderStorage.generation>=GAME_ROOMS_SCRATCH_END,"native generation scratch");
/* The standalone native generator's publish offset belongs to its original
 * renderer. Copy its cropped candidate here before invalidating its pointers. */
#if CAMPAIGN_GENERATOR_TEST
u8 campaignRoomIds[6400];
#endif
static u16 campaignDiabloOrigins[4];
#ifndef CAMPAIGN_UNIQUES
#include "monster_roster.h"
#endif
#include "finale_assets.h"
static unsigned campaignEndingTicks;
void campaignWithStack(void(*fn)(void*),void*arg,void*top);
typedef struct {unsigned floor,seed;int *up,*down;} CampaignGenerationCall;
static ROM_CODE void campaignGenerationWorker(void*arg){
 CampaignGenerationCall*c=arg;
 /* The 40x40 first-floor scratch map is idle on these levels. Retain only
  * the open macro rectangle, before the generator arena returns to video. */
 if(questNativeRooms()){
  int origin[2];u8 *open=(u8*)roomPlan;
  if(c->floor==5&&campaignQuests.state[9]){
   unsigned s=campaignQuests.stage[9];
   world_generate_valor(c->seed,s?s-1:0,(u8*)macroPlan,c->up,c->down,origin);
   campaignRelicOrigin=origin[1]*160+origin[0]*2;world_valor_open_tiles(open);return;
  }
  if(c->floor==7&&campaignQuests.state[8]){
   world_generate_blind(c->seed,campaignQuests.stage[8]!=0,(u8*)macroPlan,c->up,c->down,origin);
   campaignRelicOrigin=origin[1]*160+origin[0]*2;world_blind_open_tiles(open);return;
  }
  if(c->floor==13&&campaignQuests.state[11]){
   world_generate_late(13,c->seed,campaignQuests.stage[11]!=0,(u8*)macroPlan,c->up,c->down,origin);
   campaignWarlordOrigin=origin[1]*160+origin[0]*2;world_late_open_tiles(open,8,7);return;
  }
 }
 if(c->floor==6){int origin[2];world_generate_late(6,c->seed,campaignQuests.stage[14]!=0,&macroPlan[0][0],c->up,c->down,origin);campaignBoneOrigin=origin[1]*160+origin[0]*2;return;}
 int anvil=0;world_generate_quest(c->floor,c->seed,&macroPlan[0][0],c->up,c->down,campaignQuests.state[10]!=0,&anvil);campaignAnvilCell=anvil;
 if(c->floor==16){world_diablo_layout(0,&macroPlan[0][0],campaignDiabloOrigins);}
}
ROM_CODE int prepareCampaignTerrain(unsigned floor,unsigned seed,int *up,int *down){
 if(floor<5||floor>16)return 0;
 waitFlip();
 audioSuspend();
 u16 ime=REG(0x04000208);REG(0x04000208)=0;
 *(volatile unsigned*)0x040000B8=0;
 dungeon_workspace=campaignRenderStorage.generation;game_cave_policy=2;
 _Static_assert(sizeof campaignRenderStorage.generation%4==0,"whole DMA words");
 volatile u32 zero=0;
 dmaWords(&zero,dungeon_workspace,sizeof campaignRenderStorage.generation/4,1);
 CampaignGenerationCall call={floor,seed,up,down};
 campaignWithStack(campaignGenerationWorker,&call,dungeon_workspace+sizeof campaignRenderStorage.generation);
 int ok=campaignExpandNative(floor,&macroPlan[0][0],runtimeCells,runtimePieces);
#if CAMPAIGN_GENERATOR_TEST
 if(ok)for(int y=0;y<80;y++)for(int x=0;x<80;x++){
  int room=game_room_candidate_at(x,y);campaignRoomIds[y*80+x]=room<0?0:room;
 }
#endif
 game_rooms_invalidate();dungeon_workspace=0;
 /* Clear destroyed pages; caller must repaint the HUD and rebuild terrain. */
 dmaWords(&zero,campaignRenderStorage.generation,sizeof campaignRenderStorage.generation/4,1);
 floorCached=0;floorGridX=floorGridZ=-1000;
 hwPreparedX=hwPreparedZ=hwPreparedYaw=-1;hwPanelDirty[0]=hwPanelDirty[1]=1;
 /* DMA0CNT_L is write-only. Replaying a read-back count of zero here
  * could start a 16K-word HBlank transfer before the pending VBlank.
  * Let hwVBlank arm the correct four words and affine pointers together. */
 REG(0x04000208)=ime;
 audioResume();
 return ok;
}

#if CAMPAIGN_GENERATOR_TEST
volatile unsigned campaignTestDone,campaignTestHashes[36];
static ROM_CODE void testCampaignGenerator(void){
 const unsigned seeds[3]={1,17,0x12345678u};
 for(unsigned level=5;level<=16;level++)for(unsigned n=0;n<3;n++){
  int up[2],down[2];if(!prepareCampaignTerrain(level,seeds[n],up,down)){campaignTestDone=0xbad;return;}
  unsigned hash=2166136261u;
  for(int c=0;c<6400;c++)hash=(hash^runtimeCells[c]^((unsigned)runtimePieces[c]<<8)^((unsigned)campaignRoomIds[c]<<24))*16777619u;
  for(unsigned k=0;k<2;k++){hash=(hash^(unsigned)up[k])*16777619u;hash=(hash^(unsigned)down[k])*16777619u;}
  campaignTestHashes[(level-5)*3+n]=hash;
 }
 campaignTestDone=1;
}
#endif
