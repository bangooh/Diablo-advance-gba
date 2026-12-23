/* Source projectile types: physical bows, Succubus Blood Star,
 * Counselor Fireball/Flash, Diablo Apocalypse, Storm lightning and Inferno. */
static ROM_CODE int campaignNativeStrike(int i,int special){
 Enemy*m=&enemies[i];if(m->type<6)return 0;
 const MonsterType*t=&monsterTypes[m->type];unsigned ai=t->ai;
 int stream=special&&(ai==CAMPAIGN_AI_STORM||ai==CAMPAIGN_AI_MEGA);
 int spit=special&&campaignSpitter(ai);
 if(!spit&&!stream&&!campaignArcher(ai)&&!campaignCaster(ai)&&!(special&&ai==CAMPAIGN_AI_DIABLO))return 0;
 int tx=px,tz=pz;magicEnemyDestination(i,&tx,&tz);
 if(playerHealth<=0||!clearShot(m->x,m->z,tx,tz))return 1;
 if(stream){
  MagicBolt*b=spawnMagicBolt(ai==CAMPAIGN_AI_MEGA?SPELL_INFERNO:SPELL_LIGHTNING,0,0,m->x,m->z,tx,tz,40);
  if(b){b->owner=HOSTILE_STREAM;b->target=m->type;}
  return 1;
 }
 unsigned power=t->damageMin+randomN(t->damageMax-t->damageMin+1);
 if(campaignDifficulty==1)power=2*(power+2);else if(campaignDifficulty==2)power=4*power+6;
 if(spit){
  int acid=campaignAcid(ai);
  unsigned intel=campaignMonsterIntelligence[m->type];
  /* Both fly at speed 16. Store the tier, not a pointer to the shooter. */
  MagicBolt*b=spawnMagicBolt(acid?SPELL_BLOOD_STAR:SPELL_FIREBOLT,acid?intel:8,power,
                            m->x,m->z,tx,tz,acid?5*(intel+4)+1:257);
  if(b)b->owner=acid?HOSTILE_ACID:HOSTILE_MAGMA;
  return 1;
 }
 if(campaignArcher(ai)){
  for(unsigned n=0;n<PROJECTILE_COUNT;n++)if(!projectiles[n].active){
   int dx=tx-m->x,dz=tz-m->z;unsigned length=root(dx*dx+dz*dz);if(!length)return 1;
   Projectile*p=&projectiles[n];*p=(Projectile){0};p->x=m->x*256;p->z=m->z*256;p->startX=m->x;p->startZ=m->z;
   p->vx=divi(dx*57926,length);p->vz=divi(dz*57926,length);p->damage=power;p->lastEnemy=-1;p->firstDt=-1;p->active=2;p->kind=BOLT_ARROW;p->heading=angle256(dx,dz);p->height=ROGUE_ARROW_HEIGHT;break;
  }
 }else if(ai==CAMPAIGN_AI_DIABLO){
  int n=magicEffect(SPELL_APOCALYPSE,0,40,tx,tz,12);
  if(n>=0)magicEffects[n].action=128;
 }else if(ai==CAMPAIGN_AI_COUNSLR&&distanceSq(m->x,m->z,tx,tz)<512*512){
  int n=magicEffect(SPELL_FLASH,0,2*t->level,m->x,m->z,19);
  if(n>=0){magicEffects[n].action=128;magicEffects[n].hp=63;}
 }else{
  MagicBolt*b=spawnMagicBolt(ai==CAMPAIGN_AI_SUCC?SPELL_BLOOD_STAR:SPELL_FIREBALL,1,power,m->x,m->z,tx,tz,80);
  if(b)b->owner=1;
 }
 return 1;
}

/* The Familiar opens its melee swing with a separate 1..10 lightning
 * missile. The standard hostile bolt path handles walls and resistance. */
static ROM_CODE void campaignFamiliarLightning(int i,int tx,int tz){
 Enemy*m=&enemies[i];
 MagicBolt*b=spawnMagicBolt(SPELL_LIGHTNING,1,1+randomN(10),m->x,m->z,tx,tz,40);
 if(b)b->owner=1;
}

/* Hostile lightning and Inferno create one independent damaging effect per
 * tile after wall collision. Controllers never hit directly. Snapshot the
 * shooter kind in the otherwise unused target field, as a caster can die
 * during flight. Each cell keeps its Q6 carry in hp, matching hostile Flash. */
static ROM_CODE int campaignHostileSegment(MagicBolt*b,int x,int z){
 int cell=(z>>8)*80+(x>>8);
 if(cell==b->lastCell)return 0;
 b->lastCell=cell;
 unsigned kind=(u8)b->target;
 if(kind>=sizeof monsterTypes/sizeof *monsterTypes)return 1;
 const MonsterType*t=&monsterTypes[kind];
 int flame=b->spell==SPELL_INFERNO;
 unsigned power=t->damageMin+randomN(t->damageMax-t->damageMin+1);
 if(campaignDifficulty==1)power=2*(power+2);
 else if(campaignDifficulty==2)power=4*power+6;
 /* magicTick decrements before applying, so reserve one sentinel tick. */
 int n=magicEffect(b->spell,0,flame?power:power*2,(x&~255)+128,(z&~255)+128,flame?21+5*b->level:11);
 if(n>=0){magicEffects[n].action=128;magicEffects[n].hp=63;}
 return flame&&++b->level>=3;
}
