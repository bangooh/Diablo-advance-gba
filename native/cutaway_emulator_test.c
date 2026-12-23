#define main original_terrain_main
#include "terrain_emulator_test.c"
#undef main
int main(int argc,char**argv){
 assert(argc==2);setbuf(stdout,NULL);mLogSetDefaultLogger(&logger);
 struct mCore*c=GBACoreCreate();assert(c->init(c));mCoreConfigInit(&c->config,"cutaway-test");c->setVideoBuffer(c,pixels,240);
 assert(c->loadROM(c,VFileOpen(argv[1],O_RDONLY)));c->reset(c);frames(c,0,120);
 assert(c->busRead32(c,S_quickPage)==9);c->busWrite32(c,S_quickPage,0);empty(c);
 const struct{const char*name;int x,z,yaw;} poses[]={
 {"wall",10368,5760,128},{"stairs",10112,6276,128},{"stairs-side",10762,6026,160},
 {"downstairs",16768,12260,128},{"lamp",5488,10880,0},{"door",12672,11648,64}};
 for(unsigned i=0;i<sizeof poses/sizeof*poses;i++){
  place(c,poses[i].x,poses[i].z,poses[i].yaw);frames(c,0,45);dump(poses[i].name);
  bench(c,poses[i].name,256);
 }
 puts("PASS ROM boot, six poses and camera-turn benchmarks");c->deinit(c);return 0;
}
