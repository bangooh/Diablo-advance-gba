/* Hardware-floor build: corpses as affine sprites between the floor (BG2)
 * and the software layer (BG0).
 *
 * A corpse is its death frame laid flat on the floor at the yaw it settled
 * with (corpses.inc). Over the few hundred world units a corpse covers,
 * the floor's perspective is close to affine, so one 64x64 affine sprite
 * per corpse shows it: its matrix maps screen pixels to the image through
 * the inverse of the floor projection's Jacobian at the corpse's centre.
 * Each corpse is lit by one level from its distance, baked into its tiles
 * when the image or the level changes. Walls, props and actors in BG0
 * cover corpses; the floor never does. No terrain rebuild draws them. */
#if HW_WALL_STRIPS
#define HW_CORPSE_SLOTS 3
#else
#define HW_CORPSE_SLOTS 8
#endif
#define HW_OBJ_TILES ((volatile u32*)0x06010000)
/* Eight 4KB tile blocks fill OBJ VRAM. A block on screen (in the OAM of
 * the shown buffer) is never rewritten: a corpse whose image or level
 * changed is baked into a block the screen does not use, and if none is
 * free it keeps its old level a frame longer. At most seven are shown, so
 * one block is always off screen. */
typedef struct { short enemy,frame,level,yaw; } HwCorpseSlot;
static HwCorpseSlot hwCorpseSlots[HW_CORPSE_SLOTS];
static int hwCorpseBlocks[2] FAST_DATA;
static u16 hwOam[2][HW_CORPSE_SLOTS*4] __attribute__((aligned(4)));
static short hwOamMatrix[2][HW_CORPSE_SLOTS][4];

static ROM_CODE void hwCorpseInit(void){
 for(int i=0;i<128;i++)((volatile u16*)0x07000000)[i*4]=0x200; /* all hidden */
 for(int i=0;i<HW_CORPSE_SLOTS;i++)hwCorpseSlots[i].enemy=-1;
 hwCorpseBlocks[0]=hwCorpseBlocks[1]=0;
 for(int b=0;b<2;b++)for(int i=0;i<HW_CORPSE_SLOTS;i++)hwOam[b][i*4]=0x200;
}
/* Death frame, scaled by f to fit 64x64 around its centre, shaded. */
static ROM_CODE void hwCorpseUpload(int slot,const MonsterFrame*sp,int level,float f,unsigned kind){
#if CAMPAIGN_NATIVE
 const u8*image=monsterImage(sp,kind),*lut=shades[level];
#else
 const u8*image=monsterPixels+sp->offset,*lut=shades[level];
#endif
 const int w=sp->w,h=sp->h,step=(int)(65536.0f/f);
 const int u0=(w<<15)-step*63/2,v0=(h<<15)-step*63/2;
 volatile u32*dst=HW_OBJ_TILES+slot*1024;
 for(int y=0;y<64;y++){
  int v=(v0+step*y)>>16;
  const u8*row=(unsigned)v<(unsigned)h?image+v*w:0;
  for(int tx=0;tx<8;tx++){
   u32 word[2]={0,0};
   if(row)for(int c=0,u=u0+step*tx*8;c<8;c++,u+=step){
    int ui=u>>16,a;
    if((unsigned)ui<(unsigned)w&&(a=row[ui])!=255)word[c>>2]|=(u32)lut[a]<<((c&3)*8);
   }
   volatile u32*d=dst+((y>>3)*8+tx)*16+(y&7)*2;d[0]=word[0];d[1]=word[1];
  }
 }
}
/* Screen position (subpixel) of a ground point. */
static void hwGroundPoint(float wx,float wz,float*sx,float*sy,float*depth,float*side){
 float s=sine[yaw]/256.0f,c=sine[(yaw+64)&255]/256.0f,dx=wx-px,dz=wz-pz;
 float sd=dx*c-dz*s,fw=dx*s+dz*c;
 float d=CAMERA_PLAYER_DEPTH+fw*CAMERA_PITCH_Z/(float)CAMERA_PITCH_UNIT;
 const float K=(float)CAMERA_FOCAL/CAMERA_FOCAL_UNIT;
 *sx=CAMERA_CENTER_X+K*sd/d;*sy=GROUND_Y-K*(fw*CAMERA_PITCH_Y/(float)CAMERA_PITCH_UNIT)/d;
 *depth=d;*side=sd;
}
static inline short hwFixed88(float v){int i=(int)(v*256.0f+(v<0?-0.5f:0.5f));return i<-32768?-32768:i>32767?32767:i;}
/* Sprite attributes for the coming flip into hwOam[b]; the other buffer is
 * on screen. Returns nonzero when a corpse is waiting for a free block. */
