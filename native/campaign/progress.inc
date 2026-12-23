/* Devilution ExpLvlsTbl, NextPlrLevel and ModifyPlr* as adapted by the port's
 * progress.c. Class equipment bonuses are applied by the inventory adapter. */
static ROM_CODE void campaignApplyHero(void){
 townSyncEquipment();CampaignHero*h=&campaignHeroes[playerClass];magicHeroLevel=h->level?h->level:1;
 magicStat=townEffects.stats[1];
 if(playerHealth>PLAYER_MAX_HP)playerHealth=PLAYER_MAX_HP;
 if(magicMana>PLAYER_MAX_MANA)magicMana=PLAYER_MAX_MANA;
}
static ROM_CODE void campaignGainExperience(unsigned kind){
 CampaignHero*h=&campaignHeroes[playerClass];if(!h->level)campaignInitHeroes();
 if(playerHealth<=0||h->level>=50)return;
 const MonsterType*t=&monsterTypes[kind];unsigned level=t->level,xp=t->xp;
 if(campaignDifficulty==1){level+=15;xp=2*(xp+1000);}else if(campaignDifficulty==2){level+=30;xp=4*(xp+1000);}
 xp=(u16)xp;
 int scale=10+(int)level-h->level;xp=scale>0?(xp/10)*scale+(xp%10)*scale/10:0;
 h->experience=xp>2000000000u-h->experience?2000000000u:h->experience+xp;
 while(h->level<50&&h->experience>=campaignExperience[h->level]){
  h->level++;unsigned available=0;for(unsigned n=0;n<4;n++)available+=campaignLimits[playerClass][n]-h->stats[n];
  unsigned points=h->points+5;h->points=points<available?points:available;
  h->hpQ6+=(playerClass==2?64:128)+1;h->manaQ6+=(playerClass==0?64:128)+1;
  playerHealth=PLAYER_MAX_HP;magicMana=PLAYER_MAX_MANA;
 }
 campaignApplyHero();
}
static ROM_CODE void campaignSpendStat(unsigned stat){
 CampaignHero*h=&campaignHeroes[playerClass];if(stat>=4||!h->points||playerHealth<=0||h->stats[stat]>=campaignLimits[playerClass][stat])return;
 h->stats[stat]++;h->points--;
 if(stat==1)h->manaQ6+=playerClass==2?128:64;
 if(stat==3)h->hpQ6+=playerClass==0?128:64;
 campaignApplyHero();
}
