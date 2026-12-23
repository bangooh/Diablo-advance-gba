#include <mgba/internal/arm/arm.h>
#include <mgba/flags.h>
#include <mgba/core/core.h>
#include <stdio.h>
#include <mgba/core/blip_buf.h>
#include <stdlib.h>
static color_t pic[160*240];
int main(int argc,char**argv){
 struct mCore*c=mCoreFind(argv[1]);if(!c||!c->init(c))return 2;
 mCoreInitConfig(c,NULL);c->setVideoBuffer(c,pic,240);if(!mCoreLoadFile(c,argv[1]))return 3;
 if(getenv("SAVE"))mCoreLoadSaveFile(c,getenv("SAVE"),0); c->reset(c);
FILE *audio=fopen("audio.raw","wb");
blip_t *b=c->getAudioChannel(c,0);
blip_t *right=c->getAudioChannel(c,1);blip_set_rates(right,c->frequency(c),32768);blip_set_rates(b,c->frequency(c),32768);
 for(int i=2;i<argc;i++){
 unsigned key=0,n=0,addr,val;
 if(argv[i][0]=='b' && sscanf(argv[i],"b%x=%x",&addr,&val)==2){c->busWrite8(c,addr,val);continue;}
 if(argv[i][0]=='@'){FILE*e=fopen(argv[i]+1,"wb");for(int j=0;j<262144;j++)fputc(c->busRead8(c,0x2000000+j),e);fclose(e);continue;}
 if(argv[i][0]=='+'||argv[i][0]=='-'){size_t sz=c->stateSize(c);void*s=malloc(sz);FILE*e=fopen(argv[i]+1,argv[i][0]=='+'?"wb":"rb");if(!e)return 9;if(argv[i][0]=='+'){c->saveState(c,s);fwrite(s,1,sz,e);}else{if(fread(s,1,sz,e)!=sz||!c->loadState(c,s))return 10;}free(s);fclose(e);continue;}
 if(!strcmp(argv[i],"boss")){for(int k=0;k<80;k++){unsigned m=0x2028a54+k*40;if(c->busRead8(c,m+28)==96){fprintf(stderr,"diablo %d hp%d\n",k,c->busRead32(c,m+24));c->busWrite32(c,m,c->busRead32(c,0x2025f98)+170);c->busWrite32(c,m+4,c->busRead32(c,0x2025f94));c->busWrite32(c,m+24,1);}else c->busWrite32(c,m+24,0);}continue;}
 if(!strcmp(argv[i],"ready")){c->setKeys(c,0);int t=0;while(c->busRead16(c,0x4000000)==0x101&&t<1100){t++;c->runFrame(c);}fprintf(stderr,"wait %d\n",t);continue;}
 if(!strcmp(argv[i],"clear")){for(int h=0;h<80;h++)c->busWrite32(c,0x2028a54+h*40+24,0);continue;}
 if(!strcmp(argv[i],"down")||!strcmp(argv[i],"up")){int down=argv[i][0]==100; unsigned x=down?c->busRead32(c,0x3007134)*256+128:c->busRead32(c,0x3007124);unsigned y=down?c->busRead32(c,0x3007138)*256+128:c->busRead32(c,0x3007128);fprintf(stderr,"stairs %s %x %x\n",argv[i],x,y);if(x<0x8000&&y<0x8000){c->busWrite32(c,0x2025f98,x);c->busWrite32(c,0x2025f94,y);c->busWrite16(c,0x2032342,x>>8);c->busWrite16(c,0x2032346,y>>8);}continue;}
 if(sscanf(argv[i],"w%x=%x",&addr,&val)==2){c->busWrite16(c,addr,val);continue;}
 if(sscanf(argv[i],"%u:%x",&n,&key)<1)return 4;
 c->setKeys(c,key);while(n--){if(getenv("HOLDHP") && key==1)c->busWrite16(c,0x2028a48,0x7000);
 c->runFrame(c);fprintf(stderr,"M %u %u %u %u %u %u %u %u\n",c->busRead8(c,0x2028a71),c->busRead8(c,0x2028a72),c->busRead32(c,0x203ff28),c->busRead32(c,0x203ff2c),c->busRead32(c,0x203ff30),c->busRead16(c,0x2028a48),c->busRead32(c,0x2028a54),c->busRead32(c,0x2028a58));fprintf(stderr,"S %u %u %u %u %u %u %u %u %u\n",c->busRead32(c,0x203ff28),c->busRead32(c,0x203ff30),c->busRead32(c,0x203ff34),c->busRead32(c,0x203ff3c),c->busRead32(c,0x203fe94),c->busRead32(c,0x203ff00),c->busRead32(c,0x203ff04),c->busRead32(c,0x203fed4),c->busRead32(c,0x203ff10));fprintf(stderr,"P %x %x %x %d %d\n",((struct ARMCore*)c->cpu)->gprs[15],c->busRead16(c,0x4000000),c->busRead32(c,0x2025fb4),c->busRead16(c,0x2028a48),i);if(getenv("TRACE") && i>=atoi(getenv("TRACE"))){unsigned *g=((struct ARMCore*)c->cpu)->gprs;for(int j=15;j>=0;j--)fprintf(stderr,"%x ",g[j]);fprintf(stderr,"\n");} short out[2048];blip_read_samples(right,out,2048,0);int count=blip_read_samples(b,out,2048,0);fwrite(out,2,count,audio);fprintf(stderr,"SP %x\n",((struct ARMCore*)c->cpu)->gprs[13]);
}
#define R(x) c->busRead32(c,x)
fprintf(stderr,"%d f%d m%d t%d lv%d hp%d tab%d npc%d xy%x,%x\n",i,R(0x2025fb4),R(0x2025f70),R(0x2025fac),R(0x2029a98),R(0x2028a48),R(0x2029704),R(0x2029700),R(0x2025f98),R(0x2025f94));
 fprintf(stderr,"disp%x late%d\n",R(0x4000000),R(0x203fed4));for(int j=0;j<32;j++)fprintf(stderr,"%x",c->busRead8(c,0x2026604+j));fprintf(stderr," %x\n",R(0x203aa20));char file[48];sprintf(file,"shots/%02d.rgb",i); FILE*f=fopen(file,"wb");fwrite(pic,sizeof(pic),1,f);fclose(f);
 }
FILE*vr=fopen("vr","wb");for(int k=0;k<32768;k++)fputc(c->busRead8(c,0x6010000+k),vr);fclose(vr);
FILE*iw=fopen("iw","wb");for(int k=0;k<32768;k++)fputc(c->busRead8(c,0x3000000+k),iw);fclose(iw);
 FILE*f=fopen("ew","wb");for(int i=0;i<262144;i++)fputc(c->busRead8(c,0x2000000+i),f);fclose(f);c->deinit(c);
}
