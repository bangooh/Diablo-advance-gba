typedef unsigned char u8;
typedef unsigned short u16;
typedef struct {u16 first,count;} Clip;
#include "tables.h"
const Clip *drop(unsigned k){
 if(k<8)return (const Clip*)0x0811e1ba+(k?k-1:0);
 unsigned id=*(u8*)(0x0203a0fc+(k-8)*16);
 return clips+(id<105?id:4);
}
#define TINT (*(const u8 *volatile *)0x0203c068)
#define TOWN (*(int*)0x02025fac)
#define BLIT ((void(*)(const u8*,int,int,int,int,int,int,int,int,const u16*))0x0806eedc)
void hero(const u8*p,int sw,int sh,int l,int t,int w,int h,int s,int flash,const u16*b){
 const u8*prev=TINT;
 if(!s&&(!prev||prev==(u8*)0x0813350c)) TINT=TOWN?townTint:heroTint;
 BLIT(p,sw,sh,l,t,w,h,s,flash,b);
 TINT=prev;
}
void monster(const void*p,int x,int y,int w,int h,int s,int flash){
 const u8*prev=TINT;
 if(flash)TINT=hit;else if(!prev&&(unsigned)s<=8)TINT=s?mobShade+(s-1)*256:heroTint;
 ((void(*)(const void*,int,int,int,int,int,int))0x080614b8)(p,x,y,w,h,s,0);
 TINT=prev;
}
static void reverse(u8*p,int sw,int sh){
 for(int y=0;y<sh;y++,p+=sw)for(int i=0,j=sw-1;i<j;i++,j--){
  u8 a=p[i];p[i]=p[j];p[j]=a;
 }
}
void npc(u8*p,int sw,int sh,int l,int t,int w,int h,int s,int flash,const u16*b){
 unsigned angle=(*(unsigned*)0x02028a4c+16)>>5&7;
 // Exclude cattle and the prone townsman. The decoder returns a writable frame.
 int standing=sw<=35&&!(sh==63&&sw>=28)&&sh<=68&&sh>sw&&((unsigned)p>>24)==2;
 int mirror=standing&&angle>=3&&angle<=6;
 if(standing&&(angle==2||angle==6)){int d=w>>4;l+=d;w-=2*d;}
 if(mirror)reverse(p,sw,sh);
 BLIT(p,sw,sh,l,t,w,h,s,flash,b);
 if(mirror)reverse(p,sw,sh);
}
int plan(int page,u8*needed,void*dst){
 u8*p=(u8*)0x0203c3d4;
 int x=*(int*)0x02025f98>>7,z=*(int*)0x02025f94>>7;
 if((unsigned)(x-32)>96||(unsigned)(z-32)>96){
  int count=0,existing=0;
  for(int i=0;i<128;i++)if(needed[i]){count++;existing=i;}
  for(int j=-32;j<32;j++){
   int v=z+j;
   int a=-32,e=32;
   if((unsigned)v<160){if(x<32)e=-x;else if(x>128)a=160-x;else continue;}
   u8*row=p+((v&63)<<6);
   for(int i=a;i<e;i++)if(row[(x+i)&63]==255){
    int d=i*i+j*j;
    unsigned k=d<144?113:d<256?119:d<400?121:d<576?123:d<784?125:127;
    if(!needed[k]){if(count>=63)k=existing;else{needed[k]=1;count++;}}
    row[(x+i)&63]=k;
   }
  }
 }
 return ((int(*)(int,u8*,void*))0x08063434)(page,needed,dst);
}
