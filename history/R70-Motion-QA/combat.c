typedef unsigned U;
typedef unsigned char B;
typedef unsigned short H;
#define W(a) (*(volatile U*)(a))
#define BYTE(a) (*(volatile B*)(a))
#define T 0x203ffe0
#define ROLE BYTE(T+12)
#define STAGE BYTE(T+22)
#define PX (*(volatile H*)(T+4))
#define PZ (*(volatile H*)(T+6))
#define X W(0x2025f98)
#define Z W(0x2025f94)
#define LIVE (W(T)==0x66334d50 && !W(0x2025fac) && !STAGE)
typedef struct {int x,z,fromX,fromZ,toX,toZ;short hp,max;B type,state,frame,tick,dir,wait,b34,b35,b36,b37,b38,flash;} Mob;
_Static_assert(sizeof(Mob)==40,"stride");
#define mobs ((volatile Mob*)0x2028a54)
// Same scratch as map handoff. Reset on release of the map barrier.
typedef struct {H a[10];B phase,slow,fast,urgent,seq,mask;H dmg;} Stream;
_Static_assert(sizeof(Stream)==28,"overlay");
#define s (*(volatile Stream*)0x203ffc4)
#define pace BYTE(T+29)
#define counter BYTE(T+30)
#define part BYTE(T+31)
// Lobby-only fields are available once the host has loaded the world.
#define corpse BYTE(T+25)
#define remaining BYTE(T+14)
#define backlog BYTE(T+19)
void restart(void){
 for(U i=0;i<7;i++)W(0x203ffc4+i*4)=0;
 *(volatile H*)(T+20)=0;*(volatile H*)(T+10)=0;BYTE(T+17)=0;BYTE(T+13)=0;pace=counter=part=corpse=remaining=0;backlog=80;
}
static int closeTo(int x,int z,int a,int b){
 return (unsigned)(x-a+2048)<4096&&(unsigned)(z-b+2048)<4096;
}
static void pack(void){
 U i;
 if(backlog)i=80-backlog;
 else if(s.urgent){
  i=s.urgent-1;s.urgent=0;
  if(mobs[i].state==4){corpse=i;remaining=6;}
 }
 else if(remaining&&(counter&1)){
  i=corpse;
  if(mobs[i].state!=4||mobs[i].frame>=15)remaining=0;
  else remaining--;
 }
 else{
  i=s.slow;
  if((counter&3)!=0){
   for(U j=0;j<80;j++){
    U k=s.fast;s.fast=k==79?0:k+1;
    volatile Mob*m=mobs+k;
    if((m->hp>0||(m->state==4&&m->frame<15))&&(closeTo(m->x,m->z,X,Z)||closeTo(m->x,m->z,PX,PZ))){i=k;break;}
   }
  }
  if(i==s.slow)s.slow=i==79?0:i+1;
 }
 volatile Mob*m=mobs+i;
 U h=(H)m->hp,v=(H)m->max;
 s.a[0]=i|((m->state&15)<<7)|(s.seq<<11);
 s.a[1]=m->x&4095;s.a[2]=m->z&4095;
 s.a[3]=((m->x>>12)&7)|((m->z>>9)&56)|((m->flash&7)<<6)|((m->tick&7)<<9);
 s.a[4]=h&4095;s.a[5]=v&4095;
 s.a[6]=(h>>12)|((v>>8)&240)|((m->dir&15)<<8);
 s.a[7]=m->type|((m->dir>>4)<<8);
 s.a[8]=m->frame|((m->tick>>3&15)<<8);
 s.a[9]=m->wait|((m->b35&1)<<8)|((m->b36&7)<<9);
}
static void unpack(void){
 U i=s.a[0]&127;
 if((s.a[0]>>11)==s.seq)s.mask=0;
 if(i>=80)return;
 if((s.a[7]&255)>=249){mobs[i].hp=0;return;}
 volatile Mob*m=mobs+i;
 U x=s.a[1]|((s.a[3]&7)<<12),z=s.a[2]|((s.a[3]&56)<<9);
 if(x>=24576||z>=24576)return;
 m->x=x;m->z=z;
 m->hp=s.a[4]|((s.a[6]&15)<<12);
 m->max=s.a[5]|((s.a[6]&240)<<8);
 m->type=s.a[7];m->dir=((s.a[7]>>8)<<4)|(s.a[6]>>8);
 m->flash=(s.a[3]>>6)&7;m->tick=(s.a[3]>>9)|((s.a[8]>>8)<<3);
 m->frame=s.a[8];m->wait=s.a[9];m->b35=(s.a[9]>>8)&1;m->b36=s.a[9]>>9;
 m->state=(s.a[0]>>7)&15;
}
// Native attack resolves the guest's hit. One outstanding request, acknowledged
// by the host in the next authoritative snapshot.
void submit(U i,U amount){
 if(!LIVE||i>=80||!amount)return;
 if(!ROLE){s.urgent=i+1;return;}
 if(s.mask)return;
 s.urgent=i;s.dmg=amount>8191?8191:amount;s.seq^=1;s.mask=1;
}
U sendMob(void){
 if(!ROLE&&BYTE(T+13)){U i=BYTE(T+13)-1;BYTE(T+13)=0;if(i<80&&mobs[i].state==2)return 0x1800|((mobs[i].frame&3)<<7)|i;}
 if(++pace>=6){pace=0;return 0;}
 U p=s.phase;
 if(ROLE){
  U v=0;
  if(s.mask){
   part^=1;
   v=(s.seq<<11)|(part<<10)|(part?(s.dmg>>3):((s.dmg&7)<<7)|s.urgent);
  }else v=(s.seq<<11);
  return 0xe000|((p&1)<<12)|v;
 }
 if(!p&&!(s.mask&4)){pack();s.mask|=4;}
 return 0xe000|((p&1)<<12)|s.a[p];
}
void recvMob(U w){
 U p=s.phase;
 if(ROLE){
  if(((w>>12)&1)!=(p&1))return;
  s.a[p]=w&4095;
  if(++p==10){unpack();if(backlog)backlog--;counter++;p=0;}
 }else{
  U seq=(w>>11)&1;
  if(seq!=s.seq){
   if(w&1024){s.dmg=(s.dmg&7)|((w&1023)<<3);s.mask|=2;}
   else{BYTE(T+31)=w&127;s.dmg=(s.dmg&~7)|((w>>7)&7);s.mask|=1;}
   if((s.mask&3)==3){
    U i=BYTE(T+31);
    s.seq=seq;s.mask&=4;
    if(i<80&&s.dmg&&mobs[i].hp>0&&closeTo(mobs[i].x,mobs[i].z,PX,PZ))
     ((void(*)(U,U))0x8040e10)(i,s.dmg);
   }
  }
  if(!(s.mask&4)||((w>>12)&1)==(p&1))return;
  if(++p==10){if(backlog)backlog--;counter++;p=0;s.mask&=3;}
 }
 s.phase=p;
}
// Short windups can start and finish between two full monster snapshots.
// A compact hint is sent before the next word, without advancing its ACK.
#define hint BYTE(T+13)
void windup(void){
 for(U i=0;i<80;i++){
  volatile Mob*m=mobs+i;
  if(m->state==2&&m->frame<4&&m->hp>0&&
    (closeTo(m->x,m->z,X,Z)||closeTo(m->x,m->z,PX,PZ))){
   hint=i+1;return;
  }
 }
 hint=0;
}
void notice(U w){
 U i=w&127;
 if(i>=80||backlog)return;
 volatile Mob*m=mobs+i;
 if(m->hp<=0||m->state==4)return;
 m->state=2;m->frame=(w>>7)&3;
}
