typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned int u32;
#define W(a) (*(volatile int*)(a))
#define H(a) (*(volatile u16*)(a))
#define B(a) (*(volatile u8*)(a))
#include "names.h"
// EWRAM beyond R51 BSS (ends at 0203ff40). Never part of the save payload.
#define TARGET W(0x203ff80)
#define EFFECT W(0x203ffb0)
#define NUMBER W(0x203ffb4)
void effect(int x,int y,const char *s){EFFECT=(int)s;NUMBER=-1;}
void counter(int x,int y,int n){NUMBER=n;}
void actor(int i,int pass,int bar){
 if(bar) TARGET=i+1;
 ((void(*)(int,int,int))0x806eed4)(i,pass,bar);
}
static const u16 glyph[]={
 075557,026227,071747,071717,055711,074717,074757,071122,075757,075717,
 025755,065656,034443,065556,074647,074644,034553,055755,072227,011152,
 055655,044447,057755,057775,025552,065644,025573,065655,034217,072222,
 055557,055552,055775,055255,055222,071247,011244,000700,002020,000002,022202,022000,002720,000000};
static unsigned font(unsigned c){
 if(c>='a'&&c<='z')c-=32;
 if(c>='A'&&c<='Z')return glyph[c-'A'+10];
 if(c>='0'&&c<='9')return glyph[c-'0'];
 return glyph[c=='/'?36:c=='-'?37:c==':'?38:c=='.'?39:c=='!'?40:c==39?41:c=='+'?42:43];
}
static void line(u8 *fb,int y,const char*s,int n,int color){
 int width=4*n;
 for(int i=0;i<n;i++){
  int c=s[i]&~32;
  if(c=='W'||c=='M'||c=='N')width+=2;
 }
 int wide=width<=(y==136?88:110);
 u8 *p=fb+y*240+120-(wide?width:4*n)/2;
 while(n--){
  int c=*s&~32;
  if(wide&&(c=='W'||c=='M'||c=='N')){
   static const u8 shapes[3][5]={{17,17,21,21,10},{17,27,21,17,17},{17,25,21,19,17}};
   const u8 *g=shapes[c=='W'?0:c=='M'?1:2];
   for(int j=0;j<5;j++)for(int i=0;i<5;i++)if(g[j]&(16>>i))p[240*j+i]=color;
   p+=6;s++;continue;
  }
  unsigned v=font(*s++);
  for(int j=960;j>=0;j-=240,v>>=3){
   if(v&4)p[j]=color;
   if(v&2)p[j+1]=color;
   if(v&1)p[j+2]=color;
  }
  p+=4;
 }
}
static int len(const char*s){int i=0;while(i<52 && s[i])i++;return i;}
static char *num(char *p,unsigned v){
 if(v>=10)p=num(p,v/10);
 *p++='0'+v%10;*p=0;return p;
}
static unsigned dist(int x,int y){
 int dx=W(0x2025f98)-x,dy=W(0x2025f94)-y;
 return (unsigned)dx*dx+(unsigned)dy*dy;
}
static const char*const props[]={"","CHEST","SARCOPHAGUS","BARREL","","LEVER","CRATE","SHRINE","SHRINE","LEVER","LEVER","CRUCIFIED SKELETON","CRUCIFIED SKELETON","CRUCIFIED SKELETON","SHRINE","MAGIC CIRCLE","STONE TABLET","WEAPON RACK","WEAPON RACK","BONES","CHEST","BOOK","BOOK","BOOK","BOOK","BOOK"};
static const u8 town[][2]={{54,24},{47,25},{16,55},{72,67},{35,21},{3,34},{47,8},{54,16},{63,3}};
static const char*const drops[]={"","GOLD","HEALING POTION","MANA POTION","TEMPERED SWORD","TEMPERED BOW","TEMPERED STAFF","PATROL TOKEN"};
static const char*const classes[]={"WARRIOR","ROGUE","SORCERER"};
static void show(u8 *fb,int idx){
 int idle=0;
 int level=W(0x2029a98),inTown=W(0x2025fac),a=0,b=0,color=170;
 const char *name=0,*sub=0;
 char buf[32];
 unsigned m=0x2028a54+idx*40;
 int msg=W(0x2025fa4)>0&&!W(0x2039f88)?W(0x203aa20):0;
 if(msg==0x9ffb99f&&(inTown||(unsigned)level<15)){name="DOWN TO LEVEL";a=inTown?1:level+2;sub="A  ENTER";}
 else if(msg==0x9ffb990&&(unsigned)level<16){name=level?"UP TO LEVEL":"UP TO TOWN";a=level;sub="A  ENTER";}
 else if(msg==0x9ffb996){name="PORTAL";sub="A  ENTER";}
 else if(msg)name=(const char*)msg;
 else if(!inTown && (unsigned)idx<80 && (short)H(m+24)>0 && B(m+28)<249){
  int t=B(m+28);name=names[t];a=H(m+24);b=H(m+26);color=t>=97&&t<177||t==54||t==55||t==96?170:174;
  sub="HIT POINTS ";
 }else if(inTown){
  for(int i=0;i<9;i++)if(dist(town[i][0]*256+128,town[i][1]*256+128)<350*350){
   name=((const char*const*)0x829e03c)[i];sub="A  TALK";break;
  }
  if(dist(17*256+128,58*256+128)<320*320){name="DOWN TO LEVEL";a=1;sub="A  ENTER";}
 }else{
  if(W(0x2039f84)&&dist(W(0x2039fa4),W(0x2039fa8))<280*280){name="TOWN PORTAL";sub="A  ENTER";}
  else if(level>=0&&level<16){
   if(W(0x3007124)&&dist(W(0x3007124),W(0x3007128))<300*300){name=level?"UP TO LEVEL":"UP TO TOWN";a=level;sub="A  ENTER";}
   else if(level<15&&dist(W(0x3007134)*256+128,W(0x3007138)*256+128)<300*300){name="DOWN TO LEVEL";a=level+2;sub="A  ENTER";}
  }
 }
 if(!name&&W(0x203a0c0)){
  unsigned best=280*280;
  for(int i=0;i<16;i++){
   int p=0x2039fb0+8*i,k=B(p+6);if(!k)continue;
   unsigned d=dist(H(p),H(p+2));if(d>=best)continue;
   best=d;name=k<8?drops[k]:"ITEM";a=k==1?H(p+4):0;sub="A  PICK UP";
  }
 }
 if(!name&&!inTown){
  unsigned best=290*290;
  for(int i=0,n=B(0x20375c0);i<n&&i<32;i++){
   int p=0x20375ca+i*8,t=B(p+4);
   if(!t||t>=26||t==4||B(p+5)||((unsigned)W(0x20375c4)>>(i&31)&1))continue;
   unsigned d=dist(H(p),H(p+2));if(d>=best)continue;
   best=d;name=props[t];sub=t==3||t==6?"A  BREAK":t==1||t==2||t==20?"A  OPEN":t>=21?"A  READ":"A  USE";
  }
 }
 if(!name){
  idle=1;int c=W(0x2028a2c);name=(unsigned)c<3?classes[c]:"HERO";
  a=W(0x2028a48);b=W(0x2039f80)>>6;sub="HP ";
 }
 // Cache the data, not a frame. Native HUD refreshes must invalidate the cache.
 volatile int *key=(volatile int*)0x203ff84;
 int status=EFFECT,number=NUMBER;
 int page=(int)fb==0x2016810;
 if(!B(0x300710c+page)&&key[0]==(int)name&&key[1]==(int)sub&&key[2]==a&&key[3]==b&&key[4]==(int)fb&&key[5]==color&&key[6]==status&&key[7]==number&&((unsigned)msg-0x2000000>=0x40000))return;
 key[0]=(int)name;key[1]=(int)sub;key[2]=a;key[3]=b;key[4]=(int)fb;key[5]=color;key[6]=status;key[7]=number;
 for(int y=135;y<=138;y++)for(int x=76;x<172;x+=4)
  *(u32*)(fb+y*240+x)=0xe1e1e1e1;
 for(int y=139;y<=152;y++){
  u32 *p=(u32*)(fb+240*y+64);
  for(int i=0;i<28;i+=4)p[i]=p[i+1]=p[i+2]=p[i+3]=0xe1e1e1e1;
 }
 if(name==drops[1]&&a){
  char *p=num(buf,a);const char *end=a==1?" GOLD PIECE":" GOLD PIECES";
  while((*p++=*end++)){}
  name=buf;a=0;
 }
 if(sub&&sub[0]=='H'){
  char *p=buf;while(*sub)*p++=*sub++;
  p=num(p,a>0?a:0);
  if(buf[1]=='P'){*p++=' ';*p++=' ';*p++='M';*p++='P';*p++=' ';}else *p++='/';
  num(p,b>0?b:0);sub=buf;
 }else if(sub&&a){
  char *p=buf;while(*name)*p++=*name++;
  *p++=' ';num(p,a);name=buf;
 }
 int n=len(name),row=139;
 if((idle||number>=0||status==0x80785a8||status==0x8078579)&&((unsigned)status-0x8000000)<0x2000000){
  char text[28];int k=0;const char *src=(const char*)status;
  while(k<16&&src[k]){text[k]=src[k];k++;}
  if(number>=0&&number<100000){text[k++]=' ';num(text+k,number);k=len(text);}
  if(k<=22)line(fb,136,text,k,175);
  row=142;
 }
 if(n>27){
  int k=27;while(k>12&&name[k]!=' ')k--;
  if(k==12||n-k>28)k=27;
  line(fb,row,name,k,color);name+=k;if(*name==' ')name++;
  int z=len(name);line(fb,row+6,name,z>27?27:z,168);
 }else{
  line(fb,sub?row:row+2,name,n,color);
  if(sub)line(fb,row+6,sub,len(sub),168);
 }
 B(0x300710c+page)=1;
}
void panel(void){
 int i=(unsigned)TARGET-1;TARGET=0;
 ((void(*)(void))0x8025b18)();
 if(!W(0x2025f70)&&!B(0x2025f74))show((u8*)W(0x2025f6c),i);
 else W(0x203ff84)=0;
}
