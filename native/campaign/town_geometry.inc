/* Drelvak's public Tristram is a visual reference; this is our own low-poly
 * adaptation of source MIN/SOL footprints. No reference-mod code is used. */
static ROM_CODE const u8*townLitMaterial(unsigned id,unsigned shade){
#if HW_FLOOR && CAMPAIGN_NATIVE
 /* Outdoor ambient is stable: all three materials stay resident together. */
 shade=id==0?2:id==1?1:0;
 unsigned key=0x20000000u+(id<<4)+shade,slot;
 for(slot=0;slot<3;slot++)if(campaignFaceKeys[slot]==key)break;
 if(slot==3){
  slot=campaignFaceCursor++%3;u8*out=(u8*)connectQueue+slot*2560;const unsigned*f=townMaterials[id];
  campaignInflateTo(townBank+f[0],f[1]|32768,out,1280);
  for(int i=1279;i>=0;i--){unsigned p=out[i];out[2*i]=townShades[shade][townWallPalette[p&15]];out[2*i+1]=townShades[shade][townWallPalette[p>>4]];}
  campaignFaceKeys[slot]=key;
 }
 return (u8*)connectQueue+slot*2560;
#else
 return 0;
#endif
}
#if HW_FLOOR && CAMPAIGN_NATIVE
#include "lower_facades.inc"
#endif
static ROM_CODE void drawTownGeometry(void){
#if HW_FLOOR && CAMPAIGN_NATIVE
 wallShadeSet=0;wallTextureWrap=0;
 PROFILE_BEGIN(FACADES);drawLowerFacades();drawChurchyard();PROFILE_END(FACADES);
 /* The central well is drawn from its original CEL/MIN composite below. */
#endif
}
/* Hot exact nearest-neighbour row sampler; source rows remain in ROM. */
static __attribute__((noinline)) int townNativeRow(int sy,int left,int a,int b,unsigned step,const u8*src,int first,const u8*lut,int depth){
 int hit=0;u16*d=sceneDepth+sy*240;unsigned u=(a-left)*step-first*65536;
 for(int sx=a;sx<b;sx++,u+=step){if(depth>=d[sx])continue;unsigned color=src[u>>16];if(color==255)continue;
  writePixel(sx,sy,lut[color]);d[sx]=depth;hit=1;
 }
 return hit;
}
/* Per-row setup is hot too: keep it in IWRAM with the pixel sampler. */
static __attribute__((noinline)) void townNativeSpriteRows(const unsigned*f,int left,int top,int w,int h,const u8*lut){
  int start=top<0?0:top,end=top+h>VIEW_HEIGHT?VIEW_HEIGHT:top+h;
  int clipA=left<0?0:left,clipB=left+w>240?240:left+w;
  unsigned step=divi(f[2]*65536,w);
  unsigned boundReciprocal=(unsigned)(0x100000000ULL/step);
  /* Exact quotient/remainder stepping, including downscaled skipped rows. */
  unsigned row=divi((start-top)*f[3],h),remainder=(start-top)*f[3]-row*h;
  unsigned rowStep=divi(f[3],h),rowRemainder=f[3]-rowStep*h;
  int previousFirst=-1,previousEnd=-1,a=0,b=0;
  for(int sy=start;sy<end;sy++,row+=rowStep,remainder+=rowRemainder){
   if(remainder>=(unsigned)h){remainder-=h;row++;}
#if TERRAIN_HALF_ON
   if(sy<HALF_BAND&&(sy&1))continue;
#endif
   const u32*record=(const u32*)(townBank+f[0]+row*8);
   unsigned bounds=record[1];int first=bounds&65535,end=bounds>>16;if(first==end)continue;
   if(first!=previousFirst||end!=previousEnd){
    unsigned na=(first<<16)+step-1,nb=(end<<16)+step-1;
    unsigned qa=(unsigned)(((unsigned long long)na*boundReciprocal)>>32),qb=(unsigned)(((unsigned long long)nb*boundReciprocal)>>32);
    qa+=na-qa*step>=step;qb+=nb-qb*step>=step;
    a=left+qa;b=left+qb;
    if(a<clipA)a=clipA;if(b>clipB)b=clipB;previousFirst=first;previousEnd=end;
   }
   if(a>=b)continue;
   if(townNativeRow(sy,left,a,b,step,townBank+record[0],first,lut,actorRowDepth(sy))){
    wallRowCovered[sy]=1;terrainVisible=1;
   }
  }
}
#ifdef PROFILE_TIMERS
static volatile unsigned townDiagDraws,townDiagDecodedBytes,townDiagSkipScenery;
#endif
#if HW_FLOOR && CAMPAIGN_NATIVE && CAMERA_OCCLUSION_HIDE
/* The tree compositor can split a single object into consecutive strips.
 * Probe the actual opaque rows before drawing any strip of that object.
 * Blank space between branches must not remove the entire tree. */
