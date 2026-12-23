/* The native fire head remains a billboard. Its original trailing pixels lie
 * on the horizontal flight plane, so length/width/depth respond to camera pitch.
 * The projected box limits work. Exact per-row U/V clipping handles its edges. */
#include "fireflight_assets.h"
static ROM_CODE void fireTrailBounds(const Projectile*p,const FireFlightFrame*f,int*b){
 int sn=sine[p->heading],cs=sine[(p->heading+64)&255],cx,cy;
 int minx=240,maxx=0,miny=VIEW_HEIGHT,maxy=0;
 for(int k=0;k<4;k++){
  int dx=((k&1)?f->w*256:0)-f->cx,dy=((k&2)?f->h*256:0)-f->cy;
  int u=((((dx*f->by-dy*f->bx)>>8)*49)/10),t=((((dx*f->bx+dy*f->by)>>8)*49)/10);
  int wx=(p->x+((u*cs-t*sn)>>8))>>8,wz=(p->z+((-u*sn-t*cs)>>8))>>8;
  int rx=wx-px,rz=wz-pz,ys=sine[yaw],yc=sine[(yaw+64)&255];
  int side=(rx*yc-rz*ys)>>8,fw=(rx*ys+rz*yc)>>8,dep=cameraDepthUnclamped(fw,p->height);
  if(dep<256){
   /* Projected corners cannot bound the visible plane near the camera. */
   b[0]=0;b[1]=240;b[2]=0;b[3]=VIEW_HEIGHT;
   return;
  }
  cx=CAMERA_CENTER_X+cameraScreenOffset(side,dep);cy=GROUND_Y-cameraScreenOffset(cameraRise(fw,p->height),dep);
  if(cx<minx)minx=cx;if(cx>maxx)maxx=cx;if(cy<miny)miny=cy;if(cy>maxy)maxy=cy;
 }
 minx-=3;maxx+=4;miny-=3;maxy+=4;if(minx<0)minx=0;if(maxx>240)maxx=240;if(miny<0)miny=0;if(maxy>VIEW_HEIGHT)maxy=VIEW_HEIGHT;
 b[0]=minx;b[1]=maxx;b[2]=miny;b[3]=maxy;
}
/* Clip a linear texture coordinate to its valid texels before rasterizing.
 * Called only for a row crossing an edge; interior rows need no division. */
static ROM_CODE void fireClipAxis(int value,int step,int limit,int *begin,int *end){
 int lo=*begin,hi=*end;
 if(lo>=hi)return;
 int first=value+lo*step,last=value+(hi-1)*step;
 if((unsigned)first<(unsigned)limit&&(unsigned)last<(unsigned)limit)return;
 if(!step){*end=lo;return;}
 if(step>0){
  if(first>=limit||last<0){*end=lo;return;}
  if(first<0)lo+=divi(-first-1,step)+1;
  if(last>=limit)hi-=divi(last-limit,step)+1;
 }else{
  int delta=-step;
  if(first<0||last>=limit){*end=lo;return;}
  if(first>=limit)lo+=divi(first-limit,delta)+1;
  if(last<0)hi-=divi(-last-1,delta)+1;
 }
 *begin=lo;*end=hi;
}
static FULL_WIDTH_ROM_CODE __attribute__((noinline)) void drawFireTrail(const Projectile*p,const FireFlightFrame*f){
 int box[4];fireTrailBounds(p,f,box);if(box[0]>=box[1]||box[2]>=box[3])return;
 int relative=(p->heading-yaw)&255,sn=sine[relative],cs=sine[(relative+64)&255];
 int us=(((f->by*cs-f->bx*sn)*10)/49),vs=(((-f->bx*cs-f->by*sn)*10)/49);
 int uf=(((-f->by*sn-f->bx*cs)*10)/49),vf=(((f->bx*sn-f->by*cs)*10)/49);
 int dx=p->x-px*256,dz=p->z-pz*256,ys=sine[yaw],yc=sine[(yaw+64)&255];
 int centerSide=(int)(((long long)dx*yc-(long long)dz*ys)>>8),centerFw=(int)(((long long)dx*ys+(long long)dz*yc)>>8);
 const u8*tex=fireFlightPixels+f->tail;
 for(int y=box[2];y<box[3];y++){
  int begin=box[0],end=box[1];
  int Y=GROUND_Y-y,denom=planeDenominator(Y);
  if(denom<=0)continue;
  int fw=planeForward(Y,p->height,denom);
  int depth=cameraDepthUnclamped(fw,p->height);if(depth<64)continue;
  int side=cameraScreenRay(-CAMERA_CENTER_X*depth*256)-centerSide,forward=fw*256-centerFw;
  int u=(f->cx<<8)+(int)(((long long)side*us+(long long)forward*uf)>>8);
  int v=(f->cy<<8)+(int)(((long long)side*vs+(long long)forward*vf)>>8);
  int du=cameraScreenRay(depth*us),dv=cameraScreenRay(depth*vs);u+=begin*du;v+=begin*dv;
  int first=0,last=end-begin;
  fireClipAxis(u,du,f->w<<16,&first,&last);
  fireClipAxis(v,dv,f->h<<16,&first,&last);
  if(first>=last)continue;
  end=begin+last;begin+=first;u+=first*du;v+=first*dv;
  /* Both texture axes were intersected with the same half-open span. */
  const u16*wall=terrainVisible?DEPTH_ROW(y):0;
  int stride=f->w;
  for(int x=begin;x<end;x++,u+=du,v+=dv){
   int sx=u>>16,sy=v>>16;
   int color=tex[sy*stride+sx];if(color==255||(wall&&depth>=wall[x]))continue;
   writePixel(x,y,shades[0][color]);
  }
 }
}
static FULL_WIDTH_ROM_CODE void drawFireFlight(const Projectile*p,int frame){
 const FireFlightFrame*f=&fireFlightFrames[frame-FIRE_FIRST];Point point=project(p->x/256,p->height,p->z/256);
 int scale=spriteScale(point.d),w=(f->hw*scale)>>8,h=(f->hh*scale)>>8;
 /* Scale the full native canvas around its existing anchor. Intersect the
  * resulting head position with the flight plane to attach the ground-parallel trail. */
 int headX=point.x+(((f->cx-f->hax)*scale)>>16),headY=point.y+(((f->cy-f->hay)*scale)>>16);
 int Y=GROUND_Y-headY,denom=planeDenominator(Y);
 if(denom>0){
  int fw=planeForward(Y,p->height,denom);
  int depth=cameraDepthUnclamped(fw,p->height),side=cameraScreenRay((headX-CAMERA_CENTER_X)*depth);
  int sn=sine[yaw],cs=sine[(yaw+64)&255];Projectile trail={0};
  trail.x=(px*256+side*cs+fw*sn);trail.z=(pz*256+fw*cs-side*sn);
  trail.heading=p->heading;trail.height=p->height;drawFireTrail(&trail,f);
 }
 blitBounded(fireFlightPixels+f->head,f->hw,f->hh,point.x-((f->hax*scale)>>16),point.y-((f->hay*scale)>>16),w,h,0,0,fireFlightBounds+f->bounds);
}
