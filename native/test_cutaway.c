#include <assert.h>
#include <stdio.h>
#include <string.h>
#define HOST_TEST
#include "main.c"
static u16 canvas[240*160/2];
static void clear(void){memset(canvas,0,sizeof canvas);memset(sceneDepth,255,sizeof sceneDepth);fb=canvas;}
static int changed(int first,int last){int n=0;for(int y=first;y<last;y++)for(int x=0;x<240;x++)n+=sceneDepth[y*240+x]!=65535;return n;}
int main(void){
 px=pz=0;yaw=0;
 WallVertex front[4]={wallVertex(-128,0,-256,0,80),wallVertex(128,0,-256,32,80),wallVertex(128,560,-256,32,0),wallVertex(-128,560,-256,0,0)};
 clear();wallPolygon(front,masonryTextures[0][0],1);
 assert(!changed(0,GROUND_Y+6));assert(changed(GROUND_Y+6,VIEW_HEIGHT));
 for(int y=0;y<GROUND_Y+6;y++)for(int x=0;x<120;x++)assert(canvas[y*120+x]==0);
 WallVertex back[4]={wallVertex(-128,0,256,0,80),wallVertex(128,0,256,32,80),wallVertex(128,560,256,32,0),wallVertex(-128,560,256,0,0)};
 clear();wallPolygon(back,masonryTextures[0][0],1);assert(changed(0,GROUND_Y));
 WallScreen side[4]={{0,0,0,0,0},{60*256,0,0,0,0},{60*256,100*256,0,0,0},{0,100*256,0,0,0}};
 assert(!wallHeroCut(front,side,4));
 puts("PASS foreground color/depth omission, retained base, background and side preservation");
}
