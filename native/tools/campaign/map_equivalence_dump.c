#include "worldgen.h"
#include "fast_seed.h"
#include <stdio.h>
#include <string.h>
static uint8_t work[160000] __attribute__((aligned(8)));
uint8_t *dungeon_workspace=work;
uint8_t game_cave_policy=2;
int main(void){
 for(unsigned seed=1;seed<=256;seed++)for(int mode=0;mode<17;mode++){
  unsigned s=seed*0x9e3779b9u;int up[2],down[2],xy[2]={0};
  unsigned char tiles[1600];memset(work,0,sizeof work);
  if(mode<8)world_generate_quest(mode+5,s,tiles,up,down,0,xy);
  else if(mode==8)world_generate_quest(10,s,tiles,up,down,1,xy);
  else if(mode<=12)world_generate_valor(s,mode-9,tiles,up,down,xy);
  else if(mode<=14)world_generate_blind(s,mode-13,tiles,up,down,xy);
  else world_generate_late(6,s,mode-15,tiles,up,down,xy);
  fwrite(tiles,1,1600,stdout);fwrite(up,4,2,stdout);fwrite(down,4,2,stdout);fwrite(xy,4,2,stdout);fwrite(&world_generation_work,4,1,stdout);
 }
}
