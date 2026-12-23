/* Cathedral overlays use the supplied Rnd6 and Banner DUN macro layers.
 * Select the map once in its closed state. A turn-in must never change
 * the generation retry count, the stairs, or the surrounding rooms. */
#include "quest_early_assets.h"
static ROM_CODE int questPlainSquare(int x,int z,int size){
 for(int j=-1;j<=size;j++)for(int i=-1;i<=size;i++)if(macroPlan[z+j][x+i]!=13)return 0;
 return 1;
}
static ROM_CODE int questPlaceButcher(unsigned *seed){
 int count=0,chosen=0;
 for(int z=2;z<32;z++)for(int x=2;x<32;x++)
  if(questPlainSquare(x,z,6)&&rnd(seed)%++count==0)chosen=z*40+x;
 if(!count)return 0;
 int x=chosen%40,z=chosen/40;
 campaignButcherOrigin=z*160+x*2;
 for(int j=0;j<6;j++)for(int i=0;i<6;i++)macroPlan[z+j][x+i]=butcher_room[j][i];
 return 1;
}
static ROM_CODE int questPlaceBanner(void){
 for(int z=2;z<29;z++)for(int x=2;x<29;x++){
  if(!questPlainSquare(x,z,8))continue;
  campaignBannerOrigin=z*160+x*2;
  for(int j=0;j<8;j++)for(int i=0;i<8;i++){
   unsigned a=j*8+i;
   macroPlan[z+j][x+i]=(i>=6&&j>=6?banner1[a]:banner2[a]);
   if(!macroPlan[z+j][x+i])macroPlan[z+j][x+i]=13;
  }
  return 1;
 }
 return 0;
}
static ROM_CODE void questOpenBanner(void){
 if(!campaignBannerOrigin||campaignQuests.stage[7]<2)return;
 int x=campaignBannerOrigin%80/2,z=campaignBannerOrigin/160;
 for(int j=0;j<8;j++)for(int i=0;i<8;i++){
  if(campaignQuests.stage[7]==2&&(i>6||j>2))continue;
  unsigned id=banner1[j*8+i];if(!id)id=13;
  macroPlan[z+j][x+i]=id;
  for(int q=0;q<4;q++){
   unsigned at=((z+j)*2+(q>>1))*80+(x+i)*2+(q&1);
   unsigned piece=questL1Macros[id][q];
   runtimePieces[at]=piece;
   runtimeCells[at]=(piece==44||piece==46)?2:!generatedPieceSolid[piece];
  }
 }
}
/* Some tiles inside closed rooms have walkable floors. The exterior and
 * the first contact must be connected. The vault is opened by gameplay. */
static ROM_CODE int questClosedCell(int x,int z){
 if(campaignBannerOrigin){
  int dx=x-campaignBannerOrigin%80,dz=z-campaignBannerOrigin/80;
  if((unsigned)dx<16&&(unsigned)dz<16)return 1;
 }
 return 0;
}
