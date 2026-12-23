typedef unsigned U;
#define W(a) (*(volatile U*)(a))
#define print ((void(*)(int,int,const char*,int))0x8067fcc)
static char *num(char *p,U v){
 if(v>9)p=num(p,((U(*)(U,U))0x8001024)(v,10));
 U d=((U(*)(U,U))0x8001024)(v,10);
 *p++='0'+v-d*10;return p;
}
static char *add(char *p,const char*s){while(*s)*p++=*s++;return p;}
static U scale(U n,U l){while(l--&&n<65535)n+=n>>3;return n>65535?65535:n;}
void detail(U s,int y){
 U l=((U(*)(U))0x803b63c)(s),pl=W(0x2039f74),m=W(0x2039f7c);
 U mp=((U(*)(U,U,U))0x8048474)(s,l,W(0x2028a2c)),life=s==35?5:s==36?6:0;
 if(W(0x2039f90)){mp+=life*64;life=0;}
 char buf[64],*p=num(add(buf,"LV "),l);
 p=num(add(p,"  MP "),mp>>6);
 if(mp&63){*p++='.';p=num(p,(mp&63)*100>>6);}
 if(life)p=num(add(p," HP "),life);
 U a=0,b=0;
 switch(s){
 case 1:a=(m>>3)+l+1;b=a+9;break;
 case 31:a=pl+9;b=a+9;break;
 case 12:case 29:a=scale(2*pl+4,l);b=scale(2*pl+40,l);if(s==29){a/=2;b/=2;}break;
 case 35:a=b=m/2+3*l-m/8;break;
 case 3:case 14:a=2;b=pl*2;break;
 case 30:a=1;b=m>>2;if(!b)b=1;break;
 case 18:a=scale((pl+5)/2,l);b=scale((pl+30)/2,l);break;
 case 13:a=scale((pl>>1)+1,l);b=scale((pl>>1)+10,l);break;
 case 6:a=pl+2;b=pl+20;break;
 case 20:a=3;b=3*(pl+2)/2;break;
 case 15:a=pl+1;b=pl+10;break;
 case 24:a=pl;b=pl*6;break;
 case 4:a=scale(pl+1,l)*3/2;b=scale((pl+1)*20,l)*3/2;break;
 }
 if(a){p=num(add(p,"  DMG "),a);if(b!=a){*p++='-';p=num(p,b);}}
 else if(s==36)p=add(p," DMG 1/3 HP");
 else p=add(p,s==2||s==34?"  HEAL":"  DMG --");
 *p=0;print(37,y,buf,33);
 U state=((U(*)(U))0x804841c)(s);
 if(state)print(180,y,state==2?"TOWN":state==3?"NO ALLY":"DISABLED",35);
}
