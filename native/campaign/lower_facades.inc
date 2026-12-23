/* The first 7680 bytes of connectQueue are unused by town geometry.
 * The upper 5120-byte inflate stack remains untouched. */
#ifndef TOWN_FAR_SIMPLIFY
#define TOWN_FAR_SIMPLIFY 1
#endif
static u8*lowerSlot(unsigned slot){return slot<5?(u8*)runtimePieces+slot*2560:(u8*)connectQueue+(slot-5)*2560;}
/* Eight-colour tiles are expanded at build time, LZ77 decoded on cache misses. */
static ROM_CODE const u8*lowerMaterial(unsigned id){
 unsigned key=0x40000000u+id,slot;
 for(slot=0;slot<8;slot++)if(townLowerKeys[slot]==key)break;
 if(slot==8){
  slot=0;for(unsigned i=1;i<8;i++)if(townLowerAge[i]<townLowerAge[slot])slot=i;
  u8*out=lowerSlot(slot);const unsigned*f=(id&255)>=240?townChurchyardMaterials[(id&255)-240]:lowerMaterials[id&255];
  PROFILE_BEGIN(DECODE);
  campaignInflateTo(townBank+f[0],f[1]|32768,out,2560);
  if(id&256)for(unsigned i=0;i<2560;i++)out[i]=townShades[11][out[i]];
  townLowerKeys[slot]=key;PROFILE_END(DECODE);
 }
 townLowerAge[slot]=++townLowerClock;
 return lowerSlot(slot);
}
/* Extend the smithy posts in timber. Use plain materials above doors and windows.
 * Keep the dark flag on the stone returns inside the cathedral entrance. */
static ROM_CODE unsigned upperFacadeMaterial(unsigned id){
 static const u8 plain[]={0,1,2,2,2,0,6,6,6,9,9,11,11,11,14,14,14,9};
 return (id&256)|plain[id&255];
}
#if CAMERA_OCCLUSION_HIDE
/* Intersect a projected wall segment with the hero's foreground corridor.
 * Clip in homogeneous coordinates so a long side wall extending behind the
 * camera cannot hide a building that is entirely beside the hero. */
