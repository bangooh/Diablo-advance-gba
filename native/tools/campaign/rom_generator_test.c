#define main unused_rebuild_main
#include "../perf/rebuild_cycles.c"
#undef main
int main(int argc,char **argv){
 assert(argc==4);mLogSetDefaultLogger(&logger);
 unsigned done=sym(argv[2],"campaignTestDone"),hashes=sym(argv[2],"campaignTestHashes");
 struct mCore*c=GBACoreCreate();assert(c->init(c));mCoreConfigInit(&c->config,"campaign");
 c->setVideoBuffer(c,pixels,240);assert(c->loadROM(c,VFileOpen(argv[1],O_RDONLY)));c->reset(c);
 unsigned frame;for(frame=0;frame<30000&&!c->busRead32(c,done);frame++)c->runFrame(c);
 assert(c->busRead32(c,done)==1);FILE*f=fopen(argv[3],"r");assert(f);
 for(unsigned i=0;i<36;i++){unsigned expected;assert(fscanf(f,"%x",&expected)==1);unsigned actual=c->busRead32(c,hashes+i*4);if(actual!=expected)fprintf(stderr,"floor%u seed%u: %08x != %08x\n",i/3+5,i%3,actual,expected);assert(actual==expected);}
 fclose(f);unsigned render=sym(argv[2],"renderFrames"),before=c->busRead32(c,render);
 for(unsigned i=0;i<120;i++)c->runFrame(c);assert(c->busRead32(c,render)>before);
 printf("PASS36 ARM7 native maps match host cells, pieces, room IDs and stairs; generated in %u VBlanks; resumed rendering\n",frame);
 c->deinit(c);
}
