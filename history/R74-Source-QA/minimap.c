typedef unsigned char B;
typedef unsigned U;
#define FLAG (*(volatile B*)0x20296f4)
#define W(x) (*(volatile U*)(x))
// Reuse the old 5000-entry minimap buffer. 96 slots per row for 3 bit masks.
typedef struct { U used[81*3]; B edge[81*96]; B seen[400]; U marker,level; } Cache;
_Static_assert(sizeof(Cache)<=10000,"map budget");
#define M ((Cache*)0x203d54c)
#define EDGE(x,y) (M->edge[(y)*96+(x)])
#define MASK(x,y) (M->used[(y)*3+((x)>>5)])
// The native edge classifier uses visibility in aligned 2x2 blocks.
// Refresh the nine affected vertices, then update their connecting lines.
static void refresh(int x,int y){
 for(int v=y;v<=y+2;v++)for(int u=x;u<=x+2;u++){
  B *p=&EDGE(u,v);
  *p=(*p&240)|((U(*)(int,int))0x80676bc)(u,v);
 }
 for(int v=y-1;v<=y+3;v++)for(int u=x-1;u<=x+3;u++){
  if((U)v>80||(U)u>80)continue;
  B *p=&EDGE(u,v);
  U e=*p&15,b=1u<<(u&31);
  if(!e){
   if(*p){ *p=0; MASK(u,v)&=~b; }
   continue;
  }
  U a=(e&1)&&u<80&&(p[1]&15);
  U d=(e&2)&&v<80&&(p[96]&15);
  U corner=(a||((e&4)&&u&&(p[-1]&15)))&&(d||((e&8)&&v&&(p[-96]&15)));
  *p=e|16|(a<<5)|(d<<6)|(corner<<7);
  MASK(u,v)|=b;
 }
}
void map_tick(void){
 U level=W(0x2029a98)|(W(0x2025fac)<<16);
 if(!FLAG||M->marker!=0x74514d50||M->level!=level){
  for(U i=0;i<sizeof(Cache)/4;i++)((volatile U*)M)[i]=0;
  M->marker=0x74514d50;M->level=level;
 }else if(FLAG==1)return;
 FLAG=2;
 int budget=5;
 // Visit nearby blocks first when entering a previously explored level.
 int row=W(0x2025f94)>>9,col=W(0x2025f98)>>11;
 for(int i=0;i<79;i++){
  int y=row+((i&1)?-(i+1)/2:i/2);
  if((U)y>=40)continue;
  for(int h=0;h<19;h++){
   int j=col+((h&1)?-(h+1)/2:h/2);
   if((U)j>=10)continue;
   B *p=(B*)0x203a688+y*20+j;
   U s=p[0]|p[10];s=(s|(s>>1))&85;
   B *q=&M->seen[y*10+j];
   U diff=*q^s;
   if(!diff)continue;
   for(int k=0;k<8;k+=2)if(diff&(1<<k)){
    refresh(j*8+k,y*2);*q^=1<<k;
    if(!--budget)return;
   }
  }
 }
 FLAG=1;
}
