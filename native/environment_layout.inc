/* Native L1 staircase footprints, in world coordinates (one walk tile = 256).
 * The actor remains on the ground landing and uses A to travel between floors. */
enum { UP_RADIUS=384, UP_HALF_WIDTH=184, UP_RUN=770, UP_RISE=560,
       DOWN_HALF_WIDTH=224, DOWN_RUN=704, STAIR_WALL=96,
       LAMP_BOWL_HEIGHT=276 };
static int upStairX(void){return dungeonSpawnX-256;}
static int upStairZ(void){return dungeonSpawnZ-384;}
static int downStairX(void){return dungeonDownX*256+128;}
static int downStairZ(void){return dungeonDownZ*256+128;}
static int rectContains(int x,int z,int x0,int z0,int x1,int z1,int radius){
 return x>x0-radius&&x<x1+radius&&z>z0-radius&&z<z1+radius;
}
static ROM_CODE int environmentBlocks(int x,int z,int radius){
 if(inTown||campaignArtFloor()>=4)return 0; /* Native SOL owns regional stair geometry. */
 int dx=x-upStairX(),dz=z-upStairZ(),r=UP_RADIUS+radius;
 if(dz>=-radius&&dx*dx+dz*dz<r*r)return 1;
 if(rectContains(dx,dz,-UP_HALF_WIDTH-STAIR_WALL,-UP_RUN,UP_HALF_WIDTH+STAIR_WALL,0,radius))return 1;
 /* Flanking masonry wings follow the source's two arched wall bays. */
 if(rectContains(dx,dz,-640,-128,-UP_HALF_WIDTH,0,radius)||
    rectContains(dx,dz,UP_HALF_WIDTH,-128,640,0,radius))return 1;
 dx=x-downStairX();dz=z-downStairZ();
 /* The first 64 units are a level landing: the existing travel trigger and
  * a returning hero remain outside the stairwell and its blocking walls. */
 return rectContains(dx,dz,-DOWN_HALF_WIDTH-STAIR_WALL,-DOWN_RUN-STAIR_WALL,
                      DOWN_HALF_WIDTH+STAIR_WALL,-64,radius);
}
static int replacedEnvironmentPiece(int piece){
 return !inTown&&campaignArtFloor()<4&&((piece>=106&&piece<=143)||(piece>=270&&piece<=277));
}
