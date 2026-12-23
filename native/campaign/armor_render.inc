#include "armor_frames.h"
/* WLS, WMS, WHS, RMB, RHB, SMT, SHT. Light ranged and casting poses
 * stay in their original banks. All anchors are relative to the feet. */
static ROM_CODE void drawArmorPose(Point p,unsigned cls,unsigned action,unsigned pose,int white){
 unsigned clip=(cls*2+armorTier)*6+action;
 const ArmorFrame*f=&armorFrames[armorFirst[clip]+pose];
 const u8*src=armorPixels+f->offset;
 unsigned size=f->w*f->h;
 const u16*bounds;
 if(f->bytes){
  src=campaignImage(src,f->bytes,size,0,255,f->w);
  bounds=(const u16*)(src+((size+1)&~1u));
 }else{
  bounds=(const u16*)src;spriteRomOffsets=bounds+f->h;
 }
 blitBounded(src,f->w,f->h,p.x-f->ax,p.y-f->ay,f->w,f->h,0,white,bounds);
 spriteRomOffsets=0;
}

/* The inventory background aliases the image arena. Decode only after
 * uiInvalidateMenu, before the first scene, with no outstanding page DMA. */
static ROM_CODE void warmEquippedArmor(void){
 unsigned dir=(4+((heading-yaw+16)&255)/32)&7;
 unsigned idle=playerClass?heroClips[playerClass-1][0].count:PLAYER_FRAMES;
 unsigned walkCount=playerClass?heroClips[playerClass-1][1].count:WALK_FRAMES;
 for(unsigned i=0;i<3;i++){
  unsigned action=i==2;
  unsigned pose=action?dir*walkCount+(travel*walkCount/4096)%walkCount:
                       dir*idle+(logicTicks/4+i)%idle;
  if(!armorTier){
   if(playerClass)rangedImage(&rangedFrames[heroClips[playerClass-1][action].first+pose]);
   continue; /* Light warrior draws directly from ROM. */
  }
  const ArmorFrame*f=&armorFrames[armorFirst[(playerClass*2+armorTier)*6+action]+pose];
  campaignImage(armorPixels+f->offset,f->bytes,f->w*f->h,0,255,f->w);
 }
}
