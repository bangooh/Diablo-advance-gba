#include <stdint.h>
#include <string.h>
#include "../../reference/campaign16/src/worldgen.h"
static uint8_t workspace[160000];
uint8_t *dungeon_workspace=workspace;
uint8_t game_cave_policy=2;
void campaign_generate(unsigned level,uint32_t seed,uint8_t *macros,int *up,int *down){
 memset(workspace,0,sizeof workspace);
 world_generate(level,seed,macros,up,down);
}
