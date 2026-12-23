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
 FILE*out=fopen(av[3],"w");
 #define CALL(addr,a,b) do{u->gprs[13]=0x3007400;u->gprs[14]=0x8000100;u->gprs[0]=a;u->gprs[1]=b;u->gprs[15]=addr;ARMWritePC(u);int z=0;while(u->gprs[15]!=0x8000104){if(++z>50000)return 9;ARMRun(u);}}while(0)
 fprintf(out,"kind,id,event,slot,remaining\n");
 W(0x25fac,0); c->busWrite32(c,0x3007118,5);
 for(int k=0;k<256;k++)for(int j=0;j<3;j++){
  W(0x3ff30,0);W(0x3ff28,999);CALL(0x9a2c82c,k,j);
  fprintf(out,"enemy,%d,%d,%d,%d\n",k,j,R(0x3ff28),R(0x3ff30));
 }
 fclose(out);
 for(int k=0;k<6;k++){
 int n=c->busRead32(c,0x9a2bf70+8*k);
 char fn[80];sprintf(fn,"work/bgm%d.raw",k);out=fopen(fn,"wb");
 W(0x3fec0,k);W(0x3fec4,0);W(0x3fec8,0);W(0x3fecc,5);W(0x3fedc,0);W(0x3fee0,0);
 for(int j=0;j<n;j++){
  CALL(0x9a2b7cc,0x203950c,0);
  for(int a=0;a<256;a++)fputc(B(0x3950c+a),out);
  if(R(0x3fec4)!=(j+1)%n)return 7;
 }
 fclose(out);fprintf(stderr,"%d %d %u %u %u\n",k,n,R(0x3fedc),R(0x3fee0),R(0x3fecc));
 }
}
