/* Retire old selected spell art only after all users have finished.
 * No gameplay lifetime is altered; direct ROM rows need no cache eviction. */
static int campaignPreviousSpell;
static unsigned long long campaignWarmSpellArts;
static unsigned campaignWarmSpellArt,campaignWarmSpellPose,campaignSpellPreloads;
static u8 campaignRetiredSpells[SPELL_MAX+1];
static unsigned campaignSpellEvictions;
#define ART_BIT(a) (1ULL<<(a))
static ROM_CODE unsigned long long campaignSpellArts(int spell){
 switch(spell){
 case SPELL_FLASH:return ART_BIT(ART_BLUEXFR)|ART_BIT(ART_BLUEXBK);
 case SPELL_BLOOD_STAR:return ART_BIT(ART_FLARE)|ART_BIT(ART_FLAREEXP);
 case SPELL_FIREBALL:return ART_BIT(ART_BIGEXP);
 case SPELL_HOLY:return ART_BIT(ART_HOLY)|ART_BIT(ART_HOLYEXPL);
 case SPELL_BONE_SPIRIT:return ART_BIT(ART_SKLBALL)|ART_BIT(ART_SKLBALL9);
 case SPELL_ELEMENTAL:return ART_BIT(ART_FIRERUN)|ART_BIT(ART_BIGEXP);
 case SPELL_CHARGED:return ART_BIT(ART_MINILTNG);
 case SPELL_LIGHTNING:case SPELL_CHAIN:case SPELL_NOVA:return ART_BIT(ART_LGHNING);
 case SPELL_WAVE:return ART_BIT(ART_FIREWAL2);
 case SPELL_FIREWALL:return ART_BIT(ART_FIREWAL1)|ART_BIT(ART_FIREWAL2);
 case SPELL_INFERNO:return ART_BIT(ART_INFERNO);
 case SPELL_GUARDIAN:return ART_BIT(ART_GUARD1)|ART_BIT(ART_GUARD2)|ART_BIT(ART_GUARD3);
 case SPELL_GOLEM:return ART_BIT(ART_GOLEMW)|ART_BIT(ART_GOLEMA);
 case SPELL_APOCALYPSE:return ART_BIT(ART_NEWEXP);
 case SPELL_RESURRECT:return ART_BIT(ART_RESSUR1);
 case SPELL_SHIELD:return ART_BIT(ART_MANASHLD);
 case SPELL_TOWN:return ART_BIT(ART_PORTAL1)|ART_BIT(ART_PORTAL2)|ART_BIT(ART_RPORTAL2);
 default:return 0;
 }
}
/* One compressed frame per rendered scene; no permanent RAM partition. */
static ROM_CODE void campaignWarmSpellStep(void){
 while(campaignWarmSpellArt<sizeof magicClips/sizeof *magicClips){
  unsigned art=campaignWarmSpellArt;
  const MagicClip*c=&magicClips[art];
  if(!(campaignWarmSpellArts&ART_BIT(art))||campaignWarmSpellPose>=2||campaignWarmSpellPose>=c->count){campaignWarmSpellArt++;campaignWarmSpellPose=0;continue;}
  unsigned frame=c->first+campaignWarmSpellPose++;
  if(!campaignMagicSizes[frame])continue;
  const MagicFrame*f=&magicFrames[frame];const u8*src=magicPixels+campaignMagicOffsets[frame];
  unsigned length=(f->w*f->h+3)&~3u,at=campaignCacheFit(campaignImageCursor,length),blocked=0;
  for(unsigned k=0;k<CAMPAIGN_CACHE_ENTRIES;k++){
   const CampaignImageEntry*e=&campaignImages[k];
   if(e->source&&(e->source==src||(at<e->offset+e->length&&e->offset<at+length))){blocked=1;break;}
  }
  if(blocked)continue;
  campaignMagicImage(f);campaignSpellPreloads++;return;
 }
}
static ROM_CODE void campaignPrepareFloorSpells(void){
 campaignWarmSpellArts=0;campaignWarmSpellArt=campaignWarmSpellPose=0;
 for(unsigned i=0;i<MONSTER_COUNT;i++)if(enemies[i].health>0&&enemies[i].type>=6){
  unsigned ai=monsterTypes[enemies[i].type].ai;
  if(ai==CAMPAIGN_AI_SUCC)campaignWarmSpellArts|=campaignSpellArts(SPELL_BLOOD_STAR);
  if(ai==CAMPAIGN_AI_COUNSLR)campaignWarmSpellArts|=campaignSpellArts(SPELL_FIREBALL)|campaignSpellArts(SPELL_FLASH);
  if(ai==CAMPAIGN_AI_DIABLO)campaignWarmSpellArts|=campaignSpellArts(SPELL_APOCALYPSE);
 }
 /* Bound loading work; remaining frames are loaded on demand. */
 for(unsigned i=0;i<8;i++)campaignWarmSpellStep();
 campaignWarmSpellArts=0;campaignPreviousSpell=-1;
}
static ROM_CODE void campaignUpdateSpellCache(void){
 unsigned slot=quickSlots[activeQuickSlot];
 int selected=slot<sizeof magicList/sizeof *magicList?magicList[slot]:0;
 if(selected!=campaignPreviousSpell){
  if(campaignPreviousSpell>0&&campaignPreviousSpell<=SPELL_MAX)campaignRetiredSpells[campaignPreviousSpell]=1;
  campaignPreviousSpell=selected;
  campaignWarmSpellArts=campaignSpellArts(selected);campaignWarmSpellArt=campaignWarmSpellPose=0;
 }
 unsigned pending=0;for(unsigned s=1;s<=SPELL_MAX;s++)pending|=campaignRetiredSpells[s];
 if(!pending){campaignWarmSpellStep();return;}
 u8 active[SPELL_MAX+1]={0};
 if(selected>0&&selected<=SPELL_MAX)active[selected]=1;
 if(magicCasting&&magicCastId>0&&magicCastId<=SPELL_MAX)active[magicCastId]=1;
 for(unsigned i=0;i<MAGIC_BOLTS;i++)if(magicBolts[i].spell&&magicBolts[i].spell<=SPELL_MAX)active[magicBolts[i].spell]=1;
 for(unsigned i=0;i<MAGIC_EFFECTS;i++)if(magicEffects[i].spell&&magicEffects[i].spell<=SPELL_MAX)active[magicEffects[i].spell]=1;
 for(unsigned i=0;i<MAGIC_NOVAS;i++)if(magicNovas[i].age)active[SPELL_NOVA]=1;
 if(magicShield)active[SPELL_SHIELD]=1;
 if(magicPortal)active[SPELL_TOWN]=1;
 /* Reserve shared art used by the actual living floor population. */
 for(unsigned i=0;i<MONSTER_COUNT;i++)if(enemies[i].health>0&&enemies[i].type>=6){
  unsigned ai=monsterTypes[enemies[i].type].ai;
  if(ai==CAMPAIGN_AI_SUCC)active[SPELL_BLOOD_STAR]=1;
  if(ai==CAMPAIGN_AI_COUNSLR){active[SPELL_FLASH]=1;active[SPELL_FIREBALL]=1;}
  if(ai==CAMPAIGN_AI_DIABLO)active[SPELL_APOCALYPSE]=1;
 }
 unsigned long long keep=0,retire=0;
 for(unsigned s=1;s<=SPELL_MAX;s++){
  if(active[s])keep|=campaignSpellArts(s);
  else if(campaignRetiredSpells[s]){retire|=campaignSpellArts(s);campaignRetiredSpells[s]=0;}
 }
 retire&=~keep;
 for(unsigned art=0;art<sizeof magicClips/sizeof *magicClips;art++)if(retire&ART_BIT(art)){
  const MagicClip*c=&magicClips[art];
  for(unsigned j=0;j<c->count*c->dirs;j++){
   const u8*src=magicPixels+campaignMagicOffsets[c->first+j];
   for(unsigned k=0;k<CAMPAIGN_CACHE_ENTRIES;k++)if(campaignImages[k].source==src){campaignImages[k].source=0;campaignSpellEvictions++;}
  }
 }
 campaignWarmSpellStep();
}
#undef ART_BIT
