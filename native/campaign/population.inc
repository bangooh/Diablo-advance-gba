/* Native GetLevelMTypes budget and palette-family selection. Quest-forced
 * rosters are handled by their quest adapters, not invented random spawns. */
static ROM_CODE unsigned campaignRoster(u8 out[6]){
 u8 candidates[sizeof campaignMonsterNormal];unsigned n=0,count=0,budget=4000-386;
 unsigned level=dungeonFloorNumber+1,seed=dungeonSeed?dungeonSeed:424213;
 if(level==16){out[0]=CAMPAIGN_MONSTER_BLOOD_KNIGHT;out[1]=CAMPAIGN_MONSTER_ADVOCATE;return 2;}
 for(unsigned i=6;i<sizeof campaignMonsterNormal;i++)
  if(campaignMonsterNormal[i]&&level>=campaignMonsterMin[i]&&level<=campaignMonsterMax[i])candidates[n++]=i;
 while(n&&count<6){
  for(unsigned i=0;i<n;)if(campaignMonsterCost[candidates[i]]>budget)candidates[i]=candidates[--n];else i++;
  if(!n)break;
  unsigned kind=candidates[rnd(&seed)%n],family=campaignMonsterFamily[kind];
  out[count++]=kind;budget-=campaignMonsterCost[kind];
  for(unsigned i=0;i<n;)if(campaignMonsterFamily[candidates[i]]==family)candidates[i]=candidates[--n];else i++;
 }
 return count;
}
/* Enemy remains exactly40 bytes for existing saves. A per-kind fixed-point
 * exponent retains fractional damage and prevents signed16 HP overflow. */
static ROM_CODE unsigned campaignScaledHP(unsigned raw){
 unsigned q6=raw*32;if(q6<64)q6=64;
 if(campaignDifficulty==1)q6=3*q6+64;
 if(campaignDifficulty==2)q6=4*q6+192;
 return q6*3; /* Existing requested threefold monster HP. */
}
static ROM_CODE unsigned campaignHPShift(unsigned kind){
 if(kind<6)return 0;
 unsigned max=campaignScaledHP(monsterTypes[kind].hpMax),shift=0;
 while(max>30000){max=(max+1)>>1;shift++;}return shift;
}
static ROM_CODE int campaignHP(unsigned kind){
 const MonsterType*t=&monsterTypes[kind];
 unsigned hp=campaignScaledHP(t->hpMin+randomN(t->hpMax-t->hpMin+1));
 return hp>>campaignHPShift(kind);
}
static ROM_CODE void campaignFinalPopulation(void){
 for(unsigned i=0;i<sizeof campaignFinalGuards/4;i++){
  const u8*v=campaignFinalGuards[i];int origin=campaignDiabloOrigins[v[0]],x=2*(origin%40)+v[1],z=2*(origin/40)+v[2];
  if((unsigned)x>=80||(unsigned)z>=80)continue;
  if(!dungeonCells[z*80+x]){
   int done=0;
   for(int r=1;r<=2&&!done;r++)for(int dz=-r;dz<=r&&!done;dz++)for(int dx=-r;dx<=r;dx++){
    int xx=x+dx,zz=z+dz;if(absi(dx)+absi(dz)!=r||(unsigned)xx>=80||(unsigned)zz>=80||!dungeonCells[zz*80+xx])continue;
    unsigned used=0;for(unsigned j=0;j<i;j++)used|=(enemies[j].x>>8)==xx&&(enemies[j].z>>8)==zz;
    if(!used){x=xx;z=zz;done=1;break;}
   }
  }
  /* Start the boss behind the native guard formation, in a legal free cell.
   * Fall back to the original placement if another layout has no rear cell. */
  if(v[3]==CAMPAIGN_MONSTER_THE_DARK_LORD){
   int ox=2*(origin%40),oz=2*(origin/40),found=0;
   for(int zz=14;zz>=11&&!found;zz--)for(int xx=7;xx<=9;xx++){
    int nx=ox+xx,nz=oz+zz;if((unsigned)nx>=80||(unsigned)nz>=80||!dungeonCells[nz*80+nx])continue;
    int occupied=0;for(unsigned j=0;j<sizeof campaignFinalGuards/sizeof campaignFinalGuards[0];j++)if(j!=i&&campaignFinalGuards[j][0]==v[0]&&campaignFinalGuards[j][1]==xx&&campaignFinalGuards[j][2]==zz)occupied=1;
    if(!occupied){x=nx;z=nz;found=1;break;}
   }
  }
  Enemy*m=&enemies[i];m->x=x*256+128;m->z=z*256+128;m->type=v[3];
  m->health=m->maxHealth=campaignHP(m->type);m->heading=128;m->wait=20;
 }
}
