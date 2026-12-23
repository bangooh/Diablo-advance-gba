#if !(HW_FLOOR && CAMPAIGN_NATIVE)
const u8 *wallRawShadeLut FAST_DATA;
#endif
/* Texture mapping of convex world surfaces. Clip before division, then
 * march (1/depth,u/depth,v/depth) across one span per row. */
static int wallKeepFacade; /* Town facades do not disappear near the hero. */
static int wallKeepDetail; /* Doors opt out of distance-based 2x2 sampling. */

#ifndef CPU_WALL_COLUMNS
#define CPU_WALL_COLUMNS 0
#endif
#ifndef DOOR_EMPTY_SKIP
#define DOOR_EMPTY_SKIP 1
#endif
#if DOOR_EMPTY_SKIP
static int wallDoorFrame,wallDoorRowEnd;

#else
#define wallDoorFrame 0
#define wallDoorRowEnd 0
#endif

enum { WALL_NEAR=64, WALL_INV=1<<24, WALL_BLOCK=16 };
typedef struct {int side,rise,d,u,v;} WallVertex;
typedef struct {int x,y,w,u,v;} WallScreen;
/* Pixel loops need only perspective attributes, not screen coordinates. */
typedef struct {int w,u,v;} WallSpan;
typedef struct {int first,last;WallScreen p,step;} WallEdge;

/* Foreground faces that overlap the hero are cut across their entire width,
 * not punched out around individual sprite pixels. Keep the low screen-space
 * base; omitted rows never write color OR depth. Applies to masonry, doors,
 * and stair/prop surfaces through their shared rasterizer. */
#ifndef HERO_WALL_CUTAWAY
#define HERO_WALL_CUTAWAY 0
#endif
static ROM_CODE int wallHeroCut(const WallVertex vertices[4],const WallScreen *screen,int count){
 if((!HERO_WALL_CUTAWAY&&!CAMERA_OCCLUSION_HIDE)||wallKeepFacade)return 0;
#if CAMERA_OCCLUSION_HIDE
 if(inTown)return 0;
#endif
 int forwardSum=0;
 for(int i=0;i<4;i++){
  int forward=vertices[i].rise*CAMERA_PITCH_Y+
   (vertices[i].d-CAMERA_ACTIVE_DEPTH)*CAMERA_PITCH_Z;
  /* A surface entirely beyond the player must still occlude distant actors. */
#if CAMERA_OCCLUSION_HIDE && CAMERA_UPRIGHT_WALLS
  forwardSum+=(vertices[i].d-CAMERA_ACTIVE_DEPTH)*CAMERA_PITCH_UNIT*CAMERA_PITCH_UNIT/CAMERA_PITCH_Z;
#else
  forwardSum+=forward;
#endif
 }
 if(forwardSum>=-48*CAMERA_PITCH_UNIT*4)return 0;
 int left=0x7fffffff,right=-0x7fffffff,top=0x7fffffff,bottom=-0x7fffffff;
 for(int i=0;i<count;i++){
  if(screen[i].x<left)left=screen[i].x;
  if(screen[i].x>right)right=screen[i].x;
  if(screen[i].y<top)top=screen[i].y;
  if(screen[i].y>bottom)bottom=screen[i].y;
 }
 if(!(left<(CAMERA_CENTER_X+22)*256&&right>(CAMERA_CENTER_X-22)*256&&
  top<(GROUND_Y+2)*256&&bottom>(GROUND_Y-60)*256))return 0;
 /* The bounds only say the face is near the hero on screen; a long side
  * wall's bounds overlap the hero without covering it. Cut only a face
  * that covers a point of the hero's body. */
 static const signed char probe[][2]={{0,-8},{0,-30},{0,-52},{-9,-20},{9,-20},{-9,-42},{9,-42}};
 for(int k=0;k<(int)(sizeof probe/sizeof probe[0]);k++){
  const int qx=(CAMERA_CENTER_X+probe[k][0])*256,qy=(GROUND_Y+probe[k][1])*256;
  int positive=0,negative=0;
  for(int i=0;i<count;i++){
   const WallScreen*a=&screen[i],*b=&screen[i+1==count?0:i+1];
   const long long cross=(long long)(b->x-a->x)*(qy-a->y)-(long long)(b->y-a->y)*(qx-a->x);
   if(cross>0)positive=1;else if(cross<0)negative=1;
   if(positive&&negative)break;
  }
  if(!(positive&&negative))return 1;
 }
 return 0;
}

/* The reciprocal is shared by both texture axes and depth. The table
 * normalizes the denominator to [256,512) and interpolates its low bits. */
