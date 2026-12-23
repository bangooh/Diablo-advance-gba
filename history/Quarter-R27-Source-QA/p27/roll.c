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
 FILE*out=fopen(av[3],"w");fprintf(out,"kind,seed,index,loot,item,magic,amount,gate,quality\n");
 for(int j=5;j<ac;j++)for(unsigned n=0;n<atoi(av[4]);n++){
  int k=atoi(av[j]);unsigned idx=n%80,m=0x28a54+40*idx;
  W(0x29aa0,n/80+1);W(m,x+180);W(m+4,y);S(m+28,k);
  for(int h=1;h<32;h++)W(0x39fb0+8*h+4,0);
  for(int h=0;h<4;h++)W(0x3a0fc+16*h,255);
  u->gprs[13]=0x3007400;u->gprs[14]=0x8000100;u->gprs[0]=idx;
  u->gprs[15]=0x8041594;ARMWritePC(u);
  int z=0,gate=-1,quality=-1;
  while(u->gprs[15]!=0x8000104){
   if(++z>250000){fprintf(stderr,"timeout %x\n",u->gprs[15]);return 9;}
   if(u->gprs[15]==0x801cd00){gate=u->gprs[6];quality=u->gprs[1];}
   ARMRun(u);
  }
  int a=B(0x39fbe);int item=a>=8?B(0x3a07c+a*16):-1;
  int magic=a>=8?(R(0x3a080+a*16)>>16):0;
  fprintf(out,"%d,%u,%u,%d,%d,%d,%u,%d,%d\n",k,n/80+1,idx,a,item,magic,R(0x39fbc)&65535,gate,quality);
 }
 fclose(out);return 0;
}
