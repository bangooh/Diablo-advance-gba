#include "magic_assets.h"
#if HW_FLOOR && CAMPAIGN_NATIVE
#if COMBAT_ROWS
#include "build/hot_magic_codec.h"
#else
#include "campaign/magic_codec.h"
#endif
#if SPRITE_DEPTH_GRID
#include "build/magic-direct.h"
/* Stable ordering keeps later co-located flames on top. Nothing blended
 * may sample the lower flame in between. Never change the effect slots. */
static ROM_CODE int hiddenFlame(const MagicEffect *e,unsigned pose){
 unsigned mask=coveredByFlame[pose];
 for(const MagicEffect *p=e+1;p<magicEffects+MAGIC_EFFECTS;p++){
  if(!p->spell)continue;
  if(p->spell!=SPELL_INFERNO||p->action==ACID_POOL)break;
  if(p->x==e->x&&p->z==e->z&&(mask&(1u<<(p->age%20))))return 1;
 }
 return 0;
}
#endif
static ROM_CODE const u8*campaignMagicImage(const MagicFrame*f){
 unsigned i=f-magicFrames;const u8*src=magicPixels+campaignMagicOffsets[i];return campaignMagicSizes[i]?campaignDecodeImage(src,campaignMagicSizes[i],f->w*f->h):src;
}
#endif
#include "additive_palette.h"
static void magicSpriteLimits(int width,int step){
 int dest=0,sample=0;
 for(int source=0;source<=width;source++){
  while(sample<(source<<16)){sample+=step;dest++;}
  spriteLimits[source]=dest;
 }
}
/* Selected native frames use lossless direct ROM rows. Other frames retain
 * the shared decoded cache. Both paths use identical bounds and shading. */
extern void flamePairs(volatile u16*,const u8*,int,int,int);
static __attribute__((noinline)) void blitMagic(const MagicFrame*f,int left,int top,int w,int h,int shade){
 if(w<1||h<1||left>=240||left+w<=0||top>=VIEW_HEIGHT||top+h<=0)return;
 int ys=top<0?-top:0,ye=top+h>VIEW_HEIGHT?VIEW_HEIGHT-top:h;
 int dx=divi(f->w*65536,w),dy=divi(f->h*65536,h),sy=ys*dy;
 magicSpriteLimits(f->w,dx);
 const u8*lut=shades[shade];
#if SPRITE_DEPTH_GRID
 unsigned frameId=f-magicFrames;
 unsigned bypass=shade?0:directMagicStart[frameId];
 unsigned coarse=bypass&&(unsigned)(frameId-magicClips[ART_INFERNO].first)<20;
 unsigned zMask=spellDepthMask(left<0?0:left,top+ys,left+w>240?240:left+w,top+ye,actorDepth);
#endif
#if HW_FLOOR && CAMPAIGN_NATIVE
 const u8*decoded=campaignMagicImage(f);
 const u16*rowOffsets=campaignMagicSizes[f-magicFrames]?0:(const u16*)decoded;
#endif
 for(int y=ys;y<ye;y++,sy+=dy){
#if HW_FLOOR && CAMPAIGN_NATIVE
  unsigned bounds=campaignMagicBounds[f->row+(sy>>16)];int lo=bounds&255,hi=bounds>>8;
#else
  const MagicRow*r=&magicRows[f->row+(sy>>16)];int lo=r->bounds&255,hi=r->bounds>>8;
#endif
  if(lo>=hi)continue;int begin=spriteLimits[lo],end=spriteLimits[hi];
  if(begin<-left)begin=-left;if(end>w)end=w;if(end>240-left)end=240-left;if(begin>=end)continue;
  const u8*row=
#if HW_FLOOR && CAMPAIGN_NATIVE
 decoded+(rowOffsets?rowOffsets[sy>>16]:(sy>>16)*f->w+lo);
#else
 magicPixels+r->offset;
#endif
 int sx=begin*dx,x=left+begin,stop=left+end;
#if SPRITE_SPAN_ASM
  {
#if SPRITE_DEPTH_GRID
   /* Map the half-open screen span [x,stop) to a mask of touched tiles. */
   unsigned cells=(1u<<(((stop-1)>>4)+1))-(1u<<(x>>4));
   const u16*depth=(cells&zMask)?DEPTH_ROW(top+y)+x:0;
   /* Even row pairs share a depth-grid band. Never widen the X span
    * across a cell boundary or touch a partially occluded pair. */
   if(coarse&&!depth&&!((top+y)&1)&&y+1<ye){
    int start=(x+1)&~1,pairs=(stop-start)/2;
    if(pairs>0)flamePairs(fb+(top+y)*120+start/2,row,(start-left)*dx-lo*65536,dx*2,pairs);
    ++y;sy+=dy;
    continue;
   }
   /* A null map skips shading. Sentinel 1 additionally promises a row
    * with no colour-key samples, proved against the raw bank at build. */
   const u8*map=depth||!bypass?lut:(const u8*)(unsigned)solidMagicRows[bypass+(sy>>16)];
#else
   const u16*depth=actorDepth&&terrainVisible?DEPTH_ROW(top+y)+x:0;
   const u8*map=lut;
#endif
   spriteSpanAsm((volatile u8*)fb+(top+y)*240+x,depth,row,map,sx-lo*65536,dx,stop-x,depth?actorRowDepth(top+y):0);
   continue;}
#endif
  if(actorDepth&&terrainVisible){int dep=actorRowDepth(top+y);const u16*wall=DEPTH_ROW(top+y);
   for(;x<stop;x++,sx+=dx){int col=row[(sx>>16)-lo];if(col!=255&&dep<wall[x])writePixel(x,top+y,lut[col]);}continue;}
  volatile u16*out=fb+(top+y)*120+(x>>1);
  if(x&1){int col=row[(sx>>16)-lo];sx+=dx;if(col!=255)*out=(*out&255)|(lut[col]<<8);out++;x++;}
  for(;x+1<stop;x+=2){int a=row[(sx>>16)-lo];sx+=dx;int b=row[(sx>>16)-lo];sx+=dx;
   if(a!=255){if(b!=255)*out=lut[a]|(lut[b]<<8);else *out=(*out&65280)|lut[a];}else if(b!=255)*out=(*out&255)|(lut[b]<<8);out++;}
  if(x<stop){int col=row[(sx>>16)-lo];if(col!=255)*out=(*out&65280)|lut[col];}
 }
}
/* Blue spell overlays contribute light to the existing world pixel. */
/* Gameplay shade indices are initialized once at startup. Cache four
 * effective additive maps; zero means no light contribution, including 255. */
