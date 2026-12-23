#include <assert.h>
#include <stdio.h>
#include <string.h>
#define OPEN_ARENA_TEST
#define HOST_TEST
#include "main.c"
#include "reference/floor-baseline.inc"
static u16 buffer[240*160/2];
static void isolate(int type,int x,int z){
 floorCached=0;corpseFloorDirty=0; /* Test fixture replaces the whole population. */
 for(int i=0;i<MONSTER_COUNT;i++){enemies[i]=(Enemy){0};enemies[i].corpse=1;enemies[i].x=64;enemies[i].z=64;}
 enemies[0]=(Enemy){0};enemies[0].type=type;enemies[0].x=x;enemies[0].z=z;enemies[0].health=enemies[0].maxHealth=192;playerHealth=70;
}
static void testMonsterPerspective(void){
 static u16 expected[240*160/2];
 for(int depth=64;depth<1700;depth++)assert(spriteScale(depth)==49*CAMERA_FOCAL*256/(10*CAMERA_FOCAL_UNIT*depth));
 const int distances[]={-768,-256,-48,0,256,768};
 for(int type=0;type<6;type++)for(int angle=0;angle<256;angle+=64){
  for(unsigned n=0;n<sizeof distances/sizeof *distances;n++){
   int distance=distances[n];
   yaw=angle;
   int x=px+((sine[yaw]*distance)>>8);
   int z=pz+((sine[(yaw+64)&255]*distance)>>8);
   isolate(type,x,z);
   enemies[0].heading=yaw;
   const MonsterAnim*a=&monsterTypes[type].anim[STAND];
   const MonsterFrame*sp=&monsterFrames[a->first+4*a->count];
   Point p=project(x,0,z);
   int scale=49*CAMERA_FOCAL*256/(10*CAMERA_FOCAL_UNIT*p.d);
   assert(spriteScale(p.d)==scale);
   int w=(sp->w*scale)>>8,h=(sp->h*scale)>>8;
   int left=p.x-((sp->ax*scale)>>8),top=p.y-((sp->ay*scale)>>8);
   int shade=(distance<0?-distance:distance)*15/VISIBILITY_RADIUS;
   actorDepth=terrainVisible=0;
   const int health[]={192,192,96,1},barWidth[]={0,18,9,1};
   for(int mode=0;mode<4;mode++){
    int targeted=mode!=0,light=shade-(targeted&&shade>0&&shade<14);
    enemies[0].health=health[mode];
    memset(buffer,254,sizeof buffer);memset(expected,254,sizeof expected);
    fb=buffer;drawMonster(0,0,targeted);
    fb=expected;
    if(top<VIEW_HEIGHT&&top+h>0){
     blitBounded(monsterPixels+sp->offset,sp->w,sp->h,left,top,w,h,light,0,
      monsterRowBounds+monsterBoundsOffset[sp-monsterFrames]);
     if(targeted)for(int row=0;row<2;row++)span(top-3+row,p.x-9,p.x-9+barWidth[mode],shades[light][8]);
    }
    assert(!memcmp(buffer,expected,sizeof buffer));
   }
   memset(buffer,254,sizeof buffer);memset(expected,254,sizeof expected);
   fb=buffer;drawMonster(0,1,0);
   fb=expected;
   Point foot={left+(2*sp->footx+1)*w/(2*sp->w),top+((sp->footy+1)*h+sp->h-1)/sp->h-1,0};
   if(top<VIEW_HEIGHT&&top+h>0)contactShadow(foot,7*scale/256);
   assert(!memcmp(buffer,expected,sizeof buffer));
  }
 }
 fb=buffer;
 puts("PASS original inverse-depth scale; six types at six distances and four yaw angles match sprite, health bar and foot shadow");
}
int main(void){
 setbuf(stdout,NULL);puts("BEGIN host test");
 for(int i=1;i<4096;i++)recip[i]=65536/i;fb=buffer;initFloor();reset();
 const u8 opacityProbe[2]={0,255};buffer[50*120+25]=0x0404;
 blit(opacityProbe,2,1,50,50,2,1,0,0);assert(buffer[50*120+25]==0x0400);
 puts("PASS literal black writes color zero; transparent 255 preserves the floor");
 testMonsterPerspective();reset();
 static u16 floorReference[VIEW_HEIGHT*120];
 for(int angle=0;angle<256;angle+=16){
  yaw=angle;memset(buffer,0,sizeof(buffer));drawFloorBaseline();memcpy(floorReference,buffer,sizeof(floorReference));
  memset(buffer,0,sizeof(buffer));drawFloor();assert(!memcmp(floorReference,buffer,sizeof(floorReference)));
 }
 yaw=0;puts("PASS restored floor is pixel-identical with tile-material caching at 16 camera angles");
 int counts[6]={0};for(int i=0;i<MONSTER_COUNT;i++)counts[enemies[i].type]++;
 for(int t=0;t<6;t++)assert(counts[t]>=13);
 for(int i=0;i<MONSTER_COUNT;i++){
  const MonsterType*t=&monsterTypes[enemies[i].type];int low=t->hpMin*32,high=t->hpMax*32;
  if(low<64)low=64;if(high<64)high=64;
  assert(enemies[i].health==enemies[i].maxHealth&&enemies[i].maxHealth>=low*3&&enemies[i].maxHealth<=high*3&&enemies[i].maxHealth%96==0);
 }
 puts("PASS all 80 monsters spawn with triple health and matching maximum");
 printf("PASS 80 monsters; all six candidate types present\n");
 static Enemy initialPopulation[MONSTER_COUNT];memcpy(initialPopulation,enemies,sizeof(enemies));
 int nearest=80*256*80*256;
 for(int i=0;i<MONSTER_COUNT;i++){
  int d=distanceSq(px,pz,enemies[i].x,enemies[i].z);if(d<nearest)nearest=d;
  assert(d>=START_SAFE_RADIUS*START_SAFE_RADIUS);
 }
 for(int i=0;i<200;i++)monstersTick();assert(activeMonsters==0&&playerHealth==70);
 enemies[37].x=START_X+200;enemies[37].z=START_Z+200;enemies[37].state=WALK;reset();
 assert(!memcmp(initialPopulation,enemies,sizeof(enemies)));
 printf("PASS clear eleven-tile start, idle safety, deterministic reset; nearest=%u world units\n",root(nearest));
 isolate(0,px+2560,pz);Enemy before=enemies[0];monstersTick();assert(!memcmp(&before,&enemies[0],sizeof(before)));drawScene();assert(renderedMonsters==0);
 enemies[0].x=px+2559;monstersTick();assert(activeMonsters==1);
 drawScene();assert(renderedMonsters==0);
 enemies[0].x=px;enemies[0].z=pz+VISIBILITY_RADIUS;drawScene();assert(renderedMonsters==0);
 enemies[0].z--;drawScene();assert(renderedMonsters==1);
 puts("PASS sprite renders immediately inside the five-tile radius; AI still uses its ten-tile cutoff");
 isolate(2,px,pz+9*256);enemies[0].wait=0;enemies[0].delayed=1;int oldMonsterZ=enemies[0].z;
 for(int n=0;n<20;n++)monstersTick();assert(enemies[0].z<oldMonsterZ&&activeMonsters==1);drawScene();assert(renderedMonsters==0);
 puts("PASS monster approaches from nine tiles while outside the five-tile drawing range");
 for(int t=0;t<6;t++){
  isolate(t,px,pz+500);assert(startWalk(0,64));int dest=enemies[0].toX;
  for(int n=0;n<monsterTypes[t].anim[WALK].count;n++)monstersTick();
  assert(enemies[0].x==dest);
  hurtEnemy(0,10000);for(int n=0;n<monsterTypes[t].anim[DEATH].count;n++)monstersTick();
  assert(enemies[0].corpse&&enemies[0].frame==monsterTypes[t].anim[DEATH].count-1);
 }
 printf("PASS all six walk cycles and complete death/corpse states\n");
 isolate(0,px,pz+220);enemies[1]=(Enemy){0};enemies[1].type=1;enemies[1].health=128;enemies[1].x=px+250;enemies[1].z=pz+250;die(0);assert(enemies[1].fear==7);
 printf("PASS Fallen fear on nearby death\n");
 isolate(4,px,pz+400);enemies[0].health=64;enemies[0].maxHealth=192;enemies[1].x=px;enemies[1].z=pz+410;enemies[1].corpse=1;
 decide(0);assert(enemies[0].state==SPECIAL);for(int n=0;n<monsterTypes[4].anim[SPECIAL].count;n++)monstersTick();assert(enemies[0].health==128);
 printf("PASS Scavenger corpse eating and +1 HP healing\n");
 isolate(0,px,pz+2000);int x=px,z=pz;
 for(int n=0;n<64;n++)update(256,64);assert(pz-z==256&&px==x);assert(logicTicks>0);
 int ticks=logicTicks;for(int n=0;n<64;n++)update(256,0);assert(logicTicks-ticks==20);
 for(int angle=0;angle<256;angle+=32){yaw=angle;Point p=project(px,0,pz);assert(p.x==120&&p.y==102);}
 printf("PASS 1 tile/second, exact 20-Hz tick, fixed hero ground anchor\n");
 reset();int fixedX=px,fixedZ=pz;yaw=heading=250;
 for(int n=0;n<16;n++){update(256,256);assert(yaw==heading&&px==fixedX&&pz==fixedZ);}
 for(int n=0;n<32;n++){update(256,512);assert(yaw==heading&&px==fixedX&&pz==fixedZ);}
 assert(yaw==234);puts("PASS stationary L/R turns camera and player heading together across angle wrap");
 unsigned rendered=0;
 for(int t=0;t<6;t++)for(int st=0;st<6;st++)for(int d=0;d<8;d++)for(int f=0;f<monsterTypes[t].anim[st].count;f++){
  isolate(t,px,pz+240);Enemy*m=&enemies[0];m->state=st;m->frame=f;m->heading=d*32;
  yaw=0;drawScene();yaw=64;drawScene();rendered++;
 }
 printf("PASS rendered %u imported frames in two camera orientations under UBSan\n",rendered);
 for(int t=0;t<3;t++){
  const Sprite*sprites=t==0?player:t==1?walk:attack;
  const FootContact*feet=t==0?playerFeet:t==1?walkFeet:attackFeet;
  int n=t==0?8*PLAYER_FRAMES:t==1?8*WALK_FRAMES:8*ATTACK_FRAMES;
  for(int i=0;i<n;i++){
   const Sprite*s=&sprites[i];const FootContact*f=&feet[i];assert(s->p[f->y*s->w+f->x]!=255);
   int h=465*CAMERA_FOCAL/(CAMERA_FOCAL_UNIT*CAMERA_PLAYER_DEPTH),w=h*s->w/s->h,top=102-h*s->ground/s->h;
   Point p=footPoint(120-w/2,top,w,h,s->w,s->h,f->x,f->y);
   assert(p.y==top+((f->y+1)*h+s->h-1)/s->h-1);
   for(int k=0;k<240*160/2;k++)buffer[k]=0x0101;
   contactShadow(p,9);assert(((buffer[(p.y+1)*120+(p.x>>1)]>>(8*(p.x&1)))&255)==0);
  }
 }
 puts("PASS all 272 player foot contacts are opaque and shadows touch the sampled foot row");
 static u16 snapshot[240*160/2];int witnessedOverlap=0;
 for(int t=0;t<6;t++)for(int angle=0;angle<256;angle+=32){
  isolate(t,px,pz-100);Enemy*m=&enemies[0];m->health=0;m->corpse=1;m->state=DEATH;m->frame=monsterTypes[t].anim[DEATH].count-1;
  yaw=angle;drawScene();memcpy(snapshot,buffer,sizeof(buffer));drawPlayer(0);
  assert(!memcmp(snapshot,buffer,sizeof(buffer)));
  drawMonster(0,0,0);if(memcmp(snapshot,buffer,sizeof(buffer)))witnessedOverlap++;
 }
 assert(witnessedOverlap>0);printf("PASS corpses remain under the hero in 48 scenarios (%d would overlap if drawn last)\n",witnessedOverlap);
 int emptyPixels[3]={0};
 for(int level=0;level<3;level++){
  playerHealth=level==0?70:level==1?35:0;lifeCached[0]=-1;hud(0);
  for(int y=6;y<33;y++)for(int x=0;x<33;x++){
   int xx=x+36,actual=(buffer[(106+y)*120+(xx>>1)]>>(8*(xx&1)))&255;
   int at=y*33+x;
   if(lifeMask[at]&&lifeNativeY[y]<85-playerHealth*80/70){assert(actual==lifeEmpty[at]);emptyPixels[level]++;}
  }
 }
 assert(emptyPixels[0]<emptyPixels[1]&&emptyPixels[1]<emptyPixels[2]);
 puts("PASS native empty-flask art follows HP 100%, 50%, 0%");
 for(int k=106*120;k<112*120;k++)buffer[k]=0x0404;
 playerHealth=0;hud(0);assert(buffer[106*120+25]==0x0404);
 puts("PASS zero-HP dome has no leftover red cap outside original native bounds");
 reset();for(int n=0;n<2000;n++){update(256,(n%80<40?64:16)|(n%45==0?1:0));if(n%240==0)playerHealth=70;drawScene();}
 printf("PASS 31-second populated-map movement/attack-input soak; kills=%d HP=%d\n",kills,playerHealth);
 return 0;
}
