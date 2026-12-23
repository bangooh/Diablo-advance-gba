typedef unsigned char U;
typedef unsigned short H;
typedef unsigned W;
#define I(a) (*(volatile int*)(a))
#define X I(0x2025f98)
#define Z I(0x2025f94)
#define YAW I(0x2028a4c)
#define MOV I(0x2028a10)
#define TOWN I(0x2025fac)
#define CX I(0x203afa0)
#define CZ I(0x203afa4)
#define CY I(0x203afa8)
#define SN(a) ((const short*)0x80942d0)[(a)&255]
#define ABS(a) __builtin_abs(a)
#ifndef LIMIT
#define LIMIT 160
#endif
// Camera rotation, an exact stop, and invalidated terrain all use the native path.
int changed(void){
 int x=X-CX,z=Z-CZ,a=YAW;
 if(a!=CY)return 1;
 if(!(x|z))return 0;
 if((TOWN&&(ABS(x)>=80||ABS(z)>=80))||!MOV||ABS(x)>=LIMIT||ABS(z)>=LIMIT)return 1;
 int side=x*SN(a+64)-z*SN(a);
 return ABS(side)>40*256;
}
static inline void copy(void *src,void *dst,W words){
 volatile W *dma=(volatile W*)0x40000d4;
 dma[0]=(W)src;dma[1]=(W)dst;dma[2]=0x84000000|words;
 __asm__ volatile("nop\nnop":::"memory");
}
void restore(void){
 int x=X-CX,z=Z-CZ,a=YAW,sn=SN(a),cs=SN(a+64);
 if(ABS(x)>192||ABS(z)>192||a!=CY){for(int j=0;j<6720;j+=240)copy((W*)0x202ba3c+j,(W*)I(0x2025f6c)+j,240);return;}
 int f=(x*sn+z*cs)>>8,side=(x*cs-z*sn)>>8;
 U *src=(U*)0x202ba3c,*dst=(U*)I(0x2025f6c);
 // Approximate the short displacement with scanline transfers. BG2 and actors use live coordinates.
 if(!side){
  int y=0;
  while(y<112){
   int row=y-((f*(y+44)+512)>>10);
   int len=1;
   if(row<0)row=0;
   if(row>111)row=111;
   while(len<4 && y+len<112 && row+len<112 && (y-((f*(y+len+44)+512)>>10))==row)len++;
   copy(src+row*240,dst+y*240,len*60);
   y+=len;
  }
  return;
 }
 for(int y=0;y<112;y++,dst+=240){
  int row=y-((f*(y+44)+512)>>10);
  if(row<0)row=0;
  if(row>111)row=111;
  int shift=((side*(y+47)+1024)>>11)*4;
  if(shift>16)shift=16;if(shift< -16)shift=-16;
  U *p=src+240*row;
  if(shift>=0){
   copy(p+shift,dst,60-(shift>>2));
   for(int j=240-shift;j<240;j+=4)*(W*)(dst+j)=p[239]*0x1010101;
  }else{
   copy(p,dst-shift,60+(shift>>2));
   for(int j=0;j<-shift;j+=4)*(W*)(dst+j)=p[0]*0x1010101;
  }
 }
}
typedef struct {short x,z,hp,ticks,age,power;U target,spell,level,delay,heading,action;} Effect;
void magic(unsigned view){
 if(view>=16 && view<32){
  const Effect *pool=(const Effect*)0x2039d38,*e=pool+view-16;
  if(e->action==129 || (e->action==128 && (e->spell==20||e->spell==3))){
   for(const Effect *p=e+1;p<pool+16;p++)
    if(p->spell==e->spell && p->action==e->action && (p->x>>8)==(e->x>>8) && (p->z>>8)==(e->z>>8))return;
  }
 }
 ((void(*)(unsigned))0x8052880)(view);
}
void arc(int pose,int x,int y,int d){
 if(d<=0)return;
 int scale;
 __asm__ volatile("mov r0,%1\n mov r1,%2\n swi 0x60000\n mov %0,r0":"=r"(scale):"r"(132000),"r"(d):"r0","r1","r2","r3","cc");
 const H *p=(const H*)0x8248d58+pose*96;
 H *fb=(H*)I(0x2025f6c);
 int check=*(volatile U*)0x203af64 && I(0x203af70);
 for(int j=0;j<96;j++){
  int v=p[j];if(v==65535)break;
  int u=(x+((((v&127)-42)*scale)>>8))&~1;
  int r=y+(((((v>>7)&63)-78)*scale)>>8);
  if((W)u>=240||(W)r>=111)continue;
  int i=r*240+u;
  if(check&&((const H*)0x2000010)[i]<=d)continue;
  H color=v<8192?0x090b:v<16384?0x1014:0x1914;
  fb[i>>1]=color;fb[(i>>1)+120]=color;
 }
}
