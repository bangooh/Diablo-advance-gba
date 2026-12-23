/* Axis-aligned walls and polygonal door frames. */
#include "wall_raster.inc"
#if HW_FLOOR && CAMPAIGN_NATIVE
static ROM_CODE void dungeonEquipmentLight(unsigned radius){
 int distance=(radius*VISIBILITY_RADIUS)/10;
 if(distance==hwLightDistance||!distance)return;
 hwDungeonLevels(distance);
 wallShadeLevel[399]=0;
 if(!inTown)hwPreparedX=hwMapX[0]=hwMapX[1]=-1;
}
#endif
static ROM_CODE int dungeonShade(int ds){
#if HW_FLOOR && CAMPAIGN_NATIVE
 if((unsigned)ds>=VISIBILITY_RADIUS_SQ)return 15;
 int shade=divi(root(ds)*15,hwLightDistance);
 return shade>14?14:shade;
#else
 return divi(root(ds)*15,VISIBILITY_RADIUS);
#endif
}
#if CAMERA_OCCLUSION_HIDE
static ROM_CODE int cameraFaceBlocks(const WallVertex*v){
#if CAMERA_UPRIGHT_WALLS
 if(v[0].d+v[1].d+v[2].d+v[3].d>=4*CAMERA_ACTIVE_DEPTH-142)return 0;
#endif
 if(wallOutside(v))return 0;
 WallScreen s[6];int n=0;
 for(int i=0;i<4;i++){WallVertex a=v[(i+3)&3],b=v[i],p[2];int k=0;
  if((a.d<WALL_NEAR)!=(b.d<WALL_NEAR))p[k++]=a.d<WALL_NEAR?wallNearPoint(a,b):wallNearPoint(b,a);
  if(b.d>=WALL_NEAR)p[k++]=b;
  for(int j=0;j<k;j++)s[n++]=(WallScreen){CAMERA_CENTER_X*256+divi(p[j].side*CAMERA_FOCAL*64,p[j].d),GROUND_Y*256-divi(p[j].rise*CAMERA_FOCAL*64,p[j].d),0,0,0};
 }
 return n>=3&&wallHeroCut(v,s,n);
}
static ROM_CODE int cameraBoxCandidate(int x0,int z0,int x1,int z1,int margin){
 if(inTown)return 0;
 /* Conservative camera-space rejection before any divisions or near clipping. */
 int sn=sine[yaw],cs=sine[(yaw+64)&255],dx=(x0+x1)/2-px,dz=(z0+z1)/2-pz;
 int rx=(x1-x0)/2,rz=(z1-z0)/2,forward=(dx*sn+dz*cs)>>8,side=(dx*cs-dz*sn)>>8;
 int rf=(rx*absi(sn)+rz*absi(cs)+255)>>8,rs=(rx*absi(cs)+rz*absi(sn)+255)>>8;
 if(forward-rf>=-48)return 0;
 int farDepth=cameraDepthUnclamped(forward+rf,0);
 if(farDepth<WALL_NEAR)return 0;
 int lateral=absi(side)-rs;
 if(lateral>0&&lateral*CAMERA_FOCAL>margin*CAMERA_FOCAL_UNIT*farDepth)return 0;
 return 1;
}
static ROM_CODE int cameraBoxBlocks(int x0,int z0,int x1,int z1,int height){
 int wide=height==DUNGEON_WALL_TOP&&x1-x0==256&&z1-z0==256;
 if(!cameraBoxCandidate(x0,z0,x1,z1,wide?36:24))return 0;
 WallVertex b[4]={wallVertex(x0,0,z0,0,80),wallVertex(x1,0,z0,32,80),wallVertex(x1,0,z1,32,80),wallVertex(x0,0,z1,0,80)};
 int near=0;for(int i=0;i<4;i++)if(b[i].d<CAMERA_ACTIVE_DEPTH-32)near=1;if(!near)return 0;
 for(int i=0;i<4;i++){int j=(i+1)&3;
  int xx[4]={x0,x1,x1,x0},zz[4]={z0,z0,z1,z1};
  WallVertex q[4]={b[i],b[j],wallVertex(xx[j],height,zz[j],32,0),wallVertex(xx[i],height,zz[i],0,0)};
  /* Keep the near foreground clear without opening walls beyond the hero. */
  if(wide&&b[i].d>=WALL_NEAR&&b[j].d>=WALL_NEAR&&
     b[i].d<CAMERA_ACTIVE_DEPTH-80&&b[j].d<CAMERA_ACTIVE_DEPTH-80){
   int a=b[i].side*CAMERA_FOCAL,c=b[j].side*CAMERA_FOCAL;
   int l=36*CAMERA_FOCAL_UNIT*b[i].d,r=36*CAMERA_FOCAL_UNIT*b[j].d;
   if((a<=l||c<=r)&&(a>=-l||c>=-r)&&!wallOutside(q))return 1;
  }
  if(cameraFaceBlocks(q))return 1;
 }
 WallVertex cap[4]={wallVertex(x0,height,z0,0,0),wallVertex(x1,height,z0,0,0),wallVertex(x1,height,z1,0,0),wallVertex(x0,height,z1,0,0)};
 return cameraFaceBlocks(cap);
}
static ROM_CODE int cameraDoorBlocks(int x,int z);
/* Once the hero has crossed an open door, remove the connected run
 * between the camera and the hero. The camera mask also shades the
 * footprints and prevents later material joins from drawing across it. */