static const u16 wallReciprocal[257]={
 32768,32513,32260,32009,31760,31513,31267,31024,30782,30542,30304,30068,
 29834,29601,29370,29141,28913,28687,28463,28240,28019,27800,27582,27365,
 27151,26937,26726,26515,26307,26099,25894,25689,25486,25285,25084,24886,
 24688,24492,24297,24104,23912,23721,23531,23343,23156,22970,22786,22602,
 22420,22239,22060,21881,21703,21527,21352,21178,21005,20833,20663,20493,
 20324,20157,19991,19825,19661,19497,19335,19174,19014,18854,18696,18538,
 18382,18227,18072,17918,17766,17614,17463,17313,17164,17016,16869,16722,
 16577,16432,16288,16145,16003,15862,15721,15581,15442,15304,15167,15030,
 14895,14760,14625,14492,14359,14227,14096,13965,13835,13706,13578,13450,
 13323,13197,13071,12946,12822,12699,12576,12454,12332,12211,12091,11971,
 11852,11734,11616,11499,11383,11267,11151,11037,10923,10809,10696,10584,
 10472,10361,10251,10140,10031,9922,9814,9706,9599,9492,9386,9280,
 9175,9070,8966,8863,8760,8657,8555,8454,8353,8252,8152,8052,
 7953,7855,7757,7659,7562,7465,7369,7273,7178,7083,6988,6894,
 6801,6708,6615,6523,6431,6340,6249,6158,6068,5978,5889,5800,
 5712,5624,5536,5449,5362,5276,5190,5104,5019,4934,4849,4765,
 4681,4598,4515,4432,4350,4268,4186,4105,4024,3944,3863,3784,
 3704,3625,3546,3468,3390,3312,3235,3158,3081,3004,2928,2852,
 2777,2702,2627,2552,2478,2404,2331,2258,2185,2112,2040,1967,
 1896,1824,1753,1682,1612,1541,1471,1401,1332,1263,1194,1125,
 1057,989,921,854,786,719,653,586,520,454,389,323,
 258,193,129,64,0,
};
#if WALL_RECIPROCAL_TABLE
#include "build/wall-reciprocal-limit.h"
extern const unsigned wallReciprocalFast[WALL_RECIPROCAL_LIMIT-256];
#endif
#if WALL_RECIPROCAL_TABLE
static ROM_CODE int wallReciprocalFallback(int denominator,int*shift){
#else
static inline int wallReciprocalQ(int denominator,int*shift){
#endif
 /* The upper native range is the exact midpoint of adjacent half-range
  * entries. Their inverses have two spare low bits, so no precision is lost. */
#if CAMPAIGN_NATIVE && WALL_RECIPROCAL_TABLE
 if((unsigned)(denominator-32768)<31232u){
  unsigned half=(unsigned)denominator>>1;
  unsigned a=wallReciprocalFast[half-256]&0x1ffffffu;
  if(denominator&1){unsigned b=wallReciprocalFast[half-255]&0x1ffffffu;a=(a+b)>>1;}
  *shift=7;return a;
 }
#endif
 unsigned w=denominator;
 int bits=0;
 if(w>=0x1000000){w>>=16;bits=16;}
 if(w>=65536){w>>=8;bits+=8;}
 if(w>=4096){w>>=4;bits+=4;}
 if(w>=1024){w>>=2;bits+=2;}
 if(w>=512){w>>=1;bits++;}
 if(w<256){*shift=0;return divi(1<<29,denominator)*8u;}
 unsigned index=w-256;
 unsigned fraction=((unsigned)denominator<<8>>bits)&255;
 int a=wallReciprocal[index],b=wallReciprocal[index+1];
 *shift=bits;
 return ((a+32768)<<8)-(a-b)*fraction;
}
#if WALL_RECIPROCAL_TABLE
static inline int wallReciprocalQ(int denominator,int*shift){
 if((unsigned)(denominator-256)<WALL_RECIPROCAL_LIMIT-256){
  unsigned packed=wallReciprocalFast[denominator-256];
  *shift=packed>>25;return packed&0x1ffffff;
 }
 return wallReciprocalFallback(denominator,shift);
}
#endif
static inline int wallRatio(int numerator,int inverse,int shift){
 return (int)(((long long)numerator*inverse)>>(21+shift));
}
/* Two wallRatio results sharing one shift: the 64-bit products are shifted
 * by 21+shift with a single branch (same results). */
static inline void wallRatio2(int a,int b,int inverse,int shift,int*ra,int*rb){
 const long long pa=(long long)a*inverse,pb=(long long)b*inverse;
 const int s=21+shift;
 if(s<32){
  *ra=(int)(((unsigned)pa>>s)|((unsigned)(pa>>32)<<(32-s)));
  *rb=(int)(((unsigned)pb>>s)|((unsigned)(pb>>32)<<(32-s)));
 }else{*ra=(int)((int)(pa>>32)>>(s-32));*rb=(int)((int)(pb>>32)>>(s-32));}
}

static WallScreen wallGradient(WallScreen a,WallScreen b,int width){
 int shift;
 int inv;
 if(width<256)inv=divi(1<<28,width);
 else{int inverse=wallReciprocalQ(width,&shift);inv=inverse>>(shift+4);}
 WallScreen step={
  (int)(((long long)(b.x-a.x)*inv)>>20),0,
  (int)(((long long)(b.w-a.w)*inv)>>20),
  (int)(((long long)(b.u-a.u)*inv)>>20),
  (int)(((long long)(b.v-a.v)*inv)>>20)
 };
 return step;
}
static int wallFraction(int n,int frac){
 return (int)(((long long)n*frac)>>8);
}
static WallVertex wallVertex(int x,int height,int z,int u,int v){
 int dx=x-px,dz=z-pz,sn=sine[yaw],cs=sine[(yaw+64)&255];
 int forward=(dx*sn+dz*cs)>>8;
 WallVertex p={(dx*cs-dz*sn)>>8,cameraRise(forward,height),
  cameraDepthUnclamped(forward,height),u*32,v*32};
 return p;
}
static ROM_CODE WallVertex wallNearPoint(WallVertex low,WallVertex high){
 int step=WALL_NEAR-low.d,width=high.d-low.d;
 WallVertex p={low.side+divi((high.side-low.side)*step,width),
  low.rise+divi((high.rise-low.rise)*step,width),WALL_NEAR,
  low.u+divi((high.u-low.u)*step,width),low.v+divi((high.v-low.v)*step,width)};
 return p;
}
static FULL_WIDTH_ROM_CODE WallScreen wallInterpolate(WallScreen a,WallScreen b,int offset,int width){
 int shift,inv=wallReciprocalQ(width,&shift);
 int fraction=(int)(((long long)offset*inv)>>(16+shift));
 WallScreen p={a.x+(int)(((long long)(b.x-a.x)*fraction)>>16),0,
 a.w+(int)(((long long)(b.w-a.w)*fraction)>>16),
 a.u+(int)(((long long)(b.u-a.u)*fraction)>>16),
 a.v+(int)(((long long)(b.v-a.v)*fraction)>>16)};return p;
}
static int wallPixel(int coord){return (coord+127)>>8;}

/* Exact signed division for raster tails 1..16: reciprocal multiply and
 * one correction replace three BIOS SWIs per short span. */
static inline int wallSmallDivide(int value,int divisor){
 static const unsigned inverse[17]={0,0,2147483648u,1431655766u,1073741824u,858993460u,715827883u,613566757u,536870912u,477218589u,429496730u,390451573u,357913942u,330382100u,306783379u,286331154u,268435456u};
 if(divisor==1)return value;
 unsigned magnitude=value<0?0u-(unsigned)value:(unsigned)value;
 unsigned q=(unsigned)(((unsigned long long)magnitude*inverse[divisor])>>32);
 if((unsigned long long)q*(unsigned)divisor>magnitude)q--;
 return value<0?-(int)q:(int)q;
}
static int wallTextureWrap;
static int wallTownOcclusion;
/* Full-width GBA builds draw opaque wall blocks with wall_span.s. */
#if !defined(HOST_TEST) && TERRAIN_XSTEP == 1
#define WALL_SPAN_ASM 1
int wallSpanAsm(u8*out,u16*depth,const u8*tex,unsigned uv,int duv,int z,int dz,int count);
int wallDualSpanAsm(u16*out,u16*depth,const u8*tex,unsigned uv,int duv,int z,int dz,int count);
int wallDualSpanAsmKeyed(u16*out,u16*depth,const u8*tex,unsigned uv,int duv,int z,int dz,int count);
int wallSpanAsmKeyed(u8*out,u16*depth,const u8*tex,unsigned uv,int duv,int z,int dz,int count);
#if DOOR_EMPTY_SKIP
int wallFrameSpanAsm(u8*out,u16*depth,const u8*tex,unsigned uv,int duv,int z,int dz,int count);
#define WALL_KEYED_SPAN (wallDoorFrame?wallFrameSpanAsm:wallSpanAsmKeyed)
#else
#define WALL_KEYED_SPAN wallSpanAsmKeyed
#endif
#else
#define WALL_SPAN_ASM 0
#endif
/* 1: walls lit per block (smooth, about 2% slower); 0: one shade per panel,
 * which steps visibly as the hero moves. */
#ifndef WALL_BLOCK_LIGHT
#define WALL_BLOCK_LIGHT 1
#endif
/* Straight wall runs are lit per 16-pixel block, like the floor: the block's
 * texture column gives its point on the wall (8 world units per texel from
 * wallShadeX/Z along wallShadeTX/TZ) and its distance from the hero picks
 * the shade. 0 = the face's own texture. */
static const u8 (*wallShadeSet)[WALL_TEXELS] FAST_DATA;
static int wallShadeX FAST_DATA,wallShadeZ FAST_DATA,wallShadeTX FAST_DATA,wallShadeTZ FAST_DATA;
static u8 wallShadeLevel[400];
static int wallShadeKey FAST_DATA;static const u8*wallShadeTex FAST_DATA;
/* Light is looked up once per 8 texels (64 world units) of the wall. */
static __attribute__((noinline)) const u8*wallBlockTex(int u){
 int key=u>>19;
 if(key==wallShadeKey)return wallShadeTex;
 int t=key*64+32,dx=wallShadeX+wallShadeTX*t-px,dz=wallShadeZ+wallShadeTZ*t-pz;
 unsigned d=(unsigned)(dx*dx+dz*dz)>>12;
 wallShadeKey=key;
 return wallShadeTex=wallShadeSet[d<400?wallShadeLevel[d]:15];
}
static inline unsigned wallLitTexel(const u8*tex,unsigned i){unsigned c=tex[i];return wallRawShadeLut?wallRawShadeLut[c]:c;}
static int wallTexel(const u8*tex,int u,int v){
 int x=u>>16,y=v>>16;
 if(wallTextureWrap)x&=31;else{if(x<0)x=0;if(x>31)x=31;}
 if(y<0)y=0;if(y>79)y=79;
 return wallLitTexel(tex,((y>>WALL_TEXTURE_HALF)<<(5-WALL_TEXTURE_HALF))+(x>>WALL_TEXTURE_HALF));
}
#if TERRAIN_XSTEP > 1 || TERRAIN_HALF_ON
/* Half-width terrain stores each sample already doubled: the color byte in
 * both halves of its framebuffer word and the depth in both halves of its
 * depth pair. expandTerrain then only has to copy rows. */
typedef unsigned WallDepthWord __attribute__((may_alias));
#define WALL_HALF_DEPTH_STORE(depth,z) (*(WallDepthWord*)(depth)=((unsigned)(z)&0xffffu)*0x10001u)
#define WALL_COLOR_WORD(color) ((color)*0x101)
/* Exact bounds of u+du*k, v+dv*k for k in [0,last]: in range means the
 * clamped texel fetch of wallTexel is a plain table lookup. */
static inline int wallSpanInsideRaw(int u,int v,int du,int dv,int last){
 int ue=u+du*last,ve=v+dv*last;
 return (unsigned)u<(32u<<16)&&(unsigned)ue<(32u<<16)&&
  (unsigned)v<(80u<<16)&&(unsigned)ve<(80u<<16);
}
static inline int wallSpanInside(int u,int v,int du,int dv,int last){
 return !wallTextureWrap&&wallSpanInsideRaw(u,v,du,dv,last);
}
/* Leaf loops for opaque spans already known to sample inside the texture.
 * Kept separate so every value stays in a register. Returns whether any
 * color was written. */
static __attribute__((noinline)) int wallOpaqueSpan(u16*d,volatile u16*o,const u8*tex,
 int u,int v,int z,int su,int sv,int sz,int count){
 int hit=0;
 for(;count>0;count--,d+=2,o++,u+=su,v+=sv,z+=sz){
  int zz=z>>16;
  if(zz>=*d)continue;
  *(WallDepthWord*)d=((unsigned)zz&0xffffu)*0x10001u;
  int color=wallLitTexel(tex,((v>>(16+WALL_TEXTURE_HALF))<<(5-WALL_TEXTURE_HALF))+(u>>(16+WALL_TEXTURE_HALF)));
  if(color!=255){*o=WALL_COLOR_WORD(color);hit=1;}
 }
 return hit;
}
static __attribute__((noinline)) int wallOpaqueFlatSpan(u16*d,volatile u16*o,const u8*tex,
 int u,int v,int z,int su,int sv,int count){
 int hit=0;unsigned pair=((unsigned)z&0xffffu)*0x10001u;
 for(;count>0;count--,d+=2,o++,u+=su,v+=sv){
  if(z>=*d)continue;
  *(WallDepthWord*)d=pair;
  int color=wallLitTexel(tex,((v>>(16+WALL_TEXTURE_HALF))<<(5-WALL_TEXTURE_HALF))+(u>>(16+WALL_TEXTURE_HALF)));
  if(color!=255){*o=WALL_COLOR_WORD(color);hit=1;}
 }
 return hit;
}
static inline int wallSampleHalf(const u8*tex,int u,int v,int z,u16*depth,int opaque){
 if(z>=*depth)return 255;
 int color=wallTexel(tex,u,v);
 if(opaque||color!=255)WALL_HALF_DEPTH_STORE(depth,z);
 return color;
}
#if TERRAIN_XSTEP == 1
/* Near faces of a full-width build: a wall texel there covers about two
 * pixels or more, so these faces are drawn like the low build, one sample
 * per pixel pair on every other row, each sample also filling the pair
 * below with its own depth test. WALL_HALF_NEAR: farthest vertex depth. */
#ifndef WALL_HALF_NEAR
#define WALL_HALF_NEAR 840
#endif
static int wallHalfFace,wallDual;
/* Clamped-sample fallback (ROM: rarely used). z is 16.16. */
static __attribute__((noinline)) int wallDualSpan(u16*d,volatile u16*o,const u8*tex,
 int u,int v,int z,int su,int sv,int sz,int count,int opaque){
 int hit=0;
 for(;count>0;count--,d+=2,o++,u+=su,v+=sv,z+=sz){
  const int zz=z>>16,top=zz<d[0],low=zz<d[240];
  if(!top&&!low)continue;
  const int color=wallTexel(tex,u,v);
  if(!opaque&&color==255)continue;
  const unsigned pair=((unsigned)zz&0xffffu)*0x10001u;
  if(top){*(WallDepthWord*)d=pair;if(color!=255){o[0]=WALL_COLOR_WORD(color);hit=1;}}
  if(low){*(WallDepthWord*)(d+240)=pair;if(color!=255){o[120]=WALL_COLOR_WORD(color);hit=1;}}
 }
 return hit;
}
/* One dual piece: the assembly span where packed u/v stay valid. */
static inline int wallDualPiece(u16*d,volatile u16*o,const u8*tex,int u,int v,int z,int su,int sv,int sz,int count,int opaque){
 const int lastU=u+su*(count-1),lastV=v+sv*(count-1);
 if((unsigned)(v-2048)<(80u<<16)-4096&&(unsigned)(lastV-2048)<(80u<<16)-4096&&
    (opaque||wallTextureWrap||((unsigned)(u-1024)<(32u<<16)-2048&&(unsigned)(lastU-1024)<(32u<<16)-2048)))
  return (opaque?wallDualSpanAsm:wallDualSpanAsmKeyed)((u16*)o,d,tex,((unsigned)u<<11&0xFFFF0000u)+(unsigned)(v>>7),
   (int)(((unsigned)su<<11&0xFFFF0000u)+(unsigned)(sv>>7)),z,sz,count);
 return wallDualSpan(d,o,tex,u,v,z,su,sv,sz,count,opaque);
}
#endif
#endif
#if TERRAIN_XSTEP > 1
#define wallSample wallSampleHalf
#else
static inline int wallSample(const u8*tex,int u,int v,int z,u16*depth,int opaque){
 if(z>=*depth)return 255;
 int color=wallTexel(tex,u,v);
 if(opaque||color!=255)*depth=z;
 return color;
}
#endif

typedef unsigned WallDepthPair __attribute__((may_alias));
static inline void wallOpaquePair(volatile u16*out,WallDepthPair*depth,const u8*tex,
 int u,int v,int z,int du,int dv,int dz){
 int a=z>>16,b=(z+dz)>>16;
 unsigned old=*depth;
 int left=a<(old&65535),right=b<(old>>16);
 if(left&&right){
  unsigned lo=wallLitTexel(tex,((v>>(16+WALL_TEXTURE_HALF))<<(5-WALL_TEXTURE_HALF))+(u>>(16+WALL_TEXTURE_HALF)));
  unsigned hi=wallLitTexel(tex,(((v+dv)>>(16+WALL_TEXTURE_HALF))<<(5-WALL_TEXTURE_HALF))+((u+du)>>(16+WALL_TEXTURE_HALF)));
  *out=lo|(hi<<8);*depth=a|(b<<16);
 }else if(left){
  *out=(*out&0xff00)|wallLitTexel(tex,((v>>(16+WALL_TEXTURE_HALF))<<(5-WALL_TEXTURE_HALF))+(u>>(16+WALL_TEXTURE_HALF)));((u16*)depth)[0]=a;
 }else if(right){
  *out=(*out&255)|(wallLitTexel(tex,(((v+dv)>>(16+WALL_TEXTURE_HALF))<<(5-WALL_TEXTURE_HALF))+((u+du)>>(16+WALL_TEXTURE_HALF)))<<8);((u16*)depth)[1]=b;
 }
}
static inline int wallBlocked(const u16*depth,int n,int minDepth){
 if(depth[0]>=minDepth||depth[n-1]>=minDepth)return 0;
 for(int i=1;i<n-1;i++)if(depth[i]>=minDepth)return 0;
 return 1;
}
/* Attribute division happens at block ends, never inside the pixel loop.
 * The Mode 4 framebuffer is written a pair at a time where both pixels hit. */
/* Horizontal planes (and front-facing vertical walls) have constant
 * inverse depth across a row: one reciprocal, then affine texel stepping. */
static __attribute__((noinline)) void wallFlatPixels(int y,int x,int end,WallSpan p,WallSpan step,const u8*tex,int opaque){
 int shift,inv=wallReciprocalQ(p.w,&shift);
 int u=wallRatio(p.u,inv,shift),v=wallRatio(p.v,inv,shift),z=inv>>(8+shift);
 int du=wallRatio(step.u,inv,shift),dv=wallRatio(step.v,inv,shift);
 volatile u16*out=fb+y*120;u16*depth=sceneDepth+y*240;
#if TERRAIN_XSTEP > 1
 wallRowTouched[y]=1;
 if(x>=end)return;
 if(wallShadeSet){
  /* Lit per 16-pixel block: one leaf span per block. */
  while(x<end){
   int stop=(x+16)&~15;if(stop>end)stop=end;
   int count=(stop-x+TERRAIN_XSTEP-1)/TERRAIN_XSTEP;
   tex=wallBlockTex(u+du*((stop-x)>>1));
   if(opaque&&wallSpanInside(u,v,du*TERRAIN_XSTEP,dv*TERRAIN_XSTEP,count-1)){
    if(wallOpaqueFlatSpan(depth+x,out+(x>>1),tex,u,v,z,du*TERRAIN_XSTEP,dv*TERRAIN_XSTEP,count)){terrainVisible=1;wallRowCovered[y]=1;}
   }else for(int k=0;k<count;k++){
    int color=wallSample(tex,u+du*TERRAIN_XSTEP*k,v+dv*TERRAIN_XSTEP*k,z,depth+x+k*TERRAIN_XSTEP,opaque);
    if(color!=255){out[(x>>1)+k]=WALL_COLOR_WORD(color);terrainVisible=1;wallRowCovered[y]=1;}
   }
   u+=du*TERRAIN_XSTEP*count;v+=dv*TERRAIN_XSTEP*count;x+=count*TERRAIN_XSTEP;
  }
  return;
 }
 if(opaque&&wallSpanInside(u,v,du*TERRAIN_XSTEP,dv*TERRAIN_XSTEP,(end-1-x)/TERRAIN_XSTEP)){
  /* Same samples as below without clamping; depth is constant per row. */
  if(wallOpaqueFlatSpan(depth+x,out+(x>>1),tex,u,v,z,du*TERRAIN_XSTEP,dv*TERRAIN_XSTEP,
     (end-x+TERRAIN_XSTEP-1)/TERRAIN_XSTEP)){terrainVisible=1;wallRowCovered[y]=1;}
  return;
 }
#endif
#if WALL_SPAN_ASM
 /* Depth is constant along the row: 16-pixel pieces through the assembly
  * span (dz 0), each lit per block when the face is lit per block. Pieces
  * whose v leaves the texture, or whose u leaves an unwrapped see-through
  * face, fall back to the sampled loop below. */
 {
  int hit=0;
  while(x<end){
   int stop=(x+16)&~15;if(stop>end)stop=end;
   const int n=stop-x,nu=u+du*(n-1),nv=v+dv*(n-1);
   const u8*lit=wallShadeSet?wallBlockTex(u+du*(n>>1)):tex;
   if((unsigned)(v-1024)<(80u<<16)-2048&&(unsigned)(nv-1024)<(80u<<16)-2048&&
      (opaque||wallTextureWrap||((unsigned)(u-1024)<(32u<<16)-2048&&(unsigned)(nu-1024)<(32u<<16)-2048))){
    if((opaque?wallSpanAsm:WALL_KEYED_SPAN)((u8*)out+x,depth+x,lit,((unsigned)u<<11&0xFFFF0000u)+(unsigned)(v>>7),
       (int)(((unsigned)du<<11&0xFFFF0000u)+(unsigned)(dv>>7)),z<<16,0,n))hit=1;
    x=stop;u+=du*n;v+=dv*n;continue;
   }
   for(;x<stop;x++,u+=du,v+=dv){
    int color=wallSample(lit,u,v,z,depth+x,opaque);
    if(color==255)continue;
    if(x&1)out[x>>1]=(out[x>>1]&255)|(color<<8);else out[x>>1]=(out[x>>1]&0xff00)|color;
    hit=1;
   }
  }
  if(hit){terrainVisible=1;wallRowCovered[y]=1;}
  return;
 }
#endif
#if TERRAIN_XSTEP == 1
 if(wallShadeSet){
  /* Lit per 16-pixel block (see wallBlockTex). */
  while(x<end){
   int stop=(x+16)&~15;if(stop>end)stop=end;
   const u8*lit=wallBlockTex(u+du*((stop-x)>>1));
   for(;x<stop;x++,u+=du,v+=dv){
    int color=wallSample(lit,u,v,z,depth+x,opaque);
    if(color==255)continue;
    if(x&1)out[x>>1]=(out[x>>1]&255)|(color<<8);else out[x>>1]=(out[x>>1]&0xff00)|color;
    terrainVisible=1;wallRowCovered[y]=1;
   }
  }
  return;
 }
#endif
 for(;x<end;x+=TERRAIN_XSTEP,u+=du*TERRAIN_XSTEP,v+=dv*TERRAIN_XSTEP){
  int color=wallSample(tex,u,v,z,depth+x,opaque);
  if(color==255)continue;
#if TERRAIN_XSTEP == 1
  if(x&1)out[x>>1]=(out[x>>1]&255)|(color<<8);else out[x>>1]=(out[x>>1]&0xff00)|color;
#else
  out[x>>1]=WALL_COLOR_WORD(color);
#endif
  terrainVisible=1;wallRowCovered[y]=1;
 }
}

#ifndef DOOR_PROJECTIVE_SKIP
#define DOOR_PROJECTIVE_SKIP 0
#endif
/* Clip a scanline to an inset of the frame's known transparent rectangle.
 * u/w and v/w inequalities become linear; no reciprocal or UV division.
 * The one-texel inset guards the existing interpolator's packed rounding. */
static ROM_CODE unsigned wallDoorEmptyInterval(WallSpan p,WallSpan step,int count){
 int lo=0,hi=count-1;
 const int a[4]={p.u-9*32*p.w,23*32*p.w-p.u,p.v-36*32*p.w,79*32*p.w-p.v};
 const int b[4]={step.u-9*32*step.w,23*32*step.w-step.u,step.v-36*32*step.w,79*32*step.w-step.v};
 for(int k=0;k<4;k++){
  int left=a[k]+b[k]*lo,right=a[k]+b[k]*hi;
  if(left>=0&&right>=0)continue;
  if(left<0&&right<0)return 0xffff;
  if(!b[k]){if(a[k]<0)return 0xffff;continue;}
  if(b[k]>0){if(a[k]<0){int t=divi(-a[k]+b[k]-1,b[k]);if(t>lo)lo=t;}}
  else{if(a[k]<0)return 0xffff;int t=divi(a[k],-b[k]);if(t<hi)hi=t;}
  if(lo>hi)return 0xffff;
 }
 return (unsigned)lo|((unsigned)hi<<8);
}

#if TERRAIN_XSTEP == 1
static __attribute__((noinline)) void wallPixels(int y,int x,int end,WallSpan p,WallSpan step,const u8*tex,int opaque){
 volatile u16 *out=fb+y*120;
 u16 *depth=sceneDepth+y*240;
 if(p.w<=0)return;
 int shift,inverse=wallReciprocalQ(p.w,&shift);
 int u=wallRatio(p.u,inverse,shift),v=wallRatio(p.v,inverse,shift),z=(inverse>>shift)*256;
 int hit=0;
 const int spanEnd=DOOR_PROJECTIVE_SKIP&&wallDoorFrame?wallDoorRowEnd:end;
 /* Town spans keep the per-pixel depth test only (read once, not per block). */
 const int blockTest=!inTown||wallTownOcclusion;
 while(x<end){
  int n=end-x;if(n>WALL_BLOCK)n=WALL_BLOCK;
  /* A face very near the camera needs shorter spans where depth changes fast. */
  if(n>8&&absi(step.w)*n>p.w/8)n=8;
  /* Same test as absi(step.w)*n>p.w/5 for p.w>0, without the division. */
  if(n>4){const int t=absi(step.w)*n;if(t>429496729||t*5>p.w)n=4;}
  int sampleDistance=x+n==spanEnd?n-1:n;
  p.w+=step.w*sampleDistance;p.u+=step.u*sampleDistance;p.v+=step.v*sampleDistance;
  if(p.w<=0)break;
  inverse=wallReciprocalQ(p.w,&shift);
  int nz=(inverse>>shift)*256;
  /* Town spans retain the per-pixel depth test. Avoid a second depth scan
   * where exterior walls rarely form fully hidden blocks. Dungeon unchanged. */
  if(blockTest&&wallBlocked(depth+x,n,((z<nz?z:nz)>>16)-1)){
   x+=n;z=nz;
   if(x<end){u=wallRatio(p.u,inverse,shift);v=wallRatio(p.v,inverse,shift);}
   continue;
  }
  int nu,nv;wallRatio2(p.u,p.v,inverse,shift,&nu,&nv);
  if(wallShadeSet)tex=wallBlockTex((u>>1)+(nu>>1));
  int du,dv,dz;
  if(sampleDistance==WALL_BLOCK){du=(nu-u)>>4;dv=(nv-v)>>4;dz=(nz-z)>>4;}
  else if(sampleDistance==8){du=(nu-u)>>3;dv=(nv-v)>>3;dz=(nz-z)>>3;}
  else if(sampleDistance==4){du=(nu-u)>>2;dv=(nv-v)>>2;dz=(nz-z)>>2;}
  else if(sampleDistance){du=wallSmallDivide(nu-u,sampleDistance);dv=wallSmallDivide(nv-v,sampleDistance);dz=wallSmallDivide(nz-z,sampleDistance);}
  else du=dv=dz=0;
  int stop=x+n;
#if WALL_SPAN_ASM
  {
   /* Whole block in one assembly span. u wraps every 32 texels there,
    * which wrapped runs need and single panels only see at their edge
    * texel; v must stay inside, with a margin for the packed rounding. */
   if((unsigned)(v-1024)<(80u<<16)-2048&&(unsigned)(nv-1024)<(80u<<16)-2048&&
      (opaque||wallTextureWrap||((unsigned)(u-1024)<(32u<<16)-2048&&(unsigned)(nu-1024)<(32u<<16)-2048))){
    /* Faces with see-through texels wrap only when the face repeats. */
    if((opaque?wallSpanAsm:WALL_KEYED_SPAN)((u8*)out+x,depth+x,tex,((unsigned)u<<11&0xFFFF0000u)+(unsigned)(v>>7),
       (int)(((unsigned)du<<11&0xFFFF0000u)+(unsigned)(dv>>7)),z,dz,stop-x))hit=1;
    x=stop;u=nu;v=nv;z=nz;continue;
   }
  }
#endif
  if(x&1){
   int col=wallSample(tex,u,v,z>>16,depth+x,opaque);
   if(col!=255){out[x>>1]=(out[x>>1]&255)|(col<<8);hit=1;}
   x++;u+=du;v+=dv;z+=dz;
  }
  /* A wrapped run repeats the texture every 32 texels; a block inside one
   * repeat samples like an unwrapped face, offset by whole repeats. */
  const int ub=wallTextureWrap?((u<nu?u:nu)>>21)<<21:0;
  if(opaque&&(unsigned)(u-ub-16)<(32u<<16)-32&&(unsigned)(nu-ub-16)<(32u<<16)-32&&
     (unsigned)(v-16)<(80u<<16)-32&&(unsigned)(nv-16)<(80u<<16)-32){
   /* Endpoints bound the texture coordinates over this linear span. */
   for(;x+1<stop;x+=2,u+=2*du,v+=2*dv,z+=2*dz)
    wallOpaquePair(out+(x>>1),(WallDepthPair*)(depth+x),tex,u-ub,v,z,du,dv,dz);
   hit=1;
  }
  for(;x+1<stop;x+=2){
   int lo=wallSample(tex,u,v,z>>16,depth+x,opaque);
   u+=du;v+=dv;z+=dz;
   int hi=wallSample(tex,u,v,z>>16,depth+x+1,opaque);
   u+=du;v+=dv;z+=dz;
   if(lo!=255){out[x>>1]=lo|(hi!=255?hi<<8:out[x>>1]&0xff00);hit=1;}
   else if(hi!=255){out[x>>1]=(out[x>>1]&255)|(hi<<8);hit=1;}
  }
  if(x<stop){
   int col=wallSample(tex,u,v,z>>16,depth+x,opaque);
   if(col!=255){out[x>>1]=(out[x>>1]&0xff00)|col;hit=1;}
   x++;
  }
  u=nu;v=nv;z=nz;
 }
 if(hit){terrainVisible=1;wallRowCovered[y]=1;}
}

#if DOOR_SKIP_COUNTS
static unsigned doorProjectiveStats[3];
#define DOOR_COUNT(i,n) (doorProjectiveStats[i]+=(n))
#else
#define DOOR_COUNT(i,n) ((void)0)
#endif
#if DOOR_EMPTY_SKIP
/* Preserve the original block boundaries and full-row terminal sample. Only
 * the two visible runs enter the perspective/pixel loop. Other walls retain
 * their original hot loop without an extra per-block empty-space branch. */
static ROM_CODE void wallDoorPixels(int y,int x,int end,WallSpan p,WallSpan step,const u8*tex,int opaque){
 wallDoorRowEnd=end;DOOR_COUNT(0,1);
 unsigned empty=DOOR_PROJECTIVE_SKIP?wallDoorEmptyInterval(p,step,end-x):0xffff;
 if(empty==0xffff){wallPixels(y,x,end,p,step,tex,opaque);return;}
 DOOR_COUNT(1,1);
 const int lo=x+(empty&255),hi=x+(empty>>8),start=x;
 const WallSpan startP=p;int skipped=0;
 while(x<end){
  int n=end-x;if(n>WALL_BLOCK)n=WALL_BLOCK;
  if(n>8&&absi(step.w)*n>p.w/8)n=8;
  if(n>4){int t=absi(step.w)*n;if(t>429496729||t*5>p.w)n=4;}
  int distance=x+n==end?n-1:n;
  if(x>=lo&&x+distance<=hi){
   DOOR_COUNT(2,n);
   if(!skipped){if(x>start)wallPixels(y,start,x,startP,step,tex,opaque);skipped=1;}
  }else if(skipped){
   p.u=startP.u+step.u*(x-start);p.v=startP.v+step.v*(x-start);
   wallPixels(y,x,end,p,step,tex,opaque);return;
  }
  p.w+=step.w*distance;x+=n;
 }
 if(!skipped)wallPixels(y,start,end,startP,step,tex,opaque);
}

#else
#define wallDoorPixels wallPixels
#endif

#else
static __attribute__((noinline)) void wallPixels(int y,int x,int end,WallSpan p,WallSpan step,const u8*tex,int opaque){
 volatile u16*out=fb+y*120;u16*depth=sceneDepth+y*240;
 if(p.w<=0)return;
 wallRowTouched[y]=1;
 int shift,inv=wallReciprocalQ(p.w,&shift);
 int u=wallRatio(p.u,inv,shift),v=wallRatio(p.v,inv,shift),z=(inv>>shift)*256;
 while(x<end){
  int n=end-x;if(n>16)n=16;
  p.w+=step.w*n;p.u+=step.u*n;p.v+=step.v*n;if(p.w<=0)break;
  inv=wallReciprocalQ(p.w,&shift);
  int nz=(inv>>shift)*256;
  int hidden=1,near=((z<nz?z:nz)>>16)-1;
  for(int a=x;a<x+n;a+=TERRAIN_XSTEP)if(depth[a]>=near){hidden=0;break;}
  if(hidden){x+=n;z=nz;u=wallRatio(p.u,inv,shift);v=wallRatio(p.v,inv,shift);continue;}
  int nu=wallRatio(p.u,inv,shift),nv=wallRatio(p.v,inv,shift);
  if(wallShadeSet)tex=wallBlockTex((u>>1)+(nu>>1));
  int du,dv,dz;
  if(n==16){du=(nu-u)>>4;dv=(nv-v)>>4;dz=(nz-z)>>4;}
  else{du=wallSmallDivide(nu-u,n);dv=wallSmallDivide(nv-v,n);dz=wallSmallDivide(nz-z,n);}
  int stop=x+n;
  const int ub=wallTextureWrap?((u<nu?u:nu)>>21)<<21:0;
  if(opaque&&wallSpanInsideRaw(u-ub,v,du*TERRAIN_XSTEP,dv*TERRAIN_XSTEP,(n-1)/TERRAIN_XSTEP)){
   /* Identical samples; the endpoint test replaces per-texel clamping. */
   if(wallOpaqueSpan(depth+x,out+(x>>1),tex,u-ub,v,z,du*TERRAIN_XSTEP,dv*TERRAIN_XSTEP,dz*TERRAIN_XSTEP,
      (stop-x+TERRAIN_XSTEP-1)/TERRAIN_XSTEP)){terrainVisible=1;wallRowCovered[y]=1;}
   x=stop;
  }else
  for(;x<stop;x+=TERRAIN_XSTEP,u+=du*TERRAIN_XSTEP,v+=dv*TERRAIN_XSTEP,z+=dz*TERRAIN_XSTEP){
   int color=wallSample(tex,u,v,z>>16,depth+x,opaque);
   if(color!=255){out[x>>1]=WALL_COLOR_WORD(color);terrainVisible=1;wallRowCovered[y]=1;}
  }
  /* Last segment can be odd; no following block consumes its attributes. */
  u=nu;v=nv;z=nz;
 }
}
#endif

#if TERRAIN_HALF_ON
/* Far band of a full-width build: the low build's pair-sampled spans, with
 * perspective blocks of 32 pixels (16 samples). */
/* Upright walls use the column loop. Keep the uncommon flat,
 * half-width scanline fallback in ROM to make space for it. */
#if CPU_WALL_COLUMNS
static ROM_CODE
#else
static __attribute__((noinline))
#endif
void wallFlatPixelsHalf(int y,int x,int end,WallSpan p,WallSpan step,const u8*tex,int opaque){
 int shift,inv=wallReciprocalQ(p.w,&shift);
 int u=wallRatio(p.u,inv,shift),v=wallRatio(p.v,inv,shift),z=inv>>(8+shift);
 int du=wallRatio(step.u,inv,shift)*2,dv=wallRatio(step.v,inv,shift)*2;
 volatile u16*out=fb+y*120;u16*depth=sceneDepth+y*240;
 if(x>=end)return;
 int count=(end-x+1)>>1;
#if TERRAIN_XSTEP == 1
 if(wallDual){
  /* Lit per 32-pixel block like the rest of this row's face. */
  int hit=0;
  while(x<end){
   int stop=(x+32)&~31;if(stop>end)stop=end;
   const int k=(stop-x+1)>>1;
   const u8*lit=wallShadeSet?wallBlockTex(u+du*(k>>1)):tex;
   hit|=wallDualPiece(depth+x,out+(x>>1),lit,u,v,z<<16,du,dv,0,k,opaque);
   u+=du*k;v+=dv*k;x+=k*2;
  }
  if(hit){terrainVisible=1;wallRowCovered[y]=wallRowCovered[y+1]=1;}
  return;
 }
#endif
 if(opaque&&wallSpanInside(u,v,du,dv,count-1)){
  if(wallOpaqueFlatSpan(depth+x,out+(x>>1),tex,u,v,z,du,dv,count)){terrainVisible=1;wallRowCovered[y]=1;}
  return;
 }
 for(;x<end;x+=2,u+=du,v+=dv){
  int color=wallSampleHalf(tex,u,v,z,depth+x,opaque);
  if(color==255)continue;
  out[x>>1]=WALL_COLOR_WORD(color);
  terrainVisible=1;wallRowCovered[y]=1;
 }
}
static __attribute__((noinline)) void wallPixelsHalf(int y,int x,int end,WallSpan p,WallSpan step,const u8*tex,int opaque){
 volatile u16*out=fb+y*120;u16*depth=sceneDepth+y*240;
 if(p.w<=0)return;
 int shift,inv=wallReciprocalQ(p.w,&shift);
 int u=wallRatio(p.u,inv,shift),v=wallRatio(p.v,inv,shift),z=(inv>>shift)*256;
 while(x<end){
  int n=end-x;n=n>=32?32:n>16?16:n;
#if TERRAIN_XSTEP == 1
  /* Near faces: shorter perspective pieces where depth changes fast. */
  if(wallDual){if(n>16)n=16;if(n>8&&absi(step.w)*n>p.w/8)n=8;}
#endif
  p.w+=step.w*n;p.u+=step.u*n;p.v+=step.v*n;if(p.w<=0)break;
  inv=wallReciprocalQ(p.w,&shift);
  int nz=(inv>>shift)*256;
  int hidden=1,near=((z<nz?z:nz)>>16)-1;
  for(int a=x;a<x+n;a+=2)if(depth[a]>=near){hidden=0;break;}
#if TERRAIN_XSTEP == 1
  if(hidden&&wallDual)for(int a=x;a<x+n;a+=2)if(depth[a+240]>=near){hidden=0;break;}
#endif
  if(hidden){x+=n;z=nz;u=wallRatio(p.u,inv,shift);v=wallRatio(p.v,inv,shift);continue;}
  int nu=wallRatio(p.u,inv,shift),nv=wallRatio(p.v,inv,shift);
  if(wallShadeSet)tex=wallBlockTex((u>>1)+(nu>>1));
  int du,dv,dz;
  if(n==32){du=(nu-u)>>5;dv=(nv-v)>>5;dz=(nz-z)>>5;}
  else if(n==16){du=(nu-u)>>4;dv=(nv-v)>>4;dz=(nz-z)>>4;}
  else{du=wallSmallDivide(nu-u,n);dv=wallSmallDivide(nv-v,n);dz=wallSmallDivide(nz-z,n);}
  int stop=x+n;
#if TERRAIN_XSTEP == 1
  if(wallDual){
   if(wallDualPiece(depth+x,out+(x>>1),tex,u,v,z,du*2,dv*2,dz*2,(n+1)>>1,opaque)){terrainVisible=1;wallRowCovered[y]=wallRowCovered[y+1]=1;}
   x=stop;u=nu;v=nv;z=nz;continue;
  }
#endif
  if(opaque&&wallSpanInside(u,v,du*2,dv*2,(n-1)>>1)){
   if(wallOpaqueSpan(depth+x,out+(x>>1),tex,u,v,z,du*2,dv*2,dz*2,(n+1)>>1)){terrainVisible=1;wallRowCovered[y]=1;}
   x=stop;
  }else
  for(;x<stop;x+=2,u+=du*2,v+=dv*2,z+=dz*2){
   int color=wallSampleHalf(tex,u,v,z>>16,depth+x,opaque);
   if(color!=255){out[x>>1]=WALL_COLOR_WORD(color);terrainVisible=1;wallRowCovered[y]=1;}
  }
  u=nu;v=nv;z=nz;
 }
}
#define WALL_ROW_STEP(y) ((y)<HALF_BAND?2:1)
#else
#define WALL_ROW_STEP(y) TERRAIN_YSTEP
#endif

static int sceneOcclusionReady;

static FULL_WIDTH_ROM_CODE __attribute__((noinline,target("thumb"))) void buildSceneOcclusion(void){
 for(int ty=0;ty<7;ty++)for(int tx=0;tx<15;tx++){
  int far=0;
  for(int y=ty*16;y<ty*16+16&&far<65535;y+=TERRAIN_YSTEP)for(int x=tx*16;x<tx*16+16;x+=TERRAIN_XSTEP){
   int d=sceneDepth[y*240+x];if(d>far)far=d;if(far==65535)break;
  }
  sceneOcclusion[ty*15+tx]=far;
 }
 sceneOcclusionReady=1;
}
#if DOOR_PROJECTIVE_SKIP || VERTICAL_WALL_FAST || CAMERA_UPRIGHT_WALLS
#define WALL_HIDDEN_CODE ROM_CODE
#define WALL_HIDDEN_NAME wallHiddenSlow
#else
#define WALL_HIDDEN_CODE
#define WALL_HIDDEN_NAME wallHidden
#endif
static WALL_HIDDEN_CODE int WALL_HIDDEN_NAME(const WallScreen*screen,int count){
#if !DOOR_PROJECTIVE_SKIP && !VERTICAL_WALL_FAST && !CAMERA_UPRIGHT_WALLS
 if(!sceneOcclusionReady)return 0;
#endif
 if(sceneOcclusionReady==2)buildSceneOcclusion();
 int x0=240,y0=VIEW_HEIGHT,x1=-1,y1=-1,near=65535;
 for(int i=0;i<count;i++){
  int x=screen[i].x>>8,y=screen[i].y>>8;
  if(x<x0)x0=x;if(x>x1)x1=x;if(y<y0)y0=y;if(y>y1)y1=y;
  if(screen[i].w>0){int sh,inv=wallReciprocalQ(screen[i].w,&sh),d=inv>>(8+sh);if(d<near)near=d;}
 }
 if(x0<0)x0=0;if(y0<0)y0=0;if(x1>239)x1=239;if(y1>=VIEW_HEIGHT)y1=VIEW_HEIGHT-1;
 if(x0>x1||y0>y1)return 1;
 for(int y=y0/16;y<=y1/16;y++)for(int x=x0/16;x<=x1/16;x++)
  if(sceneOcclusion[y*15+x]>=near-2)return 0;
 return 1;
}
#if DOOR_PROJECTIVE_SKIP || VERTICAL_WALL_FAST || CAMERA_UPRIGHT_WALLS
static inline int wallHidden(const WallScreen*screen,int count){
 return sceneOcclusionReady?wallHiddenSlow(screen,count):0;
}
#endif
/* Homogeneous frustum rejection before reciprocal/division. */
static int wallOutside(const WallVertex vertices[4]){
 int outside=31;
 for(int i=0;i<4;i++){
  WallVertex p=vertices[i];int sx=p.side*CAMERA_FOCAL,sy=p.rise*CAMERA_FOCAL,d=p.d*4;
  outside&=(p.d<WALL_NEAR?1:0)|(sx<-(CAMERA_CENTER_X+1)*d?2:0)|
   (sx>(241-CAMERA_CENTER_X)*d?4:0)|(sy>(GROUND_Y+1)*d?8:0)|
   (sy<(GROUND_Y-VIEW_HEIGHT-1)*d?16:0);
 }
 return outside!=0;
}
#ifndef VERTICAL_WALL_FAST
#define VERTICAL_WALL_FAST 0
#endif
#if VERTICAL_WALL_FAST
/* Vertical faces have two active boundary edges per scanline band. Reuse
 * those edges until an endpoint is crossed; keep exact original arithmetic. */
static ROM_CODE int wallIsVertical(const WallVertex*v){
 if(inTown||v[0].side!=v[3].side||v[1].side!=v[2].side||v[0].u!=v[3].u||v[1].u!=v[2].u)return 0;
 return absi((v[3].rise-v[0].rise)*CAMERA_PITCH_Y+(v[3].d-v[0].d)*CAMERA_PITCH_Z)<=2000&&
        absi((v[2].rise-v[1].rise)*CAMERA_PITCH_Y+(v[2].d-v[1].d)*CAMERA_PITCH_Z)<=2000;
}
static ROM_CODE int wallVerticalEdges(WallEdge*edges,int num,int y,int*until){
 int a=-1,b=-1,n=0,end=VIEW_HEIGHT;
 for(int i=0;i<num;i++){
  WallEdge*e=&edges[i];
  if(e->first>y){if(e->first<end)end=e->first;continue;}
  if(y>=e->last)continue;
  if(e->last<end)end=e->last;
  if(!n)a=i;else b=i;n++;
 }
 *until=n==2?end:y+1;return n==2?a|(b<<4):-1;
}
#endif
#if CPU_WALL_COLUMNS
#include "wall_columns.inc"
#endif
#if HW_WALL_STRIPS
#include "hw_wall_strips.inc"
#endif
#if SHARED_WALL_COLUMNS
/* Non-column fallback runs synchronously before sprite inflation. Borrow
 * the idle decode stack, preserving the first 7680 bytes of palettes. */
static ROM_CODE const u8* expandWallFace(const u8*tex){
 u8*dst=(u8*)connectQueue+7680;
 for(int x=0;x<32;x++){
  const u8*col=campaignWallPixels+((const u32*)tex)[x];
  for(int y=0;y<80;y++)dst[y*32+x]=col[y*32];
 }
 return dst;
}
#endif
static __attribute__((noinline)) void wallPolygon(const WallVertex vertices[4],const u8*tex,int opaque){
 if(wallOutside(vertices))return;
#if HW_WALL_STRIPS
 if(hwWallsFace(vertices,tex,opaque))return;
#endif
 WallScreen screen[6];
 int count=0;
 for(int i=0;i<4;i++){
  WallVertex a=vertices[(i+3)&3],b=vertices[i],clipped[2];
  int n=0;
  if((a.d<WALL_NEAR)!=(b.d<WALL_NEAR))
   clipped[n++]=a.d<WALL_NEAR?wallNearPoint(a,b):wallNearPoint(b,a);
  if(b.d>=WALL_NEAR)clipped[n++]=b;
  for(int k=0;k<n;k++){
   WallVertex p=clipped[k];
   int shift,inv=wallReciprocalQ(p.d,&shift),w=inv>>(8+shift);
   screen[count++]=(WallScreen){
    CAMERA_CENTER_X*256+(int)(((long long)(p.side*CAMERA_FOCAL)*inv)>>(26+shift)),
    GROUND_Y*256-(int)(((long long)(p.rise*CAMERA_FOCAL)*inv)>>(26+shift)),
    w,p.u*w,p.v*w};
  }
 }
 if(count<3||wallHidden(screen,count))return;
 int minX=240*256,maxX=0;
 for(int i=0;i<count;i++){
  if(screen[i].x<minX)minX=screen[i].x;
  if(screen[i].x>maxX)maxX=screen[i].x;
 }
 if(minX>=240*256||maxX<=0)return;
 int cut=HERO_WALL_CUTAWAY?wallHeroCut(vertices,screen,count):0;
#if TERRAIN_HALF_ON && TERRAIN_XSTEP == 1
 wallHalfFace=!wallKeepDetail&&WALL_HALF_NEAR>0&&vertices[0].d<WALL_HALF_NEAR&&vertices[1].d<WALL_HALF_NEAR&&
  vertices[2].d<WALL_HALF_NEAR&&vertices[3].d<WALL_HALF_NEAR;
#endif
#if CPU_WALL_COLUMNS
 if(wallColumns(vertices,screen,count,tex,opaque)){wallHalfFace=wallDual=0;return;}
#if SHARED_WALL_COLUMNS
 if(wallRawShadeLut)tex=expandWallFace(tex);
#endif
#if HW_FLOOR
 /* A paired scanline may change odd-column depths outside the tracked
  * vertical runs. Stop using the bounds for the rest of this pass. */
 if(wallHalfFace)wallCover=0;
#endif
#endif
 WallEdge edges[6];
 int first=VIEW_HEIGHT,last=0,num=0;
 for(int i=0;i<count;i++){
  WallScreen a=screen[i],b=screen[i+1==count?0:i+1];
  if(a.y>b.y){WallScreen swap=a;a=b;b=swap;}
  int lo=wallPixel(a.y),hi=wallPixel(b.y);
  if(lo<0)lo=0;if(hi>VIEW_HEIGHT)hi=VIEW_HEIGHT;
  if(cut&&lo<GROUND_Y+6)lo=GROUND_Y+6;
  if(lo>=hi)continue;
  int originalLo=lo;
#if TERRAIN_HALF_ON && TERRAIN_XSTEP == 1
  /* Near half-resolution faces start on the even row above, so their
   * edges overlap by a row instead of leaving one empty. */
  if(wallHalfFace&&lo>=HALF_BAND)lo&=~1;
  else if(lo<HALF_BAND||wallHalfFace)lo=(lo+1)&~1;
#elif TERRAIN_HALF_ON
  if(lo<HALF_BAND)lo=(lo+1)&~1;
#else
  lo=(lo+TERRAIN_YSTEP-1)&~(TERRAIN_YSTEP-1);
#endif
  if(lo>=hi)continue;
  int delta=originalLo*256+128-a.y,width=b.y-a.y;
  WallScreen step={0},p;
  if(hi-originalLo==1){
   p=wallInterpolate(a,b,delta,width);
  }else{
   step=wallGradient(a,b,width);
   p=(WallScreen){a.x+wallFraction(step.x,delta),0,a.w+wallFraction(step.w,delta),
    a.u+wallFraction(step.u,delta),a.v+wallFraction(step.v,delta)};
  }
  /* Match the original odd-row rounding before skipping unused rows. */
  if(lo>originalLo){p.x+=step.x;p.w+=step.w;p.u+=step.u;p.v+=step.v;}
  else if(lo<originalLo){p.x-=step.x;p.w-=step.w;p.u-=step.u;p.v-=step.v;}
  edges[num++]=(WallEdge){lo,hi,p,step};
  if(lo<first)first=lo;if(hi>last)last=hi;
 }
#if VERTICAL_WALL_FAST
 int vertical=last-first>=24&&wallIsVertical(vertices),verticalPair=-1,verticalUntil=first;
#endif
 PROFILE_BEGIN(WALL_RASTER);
 for(int y=first,ys;y<last;y+=ys){
#if TERRAIN_HALF_ON && TERRAIN_XSTEP == 1
  ys=wallHalfFace?2:WALL_ROW_STEP(y);
#else
  ys=WALL_ROW_STEP(y);
#endif
  WallScreen l={0},r={0};
  l.x=0x7fffffff;r.x=-0x7fffffff;
#if VERTICAL_WALL_FAST
  if(vertical&&y>=verticalUntil)verticalPair=wallVerticalEdges(edges,num,y,&verticalUntil);
  if(verticalPair>=0){
   WallEdge*a=&edges[verticalPair&15],*b=&edges[verticalPair>>4];
   if(a->p.x<b->p.x){l=a->p;r=b->p;}else{l=b->p;r=a->p;}
   a->p.x+=a->step.x*ys;a->p.w+=a->step.w*ys;a->p.u+=a->step.u*ys;a->p.v+=a->step.v*ys;
   b->p.x+=b->step.x*ys;b->p.w+=b->step.w*ys;b->p.u+=b->step.u*ys;b->p.v+=b->step.v*ys;
  }else
#endif
  {
  for(int i=0;i<num;i++){
   WallEdge*e=&edges[i];
   if(y<e->first||y>=e->last)continue;
   if(e->p.x<l.x)l=e->p;
   if(e->p.x>r.x)r=e->p;
   e->p.x+=e->step.x*ys;e->p.w+=e->step.w*ys;e->p.u+=e->step.u*ys;e->p.v+=e->step.v*ys;
  }
  }
  if(l.x>=r.x)continue;
  int x=wallPixel(l.x),end=wallPixel(r.x);
  if(x<0)x=0;if(end>240)end=240;
#if TERRAIN_HALF_ON && TERRAIN_XSTEP == 1
  const int halfRow=y<HALF_BAND||wallHalfFace;
  wallDual=wallHalfFace&&y>=HALF_BAND&&y+1<VIEW_HEIGHT;
  /* Dual rows start on the pair holding their first pixel (overlap, no gap). */
  if(wallDual)x&=~1;else if(halfRow)x=(x+1)&~1;
#elif TERRAIN_HALF_ON
  const int halfRow=y<HALF_BAND;
  if(halfRow)x=(x+1)&~1;
#else
  x=(x+TERRAIN_XSTEP-1)&~(TERRAIN_XSTEP-1);
#endif
  if(x>=end)continue;
  int dt=x*256+128-l.x,width=r.x-l.x;
  WallScreen step={0},p;
  if(end-x==1){
   p=wallInterpolate(l,r,dt,width);
  }else{
   {
   /* wallGradient without the unused x step or by-value struct copies. */
   int inv;
   if(width<256)inv=divi(1<<28,width);
   else{int shift,inverse=wallReciprocalQ(width,&shift);inv=inverse>>(shift+4);}
   step.w=(int)(((long long)(r.w-l.w)*inv)>>20);
   step.u=(int)(((long long)(r.u-l.u)*inv)>>20);
   step.v=(int)(((long long)(r.v-l.v)*inv)>>20);
   }
   p=(WallScreen){0,0,l.w+wallFraction(step.w,dt),
    l.u+wallFraction(step.u,dt),l.v+wallFraction(step.v,dt)};
  }
#if TERRAIN_HALF_ON
  if(halfRow){
   if(p.w>0&&!step.w)wallFlatPixelsHalf(y,x,end,(WallSpan){p.w,p.u,p.v},(WallSpan){step.w,step.u,step.v},tex,opaque);
   else wallPixelsHalf(y,x,end,(WallSpan){p.w,p.u,p.v},(WallSpan){step.w,step.u,step.v},tex,opaque);
   continue;
  }
#endif
  if(p.w>0&&!step.w)wallFlatPixels(y,x,end,(WallSpan){p.w,p.u,p.v},(WallSpan){step.w,step.u,step.v},tex,opaque);
#if TERRAIN_XSTEP == 1
  else if(DOOR_PROJECTIVE_SKIP&&wallDoorFrame)wallDoorPixels(y,x,end,(WallSpan){p.w,p.u,p.v},(WallSpan){step.w,step.u,step.v},tex,opaque);
#endif
  else wallPixels(y,x,end,(WallSpan){p.w,p.u,p.v},(WallSpan){step.w,step.u,step.v},tex,opaque);
 }
#if TERRAIN_HALF_ON && TERRAIN_XSTEP == 1
 wallHalfFace=wallDual=0;
#endif
 PROFILE_END(WALL_RASTER);
}
