/* Apply the same foreground wall row to each stair face before projection.
 * Large stair walls can straddle that row; clipping preserves the far portion. */
typedef struct {int x,y,z,u,v;} StairVertex;
/* IWRAM in the half-width build; the full-width build has no room left. */
/* ARM helper: the 64-bit division routine returns with pop {pc}, which
 * cannot return to Thumb code on the ARMv4T, so Thumb callers go through
 * this function instead. */
static ROM_CODE int stairLerp(int d,int da,int width){return (int)((long long)d*-da/width);}
static FULL_WIDTH_ROM_CODE __attribute__((target("thumb"))) void stairPolygon(const StairVertex vertices[4],int shade,int material){
 WallVertex bounds[4];
 for(int i=0;i<4;i++)bounds[i]=wallVertex(vertices[i].x,vertices[i].y,vertices[i].z,vertices[i].u,vertices[i].v);
 if(wallOutside(bounds))return;
 StairVertex clipped[6];int count=0,crossed=0;
 if(cutRowActive){
  int limit=(cutRow+1)*256+2;
  for(int i=0;i<4;i++){
   StairVertex a=vertices[(i+3)&3],b=vertices[i];
   int da=a.x*cutX+a.z*cutZ-limit,db=b.x*cutX+b.z*cutZ-limit;
   if((da<0)!=(db<0)){
    int width=db-da;StairVertex q={
     a.x+stairLerp(b.x-a.x,da,width),a.y+stairLerp(b.y-a.y,da,width),
     a.z+stairLerp(b.z-a.z,da,width),a.u+stairLerp(b.u-a.u,da,width),
     a.v+stairLerp(b.v-a.v,da,width)};
    clipped[count++]=q;crossed=1;
   }
   if(db>=0)clipped[count++]=b;
  }
 }
 /* Unclipped faces are the projected bounds, already known to be inside. */
 if(!crossed&&(!cutRowActive||count==4)){wallPolygon(bounds,masonryTextures[material][shade],1);return;}
 if(count<3)return;
 WallVertex p[6];for(int i=0;i<count;i++)p[i]=wallVertex(clipped[i].x,clipped[i].y,clipped[i].z,clipped[i].u,clipped[i].v);
 /* Homogeneous frustum rejection avoids divisions for the many small
  * off-screen treads. The one-pixel margin preserves raster edge rounding. */
 int outside=31;
 for(int i=0;i<count;i++){
  int sx=p[i].side*CAMERA_FOCAL,sy=p[i].rise*CAMERA_FOCAL,d=p[i].d*CAMERA_FOCAL_UNIT;
  int mask=(p[i].d<WALL_NEAR?1:0)|(sx<-(CAMERA_CENTER_X+1)*d?2:0)|
   (sx>(241-CAMERA_CENTER_X)*d?4:0)|(sy>(GROUND_Y+1)*d?8:0)|
   (sy<(GROUND_Y-VIEW_HEIGHT-1)*d?16:0);
  outside&=mask;
 }
 if(outside)return;
 if(count<=4){WallVertex q[4]={p[0],p[1],p[2],p[count-1]};wallPolygon(q,masonryTextures[material][shade],1);}
 else for(int i=1;i<count-1;i++){WallVertex q[4]={p[0],p[i],p[i+1],p[i+1]};wallPolygon(q,masonryTextures[material][shade],1);}
}
static ROM_CODE void stairTop(int x0,int z0,int x1,int z1,int y,int shade,int material){
 StairVertex p[4]={{x0,y,z0,0,0},{x1,y,z0,32,0},{x1,y,z1,32,80},{x0,y,z1,0,80}};
 stairPolygon(p,shade,material);
}
static ROM_CODE void stairSurface(int x0,int z0,int x1,int z1,int low,int high,int shade,int material){
 StairVertex p[4]={{x0,low,z0,0,80},{x1,low,z1,32,80},{x1,high,z1,32,0},{x0,high,z0,0,0}};
 stairPolygon(p,shade,material);
}
