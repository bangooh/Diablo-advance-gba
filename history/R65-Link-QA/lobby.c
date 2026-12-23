#include "link.h"
typedef unsigned U;
#define W(a) (*(volatile U*)(a))
#define page W(0x02025f60)
void *memset(void *p,int c,unsigned n){volatile unsigned char *q=p;while(n--)*q++=c;return p;}
U enter(void){link_open();return 5;}
void poll(U press,U held){
 if(press&2){link_close();page=0;W(0x20289e0)=1;return;}
 if(press&4){link_open();return;}
 link_refresh(held&0xf0);
}
static void text(int x,int y,const char *s,int gold){
 ((void(*)(int,int,const char*,int))0x0806cf44)(x,y,s,gold);
}
void draw(void){
 LinkState *s=&link_state;
 if(!s->connected){
  text(120,98,s->packets?"LINK LOST":"WAITING FOR LINK",1);
  text(120,115,"SELECT: RETRY",0);
 }else{
  text(120,93,s->role?"GUEST CONNECTED":"HOST CONNECTED",1);
  char row[]="P1 00 00   P2 00 00";
  for(U i=0;i<2;i++){
   U p=s->positions[i],x=p&255,y=p>>8;
   char *d=row+11*i;
   d[3]='0'+(x>=10);d[4]='0'+x-10*(x>=10);d[7]='0'+y;
  }
  text(120,108,row,0);
  text(120,123,"D-PAD: LINK TEST",0);
 }
}
void *memcpy(void *d,const void *s,unsigned n){unsigned char *p=d;const unsigned char *q=s;while(n--)*p++=*q++;return d;}