static u8 magicBlendMaps[4][256],magicBlendKeys[4],magicBlendNext;
static ROM_CODE const u8*magicBlendLut(int shade){
 for(unsigned i=0;i<4;i++)if(magicBlendKeys[i]==shade+1)return magicBlendMaps[i];
 unsigned slot=magicBlendNext++&3;u8*out=magicBlendMaps[slot];const u8*src=shades[shade];
 for(unsigned i=0;i<255;i++){unsigned c=src[i];out[i]=c<sizeof additiveColors/sizeof *additiveColors?c:0;}
 out[255]=0;magicBlendKeys[slot]=shade+1;return out;
}
static inline __attribute__((always_inline)) unsigned magicBlendPixel(unsigned source,const u8*lut,unsigned background){
 unsigned color=lut[source];
 return color?additiveColors[color][background]:background;
}
static ROM_CODE void blitAdditiveMagic(const MagicFrame*f,int left,int top,int w,int h,int shade){
 if(w<1||h<1||left>=240||left+w<=0||top>=VIEW_HEIGHT||top+h<=0)return;
 int start=left<0?-left:0,end=left+w>240?240-left:w;
 int ys=top<0?-top:0,ye=top+h>VIEW_HEIGHT?VIEW_HEIGHT-top:h;
 int dx=divi(f->w*65536,w),dy=divi(f->h*65536,h),sy=ys*dy;
 magicSpriteLimits(f->w,dx);
 const u8*lut=magicBlendLut(shade);
#if HW_FLOOR && CAMPAIGN_NATIVE
 const u8*decoded=campaignMagicImage(f);
 const u16*rowOffsets=campaignMagicSizes[f-magicFrames]?0:(const u16*)decoded;
#endif
 for(int y=ys;y<ye;y++,sy+=dy){
#if HW_FLOOR && CAMPAIGN_NATIVE
  unsigned bounds=campaignMagicBounds[f->row+(sy>>16)];int lo=bounds&255,hi=bounds>>8;
#else
  const MagicRow*r=&magicRows[f->row+(sy>>16)];int lo=r->bounds&255,hi=r->bounds>>8;
#endif
  if(lo>=hi)continue;
  int begin=spriteLimits[lo],stop=spriteLimits[hi];
  if(begin<start)begin=start;
  if(stop>end)stop=end;
  if(begin>=stop)continue;
  const u8*row=
#if HW_FLOOR && CAMPAIGN_NATIVE
 decoded+(rowOffsets?rowOffsets[sy>>16]:(sy>>16)*f->w+lo);
#else
 magicPixels+r->offset;
#endif
 
  const u16*wall=actorDepth&&terrainVisible?DEPTH_ROW(top+y):0;
  int depth=wall?actorRowDepth(top+y):0,sx=begin*dx;
  int i=begin,x=left+begin;volatile u16*out=fb+(top+y)*120+(x>>1);
  if(x&1){
   if(!wall||depth<wall[x]){unsigned pair=*out;unsigned color=magicBlendPixel(row[(sx>>16)-lo],lut,pair>>8);*out=(pair&255)|(color<<8);}
   i++;x++;sx+=dx;out++;
  }
  for(;i+1<stop;i+=2,x+=2,sx+=2*dx,out++){
   unsigned sa=lut[row[(sx>>16)-lo]],sb=lut[row[((sx+dx)>>16)-lo]];
   if(wall){if(depth>=wall[x])sa=0;if(depth>=wall[x+1])sb=0;}
   /* No framebuffer access when neither sampled pixel can contribute. */
   if(!sa&&!sb)continue;
   unsigned pair=*out,a=pair&255,b=pair>>8;
   if(sa)a=additiveColors[sa][a];if(sb)b=additiveColors[sb][b];
   *out=a|(b<<8);
  }
  if(i<stop&&(!wall||depth<wall[x])){unsigned pair=*out;unsigned color=magicBlendPixel(row[(sx>>16)-lo],lut,pair&255);*out=(pair&65280)|color;}

 }
}
static ROM_CODE void magicArtAt(int art,int pose,int dir,Point p,int shade){
 const MagicClip*c=&magicClips[art];if(pose<0)pose=0;if(pose>=c->count)pose=c->count-1;
 dir=dir%c->dirs;const MagicFrame*f=&magicFrames[c->first+dir*c->count+pose];
 int scale=spriteScale(p.d);
 int left=p.x-((f->ax*scale)>>8),top=p.y-((f->ay*scale)>>8),w=(f->w*scale)>>8,h=(f->h*scale)>>8;
 /* Keep the lower half of the shield orb at the top edge.
  * Its source anchor sits far outside the trimmed sprite. */
 if(art==ART_MANASHLD)top=((h+1)>>1)-h;
 switch(art){
 case ART_BLUEXFR:case ART_BLUEXBK:case ART_MANASHLD:case ART_LGHNING:case ART_MINILTNG:
  blitAdditiveMagic(f,left,top,w,h,shade);break;
 default:blitMagic(f,left,top,w,h,shade);break;
 }
}
static FULL_WIDTH_ROM_CODE void magicArt(int art,int pose,int dir,int x,int height,int z,int shade){
 magicArtAt(art,pose,dir,project(x,height,z),shade);
}
static int magicCastFrames(void){static const u8 f[3]={20,16,12};return f[magicCastClass];}
static ROM_CODE void drawMagicCaster(int shadowOnly){
 Point p=project(px,0,pz);if(shadowOnly){contactShadow(p,9);return;}
 static const u8 arts[3][3]={{ART_WLSFM,ART_WLSLM,ART_WLSQM},{ART_RLBFM,ART_RLBLM,ART_RLBQM},{ART_SLTFM,ART_SLTLM,ART_SLTQM}};
 int elem=spell_defs[magicCastId].element,kind=elem==2?0:elem==3?1:2;
 int art=arts[magicCastClass][kind],dir=(4+((heading-yaw+16)&255)/32)&7;
 const MagicClip*c=&magicClips[art];int frame=divi(attackTime*20,16384);if(frame>=c->count)frame=c->count-1;
#if HW_FLOOR && CAMPAIGN_NATIVE
 if(armorTier){drawArmorPose(p,magicCastClass,3+kind,dir*c->count+frame,0);return;}
#endif
 const MagicFrame*f=&magicFrames[c->first+dir*c->count+frame];
 blitMagic(f,p.x-f->ax,p.y-f->ay,f->w,f->h,0);
}
static int magicInterpolate(int from,int to,int phase){
 return (from+(int)(((long long)(to-from)*phase)>>14))>>8;
}
static int novaRadius(const MagicNova*w){
 int radius=(w->age-1)*MAGIC_NOVA_STEP+((magicRemainder*MAGIC_NOVA_STEP)>>14);
 return radius<64?64:radius;
}
static void novaPosition(const MagicNova*w,int direction,int radius,int*x,int*z){
 *x=w->x+((sine[direction]*radius)>>8);
 *z=w->z+((sine[(direction+64)&255]*radius)>>8);
}
#define MAGIC_VIEWS (MAGIC_BOLTS+MAGIC_EFFECTS+MAGIC_NOVAS*16+2)
static ROM_CODE int magicView(int view,int*x,int*z){
 if(view<MAGIC_BOLTS){
  MagicBolt*b=&magicBolts[view];if(!b->spell||b->owner==HOSTILE_STREAM)return 0;
  *x=magicInterpolate(b->previousX,b->x,magicRemainder);
  *z=magicInterpolate(b->previousZ,b->z,magicRemainder);
  return b->spell;
 }
 view-=MAGIC_BOLTS;if(view<MAGIC_EFFECTS){MagicEffect*e=&magicEffects[view];if(!e->spell)return 0;*x=e->x;*z=e->z;
  if(e->spell==SPELL_GOLEM&&e->action==1&&e->delay){int remaining=e->delay*16384-(int)magicRemainder;*x-=divi(sine[e->heading]*remaining,8*16384);*z-=divi(sine[(e->heading+64)&255]*remaining,8*16384);}return e->spell;}
 view-=MAGIC_EFFECTS;if(view<MAGIC_NOVAS*16){MagicNova*w=&magicNovas[view/16];if(!w->age)return 0;
  novaPosition(w,(view%16)*16,novaRadius(w),x,z);return SPELL_NOVA;}
 view-=MAGIC_NOVAS*16;if(view==0&&magicShield){*x=px;*z=pz;return SPELL_SHIELD;}
 if(view==1&&magicPortal){*x=magicPortalX;*z=magicPortalZ;return SPELL_TOWN;}return 0;
}
/* Sample actual traversed segments so a turning Charged Bolt leaves a curved trail. */
static void magicBoltTrailPosition(const MagicBolt*b,int back,int*x,int*z){
 int phase=(int)magicRemainder-back*(b->spell==SPELL_CHARGED?16384:6554);
 int fromX=b->previousX,fromZ=b->previousZ,toX=b->x,toZ=b->z;
 if(phase<0){
  int old=phase<-16384?1:0;
  fromX=b->trailX[old];fromZ=b->trailZ[old];
  toX=old?b->trailX[0]:b->previousX;toZ=old?b->trailZ[0]:b->previousZ;
  phase+=16384*(old+1);
 }
 *x=magicInterpolate(fromX,toX,phase);
 *z=magicInterpolate(fromZ,toZ,phase);
}
/* Nova shares the lightning clip but samples one texel per aligned
 * 2x2 block. Keep depth and additive blending per destination pixel. */
