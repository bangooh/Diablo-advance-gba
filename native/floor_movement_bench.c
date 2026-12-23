#define main regression_main
#include "emulator_test.c"
#undef main
int main(void){
 mLogSetDefaultLogger(&logger);struct mCore*c=GBACoreCreate();assert(c->init(c));mCoreConfigInit(&c->config,"floor-moving");c->setVideoBuffer(c,pixels,240);
 assert(c->loadROM(c,VFileOpen("Diablo-Quarter-v0.25.gba",O_RDONLY)));c->reset(c);frames(c,0,120);isolate(c,0,12000);frames(c,0,30);
 unsigned first=c->busRead32(c,S_renderFrames);int oldx=c->busRead32(c,S_px);frames(c,16,600);unsigned last=c->busRead32(c,S_renderFrames);
 printf("CHECK moving-floor flips=%u/600 (%.2f FPS); distance=%d world units\n",last-first,(last-first)*59.7275/600,(int)c->busRead32(c,S_px)-oldx);
 c->deinit(c);return 0;
}
