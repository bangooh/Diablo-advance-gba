/* Upright vertical faces: one perspective division per screen column.
 * Caps and nonvertical props retain the general polygon rasterizer. */
#if !CAMERA_UPRIGHT_WALLS || TERRAIN_XSTEP != 1
#error CPU_WALL_COLUMNS requires upright full-width camera
#endif
static unsigned columnFaces,columnPixels;
/* Hot vertical sampling loop. Pair mode matches existing half-resolution
 * terrain policy; the second row retains its independent depth test. */
int wallColumnAsm(volatile u8*out,u16*depth,const u8*tex,int v,int dv,int z,int count,int stride,int mode);
__asm__(
".pushsection .text\n.balign 4\n.arm\n.global wallColumnAsm\nwallColumnAsm:\n"
"push {r4-r11,lr}\n"
"ldr r4,[sp,#36]\nldr r5,[sp,#40]\nldr r6,[sp,#44]\nldr r7,[sp,#48]\nldr r8,[sp,#52]\n"
"ldr r9,=wallRawShadeLut\nldr r9,[r9]\nmov r12,#0\n"
"cmp r6,#0\nble .LcolDone\n"
/* Bounded single-pixel columns. Keep depth-only writes for opaque key
 * texels and leave both buffers alone for transparent key texels. */
"tst r8,#4\nbne .LcolDualStart\ntst r8,#1\nbne .LcolLoop\n"
"cmp r3,#0x500000\nbhs .LcolLoop\nsub r10,r6,#1\nmla r11,r4,r10,r3\n"
"cmp r11,#0x500000\nbhs .LcolLoop\n"
/* Keep Z writes independent of colour-key writes. Opaque keyed texels
 * block objects, transparent ones keep both buffers untouched. */
"cmp r9,#0\nbne .LcolRawStart\ntst r8,#2\nbeq .LcolKeyed\n"
".LcolSolid:\nldrh r10,[r1]\ncmp r5,r10\nmovlt r10,r3,lsr #16\n"
"ldrblt r11,[r2,r10,lsl #5]\nstrhlt r5,[r1]\ncmplt r11,#255\nstrblt r11,[r0]\nmovlt r12,#1\n"
"add r0,r0,#240\nadd r1,r1,#480\nadd r3,r3,r4\nsubs r6,r6,#1\nbgt .LcolSolid\nb .LcolDone\n"
".LcolKeyed:\nldrh r10,[r1]\ncmp r5,r10\nmovlt r10,r3,lsr #16\n"
"ldrblt r11,[r2,r10,lsl #5]\ncmplt r11,#255\nstrhlt r5,[r1]\nstrblt r11,[r0]\nmovlt r12,#1\n"
"add r0,r0,#240\nadd r1,r1,#480\nadd r3,r3,r4\nsubs r6,r6,#1\nbgt .LcolKeyed\nb .LcolDone\n"
".LcolRawStart:\ntst r8,#2\nbeq .LcolLoop\n"
".LcolRaw:\nldrh r10,[r1]\ncmp r5,r10\nmovlt r10,r3,lsr #16\n"
"ldrblt r11,[r2,r10,lsl #5]\nldrblt r11,[r9,r11]\nstrhlt r5,[r1]\ncmplt r11,#255\nstrblt r11,[r0]\nmovlt r12,#1\n"
"add r0,r0,#240\nadd r1,r1,#480\nadd r3,r3,r4\nsubs r6,r6,#1\nbgt .LcolRaw\nb .LcolDone\n"
".LcolLoop:\nldrh r10,[r1]\ncmp r5,r10\nbge .LcolNext\n"
"mov r10,r3,asr #16\ncmp r10,#0\nmovlt r10,#0\ncmp r10,#79\nmovgt r10,#79\n"
"ldrb r11,[r2,r10,lsl #5]\ncmp r9,#0\nldrbne r11,[r9,r11]\n"
"cmp r11,#255\nbne .LcolStore\ntst r8,#2\nbeq .LcolNext\n"
"strh r5,[r1]\ntst r8,#1\nstrhne r5,[r1,#2]\nb .LcolNext\n"
".LcolStore:\nstrh r5,[r1]\ntst r8,#1\nstrhne r5,[r1,#2]\n"
"strbeq r11,[r0]\naddne r11,r11,r11,lsl #8\nstrhne r11,[r0]\nmov r12,#1\n"
".LcolNext:\nadd r0,r0,r7\nadd r1,r1,r7,lsl #1\nadd r3,r3,r4\nsubs r6,r6,#1\nbgt .LcolLoop\n"
"b .LcolDone\n"
/* Near 2x2 sampling. Even x/y, even viewport dimensions. Each row has
 * its own depth comparison, both share one texture and shade lookup. */
".LcolDualStart:\norr r7,r5,r5,lsl #16\n"
".LcolDual:\nldrh r10,[r1]\nadd r11,r1,#480\nldrh r11,[r11]\n"
"cmp r5,r10\ncmpge r5,r11\nbge .LcolDualNext\n"
"mov lr,r3,asr #16\ncmp lr,#0\nmovlt lr,#0\ncmp lr,#79\nmovgt lr,#79\n"
"ldrb lr,[r2,lr,lsl #5]\ncmp r9,#0\nldrbne lr,[r9,lr]\n"
"cmp lr,#255\nbeq .LcolDualKey\norr lr,lr,lr,lsl #8\nmov r12,#1\n"
"cmp r5,r10\nstrlt r7,[r1]\nstrhlt lr,[r0]\n"
"cmp r5,r11\nstrlt r7,[r1,#480]\nstrhlt lr,[r0,#240]\nb .LcolDualNext\n"
".LcolDualKey:\ntst r8,#2\nbeq .LcolDualNext\n"
"cmp r5,r10\nstrlt r7,[r1]\ncmp r5,r11\nstrlt r7,[r1,#480]\n"
".LcolDualNext:\nadd r0,r0,#480\nadd r1,r1,#960\nadd r3,r3,r4\nsubs r6,r6,#1\nbgt .LcolDual\n"
".LcolDone:\nmov r0,r12\npop {r4-r11,pc}\n.ltorg\n.popsection\n");
_Static_assert(VIEW_HEIGHT%2==0,"Dual wall rows require an even viewport");
#if DOOR_EMPTY_SKIP
#include "build/door-column-bounds.h"
#endif
#if HW_FLOOR
/* A submitted opaque column bounds the farthest possible depth in its
 * interval, including samples that lost the original depth comparison. */
