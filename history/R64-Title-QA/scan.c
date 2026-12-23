typedef unsigned U;
#define W(a) (*(volatile U*)(a))
#define WAIT (*(volatile unsigned short*)0x4000204)
#define PAGE W(0x2025f60)
#define HDR(i) W(0x202ba3c+(i))
#define id() ((int(*)(void))0x8458fe8)()
#define stable() ((int(*)(void))0x8459224)()
typedef struct {U phase,mask,hash[2],gen,live,choice;} Cache;
#define c (*(volatile Cache*)0x203ffc4)
enum {BAD=20,READY=21,EMPTY=22};
static int readbank(U n){
 U kernel[23],wait=WAIT;
 WAIT=wait|3;
 ((void(*)(U*))0x8458a18)(kernel);
 int good=((int(*)(U))0x802db94)(n);
 ((void(*)(U))0x8459689)(0);
 W(0x2030b08)=0;
 WAIT=wait;
 return good;
}
// Conservative version of the normal scan. Disagreement defers to stable().
static void advance(void){
 U p=c.phase;
 if(!p){c.mask=0;c.phase=id()?1:BAD;return;}
 if(p>11)return;
 U n=(p-1)&1,valid=readbank(n),h=valid?HDR(0x3c00):0;
 c.phase=BAD;
 if(p==5 && c.mask){
  if(valid && h==c.hash[0])c.phase=READY;
  return;
 }
 if(p<=2){c.hash[n]=h;c.mask|=valid<<n;}
 else if(h!=c.hash[n]||valid!=((c.mask>>n)&1))return;
 if(!n){c.gen=HDR(4);c.live=(int)HDR(28)>0;}
 else if(c.mask){
  U alive=(int)HDR(28)>0;
  U slot=!(c.mask&1)||(valid&&(alive!=c.live?alive:(int)(HDR(4)-c.gen)>0));
  if(p==2)c.choice=slot;
  else if(slot!=c.choice)return;
  else if(slot){c.phase=READY;return;}
 }else if(p==10){c.phase=EMPTY;return;}
 c.phase=p+1;
}
U menu(U pressed,U held){
 U page=PAGE;
 if(page==7 && W(0x20296f0)==1)c.phase=0;
 else if(page==7||page==0){
  if(!pressed && c.phase<BAD){
   advance();
   U extra=~*(volatile unsigned short*)0x4000130 & ~held & (page==7?9:0xcb);
   pressed|=extra; held|=extra;
  }
 }else c.phase=0;
 ((void(*)(U))0x802ad38)(pressed);
 if(PAGE!=0&&PAGE!=7)c.phase=0;
 return held;
}
U lookup(void){
 while(c.phase>0&&c.phase<=10)advance();
 U state=c.phase;
 c.phase=0;
 if(state==EMPTY)return 0;
 if(state==READY&&HDR(0)==0x4451383e&&HDR(0x3c00)==c.hash[c.choice&1])return 1;
 return id()&&stable()>=0;
}