static ROM_CODE int cameraDoorRun(int x,int z){
 int cell=z*80+x;
 if(!doorOpen(cell))return 0;
 int ax=doorAlongX(cell),dx=px-x*256-128,dz=pz-z*256-128;
 int along=ax?dx:dz,across=ax?dz:dx;
 int normal=sine[(yaw+(ax?64:0))&255],tangent=sine[(yaw+(ax?0:64))&255];
 if(across*normal<=0||absi(across)*256>=absi(normal)*CAMERA_EYE_BACK)return 0;
 /* Stop at the first opening, separate door or scenery substitute. */
 int lo=0,hi=0;
 for(int sign=-1;sign<=1;sign+=2)for(int i=1;i<=3;i++){
  int tx=x+(ax?sign*i:0),tz=z+(ax?0:sign*i);
  if((unsigned)tx>=80||(unsigned)tz>=80||dungeonCells[tz*80+tx]==2||
     cellOpen(tx,tz)||replacedEnvironmentPiece(dungeonPieces[tz*80+tx]))break;
  if(sign<0)lo=-i;else hi=i;
 }
 /* A sideways step cannot restore the run while it still intersects
  * the eye-to-player segment. Beyond the run, test walls individually. */
 int at=(along*normal-across*tangent)*(normal<0?-1:1);
 if(at<(lo*256-DOOR_WIDTH/2)*absi(normal)||at>(hi*256+DOOR_WIDTH/2)*absi(normal))return 0;
 for(int i=lo;i<=hi;i++){
  int tx=x+(ax?i:0),tz=z+(ax?0:i);
  if(!cameraHideCell(tx,tz)){cameraHideMark(tx,tz);cameraHiddenWalls++;}
 }
 return 1;
}
static ROM_CODE void cameraPrepareWalls(void){
 int cx=px>>8,cz=pz>>8;
 for(int z=cz-VISIBILITY_TILES;z<=cz+VISIBILITY_TILES;z++)for(int x=cx-VISIBILITY_TILES;x<=cx+VISIBILITY_TILES;x++){
  if((unsigned)x>=80||(unsigned)z>=80)continue;int cell=z*80+x;
  if(dungeonCells[cell]&&dungeonCells[cell]!=2)continue;
  if(distanceSq(px,pz,x*256+128,z*256+128)>=VISIBILITY_RADIUS_SQ)continue;
  int x0=x*256,z0=z*256,x1=x0+256,z1=z0+256;
  if(dungeonCells[cell]==2){if(cameraDoorRun(x,z))continue;if(cameraDoorBlocks(x,z)){cameraHideMark(x,z);cameraHiddenWalls++;}continue;}
  if(!cameraHideCell(x,z)&&cameraBoxBlocks(x0,z0,x1,z1,DUNGEON_WALL_TOP)){cameraHideMark(x,z);cameraHiddenWalls++;}
 }
}
#endif
#if TALL_DUNGEON_WALLS
/* Repeat the original 560-unit wall band vertically, without stretching. */
static ROM_CODE void wallExtension(int ax,int az,int bx,int bz,int width,const u8*tex){
 WallVertex q[4]={wallVertex(ax,WALL_HEIGHT,az,0,80),wallVertex(bx,WALL_HEIGHT,bz,width,80),
 wallVertex(bx,DUNGEON_WALL_TOP,bz,width,0),wallVertex(ax,DUNGEON_WALL_TOP,az,0,0)};
 wallPolygon(q,tex,1);
}
#endif

