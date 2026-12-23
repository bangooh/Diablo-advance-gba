#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#define OPEN_ARENA_TEST
#define HOST_TEST
#include "main.c"
static u16 actual[240*160/2],expected[240*160/2],first[240*160/2];
/* Deliberately scan the entire floor instead of using the projected bbox. */
static void referenceGround(Enemy*m){
 const MonsterFrame*sp=&monsterFrames[m->fromX];int sn=sine[m->fromZ],cs=sine[(m->fromZ+64)&255];
 for(int y=floorFirst;y<floorLast;y++){
  FloorRow*r=&floorRows[y];
  for(int x=r->start;x<r->end;x++){
   int light=floorLight[y][x];if(light==15)continue;
   unsigned p=floorOffsets[floorOffsetRow[y]+x-r->start];int dx=px+(short)p-m->x,dz=pz+(short)(p>>16)-m->z;
   int u=sp->ax+(int)(((int64_t)dx*cs-(int64_t)dz*sn)*3344>>22);
   int v=sp->ay+(int)((-((int64_t)dx*sn+(int64_t)dz*cs))*CORPSE_FLOOR_V>>22);
   if((unsigned)u>=sp->w||(unsigned)v>=sp->h)continue;
   int color=monsterPixels[sp->offset+v*sp->w+u];if(color==255)continue;
   pixel(x,y,shades[light][color]);
  }
 }
}
int main(void){
 for(int i=1;i<4096;i++)recip[i]=65536/i;fb=actual;initFloor();reset();
 unsigned cases=0;
 for(int t=0;t<6;t++)for(int dir=0;dir<8;dir++)for(int near=0;near<3;near++){
  Enemy m={0};m.type=t;m.x=START_X;m.z=START_Z;m.heading=dir*32;yaw=0;settleCorpse(&m);
  const MonsterAnim*a=&monsterTypes[t].anim[DEATH];assert(m.fromX==a->first+((4+dir)&7)*a->count+a->count-1);
  int frozenFrame=m.fromX,frozenYaw=m.fromZ;
  for(int angle=0;angle<=256;angle+=16){
   yaw=angle&255;int distance=near==0?220:near==1?620:0;
   px=m.x-(sine[yaw]*distance>>8);pz=m.z-(sine[(yaw+64)&255]*distance>>8);
   updateFloorGeometry();for(int k=0;k<240*160/2;k++)actual[k]=expected[k]=0x0404;
   fb=actual;drawCorpse(&m);fb=expected;referenceGround(&m);
   if(memcmp(actual,expected,sizeof(actual))){fprintf(stderr,"bbox mismatch type=%d dir=%d near=%d yaw=%d\n",t,dir,near,angle);const MonsterFrame*sp=&monsterFrames[m.fromX];fprintf(stderr,"frame %d w%d h%d ax%d ay%d\n",m.fromX,sp->w,sp->h,sp->ax,sp->ay);for(int kk=0;kk<4;kk++){int side=(((kk&1)?sp->w-sp->ax:-sp->ax)*49)/10;int fw=((sp->ay-((kk&2)?sp->h:0))*49*CAMERA_PITCH_UNIT)/(10*CAMERA_PITCH_Y);Point pp=project(m.x+side,0,m.z+fw);fprintf(stderr,"corner%d %d,%d\n",kk,pp.x,pp.y);}for(int k=0;k<240*160/2;k++)if(actual[k]!=expected[k]){fprintf(stderr,"first diff x=%d y=%d actual=%x expected=%x\n",(k%120)*2,k/120,actual[k],expected[k]);break;}return 1;}
   assert(m.fromX==frozenFrame&&m.fromZ==frozenYaw&&m.corpse==2);
   if(!angle)memcpy(first,actual,sizeof(first));if(angle==256)assert(!memcmp(first,actual,sizeof(first)));
   cases++;
  }
 }
 printf("PASS %u corpse cases: frozen art, full rotation closure, bbox versus full-floor oracle, six types/eight source directions/three distances\n",cases);
 unsigned seed=0x3251a9u;
 for(int k=0;k<4096;k++){
  Enemy m={0};m.type=k%6;m.x=START_X;m.z=START_Z;
  seed=seed*1664525u+1013904223u;yaw=seed>>24;m.heading=(seed>>16)&255;settleCorpse(&m);
  seed=seed*1664525u+1013904223u;yaw=seed>>24;int lateral=(int)((seed>>8)%1701)-850;
  seed=seed*1664525u+1013904223u;int fw=(int)((seed>>8)%1701)-850;
  px=m.x-((lateral*sine[(yaw+64)&255]+fw*sine[yaw])>>8);
  pz=m.z-((fw*sine[(yaw+64)&255]-lateral*sine[yaw])>>8);
  updateFloorGeometry();for(int n=0;n<240*160/2;n++)actual[n]=expected[n]=0x0404;
  fb=actual;drawCorpse(&m);fb=expected;referenceGround(&m);
  if(memcmp(actual,expected,sizeof(actual))){fprintf(stderr,"full-floor mismatch case%d type%d basis%d yaw%d lateral%d forward%d\n",k,m.type,m.fromZ,yaw,lateral,fw);return 1;}
 }
 puts("PASS 4096 randomized camera/death orientations and edge positions match the full-floor sampler");
 for(int i=0;i<MONSTER_COUNT;i++)enemies[i]=(Enemy){0};reset();
 Enemy*m=&enemies[0];m->health=0;m->state=DEATH;m->frame=monsterTypes[m->type].anim[DEATH].count-1;m->clock=0;m->x=px;m->z=pz+200;yaw=72;
 monstersTick();assert(m->corpse==2&&m->fromZ==72);int frame=m->fromX;
 for(int angle=0;angle<256;angle++){yaw=angle;monstersTick();assert(m->fromX==frame&&m->fromZ==72);}
 puts("PASS natural death freezes its last source direction once; later camera/AI updates cannot change it");
 reset();for(int i=0;i<MONSTER_COUNT;i++)enemies[i]=(Enemy){0};fb=actual;
 enemies[1].type=5;enemies[1].x=px;enemies[1].z=pz+250;settleCorpse(&enemies[1]);
 drawScene();assert(renderedMonsters==1);memcpy(first,floorCache,sizeof(floorCache));
 drawScene();assert(renderedMonsters==0&&!memcmp(first,floorCache,sizeof(floorCache)));
 enemies[0].type=0;enemies[0].x=px+20;enemies[0].z=pz+260;settleCorpse(&enemies[0]);drawScene();memcpy(first,floorCache,sizeof(floorCache));
 floorCached=0;drawScene();assert(!memcmp(first,floorCache,sizeof(floorCache)));
 reset();drawScene();assert(renderedMonsters==0);memcpy(first,floorCache,sizeof(floorCache));
 fb=expected;memset(expected,0,sizeof(expected));drawFloor();assert(!memcmp(first,expected,sizeof(floorCache)));
 puts("PASS stationary corpse cache reuse, incremental new-death compositing, stable overlap order and reset clearing");
 return 0;
}
