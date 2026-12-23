#include <mgba/internal/arm/arm.h>
#include <mgba/flags.h>
#include <mgba/core/core.h>
#include <stdio.h>
#include <mgba/core/blip_buf.h>
#include <stdlib.h>
static uint32_t (*rd)(struct ARMCore*,uint32_t,int*);
static void (*wr)(struct ARMCore*,unsigned,int8_t,int*);
static int fault,bank,cmd,count,prog;
static uint32_t read_hook(struct ARMCore*c,uint32_t a,int*t){
 uint32_t x=rd(c,a,t);
 if((fault==4 && bank==1 && prog==4096 && a==0xe001234 && ++count==1)||(a==0xe001234 && bank==0 && ((fault==1 && ++count==1)||(fault==2 && ++count%2==0)))){
 fprintf(stderr,"injected read glitch %d\n",count);return x^1;
 }
 return x;
}
static void write_hook(struct ARMCore*c,unsigned a,int8_t x,int*t){
 if(a>>24==14){
 unsigned v=(unsigned char)x;
 if(cmd==0xb0){bank=v;cmd=0;}
 else if(cmd==0xa0){
 prog++;cmd=0;
 if(a==0xe000000&&v==167){
 fprintf(stderr,"seal bank=%d programmed=%d\n",bank,prog);prog=0;
 if(fault==3){x=-1;fprintf(stderr,"blocked marker\n");}
 }
 }else if(a==0xe005555&&(v==0xb0||v==0xa0))cmd=v;
 }
 wr(c,a,x,t);
}
#include <mgba/core/timing.h>
static unsigned pcstat[1<<21];
static color_t pic[160*240];
int main(int argc,char**argv){
 struct mCore*c=mCoreFind(argv[1]);if(!c||!c->init(c))return 2;
 mCoreInitConfig(c,NULL);c->setVideoBuffer(c,pic,240);if(!mCoreLoadFile(c,argv[1]))return 3;
 if(getenv("SAVE"))mCoreLoadSaveFile(c,getenv("SAVE"),0); c->reset(c);
 struct ARMCore*arm=c->cpu;rd=arm->memory.load8;wr=arm->memory.store8;
 arm->memory.load8=read_hook;arm->memory.store8=write_hook;
FILE *audio=fopen("audio.raw","wb");
blip_t *b=c->getAudioChannel(c,0);
blip_t *right=c->getAudioChannel(c,1);blip_set_rates(right,c->frequency(c),32768);blip_set_rates(b,c->frequency(c),32768);
 for(int i=2;i<argc;i++){
 if(sscanf(argv[i],"fault%d",&fault)==1){count=0;continue;}
 unsigned key=0,n=0,addr,val;
 if(argv[i][0]=='b' && sscanf(argv[i],"b%x=%x",&addr,&val)==2){c->busWrite8(c,addr,val);continue;}
 if(argv[i][0]=='@'){FILE*e=fopen(argv[i]+1,"wb");for(int j=0;j<262144;j++)fputc(c->busRead8(c,0x2000000+j),e);fclose(e);continue;}
 if(argv[i][0]=='+'||argv[i][0]=='-'){size_t sz=c->stateSize(c);void*s=malloc(sz);FILE*e=fopen(argv[i]+1,argv[i][0]=='+'?"wb":"rb");if(!e)return 9;if(argv[i][0]=='+'){c->saveState(c,s);fwrite(s,1,sz,e);}else{if(fread(s,1,sz,e)!=sz||!c->loadState(c,s))return 10;}free(s);fclose(e);continue;}
 if(!strcmp(argv[i],"boss")){for(int k=0;k<80;k++){unsigned m=0x2028a54+k*40;if(c->busRead8(c,m+28)==96){fprintf(stderr,"diablo %d hp%d\n",k,c->busRead32(c,m+24));c->busWrite32(c,m,c->busRead32(c,0x2025f98)+170);c->busWrite32(c,m+4,c->busRead32(c,0x2025f94));c->busWrite32(c,m+24,1);}else c->busWrite32(c,m+24,0);}continue;}
 if(!strcmp(argv[i],"ready")){c->setKeys(c,0);int t=0;while(c->busRead16(c,0x4000000)==0x101&&t<1100){t++;c->runFrame(c);}fprintf(stderr,"wait %d\n",t);continue;}
 if(!strcmp(argv[i],"clear")){for(int h=0;h<80;h++)c->busWrite32(c,0x2028a54+h*40+24,0);continue;}
 if(!strcmp(argv[i],"down")||!strcmp(argv[i],"up")){int down=argv[i][0]==100; unsigned x=down?c->busRead32(c,0x3007134)*256+128:c->busRead32(c,0x3007124);unsigned y=down?c->busRead32(c,0x3007138)*256+128:c->busRead32(c,0x3007128);fprintf(stderr,"stairs %s %x %x\n",argv[i],x,y);if(x<0x8000&&y<0x8000){c->busWrite32(c,0x2025f98,x);c->busWrite32(c,0x2025f94,y);c->busWrite32(c,0x2032340,x<<8);c->busWrite32(c,0x2032344,y<<8);}continue;}
 if(sscanf(argv[i],"w%x=%x",&addr,&val)==2){c->busWrite16(c,addr,val);continue;}
 if(sscanf(argv[i],"%u:%x",&n,&key)<1)return 4;
 c->setKeys(c,key);while(n--){
 if(i==argc-1){
 unsigned f=c->frameCounter(c);do{
 unsigned t=mTimingCurrentTime(c->timing);
 c->runLoop(c);unsigned pc=arm->gprs[15],dt=mTimingCurrentTime(c->timing)-t;
 pcstat[((pc>>8)&0x1ffff)|((pc>>24)==3?0x20000:(pc>>24)==0?0x40000:0)]+=dt;
 }while(c->frameCounter(c)==f);
 }else c->runFrame(c);if(getenv("TRACE") && i>=atoi(getenv("TRACE"))){unsigned *g=((struct ARMCore*)c->cpu)->gprs;for(int j=15;j>=0;j--)fprintf(stderr,"%x ",g[j]);fprintf(stderr,"\n");} short out[2048];blip_read_samples(right,out,2048,0);int count=blip_read_samples(b,out,2048,0);(void)count;
}
#define R(x) c->busRead32(c,x)
fprintf(stderr,"%d f%d m%d t%d lv%d hp%d tab%d npc%d xy%x,%x\n",i,R(0x2025fb4),R(0x2025f70),R(0x2025fac),R(0x2029a98),R(0x2028a48),R(0x2029704),R(0x2029700),R(0x2025f98),R(0x2025f94));
 fprintf(stderr,"disp%x late%d\n",R(0x4000000),R(0x203fed4));for(int j=0;j<32;j++)fprintf(stderr,"%x",c->busRead8(c,0x2026604+j));fprintf(stderr," %x\n",R(0x203aa20));char file[48];sprintf(file,"shots/%02d.rgb",i); FILE*f=fopen(file,"wb");fwrite(pic,sizeof(pic),1,f);fclose(f);
 }
FILE*pal=fopen("pal","wb");for(int k=0;k<512;k++)fputc(c->busRead8(c,0x5000000+k),pal);fclose(pal);
for(int j=0;j<0x60000;j++)if(pcstat[j])fprintf(stderr,"pc %08x %u\n",(j&0x1ffff)*256+(j>=0x40000?0:j>=0x20000?0x3000000:0x8000000),pcstat[j]);FILE*vr=fopen("vr","wb");for(int k=0;k<32768;k++)fputc(c->busRead8(c,0x6010000+k),vr);fclose(vr);
FILE*iw=fopen("iw","wb");for(int k=0;k<32768;k++)fputc(c->busRead8(c,0x3000000+k),iw);fclose(iw);
 FILE*f=fopen("ew","wb");for(int i=0;i<262144;i++)fputc(c->busRead8(c,0x2000000+i),f);fclose(f);c->deinit(c);
}
