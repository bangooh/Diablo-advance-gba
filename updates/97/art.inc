#include "assets.h"
typedef struct{const B*image;short width,height,cx,cy;} Frame;
static void sprite(int x,int z,U id){
 const B*a=art[id];
 Prop tmp={x,z,27,0,0};
 Frame f={a+2,a[0],a[1],a[0]/2,a[1]-1};
 ((void(*)(Prop*,Frame*,const B*,int))0x805fa24)(&tmp,&f,a+2,0);
}
int paint(Prop*p,U i){
 U k=p->k;
 if(k==45)return 1;
 if(k==27&&level==7&&V(0x2026607)){
  sprite(p->x,p->z,13);return 1;
 }
 if((k==33||k==34)&&((spent>>i)&1)){
  sprite(p->x,p->z,k==33?14:15);return 1;
 }
 if(k<37&&!(k==3&&p->v==64))return 0;
 int x=p->x,z=p->z,dx=W(0x2025f98)-x,dz=W(0x2025f94)-z;
 if(dx*dx+dz*dz>=1280*1280)return 1;
 U frame=(W(0x2025fb4)>>2)&1,used=(spent>>i)&1;
 if(k==3){
 if(!used)sprite(x,z,10);
 else if(p->age&&p->age<4096)sprite(x,z,p->age<2100?11:12);
 return 1;
 }
 if(k==37&&used)return 0;
 if(k>=37&&k<=44){
 U id=k==37?16:k==38?17+used:k-39;
 if(k==41&&(x&256))id=9;
 if(frame&&(k==39||k==42||k==44))id=k==39?6:k==42?7:8;
 sprite(x,z,id);return 1;
 }
 return 0;
}