static int hwCorpsesPrepare(int b){
 typedef struct { short enemy,frame,level,x,y; short m[4]; float f; } Want;
 Want want[HW_CORPSE_SLOTS];int n=0;
 const float ys=sine[yaw]/256.0f,yc=sine[(yaw+64)&255]/256.0f;
 const float K=(float)CAMERA_FOCAL/CAMERA_FOCAL_UNIT,PZ=CAMERA_PITCH_Z/(float)CAMERA_PITCH_UNIT,PY=CAMERA_PITCH_Y/(float)CAMERA_PITCH_UNIT;
 for(int i=0;i<MONSTER_COUNT&&n<HW_CORPSE_SLOTS-1;i++){
  Enemy*m=&enemies[i];
  if(!m->corpse)continue;
  int dsq=distanceSq(m->x,m->z,px,pz);if(dsq>=VISIBILITY_RADIUS_SQ)continue;
  if(m->corpse==1)settleCorpse(m);
  int level=divi(root(dsq)*15,VISIBILITY_RADIUS);if(level>14)continue;
  const MonsterFrame*sp=&monsterFrames[m->fromX];
  /* Image <- world: u right along the settled yaw, v down the screen at
   * settling (floor foreshortening undone), as corpseImagePass. */
  const float cs=sine[(m->fromZ+64)&255]/256.0f,sn=sine[m->fromZ&255]/256.0f;
  const float k=3344.0f*256/4194304,k2=CORPSE_FLOOR_V*256.0f/4194304;
  const float a00=cs*k,a01=-sn*k,a10=-sn*k2,a11=-cs*k2;
  /* World offset of the image centre from the corpse position. */
  float du=sp->w*0.5f-sp->ax,dv=sp->h*0.5f-sp->ay,detA=a00*a11-a01*a10;
  float wx=m->x+(a11*du-a01*dv)/detA,wz=m->z+(-a10*du+a00*dv)/detA;
  float sx,sy,d,sd;hwGroundPoint(wx,wz,&sx,&sy,&d,&sd);
  if(d<200)continue;
  /* Screen <- world Jacobian at the centre. */
  float ax=K/d,bx=K*sd*PZ/(d*d),ey=K*PY*CAMERA_PLAYER_DEPTH/(d*d);
  float j00=ax*yc-bx*ys,j01=-ax*ys-bx*yc,j10=-ey*ys,j11=-ey*yc,detJ=j00*j11-j01*j10;
  if(detJ>-1e-6f&&detJ<1e-6f)continue;
  float i00=j11/detJ,i01=-j01/detJ,i10=-j10/detJ,i11=j00/detJ;
  int big=sp->w>sp->h?sp->w:sp->h;float f=big>60?60.0f/big:1.0f;
  int x=(int)(sx+(sx<0?-0.5f:0.5f))-64,y=(int)(sy+(sy<0?-0.5f:0.5f))-64;
  if(x<=-128||x>=240||y<=-128||y>=VIEW_HEIGHT)continue;
  Want*w=&want[n++];
  w->enemy=i;w->frame=m->fromX;w->level=level;w->x=x;w->y=y;w->f=f;
  /* Matrix entries ride in OAM attribute 3 of four consecutive sprites. */
  w->m[0]=hwFixed88(f*(a00*i00+a01*i10));w->m[1]=hwFixed88(f*(a00*i01+a01*i11));
  w->m[2]=hwFixed88(f*(a10*i00+a11*i10));w->m[3]=hwFixed88(f*(a10*i01+a11*i11));
 }
 const int shown=hwCorpseBlocks[b^1];int used=0,pending=0;
 signed char block[HW_CORPSE_SLOTS];
 /* Blocks already holding the exact image, on screen or not. */
 for(int j=0;j<n;j++){
  block[j]=-1;
  for(int k=0;k<HW_CORPSE_SLOTS;k++){
   HwCorpseSlot*s=&hwCorpseSlots[k];
   if(!(used>>k&1)&&s->enemy==want[j].enemy&&s->frame==want[j].frame&&s->level==want[j].level){block[j]=k;used|=1<<k;break;}
  }
 }
 /* New images into blocks off screen; else the old level stays. */
 for(int j=0;j<n;j++){
  if(block[j]>=0)continue;
  Want*w=&want[j];int k;
  for(k=0;k<HW_CORPSE_SLOTS;k++)if(!((used|shown)>>k&1))break;
  if(k<HW_CORPSE_SLOTS){
   hwCorpseUpload(k,&monsterFrames[w->frame],w->level,w->f,enemies[w->enemy].type);
   hwCorpseSlots[k].enemy=w->enemy;hwCorpseSlots[k].frame=w->frame;hwCorpseSlots[k].level=w->level;
   block[j]=k;used|=1<<k;continue;
  }
  pending=1;
  for(k=0;k<HW_CORPSE_SLOTS;k++){
   HwCorpseSlot*s=&hwCorpseSlots[k];
   if(!(used>>k&1)&&s->enemy==w->enemy&&s->frame==w->frame){block[j]=k;used|=1<<k;break;}
  }
 }
 u16*oam=hwOam[b];int slot=0;
 for(int j=0;j<n;j++){
  if(block[j]<0)continue;
  const Want*w=&want[j];
  oam[slot*4+0]=(u16)((w->y&255)|0x100|0x200|0x2000);
  oam[slot*4+1]=(u16)((w->x&511)|(slot<<9)|(3<<14));
  oam[slot*4+2]=(u16)((block[j]*128)|((HW_WALL_STRIPS?2:1)<<10));
  oam[slot*4+3]=0;
  for(int k=0;k<4;k++)hwOamMatrix[b][slot][k]=w->m[k];
  slot++;
 }
 for(;slot<HW_CORPSE_SLOTS;slot++)oam[slot*4]=0x200;
 hwCorpseBlocks[b]=used;
 return pending;
}
/* At the flip (VBlank): the prepared sprites and matrices into OAM. */
static void hwCorpsesFlip(int b){
 volatile u16*oam=(volatile u16*)0x07000000;
 for(int i=0;i<HW_CORPSE_SLOTS;i++){
  oam[i*4]=hwOam[b][i*4];oam[i*4+1]=hwOam[b][i*4+1];oam[i*4+2]=hwOam[b][i*4+2];
  for(int k=0;k<4;k++)oam[(i*4+k)*4+3]=hwOamMatrix[b][i][k];
 }
}
/* Corpses change with the camera, or when one settles or is removed. */
static int hwCorpseSignature(void){
 int sig=0;
 for(int i=0;i<MONSTER_COUNT;i++)if(enemies[i].corpse)sig=sig*31+i*977+enemies[i].fromX+enemies[i].corpse;
 return sig;
}