static ROM_CODE int townPanelBlocks(int ax,int az,int bx,int bz,int ha,int hb){
 int sn=sine[yaw],cs=sine[(yaw+64)&255];
 int fa=((ax-px)*sn+(az-pz)*cs)>>8,fbw=((bx-px)*sn+(bz-pz)*cs)>>8;
 if(fa>=0&&fbw>=0)return 0;
 int da=cameraDepthUnclamped(fa,0),db=cameraDepthUnclamped(fbw,0);
 if(da<WALL_NEAR&&db<WALL_NEAR)return 0;
 int xa=(((ax-px)*cs-(az-pz)*sn)>>8)*CAMERA_FOCAL;
 int xb=(((bx-px)*cs-(bz-pz)*sn)>>8)*CAMERA_FOCAL;
 int wa=da*CAMERA_FOCAL_UNIT,wb=db*CAMERA_FOCAL_UNIT;
 if((xa>11*wa&&xb>11*wb)||(xa< -11*wa&&xb< -11*wb))return 0;
 /* Each pair describes a linear inequality on the same segment parameter.
  * Only a non-empty common interval actually crosses the silhouette. */
 int margins[][2]={{da-WALL_NEAR,db-WALL_NEAR},{-1-fa,-1-fbw},
  {11*wa+xa,11*wb+xb},{11*wa-xa,11*wb-xb},
  {cameraRise(fa,ha)*CAMERA_FOCAL,cameraRise(fbw,hb)*CAMERA_FOCAL},
  {56*wa-cameraRise(fa,0)*CAMERA_FOCAL,56*wb-cameraRise(fbw,0)*CAMERA_FOCAL}};
 int lo=0,hi=65536;
 for(unsigned i=0;i<sizeof margins/sizeof margins[0];i++){
  int a=margins[i][0],b=margins[i][1];
  if(a>=0&&b>=0)continue;
  if(a<0&&b<0)return 0;
  int t=(int)((long long)a*65536/(a-b));
  if(a<0){if(t>lo)lo=t;}else if(t<hi)hi=t;
  if(lo>hi)return 0;
 }
 return 1;
}
#endif
static ROM_CODE void drawLowerFacades(void){
 const int back=CAMERA_ACTIVE_DEPTH*CAMERA_PITCH_Z*CAMERA_PITCH_UNIT/(CAMERA_EYE_NORM);
 int ex=px-((sine[yaw]*back)>>8),ez=pz-((sine[(yaw+64)&255]*back)>>8);
 unsigned char visible[11],distant[11];
#if CAMERA_OCCLUSION_HIDE
 unsigned nearby=0;
#endif
 for(unsigned i=0;i<11;i++){
  const short*b=lowerBuildingBounds[i];visible[i]=0;distant[i]=0;if(!b[4])continue;
  int x=px<b[0]?b[0]:px>b[2]?b[2]:px,z=pz<b[1]?b[1]:pz>b[3]?b[3]:pz;
  int ds=distanceSq(px,pz,x,z);if(ds>=TOWN_VISIBILITY_RADIUS_SQ)continue;
  /* Reject only when all eight corners lie outside the same frustum plane.
   * Near-plane intersections remain visible for the regular wall clipper. */
  unsigned outside=31;
  for(unsigned k=0;k<8;k++){
   WallVertex v=wallVertex(b[k&1?2:0],k&4?b[4]+WALL_HEIGHT:0,b[k&2?3:1],0,0);
   int sx=v.side*CAMERA_FOCAL,sy=v.rise*CAMERA_FOCAL,d=v.d*4;
   outside&=(v.d<WALL_NEAR?1:0)|(sx<-(CAMERA_CENTER_X+1)*d?2:0)|(sx>(241-CAMERA_CENTER_X)*d?4:0)|(sy>(GROUND_Y+1)*d?8:0)|(sy<(GROUND_Y-VIEW_HEIGHT-1)*d?16:0);
  }
  visible[i]=!outside;distant[i]=TOWN_FAR_SIMPLIFY&&ds>1536*1536;
#if CAMERA_OCCLUSION_HIDE
  if(!outside&&ds<1024*1024)nearby|=1u<<i;
#endif
 }
 unsigned baseCount=sizeof lowerFaces/sizeof lowerFaces[0],farCount=sizeof lowerFarFaces/sizeof lowerFarFaces[0];
#if CAMERA_OCCLUSION_HIDE
 /* The draw list is sorted by material. Resolve visibility per building
  * first so a hidden wall never leaves its door or upper storey behind. */
 for(unsigned i=0;nearby&&i<baseCount;i++){
  unsigned owner=lowerFaceOwners[i];
  if(!(nearby&(1u<<owner)))continue;
  const short*f=lowerFaces[i];
  if((ex-f[1])*f[7]+(ez-f[2])*f[8]<=0)continue;
  if(townPanelBlocks(f[1],f[2],f[3],f[4],f[5]+WALL_HEIGHT,f[5]+WALL_HEIGHT)){
   visible[owner]=0;nearby&=~(1u<<owner);cameraHiddenWalls++;
  }
 }
#endif
 for(unsigned i=0;i<baseCount+farCount;i++){
  int far=i>=baseCount;
  unsigned owner=far?lowerFarOwners[i-baseCount]:lowerFaceOwners[i];
  if(!visible[owner]||far!=distant[owner])continue;
  const short*f=far?lowerFarFaces[i-baseCount]:lowerFaces[i];
  int ax=f[1],az=f[2],bx=f[3],bz=f[4];
  if((ex-ax)*f[7]+(ez-az)*f[8]<=0)continue;
  int minx=ax<bx?ax:bx,maxx=ax>bx?ax:bx,minz=az<bz?az:bz,maxz=az>bz?az:bz;
  int x=px<minx?minx:px>maxx?maxx:px,z=pz<minz?minz:pz>maxz?maxz:pz;
  if(distanceSq(px,pz,x,z)>=TOWN_VISIBILITY_RADIUS_SQ)continue;
  WallVertex q[4]={wallVertex(ax,0,az,0,80),wallVertex(bx,0,bz,f[6],80),wallVertex(bx,f[5],bz,f[6],0),wallVertex(ax,f[5],az,0,0)};
  wallKeepFacade=1;wallTextureWrap=1;
  if(!wallOutside(q))wallPolygon(q,lowerMaterial(f[0]),1);
  /* A lower panel can be below the viewport while the upper one is in it. */
  q[0]=q[3];q[1]=q[2];q[0].v=q[1].v=80*32;
  q[2]=wallVertex(bx,f[5]+WALL_HEIGHT,bz,f[6],0);
  q[3]=wallVertex(ax,f[5]+WALL_HEIGHT,az,0,0);
  if(!wallOutside(q))wallPolygon(q,lowerMaterial(upperFacadeMaterial(f[0])),1);
  wallKeepFacade=0;
 }
 wallTextureWrap=0;
}


/* World-fixed thin walls. No per-object camera-facing sprite transform. */
static ROM_CODE void drawChurchyard(void){
 const int back=CAMERA_ACTIVE_DEPTH*CAMERA_PITCH_Z*CAMERA_PITCH_UNIT/(CAMERA_EYE_NORM);
 int ex=px-((sine[yaw]*back)>>8),ez=pz-((sine[(yaw+64)&255]*back)>>8);
 for(unsigned group=0;group<sizeof townChurchyardRanges/sizeof townChurchyardRanges[0];group++){
  const short*b=townChurchyardRanges[group];
  int x=px<b[0]?b[0]:px>b[2]?b[2]:px,z=pz<b[1]?b[1]:pz>b[3]?b[3]:pz;
  int ds=distanceSq(px,pz,x,z);
  if(ds>=TOWN_VISIBILITY_RADIUS_SQ)continue;
  /* Low fences stay visible in front of the hero. Keep normal depth
   * testing for the sides and cap, independent of building cutaways. */
  for(int i=b[4];i<b[5];i++){
  const short*f=townChurchyardFaces[i];
  if(!f[2]&&(ex-f[1])*(f[6]-f[3])-(ez-f[3])*(f[4]-f[1])<=0)continue;
  WallVertex q[4];for(int k=0;k<4;k++)q[k]=wallVertex(f[1+k*3],f[2+k*3],f[3+k*3],f[13+k*2],f[14+k*2]);
  if(wallOutside(q))continue;
  wallTextureWrap=1;wallPolygon(q,lowerMaterial(240+f[0]),1);
  }
 }
 wallTextureWrap=0;
}
