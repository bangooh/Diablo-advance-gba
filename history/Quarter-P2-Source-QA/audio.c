/* Quarter v0.8.1, ARM state. Two independent short overlay slots.
   FIFO A gets the overlays after the long speech/music mix. FIFO B
   remains available for hero and NPC voices and world effects. */
typedef unsigned u32;
typedef unsigned short u16;
typedef unsigned char u8;
#define W(a) (*(volatile u32 *)(a))
#define H(a) (*(volatile u16 *)(a))
#define SFX W(0x03007118)
#define IME H(0x04000208)
typedef struct {u32 cue, block, left;} Slot;
#define S ((volatile Slot*)0x0203ff28)
static void play(u32 cue) {
    if(!SFX || cue>=74) return;
    u32 ime=IME; IME=0;
    volatile Slot *s=S+(cue>=66);
    u32 group=(cue*171u)>>9;
    u32 type=cue<66?cue-3*group:3;
    u32 len=type==3?5:(type==2?4:3);
    if(!s->left || (s->cue!=cue && (type>=2 || s->left==1))) {
        s->block=type==3?220+(cue-66)*5:group*10+type*3;
        s->cue=cue;s->left=len;
    }
    IME=ime;
}
static void monster(u32 kind,u32 type){
    if(kind>104 || W(0x02025fac))return;
    u32 family=((const u8*)0x080b6476)[38*kind];
    if(family<22)play(family*3+type);
}
void impact_c(int hp,unsigned kind,int old){
    if(old>hp && old>0)monster(kind,hp<=0?2:1);
}
__asm__(".arm\n.global impact\nimpact:\n"
        "push {r0-r3,ip,lr}\nmov r1,r6\nbl impact_c\npop {r0-r3,ip,lr}\n"
        "lsl r0,r0,#16\nbx lr\n"
        ".global attack\nattack:\npush {r0-r3,ip,lr}\nldrb r0,[r6,#28]\n"
        "bl attack_c\npop {r0-r3,ip,lr}\nldr pc,=0x0803f3ec\n.ltorg\n");
void attack_c(unsigned kind){monster(kind,0);}
void spell(unsigned id) {
    unsigned cue=66;
    switch(id){
    case 1:case 6:case 12:case 15:case 20:case 24:case 29:cue=67;break;
    case 3:case 4:case 14:case 18:case 30:cue=68;break;
    case 2:case 11:case 32:case 34:cue=69;break;
    case 7:case 10:case 23:cue=70;break;
    case 13:case 21:cue=71;break;
    }
    play(cue);
}
void shrine(unsigned id){ if(id==10)play(72); else ((void(*)(unsigned))0x802a038)(id); }
int container(unsigned slot){
    int ok=((int(*)(unsigned))0x804a66c)(slot);
    if(ok && slot<32){
        unsigned kind=((const u8*)0x20375ca)[slot*8+4];
        if(kind!=2 && kind!=3 && kind!=6)play(73);
    }
    return ok;
}
static const signed char levels[16]={-70,-50,-36,-25,-17,-10,-5,0,4,8,13,19,27,38,52,70};
static void overlay(volatile u16 *dst,volatile Slot *s,int gain){
    u32 k=s->block;
    if(k>=260){s->left=0;return;}
    const u8 *src=k<112?(const u8*)0x09a2e400+64*k:(const u8*)0x09ffc200+64*(k-112);
    for(u32 i=0;i<64;i++){
        u32 v=src[i];
        for(int j=0;j<2;j++,v>>=4){
            int fx=levels[v&15]*gain;
            u16 x=*dst;
            int lo=((signed char)x*6+fx)>>3;
            int hi=((signed char)(x>>8)*6+fx)>>3;
            *dst++=(u8)lo|((u32)(u8)hi<<8);
        }
    }
    s->block=k+1;s->left--;
}
#include "coef.h"
#include "speech.h"
typedef struct {unsigned active,pos,seen,count,done,level;int u,v;} Boss;
#define B (*(volatile Boss*)0x0203ff00)
static __attribute__((noinline)) void speech(signed char *dst, unsigned music, unsigned sfx){
 int voice=(sfx>10?10:sfx)*10;
 int bed=music>5?32:16;
 if(voice>96)voice=96;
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
    unsigned lo=((bed*dst[0]+voice*x)>>7)&255; unsigned hi=(bed*dst[1]+voice*y)>>7; *(volatile unsigned short*)dst=lo|(hi<<8);
    dst+=2;v=u;u=z;
   }
  }
 }
 B.u=u;B.v=v;B.pos=pos+1;
 if(pos+1>=tracks[id][1]){B.done|=1u<<id;B.active=0;}
}
void fill(volatile u16 *dst){
    u32 level=SFX, music=W(0x03007114);
    if(B.active && level) {
        if(music)((void(*)(volatile u16*))0x09a2b7cc)(dst);
        else for(unsigned j=0;j<128;j++)dst[j]=0;
        speech((signed char *)dst,music,level);
        H(0x04000082)|=0x304;
    } else ((void(*)(volatile u16*))0x09a2b5f8)(dst);
    if(!level || W(0x2025f70)==9){S[0].left=S[1].left=0;return;}
    if(level>10)level=10;
    int gain=1+((level*5+4)>>4);
    if(W(0x203ff00))gain=(gain+1)>>1;
    if(S[0].left)overlay(dst,S,gain);
    if(S[1].left)overlay(dst,S+1,gain);
}