static ROM_CODE int townSceneryBlocks(unsigned frame,int left,int wholeTop,int width,int scale){
 const unsigned count=sizeof townNativePropFrames/sizeof townNativePropFrames[0];
 if(frame>=count)return 0;
 const unsigned*f=townNativePropFrames[frame];
 if(left>CAMERA_CENTER_X+11||left+width<=CAMERA_CENTER_X-11||wholeTop>GROUND_Y||
    wholeTop+(int)((f[7]*scale)>>16)<=GROUND_Y-56)return 0;
 int step=divi(f[2]*65536,width);
 for(;frame<count;frame++){
  f=townNativePropFrames[frame];
  int top=wholeTop+(int)((f[6]*scale)>>16);
  int bottom=wholeTop+(int)(((f[6]+f[3])*scale)>>16);
  if(top>GROUND_Y)return 0;
  int start=top>GROUND_Y-56?top:GROUND_Y-56;
  for(int y=start;y<bottom&&y<=GROUND_Y;y+=3){
   unsigned row=divi((y-top)*f[3],bottom-top);
   const u32*record=(const u32*)(townBank+f[0]+row*8);
   unsigned bounds=record[1],first=bounds&65535,end=bounds>>16;
   if(first==end)continue;
   int radius=y<GROUND_Y-40?7:10;
   for(int x=CAMERA_CENTER_X-radius;x<=CAMERA_CENTER_X+radius;x+=2){
    if((unsigned)(x-left)>=(unsigned)width)continue;
    unsigned u=((x-left)*step)>>16;
    if(u>=first&&u<end&&townBank[record[0]+u-first]!=255)return 1;
   }
  }
  if(f[6]+f[3]>=f[7])return 0;
 }
 return 0;
}
#endif
static ROM_CODE void drawTownScenery(void){
#ifdef PROFILE_TIMERS
 townDiagDecodedBytes=0;
 if(townDiagSkipScenery)return;
#endif
#ifdef TOWN_DIAGNOSTIC_SKIP_SCENERY
 return;
#endif
#if HW_FLOOR && CAMPAIGN_NATIVE
 u8 shadeCache[256];int cachedShade=-1;
#if CAMERA_OCCLUSION_HIDE
 int hidden=0;
#endif
 for(unsigned i=0;i<sizeof townNativeProps/sizeof townNativeProps[0];i++){
  const short*s=townNativeProps[i];int x=s[0],z=s[1];
  int ds=distanceSq(px,pz,x,z);if(ds>=TOWN_VISIBILITY_RADIUS_SQ)continue;
  Point p=project(x,0,z);if(p.d<WALL_NEAR)continue;const unsigned*f=townNativePropFrames[s[2]];
  int scale=divi((s[3]==2?6:4)*CAMERA_FOCAL*65536,CAMERA_FOCAL_UNIT*p.d),w=f[2]*scale>>16;
  int stripTop=f[6]*scale>>16,h=((f[6]+f[3])*scale>>16)-stripTop;
  int left=p.x-((int)f[4]*scale>>16),wholeTop=p.y-((int)f[5]*scale>>16),top=wholeTop+stripTop;
#if CAMERA_OCCLUSION_HIDE
  if(!f[6]){
   hidden=w>0&&p.d<CAMERA_ACTIVE_DEPTH&&townSceneryBlocks(s[2],left,wholeTop,w,scale);
   if(hidden)cameraHiddenObjects++;
  }
  if(hidden)continue;
#endif
  if(w<=0||h<=0||left>=240||left+w<=0||top>=VIEW_HEIGHT||top+h<=0)continue;
#if !CAMERA_OCCLUSION_HIDE
  /* Billboard silhouette uses the wall cutaway's foreground threshold and
   * exact hero probes. The complete tree disappears, never writes depth. */
  WallVertex base=wallVertex(x,0,z,0,0),quad[4]={base,base,base,base};
  int wholeBottom=wholeTop+(f[7]*scale>>16);
  WallScreen bounds[4]={{left*256,wholeTop*256,0,0,0},{(left+w)*256,wholeTop*256,0,0,0},
   {(left+w)*256,wholeBottom*256,0,0,0},{left*256,wholeBottom*256,0,0,0}};
  if(s[3]<3&&s[3]!=1&&wallHeroCut(quad,bounds,4))continue;
#endif
#ifdef PROFILE_TIMERS
  townDiagDraws++;
#endif
  int shade=divi(root(ds)*5,TOWN_VISIBILITY_RADIUS);setActorDepth(p.d);
  const u8*lut=townShades[shade];
  if(w*h>=512){
   if(cachedShade!=shade){for(int k=0;k<256;k++)shadeCache[k]=lut[k];cachedShade=shade;}
   lut=shadeCache;
  }
  townNativeSpriteRows(f,left,top,w,h,lut);
 }
 actorDepth=0;
#endif
}
