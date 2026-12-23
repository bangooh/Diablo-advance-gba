#include <assert.h>
#include <stdio.h>
#include <string.h>
#define HOST_TEST
#include "main.c"
static u16 image[240*160/2];
int main(void){
 fb=image;initFloor();reset();memset(systemFlash,255,sizeof systemFlash);
 for(int i=0;i<16;i++){
  floorRecords[i].visited=1;floorRecords[i].spent=0x123400u+i;
  floorRecords[i].doors[0]=80+i;floorRecords[i].doorCount=1;
  floorRecords[i].explored[199]=(u8)(i+1);floorRecords[i].dead[9]=(u8)(255-i);
 }
 campaignInitHeroes();
 campaignHeroes[0].experience=2500;campaignHeroes[0].level=2;campaignHeroes[0].points=4;campaignHeroes[0].stats[0]=31;
 CampaignHero expected=campaignHeroes[0];
 assert(saveCurrentGame());memset(campaignHeroes,0,sizeof campaignHeroes);memset(floorRecords,0,sizeof floorRecords);
 floorCached=1;assert(loadCurrentGame());assert(!floorCached);assert(!memcmp(&campaignHeroes[0],&expected,sizeof expected));
 for(int i=0;i<16;i++){assert(floorRecords[i].spent==0x123400u+i);assert(floorRecords[i].explored[199]==i+1);}
 /* Exact old v0.93 layout: four archives then checksum, no extra records. */
 assert(readSystemSlot(0));systemSnapshot.version=SYSTEM_SAVE_FOUR_FLOORS;
 unsigned offset=__builtin_offsetof(SystemSave,floors)+4*sizeof(FloorRecord);
 unsigned checksum=snapshotHash(offset);
 memset(systemFlash,255,sizeof systemFlash);systemFlash[0]=SYSTEM_SAVE_COMMIT;
 memcpy(systemFlash+1,&systemSnapshot,offset);memcpy(systemFlash+1+offset,&checksum,4);
 memset(floorRecords,0xcc,sizeof floorRecords);assert(loadCurrentGame());
 for(int i=0;i<4;i++)assert(floorRecords[i].spent==0x123400u+i);
 for(int i=4;i<16;i++){FloorRecord zero={0};assert(!memcmp(&zero,&floorRecords[i],sizeof zero));}
 assert(saveCurrentGame());assert(readSystemSlot(1));assert(systemSnapshot.version==SYSTEM_SAVE_VERSION);
 /* Corrupted old snapshot may not migrate. */
 systemFlash[1+offset]^=1;assert(!readSystemSlot(0));assert(loadCurrentGame());
 /* New format accepts16th-floor metadata without truncating its index. */
 assert(readSystemSlot(1));systemSnapshot.packedFloor=15|(2<<4);systemSnapshot.checksum=systemSaveChecksum();
 assert(writeSystemSlot(0));assert(readSystemSlot(0));assert(systemSnapshot.packedFloor==47);
 /* Previous sixteen-floor format lacked the three hero records. */
 systemSnapshot.version=SYSTEM_SAVE_SIXTEEN_FLOORS;
 offset=__builtin_offsetof(SystemSave,heroes);checksum=snapshotHash(offset);
 memset(systemFlash,255,sizeof systemFlash);systemFlash[0]=SYSTEM_SAVE_COMMIT;
 memcpy(systemFlash+1,&systemSnapshot,offset);memcpy(systemFlash+1+offset,&checksum,4);
 assert(readSystemSlot(0));assert(systemSnapshot.packedFloor==47);
 for(int c=0;c<3;c++){assert(systemSnapshot.heroes[c].level==1);assert(!systemSnapshot.heroes[c].experience);assert(!memcmp(systemSnapshot.heroes[c].stats,campaignInitial[c],4));}
 puts("PASS hero progression roundtrip, sixteen-floor migration, 16 archives, cache invalidation, four-floor migration, corruption fallback, floor16 metadata");
}
