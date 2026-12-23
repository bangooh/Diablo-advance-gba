#include <mgba/flags.h>
#include <mgba/internal/arm/arm.h>
#include <mgba/internal/arm/isa-inlines.h>
#include <mgba/core/core.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
int main(int ac,char**av){
 struct mCore*c=mCoreFind(av[1]); if(!c||!c->init(c))return 2;
 mCoreInitConfig(c,NULL); if(!mCoreLoadFile(c,av[1]))return 3;
 c->reset(c);size_t len=c->stateSize(c);void*s=malloc(len);
 FILE*f=fopen(av[2],"rb");if(!f||fread(s,1,len,f)!=len)return 4;fclose(f);
 if(!c->loadState(c,s))return 5;
 struct ARMCore*u=c->cpu;
 #define B(a) c->busRead8(c,0x2000000+(a))
 #define W(a,v) c->busWrite32(c,0x2000000+(a),v)
 #define R(a) c->busRead32(c,0x2000000+(a))
 #define S(a,v) c->busWrite8(c,0x2000000+(a),v)
 c->busWrite16(c,0x4000208,0);_ARMSetMode(u,MODE_ARM);
 unsigned addr,packed,n,pixels; int count=0;
 FILE*cases=fopen(av[3],"rb");
 while(fread(&addr,4,1,cases)){
  if(!fread(&packed,4,1,cases)||!fread(&n,4,1,cases)||!fread(&pixels,4,1,cases))return 7;
  int fmt=c->busRead8(c,addr);u->gprs[13]=0x3007400;u->gprs[14]=0x8000100;
  u->gprs[0]=0x2010000;u->gprs[1]=n;u->gprs[2]=addr;u->gprs[3]=packed;u->gprs[15]=fmt==33?0x803973c:0x806ef20;
  ARMWritePC(u);int z=0;while(u->gprs[15]!=0x8000104){if(++z>500000)return 9;ARMRun(u);}
  if(u->gprs[0]){fprintf(stderr,"failed %x %d\n",addr,u->gprs[0]);return 10;}
  for(unsigned i=0;i<pixels;i++)if(B(0x10000+i)!=fgetc(cases)){fprintf(stderr,"pixel mismatch %x %u\n",addr,i);return 11;}
  count++;
 }
 fprintf(stderr,"exact ARM pixel match %d\n",count);
 return count==56?0:12;
}