static ROM_CODE void texturedFace(int x1,int z1,int x2,int z2,const u8 tex[16][WALL_TEXELS],int sn,int cs,int opaque,int height){
 int dx=(x1+x2)/2-px,dz=(z1+z2)/2-pz;
 unsigned ds=dx*dx+dz*dz;
 if(ds>=VISIBILITY_RADIUS_SQ)return;
 int shade=dungeonShade(ds);
 if(shade>14)return;

 /* Camera-space near clipping keeps visible wall portions on both sides
  * of the hero. The hero plane is not a camera clipping plane. */
 WallVertex vertices[4]={
  wallVertex(x1,0,z1,0,80),wallVertex(x2,0,z2,32,80),
  wallVertex(x2,height,z2,32,0),wallVertex(x1,height,z1,0,0)
 };
 wallPolygon(vertices,tex[shade],opaque);
}
static int cutRowActive,cutRow,cutX,cutZ,cutFacing,cutCellX,cutCellZ;
static ROM_CODE void updateWallCutaway(void){
 /* Eight screen orientations with a small angular dead band. */
 if(cutFacing<0)cutFacing=((yaw+16)&255)/32;
 int difference=((yaw-cutFacing*32+128)&255)-128;
 if(difference>20||difference<-20)cutFacing=((yaw+16)&255)/32;
 static const signed char forward[8][2]={{0,1},{1,1},{1,0},{1,-1},{0,-1},{-1,-1},{-1,0},{-1,1}};
 cutX=forward[cutFacing][0];cutZ=forward[cutFacing][1];cutRowActive=0;
 if(px<cutCellX*256-16||px>=(cutCellX+1)*256+16)cutCellX=px>>8;
 if(pz<cutCellZ*256-16||pz>=(cutCellZ+1)*256+16)cutCellZ=pz>>8;
 int x=cutCellX,z=cutCellZ;
 for(int distance=1;distance<=VISIBILITY_TILES+1;distance++){
  int tx=x-cutX*distance,tz=z-cutZ*distance;
  if((unsigned)tx>=80||(unsigned)tz>=80)break;
  if((!cellOpen(tx,tz)&&dungeonCells[tz*80+tx]!=2)
#if HW_FLOOR && HW_DOOR_HIDE
     ||dungeonCells[tz*80+tx]==2
#endif
  ){
   cutRow=tx*cutX+tz*cutZ;cutRowActive=1;break;
  }
 }
}
#ifndef WALL_REAR_CUTAWAY
#define WALL_REAR_CUTAWAY 0
#endif
static int wallCut(int x,int z){
 return WALL_REAR_CUTAWAY&&cutRowActive&&x*cutX+z*cutZ<=cutRow;
}
static int cellExposed(int x,int z){
 if((unsigned)x>=80||(unsigned)z>=80)return 0;
 return dungeonCells[z*80+x]==2||cellOpen(x,z)||wallCut(x,z);
}
/* A straight run continues when masonry and walkable space stay on the
 * same sides of the shared endpoint. Mark the other endpoints as corners. */
