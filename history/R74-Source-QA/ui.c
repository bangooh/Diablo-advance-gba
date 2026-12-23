typedef unsigned U;
typedef unsigned char B;
#define W(a) (*(volatile U*)(a))
#define C(a) (*(volatile B*)(a))
void icon(void){
 if(W(0x2025f70)||C(0x2025f74))return;
 U p=W(0x2025f6c),s=C(0x2028a3c+(C(0x2028a40)&3));
 const B*src=(const B*)0x8258afb;
 if(s>=28&&s<=30)src=(const B*)0x86fcb38+(s-28)*576;
 else if(s<27)src+=C(0x811d720+s)*576;

 B *dst=(B*)p+138*240+213;
 unsigned page=p==0x2016810;
 if(C(0x203ff99+page)==s+1 && *dst==src[0] && dst[19]==src[23])return;
 C(0x203ff99+page)=s+1;
 for(int y=0;y<20;y++)for(int x=0;x<20;x++)
  {B v=src[((y*77+32)>>6)*24+((x*77+32)>>6)];dst[y*240+x]=v==33?168:v==57?170:v==51?45:v;}
 C(0x300710c+page)=1;
}
