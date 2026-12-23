#define RAIDER_HELPERS_ONLY
#include "completion_raiders_test.c"
int main(int argc,char**argv){
 raiderBoot(argc,argv);
 for(int k=92;k<=95;k++){
  setup(k,1,16);c->busWrite32(c,e,x+256);c->busWrite16(c,e+24,4000);position(x,z);
  unsigned seen=0,hidden=0,appear=0;
  for(int n=0;n<650;n++){
   run(1);unsigned r=byte(RALLY);
   if(r==6)seen=1;
   if(r==2)hidden=1;
   if(r==5)appear=1;
   if(r==1&&appear)break;
  }
  printf("kind%d out=%u hidden=%u in=%u end=%u dx=%d\n",k,seen,hidden,appear,byte(RALLY),(int)(c->busRead32(c,e)-x));
  assert(seen&&hidden&&appear&&byte(RALLY)==1&&c->busRead32(c,e)>x+256);
 }
 setup(92,1,16);c->busWrite32(c,e,x+256);c->busWrite16(c,e+24,4000);position(x,z);
 for(int i=0;i<80&&byte(RALLY)!=6;i++)run(1);
 writev("quickPage",5);writev("menuCursor",0);key(1);run(600);
 assert(byte(RALLY)==6);c->busWrite8(c,e+RALLY,0);c->busWrite8(c,e+KIND,0);
 writev("quickPage",8);writev("confirmAction",3);key(1);
 assert(byte(KIND)==92&&byte(RALLY)==6&&byte(FEAR)==3);
 puts("PASS counselor mid-dissolve Flash");assert(!readv("campaignInflateFailures"));c->deinit(c);
}