static unsigned *wallCover;
static ROM_CODE void beginWallCover(void){
 if(HALF_BAND)return;
 hwTownRowsDepth=-1;
 wallCover=hwProjection.cover;
 for(int i=0;i<240;i++)wallCover[i]=0;
}
#endif
/* Separate setup from the scan loop to keep the latter in fast RAM. */
static __attribute__((noinline)) int wallColumnLoop(int x0,int x1,int top,int bottom,
 int w,int u,int st,int sb,int sw,int su,int tv,int bv,const u8*tex,int opaque){
 int hit=0,near=wallHalfFace,band=HALF_BAND;
 int sh=0,inverse=0,dv=0;
 if(!sw&&w>0)inverse=wallReciprocalQ(w,&sh);
 if(st==sb&&bottom>top){
  int hs,hinv=wallReciprocalQ(bottom-top,&hs);
  dv=(int)(((long long)(bv-tv)*hinv)>>(24+hs));
 }
#if DOOR_EMPTY_SKIP
 const u8*bounds=0;
 if(wallDoorFrame)bounds=doorColumnBounds[0];
 else if(!opaque&&(unsigned long)tex-(unsigned long)doorTextureBank[1]<sizeof doorTextureBank[1])bounds=doorColumnBounds[1];
#endif
 /* Advance the interpolation exactly twice for paired columns. */
 int xstep=1;
 if(near||band>=VIEW_HEIGHT){
  if(x0&1){x0++;top+=st;bottom+=sb;w+=sw;u+=su;}
  xstep=2;st*=2;sb*=2;sw*=2;su*=2;
 }
 for(int x=x0;x<x1;x+=xstep,top+=st,bottom+=sb,w+=sw,u+=su){
  int lo=wallPixel(top),hi=wallPixel(bottom);
  if(w<=0||bottom<=top||hi<=0||lo>=VIEW_HEIGHT||lo>=hi)continue;
  if((x&1)&&(near||hi<=band))continue;
  if(lo<0)lo=0;if(hi>VIEW_HEIGHT)hi=VIEW_HEIGHT;
  if(sw)inverse=wallReciprocalQ(w,&sh);
  int z=inverse>>(8+sh);
#if HW_FLOOR
  if(wallCover){
   unsigned prev=wallCover[x];
   int start=prev&255,end=(prev>>8)&255;
   int first=near?(lo&~1):lo,last=near?((hi+1)&~1):hi;
   if(z>=(int)(prev>>16)&&first>=start&&last<=end)continue;
   /* A paired store checks only the left depth, so it can replace a
    * nearer right pixel. Discard that column's old guarantee. */
   if(near)wallCover[x+1]=0;
   if(opaque)wallCover[x]=((unsigned)z<<16)|(last<<8)|first;
  }
#endif
  int tx=wallRatio(u,inverse,sh);
  int col=tx>>16;if(wallTextureWrap)col&=31;else{if(col<0)col=0;if(col>31)col=31;}
  const u8*lit=(wallShadeSet?wallBlockTex(tx):tex)+col;
#if SHARED_WALL_COLUMNS
  if(wallRawShadeLut)lit=campaignWallPixels+((const u32*)tex)[col];
#endif
  if(st!=sb){
   int hs,hinv=wallReciprocalQ(bottom-top,&hs);
   dv=(int)(((long long)(bv-tv)*hinv)>>(24+hs));
  }
  int vv=tv+(int)(((long long)dv*(lo*256+128-top))>>8);
#if DOOR_EMPTY_SKIP
  /* Door detail never uses the near-wall 2x2 sample. Clip to the first
   * integer sample on the opposite side of the mask, preserving phase. */
  if(bounds&&!near&&dv>=0){
   int limit=bounds[col]<<16;
   if(bounds==doorColumnBounds[0]){
    /* Values outside the art are clamped to its first/last texel. */
    if(!limit)continue;
    if(limit<(80<<16)){
     if(vv>=limit)continue;
     if(vv+dv*(hi-lo-1)>=limit)hi=lo+1+divi(limit-1-vv,dv);
    }
   }else if(limit&&vv<limit){
    if(vv+dv*(hi-lo-1)<limit)continue;
    int skip=1+divi(limit-1-vv,dv);lo+=skip;vv+=skip*dv;
   }
  }
#endif
  if(near||lo<band){
   if(!(x&1)){
    int end=near?hi:(hi<band?hi:band),y=near?(lo&~1):((lo+1)&~1);
    int i=y*240+x;
    if(y<end)hit|=wallColumnAsm((volatile u8*)fb+i,sceneDepth+i,lit,vv+(y-lo)*dv,dv*2,z,
                               (end-y+1)>>1,480,1|opaque*2|near*4);
   }
   if(near||hi<=band)continue;
   vv+=(band-lo)*dv;lo=band;
  }
  int i=lo*240+x;
  hit|=wallColumnAsm((volatile u8*)fb+i,sceneDepth+i,lit,vv,dv,z,hi-lo,240,opaque*2);
 }
 return hit;
}
static ROM_CODE int wallColumns(const WallVertex*v,const WallScreen*s,int count,const u8*tex,int opaque){
 /* Only building panels use vertical columns in town. Low fences
  * retain their sloped top and end-cap rasterization. */
 if(inTown&&!wallKeepFacade)return 0;
 if(count!=4||v[0].side!=v[3].side||v[1].side!=v[2].side||v[0].d!=v[3].d||v[1].d!=v[2].d||v[0].u!=v[3].u||v[1].u!=v[2].u||v[0].v!=v[1].v||v[2].v!=v[3].v)return 0;
 int li=0,ri=0;for(int i=1;i<4;i++){if(s[i].x<s[li].x)li=i;if(s[i].x>s[ri].x)ri=i;}
 WallScreen lt=s[li],lb=s[li],rt=s[ri],rb=s[ri];int ln=0,rn=0;
 for(int i=0;i<4;i++){if(s[i].x==lt.x){ln++;if(s[i].y<lt.y)lt=s[i];if(s[i].y>lb.y)lb=s[i];}else if(s[i].x==rt.x){rn++;if(s[i].y<rt.y)rt=s[i];if(s[i].y>rb.y)rb=s[i];}}
 if(ln!=2||rn!=2||rt.x<=lt.x||lb.y<=lt.y||rb.y<=rt.y)return 0;
 int x0=wallPixel(lt.x),x1=wallPixel(rt.x);if(x0<0)x0=0;if(x1>240)x1=240;
 if(x0>=x1)return 1;
 int width=rt.x-lt.x;
 int sh,inv=wallReciprocalQ(width,&sh);
 int scale=inv>>(sh+4);
 int st=(int)(((long long)(rt.y-lt.y)*scale)>>20),sb=(int)(((long long)(rb.y-lb.y)*scale)>>20);
 int sw=(int)(((long long)(rt.w-lt.w)*scale)>>20),su=(int)(((long long)(rt.u-lt.u)*scale)>>20);
 int delta=x0*256+128-lt.x;
 int top=lt.y+wallFraction(st,delta),bottom=lb.y+wallFraction(sb,delta),w=lt.w+wallFraction(sw,delta),u=lt.u+wallFraction(su,delta);
 /* A full-resolution neighbour may end on an odd X. Cover the unpaired
  * edge with its own Z test, and never extend a pair into the next face.
  * Rotation uses a common half-resolution grid for the entire viewport. */
 int hit=0,tv=v[3].v*2048,bv=v[0].v*2048;
 if(wallHalfFace&&!HALF_BAND&&((x0|x1)&1)){
  wallHalfFace=0;
  if(x0&1){
   hit=wallColumnLoop(x0,x0+1,top,bottom,w,u,0,0,0,0,tv,bv,tex,opaque);
   x0++;top+=st;bottom+=sb;w+=sw;u+=su;
  }
  if(x1&1){
   int n=--x1-x0;
   hit|=wallColumnLoop(x1,x1+1,top+st*n,bottom+sb*n,w+sw*n,u+su*n,0,0,0,0,tv,bv,tex,opaque);
  }
  wallHalfFace=1;
 }
 if(x0<x1)hit|=wallColumnLoop(x0,x1,top,bottom,w,u,st,sb,sw,su,tv,bv,tex,opaque);
 if(hit){terrainVisible=1;int lo=wallPixel(lt.y<rt.y?lt.y:rt.y),hi=wallPixel(lb.y>rb.y?lb.y:rb.y);if(lo<0)lo=0;if(hi>VIEW_HEIGHT)hi=VIEW_HEIGHT;for(int y=lo;y<hi;y++)wallRowCovered[y]=1;}columnFaces++;return 1;
}
