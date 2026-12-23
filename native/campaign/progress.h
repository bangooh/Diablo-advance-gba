/* Native progression fields; per-class records preserve the existing class
 * switching control without sharing allocated attributes between classes. */
typedef struct {unsigned experience;u16 hpQ6,manaQ6;u8 stats[4],level,points,completion,reserved,drainFraction;} CampaignHero;
static CampaignHero campaignHeroes[3];
/* Port quest state convention: 0 absent, 1 available, 2 active, 3 cleansed.
 * The Water quest updates this state when its last guardian is defeated. */
static unsigned campaignWaterQuestState;
static const u8 campaignInitial[3][4]={{30,10,20,25},{20,15,30,20},{15,35,15,20}};
static const u8 campaignLimits[3][4]={{250,50,60,100},{55,70,250,80},{45,250,85,80}};
static const unsigned campaignExperience[51]={0,2000,4620,8040,12489,18258,25712,35309,47622,63364,83419,108879,141086,181683,231075,313656,424067,571190,766569,1025154,1366227,1814568,2401895,3168651,4166200,5459523,7130496,9281874,12042092,15571031,20066900,25774405,32994399,42095202,53525811,67831218,85670061,107834823,135274799,169122009,210720231,261657253,323800420,399335440,490808349,601170414,733825617,892680222,1082908612,1310707109,1583495809};
static ROM_CODE void campaignInitHeroes(void){
 campaignWaterQuestState=0;
 for(unsigned c=0;c<3;c++){
  campaignHeroes[c]=(CampaignHero){.hpQ6=(c==0?70:c==1?45:30)*64,.manaQ6=(c==0?10:c==1?22:70)*64,.level=1};
  for(unsigned k=0;k<4;k++)campaignHeroes[c].stats[k]=campaignInitial[c][k];
 }
 /* Rogue starts with22.5 mana, retained in Q6. */
 campaignHeroes[1].manaQ6=1440;
}
#if HW_FLOOR && CAMPAIGN_NATIVE
static ROM_CODE int campaignMaxHP(void){unsigned h=campaignHeroes[playerClass].hpQ6;return townEffects.max_hp?townEffects.max_hp:h?h/64:playerClass==0?70:playerClass==1?45:30;}
static ROM_CODE int campaignMaxMana(void){unsigned m=campaignHeroes[playerClass].manaQ6;return townEffects.max_hp?townEffects.max_mana*64:campaignHeroes[playerClass].level?m:playerClass==0?640:playerClass==1?1440:4480;}
#define PLAYER_MAX_HP campaignMaxHP()
#define PLAYER_MAX_MANA campaignMaxMana()
static ROM_CODE void campaignApplyHero(void);
static ROM_CODE void campaignGainExperience(unsigned kind);
static ROM_CODE void campaignSpendStat(unsigned stat);
static ROM_CODE unsigned campaignAttributeDamage(int bow){const CampaignHero*h=&campaignHeroes[playerClass];return playerClass==1?h->level*(townEffects.stats[0]+townEffects.stats[2])/200:h->level*townEffects.stats[0]/(bow?200:100);}
#endif
