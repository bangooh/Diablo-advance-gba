#include <mgba/flags.h>
#include <mgba/core/core.h>
#include <mgba/internal/arm/arm.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "pose_decode.h"
static unsigned char rom[33554432],buf[65540];
static unsigned half(unsigned a){return rom[a]+256*rom[a+1];}
static unsigned word(unsigned a){return half(a)+65536*half(a+2);}
int main(int argc,char**argv){
 FILE *in=fopen(argv[1],"rb"); if(!in||fread(rom,1,sizeof rom,in)!=sizeof rom)return 1;
 struct mCore*c=mCoreFind(argv[1]);if(!c||!c->init(c))return 2;
 mCoreInitConfig(c,NULL); if(!mCoreLoadFile(c,argv[1]))return 3;
 c->reset(c);
 struct ARMCore*cpu=c->cpu;
 for(int i=0;i<0x7100;i+=4)c->busWrite32(c,0x3000000+i,word(0x1268+i));
 c->busWrite16(c,0x4000208,0);
 // ARM loop: wait for r12, call routine then park at the next branch
 unsigned pc=0x2030000;
 unsigned code[]={0xe35c0000,0x0afffffd,0xe1a0e00f,0xe12fff1c,0xe3a0c000,0xeafffff9};
 for(unsigned i=0;i<6;i++)c->busWrite32(c,pc+4*i,code[i]);
 cpu->gprs[12]=0;cpu->gprs[13]=0x3007e00;
 cpu->gprs[15]=pc;
 cpu->memory.setActiveRegion(cpu,pc);
 cpu->prefetch[0]=code[0];cpu->prefetch[1]=code[1];cpu->gprs[15]+=4;
 unsigned sp=0x3007d00,base=0x200d210;
 c->busWrite32(c,0x2025f6c,base);
 FILE *out=fopen(argv[2],"wb");
 for(unsigned i=0;i<81;i++){
 for(unsigned j=0;j<38400;j+=4)c->busWrite32(c,base+j,(j+i)*24543561u);
 c->busWrite32(c,sp+100,pc+16);
 c->busWrite32(c,sp+12,(i+77)%81);
 cpu->gprs[13]=sp;cpu->gprs[2]=(i+78)%81;cpu->gprs[4]=i;cpu->gprs[5]=80-i;
 cpu->gprs[12]=0x8025300;cpu->cpsr.z=0;
 unsigned loops=0;
 do{c->runLoop(c);if(++loops>40000){printf("timeout %d pc %x\n",i,cpu->gprs[15]);return 5;}}while(cpu->gprs[12]||cpu->gprs[15]<pc||cpu->gprs[15]>pc+8);
 for(unsigned j=0;j<38400;j+=4){unsigned pix=c->busRead32(c,base+j);fwrite(&pix,4,1,out);}
 }
 fclose(out);c->deinit(c);
}
