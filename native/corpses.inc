/* Per-corpse constants for drawCorpseRow. */
typedef struct { const u8*image; int w,h,ax,ay,ux,uz,vx,vz,ox,oz,sn,cs; } CorpseMap;
/* Freeze completed corpses as world-ground images. Dead enemies reuse inactive
 * walk endpoints: fromX=source frame, fromZ=ground-image yaw. No pixel buffers. */
/* At most CORPSE_LIMIT corpses stay on the floor; settling one more removes
 * the oldest. A removed corpse is stored the way revisitFloor stores the
 * dead (no corpse, parked at 0,0), so saves and floor records are unchanged.
 * Each visible corpse is redrawn on every terrain rebuild. */
#ifndef CORPSE_LIMIT
#define CORPSE_LIMIT 8
#endif
static u16 corpseSerial[MONSTER_COUNT],corpseClock;
static ROM_CODE void trimCorpses(void){
 for(;;){
  int count=0,oldest=-1;unsigned age=0;
  for(int i=0;i<MONSTER_COUNT;i++)if(enemies[i].corpse){
   count++;unsigned a=(u16)(corpseClock-corpseSerial[i]);
   if(oldest<0||a>age){oldest=i;age=a;}
  }
  if(count<=CORPSE_LIMIT)return;
  Enemy*e=&enemies[oldest];e->corpse=0;e->x=e->z=0;corpseFloorDirty=1;
 }
}
static ROM_CODE void settleCorpse(Enemy*m){
 const MonsterAnim*a=&monsterTypes[m->type].anim[DEATH];
 int dir=(4+((m->heading-yaw+16)&255)/32)&7;
 m->fromX=a->first+dir*a->count+a->count-1;m->fromZ=yaw;m->corpse=2;corpseFloorDirty=1;
 if(m>=enemies&&m<enemies+MONSTER_COUNT){corpseSerial[m-enemies]=++corpseClock;trimCorpses();}
}
#define CORPSE_FLOOR_V ((3344*CAMERA_PITCH_Y+CAMERA_PITCH_UNIT/2)/CAMERA_PITCH_UNIT)
static short corpseSpans[VIEW_HEIGHT][2];
static ROM_CODE void corpseBounds(const Enemy*m,const MonsterFrame*sp,int*b){
 int sn=sine[m->fromZ&255],cs=sine[(m->fromZ+64)&255];
 int minx=240,maxx=0,miny=VIEW_HEIGHT,maxy=0;int cx[4],cy[4],safe=1;
 for(int k=0;k<4;k++){
  /* Constant divisors: C division truncates exactly like the BIOS call. */
  int side=(((k&1)?sp->w-sp->ax:-sp->ax)*49)/10;
  int fw=((sp->ay-((k&2)?sp->h:0))*49*CAMERA_PITCH_UNIT)/(10*CAMERA_PITCH_Y);
  int dx=m->x+((side*cs+fw*sn)>>8)-px,dz=m->z+((fw*cs-side*sn)>>8)-pz;
  int ys=sine[yaw],yc=sine[(yaw+64)&255];
  int lateral=(dx*yc-dz*ys)>>8,forward=(dx*ys+dz*yc)>>8;
  int depth=cameraDepthUnclamped(forward,0);if(depth<256)safe=0;if(depth<64)depth=64;
  /* Exact division avoids an undersized box from the coarse reciprocal LUT. */
  Point p={CAMERA_CENTER_X+cameraScreenOffset(lateral,depth),GROUND_Y-cameraScreenOffset(cameraRise(forward,0),depth),depth};
  cx[k]=p.x;cy[k]=p.y;
  if(p.x<minx)minx=p.x;if(p.x>maxx)maxx=p.x;
  if(p.y<miny)miny=p.y;if(p.y>maxy)maxy=p.y;
 }
 minx-=2;maxx+=3;miny-=2;maxy+=3;
 if(miny<floorFirst)miny=floorFirst;if(maxy>floorLast)maxy=floorLast;
 b[0]=minx;b[1]=maxx;b[2]=miny;b[3]=maxy;
 for(int y=miny;y<maxy;y++){corpseSpans[y][0]=safe?240:minx;corpseSpans[y][1]=safe?0:maxx;}
 if(!safe)return;
 /* Conservative scanline bounds of the projected source rectangle. Expand
  * vertically/horizontally for the same integer floor-sample rounding as v0.30. */
 static const u8 edge[4]={0,1,3,2};
 for(int i=0;i<4;i++){
  int a=edge[i],bb=edge[(i+1)&3],x0=cx[a],y0=cy[a],x1=cx[bb],y1=cy[bb];
  if(y0>y1){int t=x0;x0=x1;x1=t;t=y0;y0=y1;y1=t;}
  int slope=y1>y0?divi((x1-x0)*65536,y1-y0):0;
  int begin=y0-2,end=y1+3;if(begin<miny)begin=miny;if(end>maxy)end=maxy;
  for(int y=begin;y<end;y++){
   int lo=y-2,hi=y+2;if(lo<y0)lo=y0;if(hi>y1)hi=y1;
   int xa=x0+((slope*(lo-y0))>>16),xb=y0==y1?x1:x0+((slope*(hi-y0))>>16);
   int left=(xa<xb?xa:xb)-3,right=(xa>xb?xa:xb)+4;
   if(left<corpseSpans[y][0])corpseSpans[y][0]=left;
   if(right>corpseSpans[y][1])corpseSpans[y][1]=right;
  }
 }
}
/* Runs on every terrain rebuild for every visible corpse, so the per-pixel
 * work is kept to the projection itself: the camera sine/cosine and each
 * row's constants are hoisted, and the screen ray steps by addition. The
 * arithmetic is the same as floorOriginalOffset, so the result is exact. */
