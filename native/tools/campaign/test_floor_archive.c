/* Flash archive copy/failure/restore invariants without emulator timing. */
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
typedef uint8_t u8;typedef uint16_t u16;
#define ROM_CODE
#define MONSTER_COUNT 80
#define CAMPAIGN_FLOORS 20
#define STAND 0
#define WALK 1
#define CAMPAIGN_AI_RHINO 99
#define CAMPAIGN_AI_SNAKE 18
#include "../../campaign/monster_roster.h"
#define HW_FLOOR 0
#define CAMPAIGN_NATIVE 0
typedef struct {int x,z,fromX,fromZ,toX,toZ;short health,maxHealth;u8 type,state,frame,clock,heading,wait,delayed,fear,rally,healTries,corpse,flash;} Enemy;
static Enemy enemies[80];static u8 openDoors[800];static struct{unsigned ai;}monsterTypes[256];
typedef struct{u8 base[17000];unsigned archiveMask,archiveHashes[20];}SystemSave;
static SystemSave systemSnapshot;
static unsigned campaignArchiveBank,campaignArchiveMask,dungeonFloorNumber,inTown;
static u8 flash[2][65536];static unsigned bank;static int writeBudget=-1;
static void selectFlashBank(unsigned n){assert(n<2);bank=n;}
static u8 readFlash(unsigned at){assert(at<65536);return flash[bank][at];}
static int programFlashByte(unsigned at,u8 v){assert(at<65536);if(!writeBudget)return 0;if(writeBudget>0)writeBudget--;flash[bank][at]&=v;return flash[bank][at]==v;}
#include "../../campaign/floor_archive.inc"
int main(void){
 memset(flash,255,sizeof flash);monsterTypes[7].ai=CAMPAIGN_AI_RHINO;
 enemies[0]=(Enemy){.x=1234,.z=5678,.health=4321,.maxHealth=12345,.type=6,.heading=96,.wait=99,.state=1};
 enemies[1]=(Enemy){.x=2000,.z=3000,.health=999,.maxHealth=2000,.type=7,.state=5,.fear=3,.rally=100};
 monsterTypes[CAMPAIGN_MONSTER_CAVE_VIPER].ai=CAMPAIGN_AI_SNAKE;
 enemies[2]=enemies[1];enemies[2].type=CAMPAIGN_MONSTER_CAVE_VIPER;
 enemies[3]=enemies[1];enemies[3].type=CAMPAIGN_MONSTER_GLOOM;
 enemies[4]=enemies[3];enemies[4].fear=2; /* Bat retreat survives. */
 enemies[5]=enemies[1];enemies[5].type=CAMPAIGN_MONSTER_HIDDEN;enemies[5].frame=7;enemies[5].rally=4;enemies[5].fear=3;
 enemies[6]=enemies[1];enemies[6].type=CAMPAIGN_MONSTER_SLAYER;enemies[6].frame=3;enemies[6].rally=12;enemies[6].fear=2;
 for(unsigned i=0;i<800;i++)openDoors[i]=i*37+19;
 archiveCapture();systemSnapshot.archiveMask=1;systemSnapshot.archiveHashes[0]=archiveHashBytes(archiveScratch,ARCHIVE_FLOOR_BYTES);archiveOverride=1;assert(archiveWrite(0));
 unsigned hash=systemSnapshot.archiveHashes[0];campaignArchiveBank=1;campaignArchiveMask=1;
 memset(enemies,0,sizeof enemies);memset(openDoors,0,sizeof openDoors);restoreArchivedFloor();
 assert(enemies[0].x==1234&&enemies[0].z==5678&&enemies[0].health==4321&&enemies[0].maxHealth==12345&&enemies[0].heading==96&&enemies[0].wait==99);
 assert(enemies[0].state==STAND&&enemies[0].fromX==1234&&enemies[0].toZ==5678);assert(enemies[1].health==999&&enemies[1].state==STAND&&!enemies[1].fear&&!enemies[1].rally);
 for(unsigned i=2;i<=3;i++)assert(!enemies[i].fear&&!enemies[i].rally&&enemies[i].state==STAND);
 assert(enemies[4].fear==2);
 assert(enemies[5].state==5&&enemies[5].frame==7&&enemies[5].rally==4&&enemies[5].fear==3);
 assert(enemies[6].state==5&&enemies[6].frame==3&&enemies[6].rally==12&&enemies[6].fear==2);
 for(unsigned i=0;i<800;i++)assert(openDoors[i]==(u8)(i*37+19));
 archiveCopySource=1;archiveOverride=0;writeBudget=10;assert(!archiveWrite(1));selectFlashBank(0);assert(archiveHashFlash(0)==hash);assert(flash[1][0]==255);
 memset(flash[1],255,sizeof flash[1]);writeBudget=-1;assert(archiveWrite(1));selectFlashBank(1);assert(archiveHashFlash(0)==hash);flash[1][ARCHIVE_OFFSET]^=1;assert(archiveHashFlash(0)!=hash);selectFlashBank(0);assert(archiveHashFlash(0)==hash);
 puts("PASS exact persistent actor fields and800 doors; movement/charge settles; interrupted copy retains source; complete copy validates; corrupt archive detected");
}
