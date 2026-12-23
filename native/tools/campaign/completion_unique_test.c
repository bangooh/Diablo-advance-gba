#define RAIDER_HELPERS_ONLY
#include "completion_raiders_test.c"
int main(int argc,char**argv){
 raiderBoot(argc,argv);
 unsigned q=sym(S,"campaignQuests"),floors=sym(S,"uniqueFloors"),flags=sym(S,"uniqueFlags");
 c->busWrite8(c,q+7,0);c->busWrite8(c,q+11,0);
 for(unsigned f=2;f<=16;f++){
  if(f==16){c->busWrite8(c,q+15,3);c->busWrite8(c,q+31,7);}
  travel(0);
  unsigned num=0,group=0,t=0;
  for(unsigned i=0;i<80;i++){
   unsigned at=e+i*40,type=c->busRead8(c,at+28);
   if(type<105)continue;
   assert(type<249&&c->busRead16(c,at+24)>0);
   if(type<177){assert(i==(f==16?59:60));t=type;num++;assert(c->busRead8(c,floors+t-105)==f);}
   else {assert(t&&type==t+72&&(c->busRead8(c,flags+t-105)&1));group++;}
   for(unsigned j=0;j<80;j++)if(j!=i&&c->busRead16(c,e+j*40+24))
    assert(c->busRead32(c,e+j*40)!=c->busRead32(c,at)||c->busRead32(c,e+j*40+4)!=c->busRead32(c,at+4));
  }
  printf("F%u leaders=%u type=%u followers=%u\n",f,num,t,group);
  unsigned eligible=0;for(int j=0;j<72;j++)eligible|=c->busRead8(c,floors+j)==f;
  assert(num==eligible&&group<=8);
  if(f==3){
   unsigned member=byte(61*40+KIND);
   writev("quickPage",5);writev("menuCursor",0);key(1);run(600);
   c->busWrite8(c,e+60*40+KIND,0);c->busWrite8(c,e+61*40+KIND,0);
   writev("quickPage",8);writev("confirmAction",3);key(1);
   assert(t==byte(60*40+KIND)&&member==byte(61*40+KIND));puts("PASS leader and neighbor Flash");
  }
 }
 assert(!readv("campaignInflateFailures"));c->deinit(c);
}
