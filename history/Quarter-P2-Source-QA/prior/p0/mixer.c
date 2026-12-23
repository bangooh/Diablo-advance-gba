void decode(volatile unsigned short*);
#include "coef.h"
#include "speech.h"
#define R(a) (*(volatile unsigned*)(a))
#define H(a) (*(volatile unsigned short*)(a))
#define C(a) (*(volatile unsigned char*)(a))
typedef struct {unsigned active,pos,seen,count,done,level;int u,v;} Boss;
#define B (*(volatile Boss*)0x0203ff00)
#define FLOOR R(0x2029a98)
#define TOWN R(0x2025fac)
#define MENU R(0x2025f70)
static void begin(unsigned id){
 unsigned mask=1u<<id;
 if((id==5 ? !TOWN : TOWN) || MENU==9 || (B.seen&mask) || !R(0x3007118))return;
 unsigned ime=H(0x4000208);
 H(0x4000208)=0;
 B.seen|=mask;
 B.pos=B.u=B.v=0;B.level=FLOOR;B.active=id+1;B.count++;
 H(0x4000208)=ime;
}
static int quest_dialog(void){
 return TOWN && MENU==10 && R(0x2029700)==2 && R(0x2029704)==4;
}
void contact(unsigned npc){
 ((void(*)(unsigned))0x9ff0b00)(npc);
 if(npc==2 && quest_dialog()){
  B.seen&=~32u;
  begin(5);
 }
}
void notify(unsigned text){
 R(0x203aa20)=text;R(0x2039f88)=0;R(0x2025fa4)=32768;
 switch(text){
 case 0x80794c5:begin(0);break;
 case 0x80776d7:begin(3);break;
 }
}
void altar(unsigned* dest){
 *dest=0x80775eb;
 begin(2);
}
void tick(unsigned dt,unsigned keys){
 if(B.active && R(0x203fe98))R(0x203fe90)=H(0x4000108);
 extern void input(unsigned,unsigned); input(dt,keys);
 if(MENU==9){B.active=B.seen=0;return;}
 if(B.active==6){
  if(!quest_dialog())B.active=0;
 }else if(TOWN || (B.active && FLOOR!=B.level))B.active=0;
 if(!TOWN && !MENU){
  if(FLOOR==16 && C(0x2026604+13)!=3)begin(1);
  if(FLOOR==15 && R(0x2025fa8)>0 && R(0x2025fa8)<141)begin(4);
 }
}
static __attribute__((noinline)) void mix(signed char*dst){
 unsigned id=B.active-1,pos=B.pos;
 if(id>=6)return;
 const unsigned char *p=(const unsigned char*)(0x09a30198+tracks[id][0]+pos*35);
 unsigned h=p[0]|p[1]<<8|p[2]<<16;
 int u=B.u,v=B.v;p+=3;
 for(unsigned block=0;block<2;block++,h>>=12){
  int g=gain[h&63],c=a[(h>>6)&63],d=b[(h>>6)&63];
  for(unsigned i=0;i<16;i++){
   int q=*p++;
   for(unsigned j=0;j<4;j++,q>>=2){
    int z=((u*c+v*d+128)>>8)+g*((q&3)*2-3);
    if(z>8127)z=8127;
    if(z<-8128)z=-8128;
    int x=(u+z+64)>>7,y=(z+32)>>6;
    unsigned lo=((dst[0]+3*x)>>2)&255; unsigned hi=(dst[1]+3*y)>>2; *(volatile unsigned short*)dst=lo|(hi<<8);
    dst+=2;v=u;u=z;
   }
  }
 }
 B.u=u;B.v=v;B.pos=pos+1;
 if(pos+1>=tracks[id][1]){B.done|=1u<<id;B.active=0;}
}
// Keep the sample clock running when music is off, but send silence
// instead of advancing the song. Voice volume follows the SFX setting.
void fill(unsigned char *dst){
 unsigned music=R(0x3007114),sfx=R(0x3007118);
 if(music)decode((volatile unsigned short*)dst);
 else for(unsigned j=0;j<64;j++)((unsigned*)dst)[j]=0;
 if(B.active && !sfx)B.active=0;
 if(B.active)mix((signed char*)dst);
 unsigned ctrl=H(0x4000082);
 unsigned vol=(music?music:sfx)>5?4:0;
 unsigned flags=(ctrl&~0x304u)|vol|0x300;
 if(flags!=ctrl)H(0x4000082)=flags;
}
// Avoid rapid same-effect restarts on the single PCM effects channel.
void limit(unsigned id){
 if(id>0 && id<=16 && H(0x2025f68) && id==R(0x203fe94)
   && (unsigned short)(H(0x4000108)-H(0x203ac66))<1000)return;
 ((void(*)(unsigned))0x9ff082c)(id);
}
