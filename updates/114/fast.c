#include "fields.h"
// Active RFU turns carry a whole damage request (guest) or an absolute
// monster record (host). Movement history still has three samples.
#define dequeue ((void(*)(void))0x9a2d319)
#define next ((int(*)(void))0x9a2d2ad)
#define radioSeq BYTE(0x203fc2c)
int active(void){return LIVE&&!backlog&&!BYTE(0x203fbc2);}
void receiveFast(H*p){
 if(!active())return;
 U id=p[5]&127;
 U seq=(p[5]>>7)&1;
 if(!ROLE){
  if(s.seq==seq||id>=80||!p[6])return;
  s.seq=seq;
  if(mobs[id].hp>0&&(U)(mobs[id].x-PX+4096)<8192&&(U)(mobs[id].z-PZ+4096)<8192)
    ((void(*)(U,U))0x8040e10)(id,p[6]);
  return;
 }
 if(s.seq==seq)s.mask=0;
 if(id>=80)return;
 volatile Mob*m=mobs+id;
 m->hp=p[6];m->state=(p[5]>>8)&15;m->flash=p[5]>>12;
 m->x=p[8];m->z=p[9];m->frame=p[10];m->dir=p[10]>>8;
 m->tick=p[11];m->type=p[11]>>8;
}
void sendFast(H*d){
 if(ROLE){
  if(!s.mask)dequeue();
  d[5]=(s.seq<<7)|(s.mask?s.urgent:127);d[6]=s.mask?s.dmg:0;return;
 }
 int i=next();
 if(i>=0){clear(i);if(mobs[i].hp<=0){corpse=i;remaining=3;}}
 else if(remaining){remaining--;i=corpse;}
 else{
  i=s.slow;s.slow=i==79?0:i+1;
  if((++counter&3)!=0)for(U j=0;j<80;j++){
    U k=s.fast;s.fast=k==79?0:k+1;
    volatile Mob*m=mobs+k;
    if((m->hp>0||(m->state==4&&m->frame<15))&&(closeTo(m->x,m->z,X,Z)||closeTo(m->x,m->z,PX,PZ))){i=k;break;}
  }
 }
 volatile Mob*m=mobs+i;
 d[5]=i|(s.seq<<7)|(m->state<<8)|(m->flash<<12);d[6]=m->hp;
 d[8]=m->x;d[9]=m->z;d[10]=m->frame|(m->dir<<8);d[11]=m->tick|(m->type<<8);
}
