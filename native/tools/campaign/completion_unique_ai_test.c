#define RAIDER_HELPERS_ONLY
#include "completion_raiders_test.c"
static void phase(unsigned goal,unsigned count){
 unsigned next=0;
 for(unsigned n=0;n<500000;n++){
  c->runLoop(c);
  if(byte(RALLY)==goal&&byte(STATE)==5&&next<count&&byte(FRAME)==(goal==3?next:count-1-next))next++;
  if(next==count&&byte(RALLY)==goal-2)return;
 }
 fprintf(stderr,"phase %u pose %u state %u rally %u\n",goal,next,byte(STATE),byte(RALLY));assert(0);
}
static void acid(unsigned type){
 unsigned bolts=sym(S,"magicBolts");
 for(int j=0;j<16;j++)c->busWrite8(c,bolts+52*j+45,0);
 setup(type,2,1);c->busWrite32(c,e,x+3*256);
 for(int n=0;n<80&&byte(STATE)==0;n++)run(1);
 assert(byte(STATE)==WALK&&byte(32)==64);
 setup(type,5,1);
 int found=0;
 for(int n=0;n<120&&!found;n++){
  run(1);
  for(int j=0;j<16;j++){
   unsigned a=bolts+52*j;
   if(c->busRead8(c,a+45)&&c->busRead8(c,a+48)==3){
    assert(byte(STATE)==5&&byte(FRAME)>=8&&c->busRead8(c,a+46)==(type==151?2:0));
    found=1;break;
   }
  }
 }
 assert(found);printf("PASS acid %u retreat and ranged acid at pose %u\n",type,byte(FRAME));
}
int main(int argc,char**argv){
 raiderBoot(argc,argv);
 unsigned types[]={127,131,142},poses[]={15,16,10},distance[]={4,5,3};
 for(int j=0;j<3;j++){
  setup(types[j],1,16);phase(3,poses[j]);position(x+distance[j]*256,z);phase(4,poses[j]);
  printf("PASS sneak %u both directions %u frames\n",types[j],poses[j]);
 }
 acid(133);acid(144);acid(151);
 assert(!readv("campaignInflateFailures"));c->deinit(c);
}
