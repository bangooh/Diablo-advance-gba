/* Native ObjChangeMap rectangles and two-lever third seal. Persisted in the
 * final floor's existing prop mask: low4 switches, bit31 boss defeated. */
static ROM_CODE void campaignApplySeals(void){
 if(dungeonFloorNumber!=15)return;
 const u8*maps[3]={campaign_diab2b,campaign_diab3b,campaign_diab4b};
 static const u8 widths[3]={11,11,9},heights[3]={12,11,9};
 unsigned gates=(spentProps&3)|((spentProps&12)==12?4:0);
 for(unsigned q=0;q<3;q++)if(gates&(1u<<q)){
  unsigned ox=campaignDiabloOrigins[q+1]%40,oz=campaignDiabloOrigins[q+1]/40;
  for(unsigned z=0;z<heights[q];z++)for(unsigned x=0;x<widths[q];x++)
   if(ox+x<40&&oz+z<40)macroPlan[oz+z][ox+x]=maps[q][z*widths[q]+x]?maps[q][z*widths[q]+x]:6;
 }
 campaignExpandNative(16,&macroPlan[0][0],runtimeCells,runtimePieces);
 floorCached=0;floorGridX=floorGridZ=-1000;
 hwMapX[0]=hwMapX[1]=hwMapZ[0]=hwMapZ[1]=-1;
 hwPreparedX=hwPreparedZ=hwPreparedYaw=-1;sceneOcclusionReady=0;
}
static ROM_CODE void campaignRestoreFinale(void){
 if(dungeonFloorNumber!=15)return;
 campaignApplySeals();
 campaignEndingTicks=(spentProps&0x80000000u)?141:0;
}
static ROM_CODE void campaignTickEnding(void){
 if(inTown||dungeonFloorNumber!=15||!campaignEndingTicks)return;
 campaignQuests.state[5]=3;campaignQuests.stage[5]=campaignEndingTicks>140?140:campaignEndingTicks;
 if(campaignEndingTicks<141)campaignEndingTicks++;
 if(campaignEndingTicks==141&&campaignHeroes[playerClass].completion<campaignDifficulty+1)campaignHeroes[playerClass].completion=campaignDifficulty+1;
 spentProps|=0x80000000u;
 floorRecords[15].spent=spentProps;
}

/* Separate the native final-room guard wave from the boss. Bit30 persists
 * awakening in the existing per-floor spent mask; bit31 remains victory. */
static ROM_CODE int campaignDiabloWait(Enemy*m){
 if(inTown||dungeonFloorNumber!=15||m->type!=CAMPAIGN_MONSTER_THE_DARK_LORD||m->health<=0)return 0;
 if(spentProps&0x40000000u)return 0;
 int guards=0;
 for(unsigned j=0;j<sizeof campaignFinalGuards/sizeof campaignFinalGuards[0];j++)
  if(campaignFinalGuards[j][0]==3&&campaignFinalGuards[j][3]!=CAMPAIGN_MONSTER_THE_DARK_LORD&&enemies[j].health>0)guards++;
 if(!guards||m->health<m->maxHealth){spentProps|=0x40000000u;floorRecords[15].spent=spentProps;m->wait=0;return 0;}
 /* A player who attacks the waiting boss explicitly starts the fight. */
 if(m->state==STAND){if(++m->clock>=monsterTypes[m->type].anim[STAND].rate){m->clock=0;m->frame=(m->frame+1)%monsterTypes[m->type].anim[STAND].count;}return 1;}
 return 0;
}
