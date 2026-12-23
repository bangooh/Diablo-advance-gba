typedef unsigned U;
typedef unsigned char Byte;
typedef unsigned short H;
typedef struct {int x,y,d;} Point;
#define W(a) (*(volatile U*)(a))
#define B(a) (*(volatile Byte*)(a))
#define tier B(0x2025f7c)
#define cls W(0x2028a2c)
#define ticks W(0x20296dc)
#define strip(a) ((volatile const Byte*)(a))
#define T 0x203ffe0
static U length(U c,U a){
 if(a>=3)return 20-4*c;
 if(a==1)return 8;
 if(a==0)return c?8:10;
 return c==1?12:16;
}
U pose(void){
 U c=cls,a=0,f=0;
 U t=(ticks*20)>>14;
 if(B(0x20296d4)==1){
  U id=W(0x203aa08);
  U v=strip(0x811d73c)[id*16+9];
  a=v==2?3:v==3?4:5;
  f=t;
 }else if(B(0x2028a24)|| (c&&W(0x2028a28))){
  a=2;
  if(!c||!W(0x2028a28))f=((U(*)(U))0x8060c2c)(length(c,a));
  else if(c==2)f=t;
  else{
   U limit=W(0x20399f4)>2458?7374:2458;
   f=ticks>limit?0:((limit-ticks)*20)>>14;
  }
 }else if(W(0x2028a10)){a=1;f=(W(0x2028a34)>>9)&7;}
 else f=(W(0x202970c)>>2)%length(c,0);
 if(f>=length(c,a))f=length(c,a)-1;
 if(!W(0x2028a48))a=6;
 U v=f|(a<<5)|(tier<<8)|((W(0x2028a14)>0||a==6)<<10)|((W(0x2028a1c)!=0)<<11);
 return v?v:4095;
}
typedef struct {U at,pal;H w,h;short x,y,fx,fy;} Sprite;
typedef struct {U at;Byte w,h;short x,y,pad;} Spell;
void battle(U shadow,Point p){
 U v=*(volatile H*)(T+20),c=B(T+23),a=(v>>5)&7,n=(v>>8)&3,f=v&31;
 U dir=(((B(T+16)-W(0x2028a4c)+16)>>5)+4)&7;
 if(n>2||a>6||c>2)return;
 if(shadow){
  ((void(*)(int,int,int,int))0x806ef50)(p.y,p.x-8,p.x+9,145);
  ((void(*)(int,int,int,int))0x806ef50)(p.y+1,p.x-9,p.x+10,145);
  return;
 }
 if(a==6){a=0;f=0;}
 U count=length(c,a);
 if(f>=count)return;
 U i=dir*count+f,flash=(v>>10)&1;
 if(n||(!c&&a<3)){
  U old=tier;tier=n;
  ((void(*)(int,int,int,U,U,U,U))0x8060c8c)(p.x,p.y,p.d,c,a,i,flash);
  tier=old;
 }else if(a<3){
  const volatile Byte *clip=(c==2&&a==2)?strip(0x829f134):strip(0x8130490)+((c-1)*3+a)*4;
  const Sprite *s=(const Sprite*)0x8120474+*(const volatile H*)clip+i;
  Byte *pixels=((Byte*(*)(const Sprite*))0x8050794)(s);
  ((void(*)(Byte*,int,int,int,int,int,int,int,int,const H*))0x86fd2c8)(pixels,s->w,s->h,p.x-s->x,p.y-s->y,s->w,s->h,0,flash,(const H*)0x821e6ea+s->pal);
 }else{
  U k=strip(0x823823c)[c*3+a-3];
  const Spell *s=(const Spell*)0x8117540+((const H*)0x81143c4)[k*2]+i;
  ((void(*)(const Spell*,int,int,int,int,int))0x806efb4)(s,p.x-s->x,p.y-s->y,s->w,s->h,0);
 }
 if((v&2048)&&a<3)((void(*)(int,int,int,int))0x8060d90)(p.x,p.y,p.d,99);
}
// Dungeon only. Reuse the town animation byte as the Q8 phase fraction.
#define shown (*(volatile H*)(T+20))
#define frac B(T+17)
void advance(U dt){
 U v=shown,a=v>>5&7,c=B(T+23);
 if(a>=6||c>2)return;
 U n=length(c,a);
 U q=frac+((dt*(a==0?15:20))>>6);
 U f=(v&31)+(q>>8);
 frac=q;
 if(f>=n)f=a<2?0:n-1;
 shown=(v&~31)|f;
}
void correct(U v){
 U a=v>>5&7,old=shown,f=v&31,last=old&31;
 if(a>=7||B(T+23)>2||f>=length(B(T+23),a))return;
 if(((v^old)&224)||(a>=2&&last>f+4)){
  frac=0;
  if(a>=2&&a<6&&f<=4)f=0;
 }else if(a>=2&&a<6){
  if(f>last+2)f=last+1;
  else if(last>f+2)frac=0;
  if(f<last)f=last;
 }else if(a<2&&f<=last+1&&last<=f+1)f=last;
 shown=(v&~31)|f;
}
