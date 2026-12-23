/* Below-ground faces may only be seen through the rectangular opening.
 * The floor renderer skips pixels already covered by geometry, so simply
 * drawing the full underground wall would expose it through solid ground.
 * These four planes pass through the camera eye and the opening edges. */
typedef struct {int x,z,eyeX,eyeZ,eyeY;} StairWell;
static ROM_CODE int wellPlane(StairVertex p,const StairWell*w,int edge){
 int coordinate=edge<2?p.x:p.z,eye=edge<2?w->eyeX:w->eyeZ;
 int bound=edge==0?w->x-DOWN_HALF_WIDTH:edge==1?w->x+DOWN_HALF_WIDTH:
           edge==2?w->z-DOWN_RUN:w->z-64;
 int distance=w->eyeY*(coordinate-bound)-p.y*(eye-bound);
 return edge&1?-distance:distance;
}
static ROM_CODE void wellPolygon(const StairVertex vertices[4],const StairWell*w,int shade,int material){
 StairVertex buffers[2][8];int count=4,current=0;
 for(int i=0;i<4;i++)buffers[0][i]=vertices[i];
 for(int edge=0;edge<4&&count>=3;edge++){
  StairVertex*src=buffers[current],*dst=buffers[current^1];int out=0;
  for(int i=0;i<count;i++){
   StairVertex a=src[i?i-1:count-1],b=src[i];
   int da=wellPlane(a,w,edge),db=wellPlane(b,w,edge);
   if((da<0&&db>0)||(da>0&&db<0)){
    int width=db-da;
    dst[out++]=(StairVertex){
     a.x+(int)((long long)(b.x-a.x)*-da/width),
     a.y+(int)((long long)(b.y-a.y)*-da/width),
     a.z+(int)((long long)(b.z-a.z)*-da/width),
     a.u+(int)((long long)(b.u-a.u)*-da/width),
     a.v+(int)((long long)(b.v-a.v)*-da/width)};
   }
   if(db>=0)dst[out++]=b;
  }
  count=out;current^=1;
 }
 if(count<3)return;
 StairVertex*p=buffers[current];
 if(count<=4){StairVertex q[4]={p[0],p[1],p[2],p[count-1]};stairPolygon(q,shade,material);}
 else for(int i=1;i<count-1;i++){StairVertex q[4]={p[0],p[i],p[i+1],p[i+1]};stairPolygon(q,shade,material);}
}
static ROM_CODE void wellTop(const StairWell*w,int z0,int z1,int y,int shade,int material){
 StairVertex p[4]={{w->x-DOWN_HALF_WIDTH,y,z0,0,0},{w->x+DOWN_HALF_WIDTH,y,z0,32,0},
                   {w->x+DOWN_HALF_WIDTH,y,z1,32,80},{w->x-DOWN_HALF_WIDTH,y,z1,0,80}};
 wellPolygon(p,w,shade,material);
}
static ROM_CODE void wellSurface(const StairWell*w,int x0,int z0,int x1,int z1,int low,int high,int shade){
 StairVertex p[4]={{x0,low,z0,0,80},{x1,low,z1,32,80},{x1,high,z1,32,0},{x0,high,z0,0,0}};
 wellPolygon(p,w,shade,17);
}
static ROM_CODE void drawDownStairwell(int x,int z,int shade){
 const int norm=CAMERA_EYE_NORM;
 const int back=(CAMERA_ACTIVE_DEPTH*CAMERA_PITCH_Z*CAMERA_PITCH_UNIT+norm/2)/norm;
 const int height=(CAMERA_ACTIVE_DEPTH*CAMERA_PITCH_Y*CAMERA_PITCH_UNIT+norm/2)/norm;
 StairWell well={x,z,px-((sine[yaw]*back)>>8),pz-((sine[(yaw+64)&255]*back)>>8),height};
 int side=shade<12?shade+3:15;
 wellTop(&well,z-DOWN_RUN,z-64,-320,side,19);
 wellSurface(&well,x-DOWN_HALF_WIDTH,z-DOWN_RUN,x-DOWN_HALF_WIDTH,z-64,-320,0,side);
 wellSurface(&well,x+DOWN_HALF_WIDTH,z-64,x+DOWN_HALF_WIDTH,z-DOWN_RUN,-320,0,side);
 wellSurface(&well,x-DOWN_HALF_WIDTH,z-DOWN_RUN,x+DOWN_HALF_WIDTH,z-DOWN_RUN,-320,0,side);
 for(int i=0;i<8;i++){
  int front=z-64-i*80,back=front-80,top=-24-i*36;
  wellTop(&well,back,front,top,shade,18);
  wellSurface(&well,x-DOWN_HALF_WIDTH,front,x+DOWN_HALF_WIDTH,front,top,i?top+36:0,side);
 }
}
