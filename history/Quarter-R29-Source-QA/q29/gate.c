#define V(a) (*(volatile int*)(0x2000000+(a)))
#define B(a) (*(volatile unsigned char*)(0x2000000+(a)))
#define H(a) (*(volatile unsigned short*)(0x2000000+(a)))
#define I(a) (*(volatile int*)(0x3000000+(a)))
#define S(a) (*(volatile short*)(0x2000000+(a)))
#define X V(0x25f98)
#define Y V(0x25f94)
#define FX V(0x32340)
#define FY V(0x32344)
#define TOWN V(0x25fac)
#define L V(0x29a98)
typedef struct {int x,y,r,kind;} Gate;
static inline int dist(int x,int y){return x*x+y*y;}
static inline int close(int x,int y){return (unsigned)(x+480)<=960 && (unsigned)(y+480)<=960;}
static inline int test(Gate*g,int x,int y,int u,int v,int r,int k){
 if(!close(x-u,y-v))return 0;
 *g=(Gate){u,v,r,k};return 1;
}
__attribute__((noinline)) int nearby(Gate*g,int x,int y){
 int i=L;
 if(TOWN)return test(g,x,y,4480,14976,296,1);
 if((unsigned)i<15&&test(g,x,y,I(0x7134)*256+128,I(0x7138)*256+128,300,1))return 1;
 if((i<16||i==18)&&test(g,x,y,I(0x7124)-256,I(0x7128)-384,i<4||i==18?424:350,2))return 1;
 int u=0,v=0;
 if(i==1||i==2||i==5){
  if(i==5&&!B(0x26622))return 0;
  int p=(i==1?H(0x32696):i==2?H(0x32694):H(0x2663e));
  if(!p)return 0;
  int row=(p*52429u)>>22;
  u=(p-row*80)*256+128;v=row*256+128;
  if(i==2){u+=3072;v+=1792;}
  if(i==5){u+=1536;v+=1792;}
 }else if(i==14){
  for(int t=0;t<B(0x375c0)&&t<128;t++){
   int a=0x375ca+t*8;
   if(B(a+4)==18&&test(g,x,y,S(a),S(a+2),296,B(0x26623)>=2?3:0))return 1;
  }
  return 0;
 }else if(i==16||i==17){u=i==16?3712:13952;v=I(0x7128);}

 else if(i==19){u=4992;v=4224;}
 else return 0;
 return test(g,x,y,u,v,296,i==19&&B(0x26613)!=3?0:3);
}
__attribute__((section(".walk"))) void walk(int ox,int oy){
 Gate g;int x=FX>>8,y=FY>>8;
 if(!nearby(&g,x,y))return;
 int a=x-g.x,b=y-g.y,c=(ox>>8)-g.x,d=(oy>>8)-g.y;
 int limit=g.r*g.r;
 if(dist(a,b)>=limit||dist(a,b)>dist(c,d))return;
 if(dist(a,d)>=limit){FY=oy;return;}
 if(dist(c,b)>=limit){FX=ox;return;}
 FX=ox;FY=oy;
}
static const signed short offsets[][2]={{0,312},{312,0},{0,-312},{-312,0},{224,224},{224,-224},{-224,224},{-224,-224}};
__attribute__((section(".walk"))) void update(void){
 Gate g;int x=X,y=Y;
 if(V(0x25f70)||!nearby(&g,x,y))return;
 int r=dist(x-g.x,y-g.y);
 if(r<g.r*g.r){
  int best=0x7fffffff,px=x,py=y;
  for(int j=0;j<8;j++){
   int idx=j;
   if(g.kind==1&&!TOWN&&j<4)idx=(j+((L>=4&&L<8)?2:((L>=8&&L<12)||L==13?1:0)))&3;
   int u=g.x+offsets[idx][0],v=g.y+offsets[idx][1],d=dist(u-x,v-y);
   if(g.r==424){u+=offsets[idx][0]*7/16;v+=offsets[idx][1]*7/16;d=dist(u-x,v-y);}
   if(d>=best||u<256||v<256||u>=20224||v>=20224)continue;
   if(!TOWN&&B(0x20455+(v>>8)*80+(u>>8))!=1)continue;
   if(!((int(*)(int,int,int,int))0x804c214)(u,v,u,v))continue;
   px=u;py=v;best=d;
  }
  if(best!=0x7fffffff){X=px;Y=py;FX=px*256;FY=py*256;x=px;y=py;r=dist(x-g.x,y-g.y);}
 }
 if(g.kind==2&&r<(g.r==424?225280:159744))r=0;else if(g.kind==2)r=dist(x-I(0x7124),y-I(0x7128));
 if(g.kind&&r<(g.kind==2?32400:129024)&&V(0x25fa4)<=0){
  V(0x3aa20)=(int)(g.kind==1?"A  DOWN":g.kind==2?"A  UP":"A  ENTER");V(0x25fa4)=2048;
 }
}
