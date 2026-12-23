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
 unsigned x=R(0x25f98),y=R(0x25f94);
 c->busWrite16(c,0x4000208,0);_ARMSetMode(u,MODE_ARM);
 FILE*out=fopen(av[3],"w");fprintf(out,"spell,pl,magic,level,seed,power\n");
 for(int pl=1;pl<=49;pl+=12)for(int mag=10;mag<=150;mag+=70)
 for(int lv=1;lv<=15;lv+=2)for(int i=1;i<=36;i++)for(int seed=1;seed<=16;seed++){
  W(0x39f74,pl);W(0x39f7c,mag);W(0x3233c,seed);
  u->gprs[13]=0x3007400;u->gprs[14]=0x8000100;u->gprs[0]=i;u->gprs[1]=lv;u->gprs[15]=0x804f8a4;ARMWritePC(u);
  int z=0;while(u->gprs[15]!=0x8000104){if(++z>50000)return 9;ARMRun(u);}
  fprintf(out,"%d,%d,%d,%d,%d,%d\n",i,pl,mag,lv,seed,u->gprs[0]);
 }fclose(out);return 0;
}
