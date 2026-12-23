#include "quest_props.h"
/* Ground objects retain their source isometric pixels, but lie on y=0.
 * Source projection: u=(worldX-worldZ)/8, v=(worldX+worldZ)/16.
 * Inverse rays are computed per row; the inner loop only adds and shifts. */
static ROM_CODE void drawQuestGround(const WorldProp*p,unsigned model,unsigned opened){
 const QuestPropFrame*f=&questPropFrames[model*2+(opened!=0)];
 int distance=distanceSq(px,pz,p->x,p->z);if(distance>=VISIBILITY_RADIUS_SQ||!clearShot(px,pz,p->x,p->z))return;
 int x0=240,x1=0,y0=VIEW_HEIGHT,y1=0,near=0;
 for(int j=0;j<4;j++){
  int u=(j&1)?(f->w+1)/2:-f->w/2,v=(j&2)?(f->h+1)/2:-f->h/2;
  Point q=project(p->x+4*u+8*v,0,p->z-4*u+8*v);if(q.d<WALL_NEAR)near=1;
  if(q.x<x0)x0=q.x;if(q.x>x1)x1=q.x;if(q.y<y0)y0=q.y;if(q.y>y1)y1=q.y;
 }
 if(near){x0=y0=0;x1=239;y1=VIEW_HEIGHT-1;}
 if(x0<0)x0=0;if(x1>239)x1=239;if(y0<0)y0=0;if(y1>=VIEW_HEIGHT)y1=VIEW_HEIGHT-1;
 int sn=sine[yaw],cs=sine[(yaw+64)&255],shade=divi(root(distance)*15,VISIBILITY_RADIUS);
 const u8*img=questPropPixels+f->offset;
 for(int y=y0;y<=y1;y++){
  int den=planeDenominator(GROUND_Y-y);if(den<=0)continue;
  int forward=planeForward(GROUND_Y-y,0,den),depth=cameraDepthUnclamped(forward,0);if(depth<WALL_NEAR||depth>4096)continue;
  int side=cameraScreenRay((x0-CAMERA_CENTER_X)*depth),step=divi(depth*CAMERA_FOCAL_UNIT*256,CAMERA_FOCAL);
  int wx=(px-p->x)*256+forward*sn+side*cs,wz=(pz-p->z)*256+forward*cs-side*sn;
  int sx=step*cs>>8,sz=-(step*sn>>8),hit=0;
  for(int x=x0;x<=x1;x++,wx+=sx,wz+=sz){
   int u=((wx-wz)>>11)+f->w/2,v=((wx+wz)>>12)+f->h/2;
   if((unsigned)u>=f->w||(unsigned)v>=f->h||depth>=sceneDepth[y*240+x])continue;
   unsigned col=img[v*f->w+u];if(col==255)continue;
   col=shades[shade][col];writePixel(x,y,col?col:167);sceneDepth[y*240+x]=depth;hit=1;
  }
  if(hit){wallRowCovered[y]=1;terrainVisible=1;}
 }
}
static ROM_CODE void drawPropImage(const WorldProp*p,const QuestPropFrame*f,const u8*img,int darken){
 int d=distanceSq(px,pz,p->x,p->z);if(d>=VISIBILITY_RADIUS_SQ||!clearShot(px,pz,p->x,p->z))return;
 Point foot=project(p->x,0,p->z);if(foot.d<WALL_NEAR)return;
 int scale=spriteScale(foot.d),w=f->w*scale>>8,h=f->h*scale>>8;
 int left=foot.x-(f->ax*scale>>8),top=foot.y-(f->ay*scale>>8);
 if(w<1||h<1||left>=240||left+w<=0||top>=VIEW_HEIGHT||top+h<=0)return;
 int shade=divi(root(d)*15,VISIBILITY_RADIUS),sx=divi(f->w*65536,w),sy=divi(f->h*65536,h);
 int x0=left<0?-left:0,x1=left+w>240?240-left:w,y0=top<0?-top:0,y1=top+h>VIEW_HEIGHT?VIEW_HEIGHT-top:h;
 shade+=darken;if(shade>15)shade=15;
#if CAMERA_OCCLUSION_HIDE
 if(!inTown&&foot.d<CAMERA_ACTIVE_DEPTH-36){
  static const signed char probes[7][2]={{0,-8},{0,-30},{0,-52},{-9,-20},{9,-20},{-9,-42},{9,-42}};
  for(int i=0;i<7;i++){
   int xx=CAMERA_CENTER_X+probes[i][0]-left,yy=GROUND_Y+probes[i][1]-top;
   if((unsigned)xx<(unsigned)w&&(unsigned)yy<(unsigned)h&&img[(yy*sy>>16)*f->w+(xx*sx>>16)]!=255){
    if(!cameraHideCell(p->x>>8,p->z>>8))cameraHiddenObjects++;
    cameraHideMark(p->x>>8,p->z>>8);return;
   }
  }
 }
#endif
 setActorDepth(foot.d);
 for(int y=y0;y<y1;y++)if(propSpriteRow(fb+(top+y)*120,sceneDepth+(top+y)*240,img+(y*sy>>16)*f->w,shades[shade],left+x0,left+x1,x0*sx,sx,actorRowDepth(top+y))){wallRowCovered[top+y]=1;terrainVisible=1;}
 actorDepth=0;
}

