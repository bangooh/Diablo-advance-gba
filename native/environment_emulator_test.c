/* Staged poses in the real GBA ROM; gameplay travel is checked separately
 * by terrain_emulator_test.c. Reuse its mGBA framebuffer and input helpers. */
#define main terrain_checks_main
#include "terrain_emulator_test.c"
#undef main
int main(void){
 setbuf(stdout,NULL);mLogSetDefaultLogger(&logger);
 struct mCore*c=GBACoreCreate();assert(c->init(c));
 mCoreConfigInit(&c->config,"environment-review");
 c->setVideoBuffer(c,pixels,240);
 assert(c->loadROM(c,VFileOpen("Diablo-Quarter-v0.86.gba",O_RDONLY)));
 c->reset(c);frames(c,0,120);c->busWrite32(c,S_quickPage,0);
 empty(c);c->busWrite32(c,S_playerClass,1);
 const struct{const char*name;int x,z,yaw;} poses[]={
  {"environment-up-front",10112,6276,128},
  {"environment-up-side",10762,6026,160},
  {"environment-down",16768,12260,128},
  {"environment-lamp",5488,10880,0}
 };
 for(unsigned i=0;i<sizeof poses/sizeof*poses;i++){
  place(c,poses[i].x,poses[i].z,poses[i].yaw);
  unsigned before=c->busRead32(c,S_renderFrames);
  frames(c,0,120);assert(c->busRead32(c,S_renderFrames)>before);
  dump(poses[i].name);
 }
 color_t first[240*112];memcpy(first,pixels,sizeof first);
 frames(c,0,30);assert(memcmp(first,pixels,sizeof first));
 dump("environment-lamp-next");
 puts("PASS actual ROM stair/lamp captures and animated flame");
 c->deinit(c);return 0;
}
