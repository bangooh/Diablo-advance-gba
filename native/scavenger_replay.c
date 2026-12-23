#include <mgba/core/core.h>
#include <mgba/core/serialize.h>
#include <mgba/core/log.h>
#include <mgba/gba/core.h>
#include <mgba-util/vfs.h>
#include <assert.h>
#include <stdio.h>
#include <fcntl.h>
#include "build/replay-symbols.h"
static color_t pixels[240*160];
static void quiet(struct mLogger*l,int c,enum mLogLevel level,const char*f,va_list a){if(level==mLOG_FATAL||level==mLOG_ERROR||level==mLOG_WARN){vfprintf(stderr,f,a);fputc('\n',stderr);}}
static struct mLogger logger={quiet,0};
static struct mCore*boot(const char*rom){struct mCore*c=GBACoreCreate();assert(c->init(c));mCoreConfigInit(&c->config,"overlap-replay");c->setVideoBuffer(c,pixels,240);assert(c->loadROM(c,VFileOpen(rom,O_RDONLY)));c->reset(c);return c;}
static void dump(const char*name){FILE*f=fopen(name,"wb");assert(f);fprintf(f,"P6\n240 160\n255\n");for(int i=0;i<240*160;i++){unsigned v=pixels[i];unsigned char rgb[]={v&255,(v>>8)&255,(v>>16)&255};fwrite(rgb,1,3,f);}fclose(f);}
int main(int argc,char**argv){
 assert(argc==4);mLogSetDefaultLogger(&logger);setbuf(stdout,NULL);
 struct mCore*original=boot(argv[1]);struct VFile*state=VFileOpen(argv[3],O_RDONLY);assert(state);assert(mCoreLoadStateNamed(original,state,0));state->close(state);
 unsigned values[REPLAY_FIELDS];unsigned char monsters[3200];
 for(int i=0;i<REPLAY_FIELDS;i++)values[i]=original->busRead32(original,replaySymbols[0][i]);
 for(int i=0;i<3200;i++)monsters[i]=original->busRead8(original,replayEnemies[0]+i);
 original->deinit(original);
 FILE*fixture=fopen("build/state-world.bin","wb");assert(fixture);fwrite(values,sizeof(values),1,fixture);fwrite(monsters,sizeof(monsters),1,fixture);fclose(fixture);
 const int keys[]={64,80,16,144,128,160,32,96};
 for(int version=0;version<2;version++)for(int direction=0;direction<8;direction++){
  struct mCore*c=boot(argv[version+1]);c->setKeys(c,0);for(int n=0;n<120;n++)c->runFrame(c);
  /* Migrate gameplay data only. Never load old IWRAM code into the new ROM. */
  for(int i=0;i<REPLAY_FIELDS;i++)c->busWrite32(c,replaySymbols[version][i],values[i]);
  for(int i=0;i<3200;i++)c->busWrite8(c,replayEnemies[version]+i,monsters[i]);
  for(int n=0;n<6;n++)c->runFrame(c);
  int x=c->busRead32(c,replaySymbols[version][G_px]),z=c->busRead32(c,replaySymbols[version][G_pz]);
  if(version==1&&direction==5){struct VFile*out=VFileOpen("build/Diablo-Quarter-v0.30-scavenger.ss1",O_RDWR|O_CREAT|O_TRUNC);assert(out);assert(mCoreSaveStateNamed(c,out,SAVESTATE_ALL));out->close(out);}
  if(direction==5){char name[100];snprintf(name,sizeof(name),"build/movement-%s-00.ppm",version?"after":"before");dump(name);}
  c->setKeys(c,keys[direction]);
  for(int n=0;n<120;n++){
   c->runFrame(c);
   if(version){int px=c->busRead32(c,replaySymbols[version][G_px]),pz=c->busRead32(c,replaySymbols[version][G_pz]);for(int m=0;m<80;m++){unsigned a=replayEnemies[version]+m*40;if((short)c->busRead16(c,a+24)>0){int dx=(int)c->busRead32(c,a)-px,dz=(int)c->busRead32(c,a+4)-pz;assert(dx*dx+dz*dz>=135*135);}}}
   if(direction==5&&n%6==5){char name[100];snprintf(name,sizeof(name),"build/movement-%s-%02d.ppm",version?"after":"before",1+n/6);dump(name);}
  }
  int dx=(int)c->busRead32(c,replaySymbols[version][G_px])-x,dz=(int)c->busRead32(c,replaySymbols[version][G_pz])-z;
  printf("{\"version\":%d,\"keys\":%d,\"dx\":%d,\"dz\":%d,\"health\":%u}\n",version?30:28,keys[direction],dx,dz,c->busRead32(c,replaySymbols[version][G_playerHealth]));
  if(direction==5){if(!version)assert(dx==0&&dz==0);else assert(dx*dx+dz*dz>128*128);}
  c->deinit(c);
 }
 /* Independently reload the migrated state in the final ROM and escape again. */
 struct mCore*check=boot(argv[2]);struct VFile*saved=VFileOpen("build/Diablo-Quarter-v0.30-scavenger.ss1",O_RDONLY);assert(saved);assert(mCoreLoadStateNamed(check,saved,0));saved->close(saved);
 int checkX=check->busRead32(check,replaySymbols[1][G_px]),checkZ=check->busRead32(check,replaySymbols[1][G_pz]);check->setKeys(check,160);
 for(int n=0;n<120;n++)check->runFrame(check);
 int dx=(int)check->busRead32(check,replaySymbols[1][G_px])-checkX,dz=(int)check->busRead32(check,replaySymbols[1][G_pz])-checkZ;
 assert(dx*dx+dz*dz>128*128);check->deinit(check);
 fprintf(stderr,"PASS migrated v0.30 savestate reload; down-left escape (%d,%d)\n",dx,dz);
 return 0;
}
