typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned int u32;
#define W(a) (*(volatile int*)(a))
#define H(a) (*(volatile u16*)(a))
#define B(a) (*(volatile u8*)(a))
#include "names.h"
// EWRAM beyond R51 BSS (ends at 0203ff40). Never part of the save payload.
#define TARGET W(0x203ff80)
// The ordinary port shows no skill title in an empty world panel.
void effect(void){}
void counter(void){}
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
 int wide=width<=(88);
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
static const char*const props[]={"","SMALL CHEST","SARCOPHAGUS","BARREL","","LEVER","CRATE","SHRINE","SHRINE","LEVER","LEVER","CRUCIFIED SKELETON","CRUCIFIED SKELETON","CRUCIFIED SKELETON","SHRINE","MAGIC CIRCLE","STONE TABLET","WEAPON RACK","WEAPON RACK","BONES","CHEST","BOOKSTAND","BOOKSTAND","SKELETON TOME","BOOKSTAND","BOOKSTAND","ARMOR STAND","BOOKCASE","BLOOD FOUNTAIN","PURIFYING SPRING","MURKY POOL","FOUNTAIN OF TEARS","GOAT SHRINE","BLOOD STONE PEDESTAL","ARMOR STAND"};
static const u8 town[][2]={{54,24},{47,25},{16,55},{72,67},{35,21},{3,34},{47,8},{54,16},{63,3},{50,71},{48,73},{51,67}};
static const char *const npc[]={"GRISWOLD","OGDEN","WOUNDED TOWNSMAN","ADRIA","GILLIAN","WIRT","PEPIN","CAIN","FARNHAM","COW","COW","COW"};
static const char*const drops[]={"","GOLD","HEALTH POTION","MANA POTION","TEMPERED SWORD","TEMPERED BOW","TEMPERED STAFF","PATROL TOKEN"};
#include "history.h"
#include "meta.h"
void newhero(int c){
 for(int j=0;j<SPECIES;j++)HISTORY[j]=0;
 ((void(*)(int))0x802d788)(c);
}
void damage(int after,unsigned kind,int before){
 if(after<=0&&before>0&&kind<249){
  volatile unsigned *h=HISTORY+meta[kind].base;
  if(*h!=~0u)(*h)++;
 }
 ((void(*)(int,unsigned,int))0x9a2c874)(after,kind,before);
}
typedef struct {int count;char s[5][23];} Box;
static void add(Box *q,const char *s){
 while(*s&&q->count<5){
  int n=0,space=0;
  while(n<22&&s[n]){if(s[n]==' ')space=n;n++;}
  if(s[n]&&space)n=space;
  char *d=q->s[q->count++];
  for(int j=0;j<n;j++)*d++=*s++;
  *d=0;while(*s==' ')s++;
 }
}
static char*cat(char*p,const char*s){while(*s)*p++=*s++;*p=0;return p;}
static void value(Box*q,const char*s,unsigned v){
 char buf[44];num(cat(buf,s),v);add(q,buf);
}
static void monster(Box*q,int t,unsigned kills){
 int r=meta[t].res>>3,im=meta[t].res&7;
 add(q,names[t]);
 if(t==54||t==55||t==96||(t>=100&&t<=102)){
  add(q,r?"SOME MAGIC RESISTANCES":"NO RESISTANCES");
  add(q,im?"SOME MAGIC IMMUNITIES":"NO IMMUNITIES");return;
 }
 value(q,"TOTAL KILLS : ",kills);
 if(kills>=30){
  char s[40];char*p=num(cat(s,"HIT POINTS : "),meta[t].lo);*p++='-';num(p,meta[t].hi);add(q,s);
 }
 if(kills>=15){
  static const char*const tags[]={"","MAGIC","FIRE","MAGIC/FIRE","LIGHTNING","MAGIC/LIGHT","FIRE/LIGHT","ALL"};
  char s[32];
  if(r){cat(cat(s,"RESISTS : "),tags[r&7]);add(q,s);}
  if(im){cat(cat(s,"IMMUNE : "),tags[im]);add(q,s);}
  if(!im&&!r)add(q,"NO MAGIC RESISTANCE");
 }
}
static void travel(Box*q,int level,int townMode,int msg){
 if(msg==0x9ffb996){
  add(q,"TOWN PORTAL");if(!townMode)add(q,"TO TOWN");
  else if((unsigned)level<16)value(q,"TO LEVEL ",level+1);
 }else if(msg==0x9ffb990){
  static const u8 back[]={2,6,3,15};
  if(!level)add(q,"UP TO TOWN");
  else if((unsigned)level<20)value(q,"UP TO LEVEL ",level<16?level:back[level-16]);
  else add(q,"UP");
 }else if(townMode)add(q,"DOWN TO DUNGEON");
 else if((unsigned)level<15)value(q,"DOWN TO LEVEL ",level+2);
 else add(q,"DOWN");
 add(q,"A: ENTER");
}
static void show(u8*fb,int idx){
 int lv=W(0x2029a98),townMode=W(0x2025fac),t=-1;
 int msg=W(0x2025fa4)>0&&!W(0x2039f88)?W(0x203aa20):0;
 unsigned m=0x2028a54u+(unsigned)idx*40;
 if(!townMode&&(unsigned)idx<80&&(short)H(m+24)>0&&B(m+28)<249)t=B(m+28);
 const char *label=0;
 unsigned count=0;
 if(t>=0)count=HISTORY[meta[t].base];
 if(t<0&&!townMode){
  unsigned best=290*290;
  for(int i=0,n=B(0x20375c0);i<n&&i<32;i++){
   int p=0x20375ca+i*8,k=B(p+4);
   if(!k||k>=35||k==4||B(p+5)||((unsigned)W(0x20375c4)>>i&1))continue;
   unsigned d=dist(H(p),H(p+2));if(d>=best)continue;
   best=d;label=props[k];
  }
 }
 if(t<0&&!label&&W(0x203a0c0)){
  unsigned best=280*280;
  for(int i=0;i<16;i++){
   int p=0x2039fb0+8*i,k=B(p+6);if(!k)continue;
   unsigned d=dist(H(p),H(p+2));if(d>=best)continue;
   best=d;label=k<8?drops[k]:"ITEM";count=k==1?H(p+4):0;
   if(B(p+7)==12&&k<32){
    int item=B(0x203a07c+k*16);
    unsigned ptr=W(0x807b01c+36*item);
    if(item&&ptr>=0x8074000&&ptr<0x807b01c){label=(const char*)ptr;count=0;}
   }
  }
 }
 if(t<0&&!label&&townMode&&!msg){
  for(int i=0;i<12;i++)if(dist(town[i][0]*256+128,town[i][1]*256+128)<350*350){
   label=npc[i];break;
  }
 }
 if(t<0&&!label&&!msg&&!townMode&&W(0x2039f84)&&dist(W(0x2039fa4),W(0x2039fa8))<280*280)msg=0x9ffb996;
 if(t>=0||label)msg=0;
 volatile unsigned *key=(volatile unsigned*)0x203ff84;
 int page=(int)fb==0x2016810;
 unsigned id=(unsigned)label+(t+1),loc=lv+townMode*256;
 if(!B(0x300710c+page)&&key[0]==id&&key[1]==count&&key[2]==(unsigned)msg&&key[3]==loc&&key[4]==(unsigned)fb&&((unsigned)msg-0x2000000>=0x40000))return;
 key[0]=id;key[1]=count;key[2]=msg;key[3]=loc;key[4]=(unsigned)fb;
 Box q;q.count=0;
 if(t>=0)monster(&q,t,count);
 else if(label==drops[1]){
  char s[32];cat(num(s,count)," GOLD PIECES");add(&q,s);
 }else if(label)add(&q,label);
 else if(msg==0x9ffb990||msg==0x9ffb996||msg==0x9ffb99f)travel(&q,lv,townMode,msg);
 else if(msg)add(&q,(const char*)msg);
 // Fixed trim at scanline 158. One pixel of breathing room on each side
 // of the 29-pixel text block when all five lines are occupied.
 for(int y=127;y<=152;y++){
  u32*p=(u32*)(fb+y*240+76);
  for(int i=0;i<24;i+=4)p[i]=p[i+1]=p[i+2]=p[i+3]=0xe1e1e1e1;
 }
 // The static HUD may have been cached before the current scene.
 for(int y=153;y<=159;y++){
  const u16 *src=(const u16*)(0x8085948+y*240+62);
  u16 *dst=(u16*)(fb+y*240+62);
  for(int x=0;x<59;x++)dst[x]=src[x];
 }
 for(int j=0;j<q.count;j++)line(fb,143-3*q.count+6*j,q.s[j],len(q.s[j]),168);
 B(0x300710c+page)=1;
}
void panel(void){
 int i=(unsigned)TARGET-1;TARGET=0;
 ((void(*)(void))0x8025b18)();
 if(!W(0x2025f70)&&!B(0x2025f74))show((u8*)W(0x2025f6c),i);
 else W(0x203ff94)=0;
}
