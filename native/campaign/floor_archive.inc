#ifndef CAMPAIGN_BASE
#define CAMPAIGN_BASE(k) (k)
#endif
/* The port archives outgoing/destination state before committing a region.
 * Keep inactive actors in the dual-bank Flash snapshot, not active EWRAM.
 * Position/HP/AI bytes survive; movement reservations and flying charges are
 * transient and settle at their exact current position on a region boundary. */
enum { ARCHIVE_ENEMY_BYTES=20, ARCHIVE_FLOOR_BYTES=MONSTER_COUNT*ARCHIVE_ENEMY_BYTES+800,
       ARCHIVE_OFFSET=sizeof(SystemSave)+1, ARCHIVE_END=ARCHIVE_OFFSET+CAMPAIGN_FLOORS*ARCHIVE_FLOOR_BYTES };
_Static_assert(ARCHIVE_END<=65536,"complete floor archive exceeds Flash bank");
static const unsigned archiveLayout[4] __attribute__((used))={sizeof(SystemSave),ARCHIVE_OFFSET,ARCHIVE_FLOOR_BYTES,ARCHIVE_END};
#if HW_FLOOR && CAMPAIGN_NATIVE
#define archiveScratch ((u8*)hwPages[1])
#else
static u8 archiveScratch[ARCHIVE_FLOOR_BYTES];
#endif
static unsigned archiveCopySource,archiveOverride; /* encoded bank/floor + 1 */
static ROM_CODE unsigned archiveHashBytes(const u8*p,unsigned count){unsigned h=2166136261u;while(count--)h=(h^*p++)*16777619u;return h;}
static ROM_CODE unsigned archiveHashFlash(unsigned floor){
 unsigned h=2166136261u,at=ARCHIVE_OFFSET+floor*ARCHIVE_FLOOR_BYTES;
 for(unsigned n=0;n<ARCHIVE_FLOOR_BYTES;n++)h=(h^readFlash(at+n))*16777619u;return h;
}
static ROM_CODE void archiveCapture(void){
 for(unsigned i=0;i<MONSTER_COUNT;i++){
  Enemy e=enemies[i];
  if(e.state==WALK){e.state=STAND;e.frame=e.clock=0;e.fromX=e.toX=e.x;e.fromZ=e.toZ=e.z;}
  if(e.fear==3&&(monsterTypes[e.type].ai==CAMPAIGN_AI_RHINO||
                 monsterTypes[e.type].ai==CAMPAIGN_AI_SNAKE||CAMPAIGN_BASE(e.type)==CAMPAIGN_MONSTER_GLOOM)){e.fear=e.rally=e.delayed=0;e.state=STAND;e.frame=e.clock=0;}
  u8*p=archiveScratch+i*ARCHIVE_ENEMY_BYTES;
  unsigned v[4]={(unsigned)e.x,(unsigned)e.z,(u16)e.health,(u16)e.maxHealth};
  for(unsigned j=0;j<4;j++){p[j*2]=v[j];p[j*2+1]=v[j]>>8;}
  const u8*tail=&e.type;for(unsigned j=0;j<12;j++)p[8+j]=tail[j];
 }
 for(unsigned i=0;i<800;i++)archiveScratch[MONSTER_COUNT*ARCHIVE_ENEMY_BYTES+i]=openDoors[i];
#if HW_FLOOR && CAMPAIGN_NATIVE
 campaignResetImages();
#endif
}
static ROM_CODE void restoreArchivedFloor(void){
 if(inTown||!campaignArchiveBank||!(campaignArchiveMask&(1u<<dungeonFloorNumber)))return;
 selectFlashBank(campaignArchiveBank-1);
 unsigned at=ARCHIVE_OFFSET+dungeonFloorNumber*ARCHIVE_FLOOR_BYTES;
 for(unsigned i=0;i<MONSTER_COUNT;i++){
  Enemy*e=&enemies[i];unsigned v[4];
  for(unsigned j=0;j<4;j++)v[j]=readFlash(at+j*2)|(readFlash(at+j*2+1)<<8);
  e->x=v[0];e->z=v[1];e->health=(short)v[2];e->maxHealth=(short)v[3];
  u8*tail=&e->type;for(unsigned j=0;j<12;j++)tail[j]=readFlash(at+8+j);
  e->fromX=e->toX=e->x;e->fromZ=e->toZ=e->z;at+=ARCHIVE_ENEMY_BYTES;
 }
 for(unsigned i=0;i<800;i++)openDoors[i]=readFlash(at+i);
 selectFlashBank(0);
}
static ROM_CODE int archiveWrite(unsigned target){
 u8 block[128];
 for(unsigned f=0;f<CAMPAIGN_FLOORS;f++)if(systemSnapshot.archiveMask&(1u<<f)){
  unsigned base=ARCHIVE_OFFSET+f*ARCHIVE_FLOOR_BYTES;
  for(unsigned at=0;at<ARCHIVE_FLOOR_BYTES;at+=sizeof block){
   unsigned n=ARCHIVE_FLOOR_BYTES-at;if(n>sizeof block)n=sizeof block;
   if(archiveOverride==f+1){for(unsigned j=0;j<n;j++)block[j]=archiveScratch[at+j];}
   else{if(!archiveCopySource)return 0;selectFlashBank(archiveCopySource-1);for(unsigned j=0;j<n;j++)block[j]=readFlash(base+at+j);}
   selectFlashBank(target);
   for(unsigned j=0;j<n;j++)if(block[j]!=255&&!programFlashByte(base+at+j,block[j]))return 0;
  }
  selectFlashBank(target);if(archiveHashFlash(f)!=systemSnapshot.archiveHashes[f])return 0;
 }
 return 1;
}
