#include <assert.h>
#include <stdio.h>
#include <string.h>
#define HOST_TEST
#define OPEN_ARENA_TEST
#include "main.c"

static u16 image[240*160/2];
static void run(unsigned ticks)
{
 while(ticks){unsigned dt=ticks>4096?4096:ticks;update(dt,0);ticks-=dt;}
}
static void fixture(void)
{
 reset();playerClass=1;
 for(int i=0;i<MONSTER_COUNT;i++)enemies[i]=(Enemy){.corpse=1};
}
static int redPixels(void)
{
 int count=0;
 for(int i=0;i<240*160/2;i++)count+=(image[i]&255)==TRAP_RED,count+=(image[i]>>8)==TRAP_RED;
 return count;
}
static void target(int i,int dz)
{
 enemies[i]=(Enemy){.x=px,.z=pz+dz,.health=30000,.maxHealth=30000,.wait=255};
}
int main(void)
{
 fixture();for(int d=1;d<4096;d++)recip[d]=65536/d;
 fb=image;terrainVisible=0;
 for(int i=0;i<TRAP_COUNT;i++)assert(dungeonCells[trapTiles[i][1]*80+trapTiles[i][0]]==1);
 drawTraps();assert(redPixels()>0);
 memset(image,0,sizeof image);playerClass=0;drawTraps();assert(!redPixels());
 playerClass=1;pz=(trapTiles[0][1]-1)*256+128;fz=pz*256;
 updateTraps(0);assert(trapSpent==1&&trapNotice&&playerHealth==70);
 drawTraps();assert(!redPixels());
 fixture();playerClass=0;pz=trapTiles[0][1]*256+128;fz=pz*256;
 updateTraps(0);updateTraps(0);assert(trapSpent==1&&playerHealth==62);

 fixture();update(0,8);update(0,0);update(0,4);update(0,0);update(0,4);update(0,0);update(0,32);update(0,0);
 update(0,128);update(0,0);update(0,128);update(0,0);update(0,1);update(0,0);
 assert(magicSelected==ROGUE_BARRAGE_SLOT);
 update(0,2);assert(playerHealth==70&&!barrageShotsLeft);update(0,0);
 target(0,640);update(0,2);
 assert(playerHealth==49&&magicMana==300*64&&barrageTarget==0&&barrageShotsLeft==10);
 target(1,256);
 int x=px,z=pz;
 update(256,256|16);
 assert(yaw==1&&heading==0&&barrageTarget==0&&px==x&&pz==z);
 run(BARRAGE_RELEASE-257);assert(!projectileShots);
 run(1);assert(projectileShots==1);
 for(int shot=2;shot<=10;shot++){
  run(BARRAGE_INTERVAL-1);assert(projectileShots==(unsigned)(shot-1));
  run(1);assert(projectileShots==(unsigned)shot);
 }
 assert(!barrageShotsLeft&&barrageRecovery==BARRAGE_RECOVERY);
 update(0,1);assert(!attackActive);update(0,2);assert(playerHealth==49);
 run(BARRAGE_RECOVERY-1);assert(barrageRecovery==1&&projectileShots==10);
 assert(enemies[0].health<30000&&enemies[1].health==30000);
 update(1,1);assert(!barrageRecovery&&attackActive);

 fixture();magicSelected=ROGUE_BARRAGE_SLOT;target(0,640);update(0,2);
 enemies[0].health=0;target(1,6*256);
 update(0,0);
 assert(projectileShots==0&&!barrageShotsLeft&&barrageRecovery==BARRAGE_RECOVERY);
 assert(enemies[1].health==30000&&playerHealth==49);
 fixture();magicSelected=ROGUE_BARRAGE_SLOT;target(0,640);update(0,2);run(BARRAGE_RELEASE);
 assert(projectileShots==1);
 enemies[0].health=1;rng=1;
 projectiles[0].x=enemies[0].x*256;projectiles[0].z=enemies[0].z*256;
 barrageUntilShot=1;
 run(1);assert(enemies[0].health==0&&projectileShots==1);
 assert(!barrageShotsLeft&&barrageRecovery==BARRAGE_RECOVERY);
 run(BARRAGE_RECOVERY-1);assert(barrageRecovery==1&&projectileShots==1);
 fixture();magicSelected=ROGUE_BARRAGE_SLOT;target(0,640);update(0,2);run(BARRAGE_RELEASE);
 enemies[0].health=1;rng=1;
 projectiles[0].x=enemies[0].x*256;projectiles[0].z=enemies[0].z*256;
 target(1,768);target(2,512);enemies[2].x=px+256;
 barrageUntilShot=1;
 run(1);assert(enemies[0].health==0&&projectileShots==2&&barrageShotsLeft==8);
 assert(barrageTarget==2&&!barrageRecovery&&heading!=0&&projectiles[0].lastEnemy==-4);
 run(8*BARRAGE_INTERVAL);assert(projectileShots==10&&barrageRecovery==BARRAGE_RECOVERY);
 assert(enemies[2].health<30000&&enemies[1].health==30000);
 fixture();magicSelected=ROGUE_BARRAGE_SLOT;target(0,640);target(1,350);update(0,2);
 assert(barrageTarget==1);
 enemies[1].x=px+1050;enemies[1].z=pz;
 update(0,0);assert(barrageTarget==0&&barrageShotsLeft==10);
 enemies[0].x=px+1100;enemies[0].z=pz;
 update(0,0);assert(barrageTarget==-1&&!barrageShotsLeft&&barrageRecovery==BARRAGE_RECOVERY);
 fixture();magicSelected=ROGUE_BARRAGE_SLOT;target(0,640);playerHealth=21;update(0,2);
 assert(playerHealth==21&&!barrageShotsLeft&&magicMessage==5);
 puts("PASS Rogue traps, nearest visible retarget on a simultaneous kill, and immediate recovery without a nearby enemy");
}
