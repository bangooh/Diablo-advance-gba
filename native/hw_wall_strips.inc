/* Experimental upright walls: double-buffered OBJ art, 12 affine strips.
 * Each strip uses three 8x32 objects and a shared matrix. Software keeps
 * depth and clears its color only where the hardware surface wins. */
#if !CAMERA_UPRIGHT_WALLS
#error HW_WALL_STRIPS requires CAMERA_UPRIGHT_WALLS
#endif
#define HWS_MAX 12
#define HWS_BASE 12288
#define HWS_BANK 9216
static short hwsAttrs[2][HWS_MAX][3][3],hwsMatrices[2][HWS_MAX][4];
static short hwsDepth[2][HWS_MAX];
static int hwsCount[2],hwsShown,hwsBuilt;
static unsigned hwsAccepted,hwsRejected,hwsUploads,hwsCacheHits;
static const u8*hwsTexture[2][HWS_MAX];
static short hwsColumns[2][HWS_MAX][8];
static ROM_CODE void hwWallsBegin(void){hwsBuilt=hwsShown^1;hwsCount[hwsBuilt]=0;}
static ROM_CODE void hwWallsFlip(void){
 volatile u16*o=(volatile u16*)0x07000000;int b=hwsBuilt,n=hwsCount[b];
 int order[HWS_MAX];for(int i=0;i<n;i++)order[i]=i;
 for(int i=1;i<n;i++){int t=order[i],j=i;while(j&&hwsDepth[b][order[j-1]]>hwsDepth[b][t]){order[j]=order[j-1];j--;}order[j]=t;}
 for(int i=0;i<HWS_MAX;i++){
  for(int j=0;j<3;j++){int k=32+i*3+j; if(i<n){int a=order[i];for(int t=0;t<3;t++)o[k*4+t]=hwsAttrs[b][a][j][t];}else o[k*4]=0x200;}
  for(int k=0;k<4;k++)o[((8+i)*4+k)*4+3]=hwsMatrices[b][i][k];
 }
 hwsShown=b;
}
static __attribute__((noinline)) void hwsDepthColumn(int x,int lo,int hi,int depth){
 u16*d=sceneDepth+lo*240+x;volatile u16*p=fb+lo*120+(x>>1);unsigned mask=x&1?255:65280;
 for(int y=lo;y<hi;y++,d+=240,p+=120)if(depth<=*d){*d=depth;*p&=mask;}
}
static ROM_CODE int hwWallsFace(const WallVertex*v,const u8*tex,int opaque){
 if(inTown||!opaque||wallRawShadeLut||v[0].side!=v[3].side||v[1].side!=v[2].side||
 v[0].d!=v[3].d||v[1].d!=v[2].d||v[0].v!=80*32||v[1].v!=80*32||v[2].v||v[3].v)return 0;
 if(v[0].d<256||v[1].d<256||v[0].d>1100||v[1].d>1100)return 0;
 /* Screen coordinates in 8-bit fractional pixels. */
 int sx[2],top[2],bot[2],w[2],u[2];
 for(int i=0;i<2;i++){
  int d=v[i].d;
  sx[i]=CAMERA_CENTER_X*256+divi(v[i].side*CAMERA_FOCAL*64,d);
  bot[i]=GROUND_Y*256-divi(v[i].rise*CAMERA_FOCAL*64,d);
  top[i]=GROUND_Y*256-divi(v[3-i].rise*CAMERA_FOCAL*64,d);
  w[i]=divi(1<<24,d);u[i]=(v[i].u/32)*w[i];
 }
 if(sx[0]>sx[1]){int t;
#define HWS_SWAP(a) t=a[0];a[0]=a[1];a[1]=t
 HWS_SWAP(sx);HWS_SWAP(top);HWS_SWAP(bot);HWS_SWAP(w);HWS_SWAP(u);
#undef HWS_SWAP
 }
 int start=wallPixel(sx[0]),end=wallPixel(sx[1]);if(start<0)start=0;if(end>240)end=240;
 int width=end-start,den=sx[1]-sx[0];
 if(width<12||den<=0||bot[0]-top[0]<24*256||bot[1]-top[1]<24*256||
 bot[0]-top[0]>150*256||bot[1]-top[1]>150*256)return 0;
 int n=(width+11)/12,b=hwsBuilt;
 if(hwsCount[b]+n>HWS_MAX){hwsRejected++;return 0;}
 /* Reject steep shears which would clip a doubled 8x32 OBJ canvas. */
 if(absi(top[1]-top[0])*2>den)return 0;
 for(int j=0;j<n;j++){
  int x0=start+width*j/n,x1=start+width*(j+1)/n,sw=x1-x0;
  int mid=(x0+x1)*128,frac=(int)(((long long)(mid-sx[0])*65536)/den);
  int t=top[0]+(int)(((long long)(top[1]-top[0])*frac)>>16);
  int bottom=bot[0]+(int)(((long long)(bot[1]-bot[0])*frac)>>16),h=bottom-t;
  int iw=w[0]+(int)(((long long)(w[1]-w[0])*frac)>>16),depth=divi(1<<24,iw);
  int slot=hwsCount[b]++,tileByte=HWS_BASE+b*HWS_BANK+slot*768;
  hwsDepth[b][slot]=depth;
  int pa=divi(8*256,sw),pd=divi(80*65536,h);
  int slope=divi((top[1]-top[0])*256,den),pc=-((slope*pd)>>8);
  hwsMatrices[b][slot][0]=pa;hwsMatrices[b][slot][1]=0;
  hwsMatrices[b][slot][2]=pc;hwsMatrices[b][slot][3]=pd;
  int tx[8];
  for(int k=0;k<8;k++){
   int xx=x0*256+divi((2*k+1)*sw*128,8),f=(int)(((long long)(xx-sx[0])*65536)/den);
   int ww=w[0]+(int)(((long long)(w[1]-w[0])*f)>>16);
   int uu=u[0]+(int)(((long long)(u[1]-u[0])*f)>>16);
   tx[k]=divi(uu,ww);
  }
  const u8*lit=wallShadeSet?wallBlockTex(tx[4]<<16):tex;
  int upload=hwsTexture[b][slot]!=lit;
  for(int k=0;k<8;k++)if(hwsColumns[b][slot][k]!=tx[k])upload=1;
  if(upload){hwsUploads++;hwsTexture[b][slot]=lit;
  for(int k=0;k<8;k++)hwsColumns[b][slot][k]=tx[k];
  volatile u16*dst=(volatile u16*)(0x06010000+tileByte);
  for(int yy=0;yy<96;yy++)for(int k=0;k<8;k+=2){
   unsigned color=0;
   for(int q=0;q<2;q++)if(yy<80){int xx=tx[k+q];if(wallTextureWrap)xx&=31;else{if(xx<0)xx=0;if(xx>31)xx=31;}
    unsigned c=lit[yy*32+xx];if(c==255)c=0;color|=c<<(q*8);}
   dst[yy*4+k/2]=color;
  }
  }else hwsCacheHits++;
  for(int k=0;k<3;k++){
   int cy=(t+divi((k*32+16)*h,80)+128)>>8;
   hwsAttrs[b][slot][k][0]=((cy-32)&255)|0x100|0x200|0x2000|0x8000;
   hwsAttrs[b][slot][k][1]=(((x0+x1)/2-8)&511)|((8+slot)<<9)|(1<<14);
   hwsAttrs[b][slot][k][2]=((tileByte+k*256)/32)|(1<<10);
  }
  /* Preserve actor depth and existing software geometry. No hidden walls. */
  for(int x=x0;x<x1;x++){
   int tt=t+((slope*(x*256+128-mid))>>8),lo=wallPixel(tt),hi=wallPixel(tt+h);
   if(lo<0)lo=0;if(hi>VIEW_HEIGHT)hi=VIEW_HEIGHT;
   hwsDepthColumn(x,lo,hi,depth);
  }
 }
 terrainVisible=1;hwsAccepted++;return 1;
}
