/* Compact readable ROM font; works in framebuffer rows reserved for the panel. */
static const char magicLetters[]="ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789/-:+. ";
static const u16 magicGlyphs[]={0x7BED,0x6BAE,0x7927,0x6B6E,0x79E7,0x79E4,0x796F,0x5BED,0x7497,0x126F,0x5BAD,0x4927,0x5FED,0x5F6D,0x7B6F,0x7BE4,0x7B7F,0x7BAC,0x79CF,0x7492,0x5B6F,0x5B6A,0x5BFD,0x5AAD,0x5A92,0x72A7,0x7B6F,0x2597,0x73E7,0x73CF,0x5BC9,0x79CF,0x79EF,0x7249,0x7BEF,0x7BCF,0x1248,0x01C0,0x0410,0x05D0,0x0002,0};
static ROM_CODE void magicText(int x,int y,const char*s,int color){
 HW_PANEL_TOUCH(y+8);
 for(;*s;s++,x+=4){unsigned i=0;while(magicLetters[i]&&magicLetters[i]!=*s)i++;
  if(!magicLetters[i]){
   if(*s<'a'||*s>'z')continue;
   i=*s-'a';
  }
  u16 bits=magicGlyphs[i];
  for(int row=0;row<5;row++)for(int col=0;col<3;col++)if(bits&(1<<(14-row*3-col)))if((unsigned)(x+col)<240&&(unsigned)(y+row)<160)writePixel(x+col,y+row,color);}
}
static ROM_CODE void magicNumber(int x,int y,int n,int color){char s[6];int k=0;if(n<0)n=0;do{s[k++]='0'+n%10;n/=10;}while(n&&k<5);char out[6];for(int i=0;i<k;i++)out[i]=s[k-i-1];out[k]=0;magicText(x,y,out,color);}
static unsigned magicHudValid[2];
static int magicHudState[2][12];
static ROM_CODE void magicHud(void){
#if HW_FLOOR
 int page=fb==hwPages[1];
#else
 int page=(unsigned long)fb==0x0600a000;
#endif
 int id=(unsigned)magicSelected<SHIELD_LOADOUT_SLOT?magicList[magicSelected]:0;
 int power=id?magicEffectiveLevel(id):magicHeroLevel,maxMana=PLAYER_MAX_MANA;
 int seconds=meditationTime&&maxMana>0?((maxMana-magicMana)*MEDITATION_SECONDS+maxMana-1)/maxMana:-1;
 int state[12]={magicSelected,maxMana/64,magicMana/64,power,seconds,
  barrageShotsLeft,(barrageRecovery+16383)/16384,!!blockImpact,(frenzyTime+16383)/16384,
  !!trapNotice,playerClass,quickSpellAssigned()};
 int changed=!magicHudValid[page];
 for(int i=0;i<12;i++){if(magicHudState[page][i]!=state[i])changed=1;magicHudState[page][i]=state[i];}
 magicHudValid[page]=1;
#ifdef HOST_TEST
 changed=1;
#endif
 if(changed){
 HW_PANEL_DIRTY(page);
 for(int y=135;y<144;y++)for(int x=78;x<170;x+=2)fb[y*120+x/2]=0;
 const char *selected=!quickSpellAssigned()?"NO SPELL":magicSelected==MEDITATION_SLOT?"MEDITATION":magicSelected==FRENZY_SLOT?"FRENZY":magicSelected==ROGUE_BARRAGE_SLOT?"ARROW BARRAGE":
   id?spell_defs[id].name:"NO SPELL";
 if(seconds>=0){
  magicText(80,136,"MEDITATION",7);magicNumber(124,136,seconds,7);
 }
 else if(barrageShotsLeft){magicText(80,136,"ARROWS LEFT",7);magicNumber(128,136,barrageShotsLeft,7);}
 else if(barrageRecovery){magicText(80,136,"RECOVERY",7);magicNumber(116,136,(barrageRecovery+16383)/16384,7);}
 else if(blockImpact)magicText(80,136,"BLOCKED",7);
 else if(frenzyTime){magicText(80,136,"FRENZY",7);magicNumber(108,136,(frenzyTime+16383)/16384,7);}
 else magicText(80,136,trapNotice&&playerClass==1?"TRAP DISARMED":selected,7);
 for(int y=153;y<160;y++)for(int x=76;x<177;x+=2)fb[y*120+x/2]=0;
 magicText(79,154,"MP",7);magicNumber(91,154,magicMana/64,7);magicText(107,154,"/",7);magicNumber(111,154,maxMana/64,7);
 if(quickSpellAssigned()){magicText(131,154,"LV",7);magicNumber(143,154,power,7);}
 }
 if(magicMessage){
  static const char*const messages[]={"","NOT ENOUGH MANA/LIFE","CANNOT CAST HERE","NO ALLY TARGET","NO VALID TARGET/SPACE","NOT ENOUGH HP","WARRIOR ONLY","ROGUE ONLY","SORCERER ONLY","MANA IS FULL","SPELL NOT LEARNED","SPELL DISABLED"};
  if((unsigned)magicMessage>=sizeof messages/sizeof *messages)return;
  for(int y=0;y<9;y++)for(int x=8;x<232;x++)writePixel(x,y,0);magicText(13,2,messages[magicMessage],7);
 }
}
