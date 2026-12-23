typedef unsigned char u8;
typedef unsigned short u16;
#define REG(a) (*(volatile unsigned*)(a))
#define BYTE(a) (*(volatile u8*)(a))
static const u16 digits[]={075557,026227,071747,071717,055711,074717,074757,071122,075757,075717};
static void value(u8 *p,unsigned n){
 unsigned a=n?digits[n]:075557,b=n?digits[0]:074644,c=n?051245:074644;
 for(int y=4;y>=0;y--,a>>=3,b>>=3,c>>=3){
  u8 *d=p+y*240;
  for(int x=0;x<3;x++){
   d[x]=(a&(4>>x))?168:208;
   d[x+4]=(b&(4>>x))?168:208;
   d[x+8]=(c&(4>>x))?168:208;
  }
 }
}
static void copy(u8 *fb,int x,int y,int width,int h){
 const u8*base=(const u8*)0x08085948;
 for(int j=y;j<y+h;j++)
  for(int i=j*240+x;i<j*240+x+width;i+=2)
   *(u16*)(fb+i)=*(const u16*)(base+i);
}
void hud(void){
 ((void(*)(void))0x08457fb0)();
 if(REG(0x2025f70)||BYTE(0x2025f74))return;
 u8 *fb=(u8*)REG(0x2025f6c);
 int page=(unsigned)fb==0x2016810;
 unsigned v=REG(0x203fb80);
 if((v>>8)!=0x504f54||(v&15)>8||((v>>4)&15)>8)v=0x504f5433;
 // Support cached HUDs restored from pre-R56 emulator states too.
 int old=fb[116*240+8]!=170||fb[116*240+214]!=170||fb[139*240+10]!=170;
 unsigned slot=BYTE(0x2028a40)&3;
 v^=(slot+1)<<24;
 if(!old&&REG(0x203ffb8+4*page)==v&&fb[151*240+20]==168&&fb[132*240+233]==170)return;
 if(old){
  copy(fb,2,115,30,20);
  copy(fb,208,115,30,20);
  copy(fb,2,138,30,20);
 }
 REG(0x203ffb8+4*page)=v;
 value(fb+151*240+15,v&15);
 unsigned g=digits[slot+1];
 for(int y=4;y>=0;y--,g>>=3)
  for(int x=0;x<3;x++)fb[(128+y)*240+231+x]=(g&(4>>x))?170:208;
 BYTE(0x300710c+page)=1;
}
