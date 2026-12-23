#define RAIDER_HELPERS_ONLY
#include "completion_raiders_test.c"
int main(int argc,char**argv){
 raiderBoot(argc,argv);
 for(int t=105;t<249;t++){
  setup(t,1,16);c->busWrite8(c,e+RALLY,1);c->busWrite8(c,e+WAIT,90);
  writev("meleeLock",0);writev("yaw",0);writev("heading",192);
  rendered(4);assert(!readv("campaignInflateFailures"));
  if(t<177)screenshot(t,argv[3]);
 }
 puts("PASS 144 aliases without decompression failures");c->deinit(c);
}
