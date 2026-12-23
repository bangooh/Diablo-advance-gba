#include <mgba/internal/arm/arm.h>
#define TRAVEL_HELPERS_ONLY 1
#include "travel_test.c"
static int room(void){unsigned map=readv("dungeonCells");for(int z=8;z<70;z++)for(int x=8;x<70;x++){int ok=1;for(int dz=-4;dz<=4;dz++)for(int dx=-4;dx<=4;dx++)if(c->busRead8(c,map+(z+dz)*80+x+dx)!=1)ok=0;if(ok)return z*80+x;}return -1;}
int main(int argc,char**argv){assert(argc==4||argc==5);S=argv[2];mLogSetDefaultLogger(&logger);c=GBACoreCreate();assert(c->init(c));mCoreConfigInit(&c->config,"combat");c->setVideoBuffer(c,pixels,240);assert(c->loadROM(c,VFileOpen(argv[1],O_RDONLY)));c->reset(c);rendered(2);writev("quickPage",0);
 int cell=room();assert(cell>=0);int x=(cell%80)*256+128,z=(cell/80)*256+128;
 const unsigned kinds[]={26,88,95,96};
 for(unsigned n=0;n<4;n++){
  unsigned es=sym(S,"enemies");for(unsigned k=0;k<80*40;k++)c->busWrite8(c,es+k,0);
  writev("px",x);writev("pz",z);writev("fx",x*256);writev("fz",z*256);writev("yaw",0);writev("heading",0);writev("floorCached",0);writev("playerHealth",10000);writev("shieldEquipped",0);
  c->busWrite32(c,es,x);c->busWrite32(c,es+4,z+768);c->busWrite16(c,es+24,30000);c->busWrite16(c,es+26,30000);c->busWrite8(c,es+28,kinds[n]);c->busWrite8(c,es+32,128);
  for(unsigned k=0;k<16*52;k++)c->busWrite8(c,sym(S,"magicBolts")+k,0);
  for(unsigned k=0;k<8*48;k++)c->busWrite8(c,sym(S,"projectiles")+k,0);
  int saw=0,damage=0,irqBlocked=0;unsigned frames=readv("renderFrames");
  for(int t=0;t<900;t++){
   c->runFrame(c);if(!c->busRead16(c,0x04000208)){irqBlocked++;unsigned pc=((struct ARMCore*)c->cpu)->gprs[15];printf("masked PC=%08x\n",pc);assert(pc>=sym(S,"audioPlay")&&pc<sym(S,"audioPlay")+0x180);unsigned steps=0;while(!c->busRead16(c,0x04000208)&&steps<64){c->step(c);steps++;}assert(steps<64);printf("audio critical section restored IRQ after %u instructions\n",steps);}if(readv("playerHealth")<10000)damage=1;writev("playerHealth",10000);
   if(n==0){for(int j=0;j<8;j++)saw|=c->busRead8(c,sym(S,"projectiles")+j*48+44)==2;}
   else if(n<3){for(int j=0;j<16;j++){unsigned p=sym(S,"magicBolts")+j*52;saw|=c->busRead8(c,p+48)==1&&c->busRead8(c,p+45)==(n==1?35:12);}}
   else for(int j=0;j<16;j++){unsigned p=sym(S,"magicEffects")+j*18;saw|=c->busRead8(c,p+17)==128&&c->busRead8(c,p+13)==24;}
  }
  if(argc==5)assert(!irqBlocked);
  printf("VBlank boundaries with IRQ disabled: %d/900\n",irqBlocked);
  printf("kind%u projectile%u damage%u frames%u approximate_fps%.1f codec_errors%u\n",kinds[n],saw,damage,readv("renderFrames")-frames,(readv("renderFrames")-frames)/15.0,readv("campaignInflateFailures"));fflush(stdout);assert(saw&&damage&&!readv("campaignInflateFailures"));
  screenshot(kinds[n],argv[3]);
 }
 puts("PASS bows, Blood Star, Fireball, Apocalypse native attack dispatch and damage");c->deinit(c);
}
