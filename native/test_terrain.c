#include <assert.h>
#include <stdio.h>
#include <string.h>
#define HOST_TEST
#include "main.c"
static u16 buffer[240*160/2],reference[VIEW_HEIGHT*120];
static void empty(void){for(int i=0;i<MONSTER_COUNT;i++){enemies[i]=(Enemy){0};enemies[i].corpse=1;enemies[i].x=enemies[i].z=128;}resetProjectiles();}
static void place(int x,int z,int angle){px=x;pz=z;fx=x*256;fz=z*256;yaw=heading=angle;floorCached=0;}
int main(void){
 for(int i=1;i<4096;i++)recip[i]=65536/i;fb=buffer;initFloor();reset();
 for(int i=0;i<MONSTER_COUNT;i++)assert(canStand(enemies[i].x,enemies[i].z));
 puts("PASS all 80 spawns on legal L1 floor, outside the 11-tile safe start");
 for(int y=floorFirst;y<floorLast;y++)for(int x=floorRows[y].start;x<floorRows[y].end;x++)assert(((floorPackedLight[(floorOffsetRow[y]+x-floorRows[y].start)>>1]>>((x&1)*4))&15)==floorLight[y][x]);
 puts("PASS ROM light cache is byte-exact to the original integer light calculation");
 empty();int doors=0;
 for(int i=0;i<6400;i++)if(dungeonCells[i]==2){
  int x=(i%80)*256+128,z=(i/80)*256+128,right=dungeonPieces[i]==46;
  assert(!canStand(x,z));assert(!terrainFits(x,z,0));
  place(x-(right?0:256),z-(right?256:0),right?0:64);assert(canStand(px,pz));
  drawScene();memcpy(reference,floorCache,sizeof(reference));assert(floorCached);
  update(0,1);assert(!floorCached&&doorOpen(i)&&!attackActive);
  for(int n=0;n<70;n++)update(256,1);
  assert(doorOpen(i)&&!attackActive);
  update(0,0);update(0,1);assert(!doorOpen(i)&&!attackActive);
  update(0,0);update(0,1);assert(doorOpen(i)&&!attackActive);
  update(0,0);
  enemies[0]=(Enemy){.health=64,.x=x,.z=z};
  update(0,1);assert(doorOpen(i)&&attackActive);
  attackActive=0;empty();update(0,0);
  enemies[0]=(Enemy){.health=64,.x=x+(right?0:256),.z=z+(right?256:0),.toX=x,.toZ=z,.state=WALK};
  assert(!tryDoorToggle(i));empty();
  assert(canStand(x,z));assert(clearShot(px,pz,x+(right?0:256),z+(right?256:0)));
  assert(terrainFits(x+(right?105:0),z+(right?0:105),0));
  assert(terrainFits(x+(right?64:0),z+(right?0:64),40));
  assert(!terrainFits(x+(right?72:0),z+(right?0:72),40));
  drawScene();assert(memcmp(reference,floorCache,sizeof(reference)));
  int dir=right?0:64;assert(terrainPath(px,pz,px+2*sine[dir],pz+2*sine[(dir+64)&255],40));
  for(int k=0;k<130;k++)update(256,64);
  assert(right?pz>z:px>x);doors++;
 }
 assert(doors==4);puts("PASS all four doors: A opens/closes, holds are consumed, targets take priority and moving actors protect doorways");
 unsigned char seen[6400]={0};int queue[6400],head=0,tail=1;queue[0]=(START_Z>>8)*80+(START_X>>8);seen[queue[0]]=1;
 while(head<tail){int i=queue[head++],x=i%80,z=i/80;int dx[]={1,-1,0,0},dz[]={0,0,1,-1};for(int k=0;k<4;k++){int xx=x+dx[k],zz=z+dz[k];if(cellOpen(xx,zz)&&!seen[zz*80+xx]){seen[zz*80+xx]=1;queue[tail++]=zz*80+xx;}}}
 assert(tail==2407&&seen[DOWN_Z*80+DOWN_X]);puts("PASS all 2407 floor cells and downstairs connected after opening doors");
 int edges=0;
 for(int z=1;z<79;z++)for(int x=1;x<79;x++)if(dungeonCells[z*80+x]==1){
  int dx[]={1,-1,0,0},dz[]={0,0,1,-1};
  for(int k=0;k<4;k++)if(!cellOpen(x+dx[k],z+dz[k])){
   int ax=x*256+128,az=z*256+128,bx=ax+dx[k]*256,bz=az+dz[k]*256;
   if(!canStand(ax,az))continue; /* raised stairs are no longer legal floor */
   assert(!terrainPath(ax,az,bx,bz,40)&&!clearShot(ax,az,bx,bz));
   place(ax,az,direction(dx[k],dz[k]));
   for(int t=0;t<40;t++)update(256,64);assert(canStand(px,pz));assert((px>>8)==x&&(pz>>8)==z);
   for(int kind=0;kind<2;kind++){
    resetProjectiles();Projectile*p=&projectiles[0];p->active=1;p->kind=kind;p->firstDt=-1;p->lastEnemy=-1;p->x=ax*256;p->z=az*256;p->vx=dx[k]*57926;p->vz=dz[k]*57926;
    updateProjectiles(4096);assert(kind==0?!p->active:p->kind==BOLT_IMPACT);assert(terrainFits(p->x/256,p->z/256,0));
   }
   edges++;
  }
 }
 printf("PASS %d wall boundaries block movement, arrows and firebolt without crossing\n",edges);
 /* Compare cached scene against a full rebuild, including newly settled corpses. */
 reset();empty();place(START_X,START_Z,128);drawScene();assert(terrainVisible);memcpy(reference,floorCache,sizeof(reference));
 drawScene();assert(!memcmp(reference,floorCache,sizeof(reference)));floorCached=0;drawScene();assert(!memcmp(reference,floorCache,sizeof(reference)));
 Enemy*m=&enemies[0];m->corpse=0;m->x=px;m->z=pz-200;m->type=3;settleCorpse(m);drawScene();memcpy(reference,floorCache,sizeof(reference));floorCached=0;drawScene();assert(!memcmp(reference,floorCache,sizeof(reference)));
 puts("PASS terrain cache reuse and corpse compositing match full rebuilds");
 /* Every actor drawing primitive respects terrain depth, including literal black. */
 for(int y=0;y<VIEW_HEIGHT;y++)for(int x=0;x<240;x++){sceneDepth[y*240+x]=800;buffer[y*120+(x>>1)]=0x0404;}
 terrainVisible=1;setActorDepth(1200);const u8 opaque[]={0,8};blit(opaque,2,1,50,50,2,1,0,0);span(50,50,52,0);assert(buffer[50*120+25]==0x0404);
 setActorDepth(CAMERA_PLAYER_DEPTH);blit(opaque,2,1,50,50,2,1,0,0);assert((buffer[50*120+25]&255)==0);assert((buffer[50*120+25]>>8)==shades[0][8]);actorDepth=0;
 puts("PASS terrain depth clips actors/shadows/HP bars and keeps black pixels opaque");
 /* Wall beyond the hero cannot cover its upper body at a close contact. */
 reset();empty();int wallX=0,wallZ=0;
 for(int z=2;z<78&&!wallX;z++)for(int x=2;x<78;x++)
  if(dungeonCells[z*80+x]==1&&cellOpen(x-1,z)&&cellOpen(x+1,z)&&cellOpen(x,z+1)&&!cellOpen(x-1,z-1)&&!cellOpen(x,z-1)&&!cellOpen(x+1,z-1)&&dungeonCells[(z-1)*80+x]!=2&&canStand(x*256+128,z*256+41)&&!environmentBlocks(x*256+128,z*256+41,512)){
   wallX=x*256+128;wallZ=z*256+41;break;
  }
 assert(wallX);place(wallX,wallZ,128);drawScene();memcpy(reference,buffer,sizeof(reference));
 terrainVisible=0;drawPlayer(0);assert(!memcmp(reference,buffer,sizeof(reference)));
 puts("PASS close wall behind the hero leaves its full sprite visible (pitched per-row actor depth)");
 /* Both actors can stand outside a closed door and be in melee range. */
 reset();empty();int door=3650,dx=(door%80)*256,dz=(door/80)*256+128;
 place(dx-128,dz,64);magicSelected=0;update(0,2);
 assert(!doorOpen(door)&&magicCasting);reset();empty();
 place(dx-41,dz,64);Enemy*enemy=&enemies[0];enemy->corpse=0;enemy->type=2;enemy->x=dx+256+41;enemy->z=dz;enemy->health=enemy->maxHealth=1200;
 assert(canStand(px,pz)&&canStand(enemy->x,enemy->z));assert(distanceSq(px,pz,enemy->x,enemy->z)<360*360);
 for(int n=0;n<100;n++){strike();monsterStrike(enemy);}assert(playerHealth==70&&enemy->health==1200);
 playerClass=1;aimRanged();assert(attackAimX!=enemy->x||attackAimZ!=enemy->z);
 puts("PASS closed door blocks both melee directions and ranged target acquisition");
 empty();unsigned walks=0;
 for(int cell=81;cell<6319;cell+=13)if(dungeonCells[cell]==1){
  int x=(cell%80)*256+128,z=(cell/80)*256+128;
  place(x+512,z+1024,0);
  for(int angle=0;angle<256;angle+=32){
   Enemy*m=&enemies[0];*m=(Enemy){0};m->x=x;m->z=z;m->health=m->maxHealth=1200;m->type=2;
   if(startWalk(0,angle)){
    assert(terrainPath(x,z,m->toX,m->toZ,40));int ticks=monsterTypes[m->type].anim[WALK].count;
    for(int n=0;n<ticks;n++){monstersTick();assert(canStand(m->x,m->z));}walks++;
   }
  }
 }
 printf("PASS %u monster steps remain on legal floor throughout their walk animation\n",walks);
 /* DDA must retain the original signed-division sample locations. */
 unsigned seed=33;
 for(int n=0;n<2000;n++){
  seed=seed*1664525u+1013904223u;int ax=(seed>>8)%20000;
  seed=seed*1664525u+1013904223u;int az=(seed>>8)%20000;
  seed=seed*1664525u+1013904223u;int bx=ax+(int)((seed>>8)%2049)-1024;
  seed=seed*1664525u+1013904223u;int bz=az+(int)((seed>>8)%2049)-1024;
  int dx=bx-ax,dz=bz-az,len=absi(dx)>absi(dz)?absi(dx):absi(dz),steps=(len+31)>>5,expected=1,radius=(n&1)?40:0;if(!steps)steps=1;
  for(int i=1;i<=steps;i++)if(!terrainFits(ax+dx*i/steps,az+dz*i/steps,radius)){expected=0;break;}
  assert(terrainPath(ax,az,bx,bz,radius)==expected);
 }
 puts("PASS 2000 signed-DDA collision segments equal original per-sample division");
 /* All viewpoints and near-wall positions under UBSan. */
 reset();empty();unsigned views=0;
 for(int a=0;a<256;a+=8){place(START_X,START_Z,a);drawScene();views++;}
 for(int i=0;i<6400;i+=7)if(dungeonCells[i]==1){place((i%80)*256+128,(i/80)*256+128,(i*37)&255);drawScene();views++;}
 printf("PASS %u terrain views and camera angles under UBSan\n",views);
 return 0;
}
