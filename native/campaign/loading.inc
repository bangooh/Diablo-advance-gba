/* Port artwork and progress geometry; displayed VRAM survives generation's
 * reuse of both software pages and monster preparation scratch. */
static volatile unsigned campaignLoadingPhase,campaignLoadingStarts,campaignLoadingArea;
static ROM_CODE void campaignLoadingStep(unsigned percent,const char*label){
#if HW_FLOOR && CAMPAIGN_NATIVE && !defined(HOST_TEST)
 (void)label;waitFlip();fb=hwPages[0];
 unsigned area=campaignLoadingArea;const unsigned*r=nativeLoading[area];
 campaignFastDecode((u8*)fb,38400,townBank+r[0],r[1]);
 unsigned color=area==1?138:area==2?254:43,y=(area==1||area==2)?12:140;
 uiFill(20,y,percent*2,7,color);
 HW_PANEL_DIRTY(0);
 while(REG(0x4000006)>=160){}while(REG(0x4000006)<160){}
 for(unsigned i=0;i<256;i++)REG(0x5000000+i*2)=nativeLoadingPalettes[area][i];
 hwFlip(0,0);
 campaignLoadingPhase=percent;
#else
 (void)percent;(void)label;
#endif
}
static ROM_CODE void campaignLoadingSelectArt(void){
 campaignLoadingArea=inTown?(quickPage==SYSTEM_TITLE||quickPage==SYSTEM_CONFIRM?5:0):
  campaignArtFloor()>=12?4:campaignArtFloor()>=8?3:campaignArtFloor()>=4?2:campaignArtFloor()>=1?1:0;
}
static ROM_CODE void campaignLoadingBegin(void){
 uiInvalidateMenu();campaignLoadingSelectArt();
 campaignLoadingPhase=0;campaignLoadingStarts++;campaignLoadingStep(10,"Preparing level");
}
#if HW_FLOOR && CAMPAIGN_NATIVE
static ROM_CODE void campaignPrepareMonsterColors(void){
 invalidateFloorColors();
 if(inTown)return;
 u8 counts[sizeof campaignMonsterLut/sizeof *campaignMonsterLut]={0};
 for(unsigned i=0;i<MONSTER_COUNT;i++){
  unsigned k=enemies[i].type;
  if(k>=6&&k<sizeof counts/sizeof *counts&&enemies[i].health>0)counts[k]++;
 }
 for(unsigned slot=0;slot<2;slot++){
  unsigned best=0;
  for(unsigned k=6;k<sizeof counts/sizeof *counts;k++)if(counts[k]>counts[best])best=k;
  if(!best)break;
  counts[best]=0;
  const u8 *src=campaignMonsterLut[best];
  u8 *dst=(u8*)connectQueue+slot*3840;
  for(unsigned s=0;s<15;s++)for(unsigned c=0;c<256;c++)*dst++=shades[s][src[c]];
  floorPaletteKeys[slot]=src;
 }
}
#endif
static ROM_CODE void campaignLoadingEnd(void){
#if HW_FLOOR && CAMPAIGN_NATIVE
 campaignPrepareFloorSpells();
 campaignPrepareMonsterColors();
#endif
 campaignLoadingStep(100,"Ready");
 initPanel();
}
