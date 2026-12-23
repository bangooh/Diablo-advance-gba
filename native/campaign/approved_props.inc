#include "approved_props.h"
/* Small hot row loop executes in IWRAM; model selection stays in ROM. */
static __attribute__((noinline)) int approvedPropRow(int y,int left,int a,int b,int stepx,int b0,const u8*src,const u8*lut,int d){
 int hit=0;u16*depth=sceneDepth+y*240;
 for(int xx=a,u=a*stepx;xx<b;xx++,u+=stepx){
  int sx=(u>>16)-b0,col=(src[sx>>1]>>((sx&1)*4))&15,x=left+xx;
  if(col==15||d>=depth[x])continue;
  writePixel(x,y,lut[col]);depth[x]=d;hit=1;
 }
 return hit;
}
static ROM_CODE void drawApprovedProp(unsigned model,int x,int z,unsigned shade,int cut){
 int dx=x-px,dz=z-pz;Point foot=project(x,0,z);if(foot.d<WALL_NEAR)return;
 int hx=dx+(PROP_CAMERA_BACK*sine[yaw]>>8),hz=dz+(PROP_CAMERA_BACK*sine[(yaw+64)&255]>>8),reach=root(hx*hx+hz*hz),e=0;
 static const int edges[3]={488,781,1192};
 /* Rocks and well use one 44-degree bake at every distance. */
 if(model==2||model==3||model==9)e=2;
 else while(e<3&&PROP_CAMERA_RISE*1000>edges[e]*reach)e++;
 const ApprovedPropFrame*f=&approvedPropFrames[model*32+e*8+(((yaw+16)>>5)&7)];
 int depth=foot.d-approvedPropHeights[model]*CAMERA_PITCH_Y/(2*CAMERA_PITCH_UNIT);if(depth<WALL_NEAR)depth=WALL_NEAR;
 int scale=divi(4*CAMERA_FOCAL*256,CAMERA_FOCAL_UNIT*depth),w=f->w*scale>>8,h=f->h*scale>>8;
 int left=foot.x-(f->ax*scale>>8),top=foot.y-(f->ay*scale>>8);
 if(w<1||h<1||left>=240||left+w<=0||top>=VIEW_HEIGHT||top+h<=0)return;
 if(cut){WallVertex base=wallVertex(x,0,z,0,0),quad[4]={base,base,base,base};WallScreen bounds[4]={{left*256,top*256,0,0,0},{(left+w)*256,top*256,0,0,0},{(left+w)*256,(top+h)*256,0,0,0},{left*256,(top+h)*256,0,0,0}};if(wallHeroCut(quad,bounds,4))return;}
 const u8*lut=model==9?approvedWellLut[campaignWaterQuestState==1||campaignWaterQuestState==2]:approvedPropLut[inTown!=0][shade>15?15:shade];int stepx=divi(f->w*65536,w),stepy=divi(f->h*65536,h);
 int start=top<0?-top:0,end=top+h>VIEW_HEIGHT?VIEW_HEIGHT-top:h;setActorDepth(foot.d);
 int lastB0=-1,lastB1=-1,a=0,b=0;
 for(int yy=start,sy=start*stepy;yy<end;yy++,sy+=stepy){
  int r=sy>>16,b0=approvedPropBounds[f->bounds+r*2],b1=approvedPropBounds[f->bounds+r*2+1];
  if(b0!=lastB0||b1!=lastB1){
   a=divi((b0<<16)+stepx-1,stepx);b=divi((b1<<16)+stepx-1,stepx);
   if(left+a<0)a=-left;if(left+b>240)b=240-left;lastB0=b0;lastB1=b1;
  }
  if(a>=b)continue;
  const u8*src=approvedPropPixels+f->pixels+approvedPropRows[(f->bounds>>1)+r];int y=top+yy,d=actorRowDepth(y);
  if(approvedPropRow(y,left,a,b,stepx,b0,src,lut,d)){wallRowCovered[y]=1;terrainVisible=1;}
 }
 actorDepth=0;
}
static ROM_CODE int approvedTownBlocks(int x,int z,int radius){
 /* Native vegetation now uses source SOL cells in runtimeCells. Do not keep
  * invisible circular blockers from the replaced 3D approximations. */
 (void)x;(void)z;(void)radius;return 0;
}
