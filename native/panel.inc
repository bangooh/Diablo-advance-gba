#include "life_flask.h"
#include "mana_flask.h"
static int manaCached[2];
/* Original empty-flask art, fill height = HP / maxHP * 80 (control.cpp).
 * Lower rows redraw only when that framebuffer page's fill level changes. */
static int lifeCached[2];
static int classCached[2];
static const char*const classNames[3]={"WARRIOR","ROGUE","SORCERER"};
static const char classLetters[]="WARIOGUESC";
static const u8 classGlyphs[10][5]={{5,5,5,7,5},{2,5,7,5,5},{6,5,6,5,5},{7,2,2,2,7},{2,5,5,5,2},{3,4,5,5,3},{5,5,5,5,7},{7,4,6,4,7},{3,4,2,1,6},{3,4,4,4,3}};
static void classLabel(int page){
 if(classCached[page]==playerClass)return;
 for(int y=144;y<151;y++)for(int x=96;x<144;x+=2)fb[y*120+x/2]=0;
 const char*name=classNames[playerClass];int length=0;while(name[length])length++;
 int left=120-(length*4-1)/2;
 for(int n=0;n<length;n++){
  int glyph=0;while(classLetters[glyph]!=name[n])glyph++;
  for(int y=0;y<5;y++)for(int x=0;x<3;x++)if(classGlyphs[glyph][y]&(4>>x)){
   int xx=left+4*n+x;volatile u16*p=fb+(145+y)*120+xx/2;int shift=(xx&1)*8;
   *p=(*p&~(255u<<shift))|(7u<<shift);
  }
 }
 classCached[page]=playerClass;
}
#ifndef HOST_TEST
static ROM_CODE void initPanel(void){
 lifeCached[0]=lifeCached[1]=-1;manaCached[0]=manaCached[1]=-1;
 classCached[0]=classCached[1]=-1;
#if !(HW_FLOOR && CAMPAIGN_NATIVE)
 for(int i=0;i<88;i++)((volatile u16*)0x5000000)[168+i]=panelPalette[i];
#endif
 /* Native gameplay publishes the complete palette on its first flip.
    Page preparation can run while the loading artwork is still visible. */
#if HW_FLOOR && CAMPAIGN_NATIVE
 for(int page=0;page<1;page++){
#else
 for(int page=0;page<2;page++){
#endif
#if HW_FLOOR
  volatile u16 *dst=hwPages[page]+112*120;
#else
  volatile u16 *dst=(volatile u16*)(0x6000000+(page?0xA000:0))+112*120;
#endif
  for(int i=0;i<48*120;i++)dst[i]=panelPixels[6*120+i];
 }
}
#endif
/* Cached HUD redraw stays in ROM to reserve stack space for transitions. */
#include "panel_spans.h"
static ROM_CODE void hud(int page){
 int filled=divi(playerHealth*80,PLAYER_MAX_HP);if(filled<0)filled=0;if(filled>80)filled=80;
 int cutoff=85-filled;
 int capacity=PLAYER_MAX_MANA;
 int manaFill=capacity>0?divi(magicMana*80,capacity):0;
 if(manaFill<0)manaFill=0;if(manaFill>80)manaFill=80;int manaCut=85-manaFill;
 if(lifeCached[page]!=filled||manaCached[page]!=manaFill||classCached[page]!=playerClass)HW_PANEL_DIRTY(page);
 /* The original dome is only native x=109..167, y=3..15.
  * Never draw a full red dome first: transparent empty-CEL pixels must
  * expose the scene, not leave red pixels behind at zero HP. */
 for(unsigned span=0;span<sizeof panelDomeSpans/sizeof panelDomeSpans[0];span++){
  int y=panelDomeSpans[span][0];
  for(int x=panelDomeSpans[span][1];x<panelDomeSpans[span][2];x++){
  int word=y*120+(x>>1),shift=(x&1)*8;
  if(!((panelTopMask[word]>>shift)&255))continue;
  int col=(panelPixels[word]>>shift)&255;
  if(x>=36&&x<69){
   int sx=((2*x+1)*640)/480,sy=lifeNativeY[y],at=y*33+x-36;
   if(sy<3||sy>=16||sx<109||sx>=168)continue;
   if(sy<cutoff){if(!lifeMask[at])continue;col=lifeEmpty[at];}
  }
  if(x>=174&&x<207){int sx=((2*x+1)*640)/480,sy=manaNativeY[y],at=y*33+x-174;if(sy>=3&&sy<16&&sx>=477&&sx<536&&sy<manaCut){if(!manaMask[at])continue;col=manaEmpty[at];}}
  volatile u16*p=fb+(106+y)*120+(x>>1);*p=(*p&~(255u<<shift))|(col<<shift);
 }
 }
 for(int y=6;y<33;y++){
  if(lifeCached[page]==filled)continue;
  for(int x=0;x<33;x++){
   int xx=x+36,word=y*120+(xx>>1),shift=(xx&1)*8;
   int at=y*33+x,col=(panelPixels[word]>>shift)&255;
   if(lifeMask[at]&&lifeNativeY[y]<cutoff)col=lifeEmpty[at];
   volatile u16*p=fb+(106+y)*120+(xx>>1);
   *p=(*p&~(255u<<shift))|(col<<shift);
  }
 }
 for(int y=6;y<33;y++)if(manaCached[page]!=manaFill)for(int x=0;x<33;x++){int xx=x+174,word=y*120+(xx>>1),shift=(xx&1)*8,at=y*33+x,col=(panelPixels[word]>>shift)&255;if(manaMask[at]&&manaNativeY[y]<manaCut)col=manaEmpty[at];volatile u16*p=fb+(106+y)*120+(xx>>1);*p=(*p&~(255u<<shift))|(col<<shift);}
 manaCached[page]=manaFill;
 lifeCached[page]=filled;
 classLabel(page);
}

