typedef unsigned char U;
#define I(a) (*(volatile int*)(a))
#define B(a) (*(volatile U*)(a))
#define hp I(0x2028a48)
#define mp I(0x2039f80)
#define menu I(0x20289e0)
#define state I(0x203fb80)
#define delay I(0x203fb84)
#define tick ((void(*)(void))0x804cabc)
#define maxHP ((int(*)(void))0x803763c)
#define maxMP ((int(*)(void))0x80398e0)
#define consume ((int(*)(int))0x803aa18)
#define options ((void(*)(int))0x802be18)
#define text ((void(*)(int,int,const char*,int,int))0x8068740)
static int settings(void){
 unsigned s=state;
 if((s>>8)!=0x504f54u||(s&15)>8||((s>>4)&15)>8){state=0x504f5423;delay=0;}
 return state;
}
void step(void){
 tick();
 int s=settings();
 if(I(0x2039f98)<=1) delay=0;
 if(delay>0){delay--;if(delay)return;}
 if(hp<=0||I(0x2025fac)||I(0x2025f70)||I(0x2025f74))return;
 int h=s&15,m=(s>>4)&15;
 int lowH=h&&hp*10<=maxHP()*h;
 int lowM=m&&!(B(0x203776f)&2)&&mp*10<=maxMP()*m;
 if(!(lowH||lowM))return;
 int best=8,slot=-1,colors=0;
 for(int i=0;i<10;i++){
  int id=B(0x203a0b3+i),full=id>=78;
  if(full)id-=77;
  if(id<1||id>3)continue;
  if(id!=3)colors=1;
  if((id==1&&!lowH)||(id==2&&!lowM))continue;
  int rank=id*2+full;
  if(rank<best){best=rank;slot=i;}
 }
 if(slot>=0&&!(colors&&best>=6)&&consume(slot))delay=20;
}
void keys(int k){
 int n=menu;
 if(k&64)n=n?n-1:6;
 if(k&128)n=n==6?0:n+1;
 menu=n;
 if(n<4){options(k&~192);return;}
 if(n==6){if(k&1){menu=4;options(1);}return;}
 int bit=(n-4)*4,s=settings(),v=(s>>bit)&15;
 if((k&16)&&v<8)v++;
 if((k&32)&&v)v--;
 state=(s&~(15<<bit))|(v<<bit);
}
void draw(void){
 ((void(*)(void))0x8066658)();
 for(int i=0;i<2;i++){
  int v=(settings()>>(i*4))&15;
  char str[]={'0'+v,'0','%',0};
  text(177,46+(4+i)*12,v?str:"Off",34,0);
 }
}
const char *const names[]={(void*)NAME0,(void*)NAME1,(void*)NAME2,(void*)NAME3,"Auto HP","Auto MP",(void*)NAME4};