static ROM_CODE void drawNovaBlock(int pose,Point p){
 const MagicFrame*f=&magicFrames[magicClips[ART_LGHNING].first+pose];
 int scale=spriteScale(p.d);
 int left=p.x-((f->ax*scale)>>8),top=p.y-((f->ay*scale)>>8);
 int w=(f->w*scale)>>8,h=(f->h*scale)>>8;
 if(w<1||h<1||left>=240||left+w<=0||top>=VIEW_HEIGHT||top+h<=0)return;
 int start=left<0?-left:0,end=left+w>240?240-left:w;
 int ys=top<0?-top:0,ye=top+h>VIEW_HEIGHT?VIEW_HEIGHT-top:h;
 int dx=divi(f->w*65536,w),dy=divi(f->h*65536,h);
 magicSpriteLimits(f->w,dx);
 const u8*lut=magicBlendLut(0);
#if HW_FLOOR && CAMPAIGN_NATIVE
 const u8*decoded=campaignMagicImage(f);
 const u16*rowOffsets=campaignMagicSizes[f-magicFrames]?0:(const u16*)decoded;
#endif
  for(int y=ys+((top+ys)&1);y+1<ye;y+=2){
   int j=(y*dy)>>16;
#if HW_FLOOR && CAMPAIGN_NATIVE
   unsigned bounds=campaignMagicBounds[f->row+j];
#else
   unsigned bounds=magicRows[f->row+j].bounds;
#endif
   int lo=bounds&255,hi=bounds>>8;
   if(lo>=hi)continue;
   int begin=spriteLimits[lo],stop=spriteLimits[hi];
   if(begin<start)begin=start;if(stop>end)stop=end;
   int x=(left+begin+1)&~1,last=left+stop;
   if(x+1>=last)continue;
#if HW_FLOOR && CAMPAIGN_NATIVE
   const u8*row=decoded+(rowOffsets?rowOffsets[j]:j*f->w+lo);
#else
   const u8*row=magicPixels+magicRows[f->row+j].offset;
#endif
   int Y=top+y;
   const u16*w0=actorDepth&&terrainVisible?DEPTH_ROW(Y):0;
   const u16*w1=w0?DEPTH_ROW(Y+1):0;
   int d0=w0?actorRowDepth(Y):0,d1=w1?actorRowDepth(Y+1):0;
   volatile u16*out=fb+Y*120+x/2;
   int sx=(x-left)*dx-lo*65536;
   for(;x+1<last;x+=2,sx+=2*dx,out++){
    unsigned col=lut[row[sx>>16]];if(!col)continue;
    const u8*mix=additiveColors[col];
    unsigned t=out[0],b=out[120];
    unsigned l=t&255,r=t>>8,u=b&255,v=b>>8;
    if(!w0||d0<w0[x])l=mix[l];
    if(!w0||d0<w0[x+1])r=mix[r];
    if(!w1||d1<w1[x])u=mix[u];
    if(!w1||d1<w1[x+1])v=mix[v];
    out[0]=l|(r<<8);out[120]=u|(v<<8);
   }
  }
 }