/* Three small passes per row keep every loop's values in registers. The
 * arithmetic per pixel is unchanged; pixels later skipped (shade 15 or
 * covered by a wall) are merely computed and dropped. */
static __attribute__((noinline)) void corpseFloorPass(unsigned*dst,int side,int step,int cs,int sn,
 int wxBase,int wzBase,int n){
 for(;n>0;n--,side+=step){
  int sx=side>>8;
  *dst++=(unsigned short)((sx*cs+wxBase)>>8)|((unsigned)((wzBase-sx*sn)>>8)<<16);
 }
}
static __attribute__((noinline)) void corpseImagePass(u8*dst,const unsigned*src,const CorpseMap*k,int n){
 const int ux=k->ux,uz=k->uz,vx=k->vx,vz=k->vz,ax=k->ax,ay=k->ay;
 const unsigned w=k->w,h=k->h;const u8*image=k->image;
 for(;n>0;n--){
  unsigned p=*src++;int dx=(short)p,dz=(int)p>>16;
  int u=ax+((dx*ux+dz*uz)>>22),v=ay+((dx*vx+dz*vz)>>22);
  *dst++=(unsigned)u<w&&(unsigned)v<h?image[v*w+u]:255;
 }
}
static __attribute__((noinline)) void corpseWritePass(volatile u16*out,const u8*lights,const u16*depth,
 const u8*color,int pairs){
 for(;pairs>0;pairs--,out++,color+=2){
  int light=*lights++,value=*out,mask=0;
  int a=color[0],b=color[1];
  if(a!=255&&(light&15)!=15&&!(depth&&depth[0]!=65535)){value=(value&~255)|shades[light&15][a];mask=1;}
  if(b!=255&&(light>>4)!=15&&!(depth&&depth[1]!=65535)){value=(value&255)|(shades[light>>4][b]<<8);mask=1;}
  if(depth)depth+=2;
  if(mask)*out=value;
 }
}
static __attribute__((noinline)) void drawCorpseRow(volatile u16*out,const u8*lights,const u16*depth,
 int side,int step,int fwsn,int fwcs,int pairs,const CorpseMap*k){
 unsigned coords[240];u8 colors[240];
 corpseFloorPass(coords,side,step,k->cs,k->sn,fwsn+(k->ox<<8),fwcs+(k->oz<<8),pairs*2);
 corpseImagePass(colors,coords,k,pairs*2);
 corpseWritePass(out,lights,depth,colors,pairs);
}
/* Corpse art is sampled once per CORPSE_STEP x CORPSE_STEP screen block
 * (blocks aligned to the screen so they do not crawl); light and wall
 * occlusion are still applied per pixel. 1 reproduces v0.90 exactly. */
#if CORPSE_STEP == 1
#define CORPSE_STEP_SHIFT 0
#elif CORPSE_STEP == 2
#define CORPSE_STEP_SHIFT 1
#elif CORPSE_STEP == 4
#define CORPSE_STEP_SHIFT 2
#else
#error "CORPSE_STEP must be 1, 2 or 4"
#endif
/* Light, wall occlusion and write for one row; the art sample of pixel x is
 * samples[(first+x-begin)>>CORPSE_STEP_SHIFT]. */
static __attribute__((noinline)) void corpseWriteSampled(volatile u16*out,const u8*lights,const u16*depth,
 const u8*samples,int first,int pairs){
 for(;pairs>0;pairs--,out++,first+=2){
  int light=*lights++,value=*out,mask=0;
  int a=samples[first>>CORPSE_STEP_SHIFT],b=samples[(first+1)>>CORPSE_STEP_SHIFT];
  if(a!=255&&(light&15)!=15&&!(depth&&depth[0]!=65535)){value=(value&~255)|shades[light&15][a];mask=1;}
  if(b!=255&&(light>>4)!=15&&!(depth&&depth[1]!=65535)){value=(value&255)|(shades[light>>4][b]<<8);mask=1;}
  if(depth)depth+=2;
  if(mask)*out=value;
 }
}
#ifdef CORPSE_HALF_RES
/* Half-width terrain: corpses join the floor before expandTerrain, one
 * doubled sample per pixel pair on even rows, like the floor itself. */
