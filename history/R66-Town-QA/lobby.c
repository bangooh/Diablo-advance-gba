typedef unsigned U;
typedef unsigned short H;
typedef unsigned char B;
#define W(a) (*(volatile U*)(a))
#define REG(a) (*(volatile H*)(0x4000000+(a)))
#define PAGE W(0x02025f60)
#define MODE W(0x02025f70)
#define X W(0x02025f98)
#define Z W(0x02025f94)
#define DIR W(0x02028a50)
#define CLS W(0x02028a2c)
#define WALK W(0x02028a10)
#define STEP W(0x02028a34)
#define TAG 0x66334d50
#define IDLE 0x36da
#define GO 0x36db
#define BYE 0x36dc
#define SEND REG(0x12a)
#define SIO REG(0x128)
#define IRQ REG(0x202)
typedef struct {
 U tag;
 H x,z,age,count;
 B role,seen,go,axis,dir,walking,have,wait;
 H walkframe,angles,lastDir,exit;
} Town;
volatile Town t;
static void close(void){
 SEND=0xffff;
 if(!t.role){SIO=0;REG(0x134)=0x8000;}
 IRQ=128;t.tag=0;
}
U enter(void){
 t=(Town){0};REG(0x134)=0;SIO=0x6003;IRQ=128;
 t.role=(SIO>>2)&1;SEND=IDLE;
 return 5;
}
static U word(void){
 if(t.exit)return BYE;
 if(t.tag!=TAG)return t.go?GO:IDLE;
 // Send facing and walking together to prevent mixed direction bits.
 U a=t.axis;t.axis=a==2?0:a+1;
 if(a==2)return 0x3000|(DIR&255)|((WALK&1)<<8);
 return (a?0x8000:0x4000)|(((a?Z:X)>>1)&16383);
}
static void transfer(void){
 t.age++;
 if(IRQ&128){
  U s=SIO,id=(s>>4)&3;
  IRQ=128;
  if(id<=1 && !(s&64)){
   t.role=id;
   U w=REG(0x120+2*(1-id));
   if(w==IDLE||w==GO){
    t.seen=1;t.age=0;
    if(w==GO&&id)t.go=1;
   }else if(w==BYE&&t.tag==TAG&&!t.exit)t.exit=1;
   else if(t.tag==TAG && (w&0xfe00)==0x3000){
    t.dir=w&255;t.walking=(w>>8)&1;t.have|=4;
    t.age=0;t.count++;
   }else if(t.tag==TAG && ((w>>14)==1||(w>>14)==2) && (w&16383)<12288 && (w&16383)>0){
    U v=(w&16383)<<1;
    if(w&0x8000){t.z=v;t.have|=2;}
    else{t.x=v;t.have|=1;}
    t.age=0;t.count++;
   }
  }
  SEND=word();
 }
 if(!(SIO&4)&&(SIO&8)&&!(SIO&128)){
  if(t.tag!=TAG)SEND=word();
  SIO=0x6083;
 }
}
static void start(void){
 U role=t.role;
 t.tag=TAG;
 PAGE=9;W(0x2029a88)=0;W(0x2029a8c)=role;W(0x2029a90)=0;
 ((void(*)(U))0x802ad38)(1);
 t.tag=TAG;t.role=role;
 if(role){X+=256;Z+=256;W(0x2032344)=Z<<8;W(0x2032340)=X<<8;}
 t.age=0;t.axis=0;t.have=0;SEND=word();
}
void poll(U press,U held){
 if(press&2){close();PAGE=0;W(0x20289e0)=1;return;}
 if(press&4){enter();return;}
 if(!t.role&&t.seen&&(press&1))t.go=1;
 transfer();
 if(t.age>44){t.seen=t.go=t.wait=0;}
 if(t.go && (t.role||++t.wait>=3))start();
}
static void text(int y,const char *s,int gold){
 ((void(*)(int,int,const char*,int))0x0806cf44)(120,y,s,gold);
}
void draw(void){
 if(!t.seen){text(98,"WAITING FOR LINK",1);text(115,"SELECT: RETRY",0);}
 else{
 text(94,t.role?"P2  ROGUE":"P1  WARRIOR",1);
 text(110,t.role?"WAITING FOR HOST":"A: ENTER TOWN",0);
 text(125,"L/R: CAMERA",0);
 }
}
void game(U dt,U keys){
 if((keys&12)==12&&!t.exit)t.exit=1;
 transfer();
 if(t.exit&&t.exit<9)t.exit++;
 if((t.age>160||t.exit>=9)&&!(keys&12)){
  ((void(*)(U))0x8023e98)(9);close();return;
 }
 ((void(*)(U,U))0x9a2b484)(dt,t.exit?0:keys&0x3f0);
}
typedef struct {int x,y,d;} Point;

#define TABLE 0x09aad0b4
typedef B Byte;typedef H U16;
#include "town.inc"
#define player ((void(*)(U))0x9aaccb4)
void body(U shadow){
 if(t.have!=7||t.age>60){player(shadow);return;}
 Point p=project(t.x,0,t.z),q=project(X,0,Z);
 if(p.x < -40 || p.x>280 || p.y< -12 || p.y>160){player(shadow);return;}
 if(p.y<q.y)remote(shadow,p);
 player(shadow);
 if(p.y>=q.y)remote(shadow,p);
}
void *memset(void *p,int c,U n){volatile B *q=p;while(n--)*q++=c;return p;}
