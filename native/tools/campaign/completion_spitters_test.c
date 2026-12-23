/* mGBA fixture. Close a tile after release to exercise collision in flight. */
#define RAIDER_HELPERS_ONLY
#include "completion_raiders_test.c"
static void trial(unsigned type,int blocked,const char*dir){
 unsigned acid=type<60,impact=acid?8:type==60?13:14;
 unsigned bolt=sym(S,"magicBolts"),fx=sym(S,"magicEffects"),wall=readv("dungeonCells")+(z>>8)*80+(x>>8)+1;
 setup(type,2,2025);
 for(unsigned i=0;i<16;i++){c->busWrite8(c,bolt+52*i+45,0);c->busWrite8(c,fx+18*i+13,0);}
 unsigned fired=0,finished=0;
 for(unsigned n=0;n<700000;n++){
  c->runLoop(c);
  if(byte(STATE)==5)c->busWrite8(c,e+WAIT,120);
  unsigned s=c->busRead8(c,bolt+45);
  if(s&&!fired&&c->busRead8(c,bolt+48)==(acid?3:4)){
   assert(s==(acid?35:1)&&byte(STATE)==5&&byte(FRAME)==impact);
   assert(c->busRead8(c,bolt+48)==(acid?3:4));
   fired=1;
   if(blocked)c->busWrite8(c,wall,0);
  }
  if(fired&&!s){finished=1;break;}
 }
 assert(fired&&finished);
 if(blocked)c->busWrite8(c,wall,1);
 unsigned hp=readv("playerHealth");
 assert(blocked?hp==70:hp<70);
 if(acid){
  assert(c->busRead8(c,fx+17)==129);
  unsigned duration=c->busRead16(c,fx+6),min=40*(type-49);
  assert(duration>=min&&duration<=min+15);
  unsigned cell=c->busRead16(c,fx)>>8;
  assert(cell==(x>>8)+(blocked?0:2));
  if(!blocked){rendered(2);assert(readv("playerHealth")<hp);}
  else {rendered(2);assert(readv("playerHealth")==70);}
 }else assert(c->busRead8(c,fx+17)!=129);
 if(blocked&&type==50)screenshot(50,dir);
 printf("PASS type %u blocked %d release %u hp %u\n",type,blocked,impact,hp);
}
int main(int argc,char**argv){
 raiderBoot(argc,argv);
 for(int i=0;i<8;i++)for(int j=0;j<2;j++)trial(i<4?50+i:56+i,j,argv[3]);
 assert(!readv("campaignInflateFailures"));c->deinit(c);
}
