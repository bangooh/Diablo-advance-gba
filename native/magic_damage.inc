/* Original GBA damage_roll switch; context renamed for this engine. */
static ROM_CODE unsigned magicDamage(unsigned s,unsigned level){
 unsigned pl=magicHeroLevel;
 switch(s){
 case SPELL_FIREBOLT:return randomN(10)+(magicStat>>3)+level+1;
 case SPELL_HOLY:return randomN(10)+pl+9;
 case SPELL_FIREBALL:case SPELL_ELEMENTAL:return magicScale(2*(pl+randomN(10)+randomN(10))+4,level)/(s==SPELL_ELEMENTAL?2:1);
 case SPELL_BLOOD_STAR:return (magicStat/2)+3*level-(magicStat/8);
 case SPELL_BONE_SPIRIT:return 0;
 case SPELL_LIGHTNING:case SPELL_CHAIN:return randomN(pl)+randomN(pl)+2;
 case SPELL_CHARGED:return randomN(magicStat>>2)+1;
 case SPELL_NOVA:return magicScale((randomN(6)+randomN(6)+randomN(6)+randomN(6)+randomN(6)+pl+5)/2,level);
 case SPELL_GUARDIAN:return magicScale(randomN(10)+(pl>>1)+1,level);
 case SPELL_FIREWALL:return randomN(10)+randomN(10)+pl+2;
 case SPELL_INFERNO:return (3*(randomN(pl)+randomN(2)+2))/2;
 case SPELL_WAVE:return randomN(10)+pl+1;
 case SPELL_APOCALYPSE:{unsigned v=0;for(unsigned i=0;i<pl;i++)v+=randomN(6)+1;return v;}
 case SPELL_FLASH:{unsigned v=0;for(unsigned i=0;i<=pl;i++)v+=randomN(20)+1;return magicScale(v,level)*3/2;}
 default:return 0;
 }
}
