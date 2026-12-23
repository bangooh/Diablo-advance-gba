typedef unsigned U;
#define W(a) (*(volatile int*)(a))
#define row W(0x20289cc)
#define col W(0x20289d0)
#define prev (*(volatile unsigned char*)0x203ff98)
#define held (W(0x20289d8)>=0)
enum {HEAD,RING1,RING2,NECK,HAND,SHIELD,CHEST};
void move(U key){
 int x=col,y=row;
 if(!(key&240))return;
 if(y==5){
  if(key&64)y=3;
  else if((key&32)&&x)x--;
  else if((key&16)&&x<9)x++;
 }else if(y==4){
  static const unsigned char dir[4][7]={
   {HEAD,RING1,RING1,HEAD,HAND,CHEST,HAND},
   {NECK,RING2,RING2,NECK,CHEST,SHIELD,SHIELD},
   {HEAD,HAND,SHIELD,NECK,HEAD,NECK,HEAD},
   {CHEST,10,11,SHIELD,RING1,RING2,12}};
  if((U)x>6)x=0;
  x=dir[key&64?2:key&128?3:key&32?0:1][x];
  if(x>=10){
   int c=prev;
   x=x==10?(c<3?c:1):x==11?(c>=7&&c<10?c:8):(c>=3&&c<7?c:5);
   y=0;
  }
 }else{
  int dx=key&32?-1:key&16?1:0,dy=key&64?-1:key&128?1:0;
  int item=held?-1:((int(*)(void))0x803a5d0)();
  for(int i=0;i<10;i++){
   x+=dx;y+=dy;
   if((U)x>9)return;
   if(y<0){prev=x;y=4;x=x<3?RING1:x<7?CHEST:RING2;break;}
   if(y==4){y=5;break;}
   if(item<0||*(volatile unsigned char*)(0x203a9d8+y*10+x)!=item)break;
  }
 }
 row=y;col=x;
}
typedef unsigned char B;
typedef struct {unsigned short x,z;B kind,data;unsigned short extra;} Prop;
void shrine(void){
 if(W(0x2025fac))return;
 int n=W(0x20375c0);
 Prop*p=(Prop*)0x20375ca;
 const B *map=*(const B**)0x300712c;
 if(!map||n>32)return;
 for(int i=0;i<n;i++){
  if(p[i].kind!=7&&p[i].kind!=8)continue;
  int x=p[i].x>>8,z=p[i].z>>8;
  for(int step=0;step<14;step++){
   int vertical=(step&1)^(p[i].kind==8);
   int u=x-(vertical?0:step/2),v=z-(vertical?step/2:0);
   if((U)(u-1)>77||(U)(v-1)>77)continue;
   int side=vertical?1:80,front=vertical?80:1;
   const B*c=map+v*80+u;
   if(c[0]!=1||c[-front]||c[side]!=1||c[-side]!=1||c[front]!=1)continue;
   int ok=1;
   for(int d=1;d<=step/2;d++)if(c[d*front]!=1)ok=0;
   for(int j=0;j<n;j++)if(i!=j){
    int a=(p[j].x>>8)-u,b=(p[j].z>>8)-v;
    if(a*a+b*b<=2)ok=0;
   }
   if(!ok)continue;
   p[i].x=u*256+128;p[i].z=v*256+128;p[i].kind=7+vertical;
   break;
  }
 }
}
