/* Real population sanity check for the larger awareness radius. */
#define main isolated_benchmark_main
#include "profile_bench.c"
#undef main
int main(int argc,char**argv){
 assert(argc==2);mLogSetDefaultLogger(&logger);
 struct mCore*c=GBACoreCreate();assert(c->init(c));mCoreConfigInit(&c->config,"world-exploration");c->setVideoBuffer(c,pixels,240);
 assert(c->loadROM(c,VFileOpen(argv[1],O_RDONLY)));c->reset(c);run(c,0,120,0);run(c,16,120,1);
 unsigned before=c->busRead32(c,S_renderFrames);int x=c->busRead32(c,S_px),z=c->busRead32(c,S_pz),maxActive=0;
 for(int i=0;i<1200;i++){
  if(i%60==0)c->busWrite32(c,S_playerHealth,70);c->runFrame(c);
  int active=c->busRead32(c,S_activeMonsters);if(active>maxActive)maxActive=active;
 }
 unsigned frames=c->busRead32(c,S_renderFrames)-before;
 printf("{\"scene\":\"world_exploration\",\"vblanks\":1200,\"frames\":%u,\"fps\":%.4f,\"dx\":%d,\"dz\":%d,\"max_active\":%d,\"hp\":%u}\n",frames,frames*59.7275/1200,(int)c->busRead32(c,S_px)-x,(int)c->busRead32(c,S_pz)-z,maxActive,c->busRead32(c,S_playerHealth));
 c->deinit(c);return 0;
}
