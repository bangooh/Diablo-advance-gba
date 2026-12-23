#include <stdio.h>
#include <assert.h>
#include <string.h>
#define HOST_TEST
#include "main.c"
static u16 pixels[240*160/2];
static void shot(const char *name){char p[160];snprintf(p,sizeof p,"build/environment-%s.ppm",name);FILE*f=fopen(p,"wb");assert(f);fprintf(f,"P6\n240 112\n255\n");for(int i=0;i<240*112;i++){unsigned c=palette[(pixels[i/2]>>((i&1)*8))&255];unsigned char b[]={(c&31)*255/31,((c>>5)&31)*255/31,((c>>10)&31)*255/31};fwrite(b,1,3,f);}fclose(f);}
static void quiet(void){for(int i=0;i<MONSTER_COUNT;i++)enemies[i]=(Enemy){.corpse=1};}
static void at(int x,int z,int angle){px=x;pz=z;fx=x*256;fz=z*256;yaw=heading=angle;floorCached=0;floorGridX=-1000;}
int main(void){
 for(int i=1;i<4096;i++)recip[i]=65536/i;fb=pixels;initFloor();reset();quiet();
 assert(worldPropCount>=4);int lamps=0;for(int i=0;i<worldPropCount;i++)if(worldProps[i].kind==PROP_LAMP){lamps++;if(i>=12)assert(dungeonPieces[(worldProps[i].z>>8)*80+(worldProps[i].x>>8)]==270);}assert(lamps>=4);
 assert(!environmentBlocks(dungeonSpawnX,dungeonSpawnZ,40));assert(canStand(dungeonSpawnX,dungeonSpawnZ));
 assert(!environmentBlocks(downStairX(),downStairZ(),40));assert(environmentBlocks(downStairX(),downStairZ()-200,40));
 assert(environmentBlocks(upStairX(),upStairZ()+200,40));
 playerClass=1;
 for(int d=0;d<8;d++){at(dungeonSpawnX,dungeonSpawnZ,d*32);drawScene();char n[60];sprintf(n,"up-close-%d",d);shot(n);}
 for(int d=0;d<8;d++){at(upStairX()+sine[d*32]*900/256,upStairZ()+sine[(d*32+64)&255]*900/256,(d*32+128)&255);drawScene();char n[60];sprintf(n,"up-far-%d",d);shot(n);}
 for(int d=0;d<8;d++){at(downStairX()+sine[d*32]*650/256,downStairZ()+sine[(d*32+64)&255]*650/256,(d*32+128)&255);drawScene();char n[60];sprintf(n,"down-%d",d);shot(n);}
 WorldProp l=worldProps[worldPropCount-1];for(int d=0;d<8;d++){at(l.x+sine[d*32]*450/256,l.z+sine[(d*32+64)&255]*450/256,(d*32+128)&255);drawScene();char n[60];sprintf(n,"lamp-%d",d);shot(n);}
 at(l.x+240,l.z,0);logicTicks=0;drawScene();shot("lamp-scale");
 for(unsigned seed=1;seed<=24;seed++){
  dungeonSeed=seed;selectDungeon();assert(dungeonSeed==seed);
  assert(canStand(dungeonSpawnX,dungeonSpawnZ));assert(canStand(downStairX(),downStairZ()));
 }
 puts("PASS native lamp anchors, stair collision, 24 seeded landings, 32 environment views");
}
