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
 H walkframe;B stage,peer,prev,saved;H exit;B fresh,px,pz,peerPos;
} Town;
volatile Town t;
#include "world.inc"
extern void restart(void),recvMob(U);
extern U sendMob(void);
static void close(void){
 SEND=0xffff;
 if(!t.role){SIO=0;REG(0x134)=0x8000;}
 IRQ=128;t.tag=0;W(0x203ffc4)=0;
}
U enter(void){
 t=(Town){0};t.pz=5;t.saved=((U(*)(void))0x845bd08)();REG(0x134)=0;SIO=0x6003;IRQ=128;
 t.role=(SIO>>2)&1;t.px=t.role?10:5;SEND=IDLE;
 return 5;
}
extern U pose(void);
extern void correct(U),advance(U);
#define lag ((volatile signed char*)(&t.count))
static void position(U z,U v){
 volatile H *dst=z?&t.z:&t.x;
 if(*dst==v&&(t.have&(1<<z)))return;
 int err=*dst+4*lag[z]-v;
 lag[z]=(err>1023||err< -1023||!(t.have&(1<<z)))?0:err/8;
 *dst=v;t.have|=1<<z;
}
extern void windup(void),notice(U);
static U word(void){
 if(t.exit)return BYE;
 if(t.tag!=TAG)return t.go?GO:0x2000|(t.px<<4)|t.pz;
 if(t.stage){
  if(t.role)return 0x1000|(CLS<<6)|t.stage;
  if(t.stage<=N)return 0xc000|((t.stage-1)<<8)|data[t.stage-1];
  return 0x1200;
 }
 if(!TOWN&&(t.prev&128)){t.prev&=127;return pose();}
 if(!TOWN&&((t.fresh^DIR)&224)){t.fresh=(t.fresh&1)|(DIR&224);return 0x3000|(DIR&255);}
 if(!TOWN){U w=sendMob();if(w)return w;}
 // Send facing and walking together to prevent mixed direction bits.
 U a=t.axis;t.axis=a>=(TOWN?2:3)?0:a+1;
 if(a==3)return pose();
 if(a==2)return 0x3000|(DIR&255)|((WALK&1)<<8)|((*(volatile B*)0x2025f7c)<<9);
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
   if(t.tag==TAG&&!TOWN&&!t.stage&&(w&0xe000)==0xe000&&w!=65535){
    recvMob(w);t.age=0;
   }else if(t.tag==TAG&&id&&(w&0xe000)==0xc000){
    U j=(w>>8)&31;
    if(!j){t.stage=1;t.have=0;}
    if(j<N&&j+1==t.stage){data[j]=w;t.stage++;if(j==N-1)apply();}
    t.age=0;
   }else if(t.tag==TAG&&!id&&(w&0xff00)==0x1000){
    U k=w&63,h=(w>>6)&3;
    if(h<3&&t.stage&&k==t.stage+1){t.peer=h;t.stage=k;}
    t.age=0;
   }else if(t.tag==TAG&&id&&w==0x1200&&t.stage==N+1){
    t.stage=0;restart();t.age=0;
   }else if((w&0xfe00)==0x2000||w==GO){
    if(w!=GO&&(w&15)<=10)t.peerPos=w;
    t.seen=1;t.age=0;
    if(w==GO&&id&&t.tag!=TAG)t.go=1;
   }else if(w==BYE&&t.tag==TAG&&!t.exit)t.exit=1;
   else if(t.tag==TAG&&id&&!t.stage&&!TOWN&&(w&0xfe00)==0x1800){notice(w);t.age=0;}
   else if(t.tag==TAG&&!t.stage&&!TOWN&&w&&w<4096){correct(w==4095?0:w);t.age=0;}
   else if(t.tag==TAG && (w&0xf800)==0x3000&&((w>>9)&3)<3){
    if(!id&&t.stage==N+1){t.stage=0;restart();}
    t.dir=w&255;if(TOWN)t.walking=(w>>8)&7;t.have|=4;
    t.age=0;
   }else if(t.tag==TAG && ((w>>14)==1||(w>>14)==2) && (w&16383)<12288 && (w&16383)>0){
    U v=(w&16383)<<1;
    position(w>>15,v);
    t.age=0;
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
 if(t.saved&&!((U(*)(void))0x802c378)()){
  close();PAGE=0;W(0x20289e0)=1;return;
 }
 if(!t.saved){PAGE=9;W(0x2029a88)=0;W(0x2029a8c)=role;W(0x2029a90)=0;
 ((void(*)(U))0x802ad38)(1);}
 t.tag=TAG;t.role=role;
 if(role)t.stage=1;else capture();
 t.age=0;t.axis=0;t.have=0;SEND=word();
}
void poll(U press,U held){
 if(press&2){close();PAGE=0;W(0x20289e0)=1;return;}
 if(press&4){enter();return;}
 if(press&16&&t.px<15)t.px++;
 if(press&32&&t.px)t.px--;
 if(press&64&&t.pz)t.pz--;
 if(press&128&&t.pz<10)t.pz++;
 if(!t.role&&t.seen&&(press&1))t.go=1;
 transfer();
 if(t.age>44){t.seen=t.go=t.wait=0;}
 if(t.go && (t.role||++t.wait>=3))start();
}
static void text(int y,const char *s,int gold){
 ((void(*)(int,int,const char*,int))0x0806cf44)(120,y,s,gold);
}
void draw(void){
 B *p=(B*)W(0x2025f6c);
 for(int i=0;i<38400;i++)p[i]=249;
 text(8,"MULTIPLAYER LOBBY",1);
 text(24,t.role?"CLIENT / PLAYER 2":"HOST / PLAYER 1",0);
 text(40,t.go?"CONNECTING...":!t.seen?"WAITING FOR LINK":t.saved?"SAVED HEROES / READY":"NEW HERO / READY",1);
 for(int x=19;x<=220;x++)p[60*240+x]=p[120*240+x]=253;
 for(int y=60;y<=120;y++)p[y*240+19]=p[y*240+220]=253;
 for(U i=0;i<=t.seen;i++){
  int x=30+12*(i?t.peerPos>>4:t.px),y=65+5*(i?t.peerPos&15:t.pz);
  for(int j=-2;j<=2;j++)for(int k=-2;k<=2;k++)p[(y+j)*240+x+k]=(t.role^i)?0:253;
 }
 text(126,t.role?"WAIT FOR HOST / B EXIT":"A START / B EXIT",0);
 text(143,t.role?"JOIN THE HOST'S WORLD":"HOST WORLD",1);
}
void game(U dt,U keys){
 if((keys&12)==12&&!t.exit)t.exit=1;
 if(!t.stage){
  lag[0]/=2;lag[1]/=2;
  if(!TOWN&&!t.wait){
   advance(dt);
   // Priority word on action changes and continuous attack restarts.
   U v=pose();if(v==4095)v=0;
   U a=(v>>5)&7,old=(t.prev>>1)&7;
   U edge=a!=old||(a>=2&&(v&31)+6<((t.prev>>4&7)<<2));
   t.prev=(t.prev&129)|(a<<1)|((v>>2&7)<<4)|(edge<<7);
  }
 }
 transfer();
 for(U j=0;j<(t.stage?8:t.wait?360:30)&&(t.stage||!TOWN)&&!t.exit;j++){
  U n=1500;
  while(!(IRQ&128)&&--n){}
  if(!n)break;
  transfer();
 }
 if(t.exit&&t.exit<9)t.exit++;
 if((t.age>360||t.exit>=9)&&!(keys&12)){
  ((void(*)(U))0x8023e98)(9);close();return;
 }
 if(t.stage||t.exit||(!TOWN&&t.wait))return;
 U old=MAP;
 if(!t.role&&(keys&1)&&!(t.prev&1))((U(*)(void))0x8028e70)();
 t.prev=(t.prev&254)|(keys&1);
 if(MAP!=old){capture();return;}
 ((void(*)(U,U))0x9a2b484)(dt,keys&(TOWN?0x3f0:0x3f1));
 if(!t.role&&MAP!=old)capture();else if(!t.role&&!TOWN)windup();
}
typedef struct {int x,y,d;} Point;

#define TABLE 0x09aad0b4
typedef B Byte;typedef H U16;
#include "town.inc"
#define player ((void(*)(U))(TOWN?0x9aaccb4:0x805206c))
extern void battle(U,Point);
static void peerBody(U shadow,Point p){if(TOWN)remote(shadow,p);else battle(shadow,p);}
void body(U shadow){
 if(t.peer>2||t.stage||t.have!=7||t.age>60){player(shadow);return;}
 Point p=project(t.x+4*lag[0],0,t.z+4*lag[1]),q=project(X,0,Z);
 if(p.x < -40 || p.x>280 || p.y< -12 || p.y>160){player(shadow);return;}
 if(p.y<q.y)peerBody(shadow,p);
 player(shadow);
 if(p.y>=q.y)peerBody(shadow,p);
}
void *memset(void *p,int c,U n){volatile B *q=p;while(n--)*q++=c;return p;}