static ROM_CODE int wallEnd(int x,int z,int normalX,int normalZ,int stepX,int stepZ){
 x+=stepX;z+=stepZ;
 return cellExposed(x,z)||!cellExposed(x+normalX,z+normalZ);
}
enum { WALL_REGION=VISIBILITY_TILES*2+1 };
static u8 wallSeen[WALL_REGION*WALL_REGION];
static int wallRegionX,wallRegionZ;
static int wallFaceIndex(int x,int z){
 x-=wallRegionX;z-=wallRegionZ;
 return (unsigned)x<WALL_REGION&&(unsigned)z<WALL_REGION?z*WALL_REGION+x:-1;
}
/* Door cutaway: shared rear-wall rule, hysteresis, render-only. */
#if HW_FLOOR && HW_DOOR_HIDE
static int nearDoorCell,nearDoorAlongX,nearDoorMin,nearDoorMax;
static ROM_CODE void updateNearDoorCut(void){
 if(nearDoorCell>=0&&dungeonCells[nearDoorCell]==2&&doorOpen(nearDoorCell)){
  int x=nearDoorCell%80,z=nearDoorCell/80;
  if(wallCut(x,z)&&distanceSq(px,pz,x*256+128,z*256+128)<VISIBILITY_RADIUS_SQ)return;
 }
 int chosen=-1,best=0x7fffffff;
 for(int z=(pz>>8)-2;z<=(pz>>8)+2;z++)for(int x=(px>>8)-2;x<=(px>>8)+2;x++){
  if((unsigned)x>=80||(unsigned)z>=80)continue;
  int cell=z*80+x;
  if(dungeonCells[cell]!=2||!doorOpen(cell))continue;
  int ax=doorAlongX(cell),dx=absi(px-x*256-128),dz=absi(pz-z*256-128);
  int along=ax?dx:dz,across=ax?dz:dx,keep=cell==nearDoorCell;
  if(along>(keep?208:160)||across>(keep?320:224))continue;
  int score=along+across;if(score<best){chosen=cell;best=score;}
 }
 nearDoorCell=chosen;if(chosen<0)return;
 nearDoorAlongX=doorAlongX(chosen);
 int cx=chosen%80,cz=chosen/80,center=nearDoorAlongX?cx:cz;
 nearDoorMin=nearDoorMax=center;
 for(int sign=-1;sign<=1;sign+=2)for(int i=1;i<=3;i++){
  int x=cx+(nearDoorAlongX?sign*i:0),z=cz+(nearDoorAlongX?0:sign*i);
  if((unsigned)x>=80||(unsigned)z>=80||dungeonCells[z*80+x]==2||cellOpen(x,z)||replacedEnvironmentPiece(dungeonPieces[z*80+x]))break;
  if(sign<0)nearDoorMin=center-i;else nearDoorMax=center+i;
 }
}
static int nearDoorCutSignature(void){return nearDoorCell<0?0:(nearDoorCell+1)|(nearDoorMin<<13)|(nearDoorMax<<20);}
static ROM_CODE int nearDoorCut(int x,int z){
 if(nearDoorCell<0)return 0;
 int along=nearDoorAlongX?x:z,cross=nearDoorAlongX?z:x;
 int line=nearDoorAlongX?nearDoorCell/80:nearDoorCell%80;
 return cross==line&&along>=nearDoorMin&&along<=nearDoorMax;
}
#else
#define updateNearDoorCut() ((void)0)
#define nearDoorCut(x,z) 0
#endif
static ROM_CODE int wallBasicMaterial(int x,int z,int nx,int nz){
#if CAMERA_OCCLUSION_HIDE
 if(cameraHideCell(x,z))return -1;
#endif
 if((unsigned)x>=80||(unsigned)z>=80||wallCut(x,z)||nearDoorCut(x,z)||cellOpen(x,z)||dungeonCells[z*80+x]==2||replacedEnvironmentPiece(dungeonPieces[z*80+x]))return -1;
 if(!cellExposed(x+nx,z+nz))return -1;
 int tx=-nz,tz=nx;
 int m=wallEnd(x,z,nx,nz,-tx,-tz)|(wallEnd(x,z,nx,nz,tx,tz)<<1);
 int piece=dungeonPieces[z*80+x];
 if(!inTown&&campaignArtFloor()<4&&(piece==8||piece==10||piece==16||piece==17||piece==20||piece==21||piece==22||piece==24))return -1;
 return m;
}
static ROM_CODE void wallFace(int x,int z,int normalX,int normalZ,int sn,int cs){
 if(nearDoorCut(x,z))return;
 const int eyeBack=(CAMERA_ACTIVE_DEPTH*CAMERA_PITCH_Z*CAMERA_PITCH_UNIT)/
  (CAMERA_EYE_NORM);
 int eyeX=px-((sn*eyeBack)>>8),eyeZ=pz-((cs*eyeBack)>>8);
 if((eyeX-(x*256+128+normalX*128))*normalX+
    (eyeZ-(z*256+128+normalZ*128))*normalZ<=0)return;
 int index=wallFaceIndex(x,z),bit=normalX<0?1:normalX>0?2:normalZ<0?4:8;
 if(index<0||(wallSeen[index]&bit))return;
 wallSeen[index]|=bit;
 int tangentX=-normalZ,tangentZ=normalX;
 int ax=x*256+128+128*(normalX-tangentX);
 int az=z*256+128+128*(normalZ-tangentZ);
 int endA=wallEnd(x,z,normalX,normalZ,-tangentX,-tangentZ);
 int endB=wallEnd(x,z,normalX,normalZ,tangentX,tangentZ);
 int piece=dungeonPieces[z*80+x],material=endA|(endB<<1);
 static const u8 special[25]={[8]=6,[10]=7,[16]=8,[17]=9,[20]=10,[21]=11,[22]=12,[24]=13};
 if(!inTown&&campaignArtFloor()<4&&(unsigned)piece<sizeof special&&special[piece])material=special[piece];
 int run=1;
 int shade=dungeonShade(distanceSq(px,pz,x*256+128,z*256+128));
 /* An unlit panel is dropped before it can start a run: a run joins the
  * nearer panels after it, which would be lost with it. */
 if(shade>14)return;
#if HW_FLOOR && CAMPAIGN_NATIVE
 if(inTown||campaignArtFloor()>=4){
  int height=inTown?townHeights[piece]:WALL_HEIGHT;
  WallVertex q[4]={wallVertex(ax,0,az,0,80),wallVertex(ax+256*tangentX,0,az+256*tangentZ,32,80),
   wallVertex(ax+256*tangentX,height,az+256*tangentZ,32,0),wallVertex(ax,height,az,0,0)};
  /* Reject before touching the material cache, as town facades do. */
  if(wallOutside(q)&&(!TALL_DUNGEON_WALLS||inTown))return;
  const u8*tex=campaignLitWall(piece,normalZ!=0,shade);
  wallShadeSet=0;wallRawShadeLut=inTown?0:campaignWallLut[shade];wallPolygon(q,tex,1);
#if TALL_DUNGEON_WALLS
  if(!inTown)wallExtension(ax,az,ax+256*tangentX,az+256*tangentZ,32,tex);
#endif
  wallRawShadeLut=0;return;
 }
#endif
 /* Join only undecorated middle panels with identical lighting. Corner and
  * special materials remain individual, with original texture repetition. */
 if(material==0){
  for(;run<WALL_REGION;run++){
   int tx=x+run*tangentX,tz=z+run*tangentZ,ix=wallFaceIndex(tx,tz);
   if(ix<0||(wallSeen[ix]&bit)||wallBasicMaterial(tx,tz,normalX,normalZ)!=0)break;
   int d=distanceSq(px,pz,tx*256+128,tz*256+128);
   if(d>=VISIBILITY_RADIUS_SQ)break;
#if !WALL_BLOCK_LIGHT
   if(dungeonShade(d)!=shade)break;
#endif
   /* Do not join across the hero cutaway transition. */
   int f0=((x*256+128-px)*sn+(z*256+128-pz)*cs)>>8;
   int f1=((tx*256+128-px)*sn+(tz*256+128-pz)*cs)>>8;
   if(f0<0||f1<0)break;
   wallSeen[ix]|=bit;
  }
 }
 if(!wallShadeLevel[399]){
#if HW_FLOOR && CAMPAIGN_NATIVE
  for(int i=0;i<400;i++)wallShadeLevel[i]=hwLevel[i]>>2;
#else
  for(int i=0;i<400;i++){int l=divi(root((i<<12)+2048)*15,VISIBILITY_RADIUS);wallShadeLevel[i]=l>15?15:l;}
#endif
 }
 wallShadeSet=WALL_BLOCK_LIGHT?masonryTextures[material]:0;wallShadeKey=0x7fffffff;wallShadeX=ax;wallShadeZ=az;wallShadeTX=tangentX;wallShadeTZ=tangentZ;
 if(run==1){texturedFace(ax,az,ax+256*tangentX,az+256*tangentZ,
  masonryTextures[material],sn,cs,1,WALL_HEIGHT);
#if TALL_DUNGEON_WALLS
  wallExtension(ax,az,ax+256*tangentX,az+256*tangentZ,32,masonryTextures[material][shade]);
#endif
  wallShadeSet=0;return;}

 WallVertex q[4]={wallVertex(ax,0,az,0,80),
  wallVertex(ax+run*256*tangentX,0,az+run*256*tangentZ,run*32,80),
  wallVertex(ax+run*256*tangentX,WALL_HEIGHT,az+run*256*tangentZ,run*32,0),
  wallVertex(ax,WALL_HEIGHT,az,0,0)};
 wallTextureWrap=1;wallPolygon(q,masonryTextures[material][shade],1);
#if TALL_DUNGEON_WALLS
 wallExtension(ax,az,ax+run*256*tangentX,az+run*256*tangentZ,run*32,masonryTextures[material][shade]);
#endif
 wallTextureWrap=0;
 wallShadeSet=0;
}
typedef struct { int x,z,alongX; } DoorBasis;
static inline __attribute__((always_inline)) WallVertex doorVertex(DoorBasis b,int along,int depth,int height,int u,int v){
 return wallVertex(b.x+(b.alongX?along:depth),height,b.z+(b.alongX?depth:along),u,v);
}
#if CAMERA_OCCLUSION_HIDE
static ROM_CODE int cameraDoorBlocks(int x,int z){
 DoorBasis b={x*256+128,z*256+128,doorAlongX(z*80+x)};
 int half=DOOR_LEAF_WIDTH/2;
 if(!cameraBoxCandidate(b.x-DOOR_WIDTH/2,b.z-DOOR_WIDTH/2,b.x+DOOR_WIDTH/2,b.z+DOOR_WIDTH/2,24))return 0;
 for(int side=-1;side<=1;side+=2){
  for(int sign=-1;sign<=1;sign+=2){
   int a=sign*half,bb=sign*DOOR_WIDTH/2;
   WallVertex post[4]={doorVertex(b,a,side*24,0,0,0),doorVertex(b,bb,side*24,0,0,0),doorVertex(b,bb,side*24,DUNGEON_WALL_TOP,0,0),doorVertex(b,a,side*24,DUNGEON_WALL_TOP,0,0)};
   if(cameraFaceBlocks(post))return 1;
   if(side<0){ /* Both sides of the frame share this jamb. */
   WallVertex jamb[4]={doorVertex(b,a,-24,0,0,0),doorVertex(b,a,24,0,0,0),doorVertex(b,a,24,doorArchHeight[0],0,0),doorVertex(b,a,-24,doorArchHeight[0],0,0)};
   if(cameraFaceBlocks(jamb))return 1;
   }
   for(int i=0;i<4;i++){
    a=sign*(half-i*half/4);bb=sign*(half-(i+1)*half/4);
    WallVertex arch[4]={doorVertex(b,a,side*24,doorArchHeight[i],0,0),doorVertex(b,bb,side*24,doorArchHeight[i+1],0,0),doorVertex(b,bb,side*24,DUNGEON_WALL_TOP,0,0),doorVertex(b,a,side*24,DUNGEON_WALL_TOP,0,0)};
    if(cameraFaceBlocks(arch))return 1;
   }
  }
 }
#if TALL_DUNGEON_WALLS
 for(int sign=-1;sign<=1;sign+=2){
  int a=sign*DOOR_WIDTH/2;
  WallVertex end[4]={doorVertex(b,a,-24,DOOR_HEIGHT,0,0),doorVertex(b,a,24,DOOR_HEIGHT,0,0),doorVertex(b,a,24,DUNGEON_WALL_TOP,0,0),doorVertex(b,a,-24,DUNGEON_WALL_TOP,0,0)};
  if(cameraFaceBlocks(end))return 1;
 }
#endif
 int ax=b.x-(b.alongX?half:0),az=b.z-(b.alongX?0:half);
 int bx=doorOpen(z*80+x)?b.x+(b.alongX?-half:DOOR_LEAF_WIDTH):b.x+(b.alongX?half:0);
 int bz=doorOpen(z*80+x)?b.z+(b.alongX?DOOR_LEAF_WIDTH:-half):b.z+(b.alongX?0:half);
 WallVertex leaf[4]={wallVertex(ax,0,az,0,0),wallVertex(bx,0,bz,0,0),wallVertex(bx,doorArchHeight[4],bz,0,0),wallVertex(ax,doorArchHeight[4],az,0,0)};
 return cameraFaceBlocks(leaf);
}
#endif
static ROM_CODE void doorReveal(DoorBasis b,int a,int z,int h0,int h1,int shade){
 WallVertex p=doorVertex(b,a,-24,h0,0,62),q=doorVertex(b,z,-24,h1,31,62);
 WallVertex r=doorVertex(b,z,24,h1,31,68),s=doorVertex(b,a,24,h0,0,68);
 WallVertex vertices[4]={p,q,r,s};wallPolygon(vertices,masonryTextures[0][shade],1);
}
static ROM_CODE void doorJamb(DoorBasis b,int u,int shade){
 WallVertex a=doorVertex(b,u,-24,0,0,79),c=doorVertex(b,u,-24,doorArchHeight[0],0,20);
 WallVertex d=doorVertex(b,u,24,doorArchHeight[0],8,20),e=doorVertex(b,u,24,0,8,79);
 WallVertex vertices[4]={a,c,d,e};wallPolygon(vertices,masonryTextures[0][shade],1);
}
/* Test the complete doorway envelope once. Arch intrados and jambs
 * inherit this result even when an individual face misses the hero bounds. */