#if HW_FLOOR && CAMPAIGN_NATIVE
#if COMBAT_ROWS
#include "build/hot_spitter.h"
#else
#include "campaign/spitter_art.h"
#endif
static ROM_CODE void drawSpitFrame(int x,int z,int height,unsigned index){
 const SpitFrame*f=&spitFrames[index];
 Point p=project(x,height,z);
 int scale=spriteScale(p.d),w=(f->w*scale)>>8,h=(f->h*scale)>>8;
 int left=p.x-((f->ax*scale)>>8),top=p.y-((f->ay*scale)>>8);
 if(w<1||h<1||left>=240||left+w<=0||top>=VIEW_HEIGHT||top+h<=0)return;
 const u8*pixels=spitPixels+f->offset;
 if(f->bytes)pixels=campaignDecodeImage(pixels,f->bytes,f->w*f->h);
 blitBounded(pixels,f->w,f->h,left,top,w,h,0,0,0);
}
#endif
static ROM_CODE void drawMagic(int view){
 int x,z,s=magicView(view,&x,&z);if(!s)return;
 int art=ART_LGHNING,pose=magicTicks%8,dir=0,height=0;
 if(view<MAGIC_BOLTS){MagicBolt*b=&magicBolts[view];int dir16=(8+((b->heading-yaw+8)&255)/16)&15,dir8=(4+((b->heading-yaw+16)&255)/32)&7;
#if HW_FLOOR && CAMPAIGN_NATIVE
  if(b->owner==HOSTILE_ACID){drawSpitFrame(x,z,MAGIC_LOW_PROJECTILE_HEIGHT,SPIT_ACIDBF+dir16*8+(b->age&7));return;}
  if(b->owner==HOSTILE_MAGMA){drawSpitFrame(x,z,MAGIC_PROJECTILE_HEIGHT,SPIT_MAGBALL+dir8*16+(b->age&15));return;}
#endif
  switch(s){
  case SPELL_FIREBOLT:case SPELL_FIREBALL:{Projectile p={0};p.x=x*256;p.z=z*256;p.kind=BOLT_FIRE;p.height=MAGIC_PROJECTILE_HEIGHT;p.heading=b->heading;p.age=b->age*16384/20;drawFireFlight(&p,FIRE_FIRST+dir16*14+b->age%14);return;}
  case SPELL_HOLY:art=ART_HOLY;pose=b->age%14;dir=dir16;height=MAGIC_PROJECTILE_HEIGHT;break;
  case SPELL_BLOOD_STAR:art=ART_FLARE;pose=b->age%16;height=MAGIC_LOW_PROJECTILE_HEIGHT;break;
  case SPELL_BONE_SPIRIT:art=ART_SKLBALL;pose=b->age%16;dir=dir8;height=MAGIC_LOW_PROJECTILE_HEIGHT;break;
  case SPELL_ELEMENTAL:art=ART_FIRERUN;pose=b->age%12;dir=dir8;break;
  case SPELL_CHARGED:art=ART_MINILTNG;pose=b->age%8;break;
  case SPELL_WAVE:art=ART_FIREWAL2;pose=b->age%11;break;
  default:art=ART_LGHNING;pose=b->age%8;break;
  }
 }else if(view<MAGIC_BOLTS+MAGIC_EFFECTS){MagicEffect*e=&magicEffects[view-MAGIC_BOLTS];
#if HW_FLOOR && CAMPAIGN_NATIVE
  if(e->action==ACID_POOL){
   unsigned frame=e->age<8?SPIT_ACIDSPLA+e->age:
      e->ticks<=4?SPIT_ACIDPUD2+4-e->ticks:SPIT_ACIDPUD1+(e->age-8)%9;
   drawSpitFrame(x,z,0,frame);return;
  }
#endif
  switch(s){
  case SPELL_FIREBOLT:{const RangedFrame*f=&rangedFrames[IMPACT_FIRST+10-e->ticks];Point p=project(x,MAGIC_PROJECTILE_HEIGHT,z);int scale=spriteScale(p.d);blitBounded(rangedImage(f),f->w,f->h,p.x-((f->ax*scale)>>8),p.y-((f->ay*scale)>>8),(f->w*scale)>>8,(f->h*scale)>>8,0,0,rangedBounds+f->bounds);return;}
  case SPELL_HOLY:art=ART_HOLYEXPL;pose=8-e->ticks;break;
  case SPELL_BLOOD_STAR:art=ART_FLAREEXP;pose=7-e->ticks;height=MAGIC_LOW_PROJECTILE_HEIGHT;break;
  case SPELL_BONE_SPIRIT:art=ART_SKLBALL9;pose=8-e->ticks;height=MAGIC_LOW_PROJECTILE_HEIGHT;break;
  case SPELL_FIREWALL:if(e->ticks<=13){art=ART_FIREWAL1;pose=e->ticks-1;}else if(e->age<13){art=ART_FIREWAL1;pose=e->age;}else{art=ART_FIREWAL2;pose=e->age%11;}break;
  case SPELL_INFERNO:art=ART_INFERNO;pose=e->age%20;
#if SPRITE_DEPTH_GRID
   if(hiddenFlame(e,pose))return;
#endif
   break;
  case SPELL_LIGHTNING:art=ART_LGHNING;pose=e->age%8;break;
  case SPELL_GUARDIAN:if(e->age<GUARDIAN_SUMMON_TICKS){art=ART_GUARD1;pose=e->age;}else if(e->ticks<=GUARDIAN_FADE_TICKS){art=ART_GUARD1;pose=e->ticks-1;}else if(e->delay){art=ART_GUARD3;pose=3-e->delay;}else{art=ART_GUARD2;pose=(magicTicks/3)%14;}break;
  case SPELL_GOLEM:art=e->action==2?ART_GOLEMA:ART_GOLEMW;pose=e->action==2?12-e->delay:e->action==1?(8-e->delay)*2:0;dir=(4+((e->heading-yaw+16)&255)/32)&7;break;
  case SPELL_FLASH:art=ART_BLUEXFR;pose=e->age*2/3;magicArt(ART_BLUEXBK,pose,0,x,0,z,0);break;
  case SPELL_APOCALYPSE:art=ART_NEWEXP;pose=15-e->ticks;break;
  case SPELL_FIREBALL:art=ART_BIGEXP;pose=15-e->ticks;break;
  case SPELL_RESURRECT:art=ART_RESSUR1;pose=16-e->ticks;break;
  default:return;
  }
 }else if(s==SPELL_SHIELD){art=ART_MANASHLD;pose=0;height=360;}
 else if(s==SPELL_TOWN){art=ART_PORTAL2;pose=magicTicks%16;}
 if(s==SPELL_NOVA){
  /* Two rays per pose, with different phases on adjacent and opposite rays.
   * Rotate the pattern per active wave without consuming gameplay RNG. */
  static const u8 phase[16]={0,5,2,7,3,6,1,4,2,6,0,4,7,1,5,3};
  unsigned ray=view-MAGIC_BOLTS-MAGIC_EFFECTS;
  drawNovaBlock((pose+phase[(ray+3*(ray>>4))&15])&7,project(x,0,z));
  return;
 }
 magicArt(art,pose,dir,x,height,z,0);
}