static ROM_CODE void drawQuestObject(const WorldProp*p,unsigned model,unsigned opened){
 const QuestPropFrame*f=&questPropFrames[model*2+(opened!=0)];
 drawPropImage(p,f,questPropPixels+f->offset,0);
}

/* Quest furniture is fixed to the floor. Only submit the two sides facing
 * the actual camera, plus the cap. The material indices are the same wood,
 * brass, dark iron and stone used by the stairs, switches and braziers. */
static ROM_CODE void questBlock(int x,int z,int w,int l,int bottom,int top,int shade,int material){
 int cx=px-(PROP_CAMERA_BACK*sine[yaw]>>8),cz=pz-(PROP_CAMERA_BACK*sine[(yaw+64)&255]>>8);
 int x0=x-w,x1=x+w,z0=z-l,z1=z+l;
 int side=shade<13?shade+2:15;
 if(cx<x0)propSurface(x0,z1,x0,z0,bottom,top,side,material);
 if(cx>x1)propSurface(x1,z0,x1,z1,bottom,top,side,material);
 if(cz<z0)propSurface(x1,z0,x0,z0,bottom,top,shade,material);
 if(cz>z1)propSurface(x0,z1,x1,z1,bottom,top,shade,material);
 propTop(x0,z0,x1,z1,top,shade,material);
}
/* One palette sample for each inlaid stone. Constant (0,0) texture
 * coordinates let the normal clipped, depth-tested cap share the shade LUT. */
static ROM_CODE void questStone(int x,int z,int shade,int filled){
 WallVertex cap[4]={wallVertex(x-14,102,z,0,0),wallVertex(x,102,z-17,0,0),
                    wallVertex(x+14,102,z,0,0),wallVertex(x,102,z+17,0,0)};
 wallPolygon(cap,&shades[shade][filled?119:143],1);
}
static ROM_CODE void drawQuestFurniture(const WorldProp*p,int spent,int shade){
 int x=p->x,z=p->z,kind=p->kind;
 if(kind==PROP_ARMOR_STAND)kind=PROP_WAR_ARMOR;
 else if(kind==PROP_WEAPON_RACK)kind=PROP_WAR_WEAPON;
 if(kind==PROP_VALOR_PEDESTAL){
  questBlock(x,z,50,47,0,16,shade,17);
  questBlock(x,z,32,30,16,78,shade,3);
  questBlock(x,z,58,49,78,98,shade,18);
  /* Reading the book sets stage one. Each later stage fills one socket. */
  for(int n=0;n<3;n++)questStone(x+(n-1)*34,z+(n==1?18:-12),shade,campaignQuests.stage[9]>n+1);
 }else if(kind==PROP_ZHAR_SHELF){
  questBlock(x,z,58,20,0,164,shade,4);
  for(int h=8;h<=158;h+=50)questBlock(x,z,63,31,h,h+9,shade,15);
  if(!spent)questBlock(x+21,z,12,25,67,108,shade,5);
 }else if(kind==PROP_WAR_ARMOR||kind==PROP_WAR_WEAPON){
  questBlock(x,z,48,30,0,14,shade,4);
  questBlock(x,z,8,8,14,147,shade,4);
  questBlock(x,z,51,10,118,130,shade,4);
  if(spent)return;
  if(kind==PROP_WAR_ARMOR){
   questBlock(x,z,30,20,65,100,shade,14);
   questBlock(x,z,38,24,100,137,shade,18);
   questBlock(x,z,52,21,125,142,shade,16);
   questBlock(x,z,17,14,142,151,shade,5);
  }else{
   for(int side=-1;side<=1;side+=2){
    int ax=x+side*28;
    questBlock(ax,z,7,5,14,124,shade,18);
    questBlock(ax,z,21,12,124,134,shade,5);
    questBlock(ax,z,5,5,134,167,shade,15);
   }
  }
 }else{
  /* Lectern with a closed volume or two leaves separated by the binding. */
  int material=kind==PROP_WARLORD_BOOK?15:kind==PROP_BLIND_BOOK?3:4;
  questBlock(x,z,36,32,0,14,shade,material);
  questBlock(x,z,16,16,14,104,shade,material);
  questBlock(x,z,56,40,104,117,shade,material);
  if(spent){
   questBlock(x-24,z,21,34,117,125,shade,5);
   questBlock(x+24,z,21,34,117,125,shade,5);
  }else{
   questBlock(x,z,24,34,117,132,shade,5);
   questBlock(x,z,25,6,132,136,shade,15);
  }
 }
}