static ROM_CODE int doorFaceHidesHero(const WallVertex vertices[4]){
 WallScreen screen[6];int count=0;
 for(int i=0;i<4;i++){
  WallVertex a=vertices[(i+3)&3],b=vertices[i],clipped[2];int n=0;
  if((a.d<WALL_NEAR)!=(b.d<WALL_NEAR))
   clipped[n++]=a.d<WALL_NEAR?wallNearPoint(a,b):wallNearPoint(b,a);
  if(b.d>=WALL_NEAR)clipped[n++]=b;
  for(int k=0;k<n;k++){
   WallVertex p=clipped[k];
   screen[count++]=(WallScreen){CAMERA_CENTER_X*256+divi(p.side*CAMERA_FOCAL*64,p.d),
    GROUND_Y*256-divi(p.rise*CAMERA_FOCAL*64,p.d),0,0,0};
  }
 }
 return count>=3&&wallHeroCut(vertices,screen,count);
}
static ROM_CODE int doorFrameHidesHero(DoorBasis b){
 if(!HERO_WALL_CUTAWAY)return 0;
 for(int side=-1;side<=1;side+=2){
  WallVertex face[4]={doorVertex(b,-DOOR_WIDTH/2,side*24,0,0,0),
   doorVertex(b,DOOR_WIDTH/2,side*24,0,0,0),
   doorVertex(b,DOOR_WIDTH/2,side*24,DOOR_HEIGHT,0,0),
   doorVertex(b,-DOOR_WIDTH/2,side*24,DOOR_HEIGHT,0,0)};
  if(doorFaceHidesHero(face))return 1;
  WallVertex end[4]={doorVertex(b,side*DOOR_WIDTH/2,-24,0,0,0),
   doorVertex(b,side*DOOR_WIDTH/2,24,0,0,0),
   doorVertex(b,side*DOOR_WIDTH/2,24,DOOR_HEIGHT,0,0),
   doorVertex(b,side*DOOR_WIDTH/2,-24,DOOR_HEIGHT,0,0)};
  if(doorFaceHidesHero(end))return 1;
 }
 return 0;
}
#if TALL_DUNGEON_WALLS
static ROM_CODE void doorUpperWall(DoorBasis b,int x,int z,int shade){
 const u8*tex=masonryTextures[0][shade];
 if(campaignArtFloor()>=4){
  for(int sign=-1;sign<=1;sign+=2){int xx=x+(b.alongX?sign:0),zz=z+(b.alongX?0:sign);
   if((unsigned)xx<80&&(unsigned)zz<80&&!cellOpen(xx,zz)){
    tex=campaignLitWall(dungeonPieces[zz*80+xx],b.alongX,shade);wallRawShadeLut=campaignWallLut[shade];break;
   }
  }
 }
 int half=DOOR_WIDTH/2,uv=(DUNGEON_WALL_TOP-DOOR_HEIGHT)*80/WALL_HEIGHT;
 const int edge[4][4]={{-DOOR_WIDTH/2,-24,DOOR_WIDTH/2,-24},{DOOR_WIDTH/2,24,-DOOR_WIDTH/2,24},{-DOOR_WIDTH/2,24,-DOOR_WIDTH/2,-24},{DOOR_WIDTH/2,-24,DOOR_WIDTH/2,24}};
 wallTextureWrap=1;
 for(int i=0;i<4;i++){
  int a=edge[i][0],d=edge[i][1],aa=edge[i][2],dd=edge[i][3],u=(absi(aa-a)+absi(dd-d))*32/256;
  WallVertex q[4]={doorVertex(b,a,d,DOOR_HEIGHT,0,uv),doorVertex(b,aa,dd,DOOR_HEIGHT,u,uv),
   doorVertex(b,aa,dd,DUNGEON_WALL_TOP,u,0),doorVertex(b,a,d,DUNGEON_WALL_TOP,0,0)};
  wallPolygon(q,tex,1);
 }
 wallTextureWrap=0;wallRawShadeLut=0;
}
#endif
static ROM_CODE void drawDoor(int x,int z,int sn,int cs){
 if(nearDoorCut(x,z))return;
 int cell=z*80+x;
 DoorBasis b={x*256+128,z*256+128,doorAlongX(cell)};
 int dx=b.x-px,dz=b.z-pz,d=dx*dx+dz*dz;
 if(d>=VISIBILITY_RADIUS_SQ)return;
 int shade=dungeonShade(d);
 int face=(b.alongX?pz>b.z:px>b.x)?24:-24;
 int ax=b.x+(b.alongX?-DOOR_WIDTH/2:face),az=b.z+(b.alongX?face:-DOOR_WIDTH/2);
 int bx=ax+(b.alongX?DOOR_WIDTH:0),bz=az+(b.alongX?0:DOOR_WIDTH);
 int half=DOOR_LEAF_WIDTH/2;
 wallKeepDetail=1;
#if TALL_DUNGEON_WALLS
 if(!inTown)doorUpperWall(b,x,z,shade);
#endif
 if(!doorFrameHidesHero(b)){
#if DOOR_EMPTY_SKIP
 wallDoorFrame=1;
#endif
 texturedFace(ax,az,bx,bz,doorTextureBank[0],sn,cs,0,DOOR_HEIGHT);
#if DOOR_EMPTY_SKIP
 wallDoorFrame=0;
#endif
 int recess=shade<14?shade+1:14;
 doorJamb(b,-half,recess);doorJamb(b,half,recess);
 for(int i=0;i<4;i++){
  int a=half-i*half/4,z=half-(i+1)*half/4;
  doorReveal(b,a,z,doorArchHeight[i],doorArchHeight[i+1],recess);
  doorReveal(b,-a,-z,doorArchHeight[i],doorArchHeight[i+1],recess);
 }
 } /* Entire frame omitted; door leaf and interaction remain independent. */
 if(doorOpen(cell))texturedFace(b.x-(b.alongX?half:0),b.z-(b.alongX?0:half),
    b.x+(b.alongX?-half:DOOR_LEAF_WIDTH),b.z+(b.alongX?DOOR_LEAF_WIDTH:-half),
    doorTextureBank[1],sn,cs,0,doorArchHeight[4]);
 else texturedFace(b.x-(b.alongX?half:0),b.z-(b.alongX?0:half),
    b.x+(b.alongX?half:0),b.z+(b.alongX?0:half),
    doorTextureBank[1],sn,cs,0,doorArchHeight[4]);
 wallKeepDetail=0;
}
static ROM_CODE void drawWallCell(int x,int z,int sn,int cs){
#if CAMERA_OCCLUSION_HIDE
 if(cameraHideCell(x,z))return;
#endif
 if((unsigned)x>=80||(unsigned)z>=80||wallCut(x,z))return;
 #if HW_FLOOR && CAMPAIGN_NATIVE
 if(inTown&&!townHeights[dungeonPieces[z*80+x]])return;
 #endif
 if(dungeonCells[z*80+x]==2){drawDoor(x,z,sn,cs);return;}
 if(nearDoorCut(x,z)||cellOpen(x,z)||replacedEnvironmentPiece(dungeonPieces[z*80+x]))return;
 int west=cellExposed(x-1,z),east=cellExposed(x+1,z);
 int north=cellExposed(x,z-1),south=cellExposed(x,z+1);
 if(!(west||east||north||south))return;
 /* The camera is behind and above the hero. Hero-position backface
  * rejection incorrectly removes visible end faces. Let depth resolve
  * all exposed faces, including the ends of isolated wall runs. */
 if(west)wallFace(x,z,-1,0,sn,cs);
 if(east)wallFace(x,z,1,0,sn,cs);
 if(north)wallFace(x,z,0,-1,sn,cs);
 if(south)wallFace(x,z,0,1,sn,cs);
 if(inTown)return;
 /* The fixed camera eye is below full-height wall caps. */
 const int eyeHeight=CAMERA_ACTIVE_DEPTH*CAMERA_PITCH_Y*CAMERA_PITCH_UNIT/
  (CAMERA_EYE_NORM);
 if(eyeHeight<DUNGEON_WALL_TOP)return;
 int x0=x*256,z0=z*256,x1=x0+256,z1=z0+256;
 int dx=x0+128-px,dz=z0+128-pz,ds=dx*dx+dz*dz;
 if(ds>=VISIBILITY_RADIUS_SQ)return;
 int shade=dungeonShade(ds);
 WallVertex cap[4]={wallVertex(x0,DUNGEON_WALL_TOP,z0,0,0),
  wallVertex(x1,DUNGEON_WALL_TOP,z0,32,0),wallVertex(x1,DUNGEON_WALL_TOP,z1,32,80),
  wallVertex(x0,DUNGEON_WALL_TOP,z1,0,80)};
 wallPolygon(cap,masonryTextures[14][shade],1);

}
static ROM_CODE void drawWalls(int sn,int cs){
 if(inTown){drawTownGeometry();return;}
#if CPU_WALL_COLUMNS && HW_FLOOR
 beginWallCover();
#endif
 updateWallCutaway();updateNearDoorCut();
#if CAMERA_OCCLUSION_HIDE
 cameraPrepareWalls();
#endif
 int cx=px>>8,cz=pz>>8;
 wallRegionX=cx-VISIBILITY_TILES;wallRegionZ=cz-VISIBILITY_TILES;
 for(int i=0;i<WALL_REGION*WALL_REGION;i++)wallSeen[i]=0;
 drawWallCell(cx,cz,sn,cs);
 for(int ring=1;ring<=VISIBILITY_TILES;ring++){
  int x0=cx-ring,x1=cx+ring,z0=cz-ring,z1=cz+ring;
  for(int x=x0;x<=x1;x++){drawWallCell(x,z0,sn,cs);drawWallCell(x,z1,sn,cs);}
  for(int z=z0+1;z<z1;z++){drawWallCell(x0,z,sn,cs);drawWallCell(x1,z,sn,cs);}
 }
#if CPU_WALL_COLUMNS && HW_FLOOR
 wallCover=0;
#endif
}
static ROM_CODE int tryDoorToggle(int cell){
 if(doorOpen(cell)){
  if((pz>>8)*80+(px>>8)==cell)return 0;
  for(int i=0;i<MONSTER_COUNT;i++){
   const Enemy*m=&enemies[i];
   if(m->health<=0)continue;
   if((m->z>>8)*80+(m->x>>8)==cell)return 0;
   if(m->state==WALK&&(m->toZ>>8)*80+(m->toX>>8)==cell)return 0;
  }
  for(int i=0;i<MAGIC_EFFECTS;i++){
   const MagicEffect*e=&magicEffects[i];
   if(e->spell==SPELL_GOLEM&&(e->z>>8)*80+(e->x>>8)==cell)return 0;
  }
 }
 openDoors[cell>>3]^=1<<(cell&7);
 audioPlay(doorOpen(cell)?AUDIO_DOOR_OPEN:AUDIO_DOOR_CLOSE,AUDIO_WORLD);
 floorCached=0;
 return 1;
}
static ROM_CODE int useDoor(void){
 int playerX=px>>8,playerZ=pz>>8,best=-1,bestScore=0;
 for(int z=playerZ-1;z<=playerZ+1;z++)for(int x=playerX-1;x<=playerX+1;x++){
  if((unsigned)x>=80||(unsigned)z>=80)continue;
  int cell=z*80+x;
  if(dungeonCells[cell]!=2)continue;
  if(doorAlongX(cell)?z==playerZ:x==playerX)continue;
  int score=distanceSq(px,pz,x*256+128,z*256+128);
  if(doorOpen(cell))score+=1024*1024;
  if(best<0||score<bestScore){best=cell;bestScore=score;}
 }
 if(best<0)return 0;
 if(!barrageRecovery&&(playerClass==1?findRangedTarget(1):meleeTarget())>=0)return 0;
 tryDoorToggle(best);
 return 1;
}