static __attribute__((noinline)) void corpseWriteHalf(volatile u16*out,const u8*lights,const u16*depth,
 const u8*samples,int first,int pairs){
 for(;pairs>0;pairs--,out++,lights++,first+=2){
  int a=samples[first>>CORPSE_STEP_SHIFT],shade=*lights&15;
  if(depth){int d=depth[0];depth+=2;if(d!=65535)continue;}
  if(a!=255&&shade!=15)*out=shades[shade][a]*0x101;
 }
}
#endif
static int corpseRowSpan(int y,int*begin,int*end){
 const FloorRow*r=&floorRows[y];int b=corpseSpans[y][0]&~1,e=(corpseSpans[y][1]+1)&~1;
 if(b<r->start)b=r->start;if(e>r->end)e=r->end;
 *begin=b;*end=e;return b<e;
}
static ROM_CODE void drawCorpse(Enemy*m){
 if(m->corpse==1)settleCorpse(m); /* Older states/test fixtures. */
 const MonsterFrame*sp=&monsterFrames[m->fromX];
 int sn=sine[m->fromZ&255],cs=sine[(m->fromZ+64)&255];
 int box[4];corpseBounds(m,sp,box);int miny=box[2],maxy=box[3];
 const int ysn=sine[yaw],ycs=sine[(yaw+64)&255];
#if HW_FLOOR && CAMPAIGN_NATIVE
 const u8*image=monsterImage(sp,m->type);
#else
 const u8*image=monsterPixels+sp->offset;
#endif
 CorpseMap k={image,sp->w,sp->h,sp->ax,sp->ay,cs*3344,-sn*3344,-sn*CORPSE_FLOOR_V,-cs*CORPSE_FLOOR_V,
  px-m->x,pz-m->z,ysn,ycs};
#if CORPSE_STEP == 1
 for(int y=miny;y<maxy;y++){
  const FloorRow*r=&floorRows[y];int begin,end;
  if(!corpseRowSpan(y,&begin,&end))continue;
  unsigned at=floorOffsetRow[y]+begin-r->start;
  const u16*depth=floorOcclusion&&wallRowCovered[y]?DEPTH_ROW(y)+begin:0;
  drawCorpseRow(fb+y*120+(begin>>1),&floorPackedLight[at>>1],depth,r->side+r->step*begin,r->step,
   r->fw*ysn,r->fw*ycs,(end-begin)>>1,&k);
 }
#else
 unsigned coords[240/CORPSE_STEP+2];u8 samples[240/CORPSE_STEP+2];
 for(int yb=miny&~(CORPSE_STEP-1);yb<maxy;yb+=CORPSE_STEP){
  int y0=yb<miny?miny:yb,y1=yb+CORPSE_STEP>maxy?maxy:yb+CORPSE_STEP;
  /* Union of the block's spans; the art is sampled on one floor row. */
  int lo=240,hi=0,anchor=-1;
  for(int y=y0;y<y1;y++){int b,e;if(!corpseRowSpan(y,&b,&e))continue;if(anchor<0)anchor=y;if(b<lo)lo=b;if(e>hi)hi=e;}
  if(anchor<0)continue;
  if(yb>=miny&&floorRows[yb].start<floorRows[yb].end)anchor=yb;
  lo&=~(CORPSE_STEP-1);
  int n=(hi-lo+CORPSE_STEP-1)>>CORPSE_STEP_SHIFT;
  const FloorRow*a=&floorRows[anchor];
  corpseFloorPass(coords,a->side+a->step*lo,a->step*CORPSE_STEP,ycs,ysn,
   a->fw*ysn+(k.ox<<8),a->fw*ycs+(k.oz<<8),n);
  corpseImagePass(samples,coords,&k,n);
#ifdef CORPSE_HALF_RES
  for(int y=(y0+1)&~1;y<y1;y+=2){
#else
  for(int y=y0;y<y1;y++){
#endif
   const FloorRow*r=&floorRows[y];int begin,end;
   if(!corpseRowSpan(y,&begin,&end))continue;
   unsigned at=floorOffsetRow[y]+begin-r->start;
   const u16*depth=floorOcclusion&&wallRowCovered[y]?DEPTH_ROW(y)+begin:0;
#ifdef CORPSE_HALF_RES
   corpseWriteHalf(fb+y*120+(begin>>1),&floorPackedLight[at>>1],depth,samples,begin-lo,(end-begin)>>1);
#else
   corpseWriteSampled(fb+y*120+(begin>>1),&floorPackedLight[at>>1],depth,samples,begin-lo,(end-begin)>>1);
#endif
  }
 }
#endif
 renderedMonsters++;
}
static ROM_CODE void drawGroundCorpses(void){
 /* Stable order makes overlaps independent of camera yaw. */
 for(int i=0;i<MONSTER_COUNT;i++)if(enemies[i].corpse&&distanceSq(enemies[i].x,enemies[i].z,px,pz)<VISIBILITY_RADIUS_SQ)drawCorpse(&enemies[i]);
}
