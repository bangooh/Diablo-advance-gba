#define TRAVEL_HELPERS_ONLY 1
#include "travel_test.c"
#include <mgba/internal/arm/arm.h>
#include "../../campaign/port_items/src/adapter.h"
typedef struct {unsigned addr;char name[96];unsigned long long cycles;} Sample;
static Sample samples[20000],sorted[20000];static int ns;
static int acmp(const void*a,const void*b){unsigned x=((const Sample*)a)->addr,y=((const Sample*)b)->addr;return x<y?-1:x>y;}
static int ccmp(const void*a,const void*b){unsigned long long x=((const Sample*)a)->cycles,y=((const Sample*)b)->cycles;return x>y?-1:x<y;}
static void measure(const char*name,int profile){
 rendered(5);unsigned start=readv("renderFrames");run(300);unsigned n=readv("renderFrames")-start;
 printf("%s: renders=%u vblanks=300 fps=%.2f ms_per_render=%.2f\n",name,n,n*59.7275/300,300*1000.0/(59.7275*n));
 if(!profile)return;
 for(int i=0;i<ns;i++)samples[i].cycles=0;
 struct ARMCore*cpu=c->cpu;unsigned frame=c->frameCounter(c);unsigned long long total=0;
 while(c->frameCounter(c)-frame<30){
  unsigned pc=cpu->gprs[15];int before=cpu->cycles;c->step(c);int d=cpu->cycles-before;if(d<=0||d>200)d=1;total+=d;
  int lo=0,hi=ns-1,k=-1;while(lo<=hi){int m=(lo+hi)/2;if(samples[m].addr<=pc){k=m;lo=m+1;}else hi=m-1;}if(k>=0)samples[k].cycles+=d;
 }
 memcpy(sorted,samples,ns*sizeof *samples);qsort(sorted,ns,sizeof *sorted,ccmp);
 for(int i=0;i<10;i++)printf("  %.2f%% %s\n",100.0*sorted[i].cycles/total,sorted[i].name);
}
static void moving(const char*name){
 rendered(5);unsigned start=readv("renderFrames"),last=start,x=0;
 for(int i=0;i<300;i++){unsigned now=readv("renderFrames");if(now!=last){writev("bagX",(++x)%10);last=now;}c->runFrame(c);}
 unsigned n=readv("renderFrames")-start;
 printf("%s: renders=%u vblanks=300 fps=%.2f ms_per_render=%.2f\n",name,n,n*59.7275/300,300*1000.0/(59.7275*n));
}
int main(int argc,char**argv){
 assert(argc==3);S=argv[2];setbuf(stdout,NULL);FILE*f=fopen(S,"r");char line[256],type;unsigned a;char name[96];
 while(fgets(line,sizeof line,f))if(sscanf(line,"%x %c %95s",&a,&type,name)==3&&(type=='t'||type=='T')){samples[ns].addr=a;strcpy(samples[ns++].name,name);}fclose(f);qsort(samples,ns,sizeof *samples,acmp);
 mLogSetDefaultLogger(&logger);c=GBACoreCreate();assert(c->init(c));mCoreConfigInit(&c->config,"inv-perf");c->setVideoBuffer(c,pixels,240);assert(c->loadROM(c,VFileOpen(argv[1],O_RDONLY)));c->reset(c);rendered(3);key(8);for(int i=0;i<4;i++)key(1);
 measure("town_idle",0);writev("quickPage",5);measure("system_menu",0);writev("quickPage",6);measure("character",0);writev("quickPage",10);writev("townNpc",0);writev("townMenuMode",0);measure("npc_landing",0);
 writev("quickPage",2);writev("bagX",0);writev("bagY",0);writev("inventoryHeld",-1);measure("inventory_starter",1);
 unsigned inv=sym(S,"townInventory");
 for(int i=0;i<47;i++)c->busWrite8(c,inv+i*16+4,255);
 measure("inventory_empty",1);moving("inventory_empty_cursor");writev("bagX",0);
 for(int i=0;i<40;i++){Item it=item_create(ITEM_HEAL,1);it.pos=i;for(unsigned j=0;j<sizeof it;j++)c->busWrite8(c,inv+i*16+j,((unsigned char*)&it)[j]);}
 measure("inventory_40_potions",1);moving("inventory_full_cursor");writev("bagX",0);
 for(int i=0;i<40;i++){Item it=item_create(i&1?ITEM_MANA:ITEM_HEAL,1);it.pos=i;for(unsigned j=0;j<sizeof it;j++)c->busWrite8(c,inv+i*16+j,((unsigned char*)&it)[j]);}
 moving("inventory_mixed_cursor");writev("bagX",0);
 Item unique={0};int found=0;for(unsigned id=0;id<ITEM_UNIQUE_COUNT&&!found;id++)for(unsigned kind=1;kind<ITEM_COUNT&&!found;kind++){unique=item_create(kind,123);if(item_make_unique(&unique,id)&&item_power_count(&unique)>=6){unique.enchant|=0x8000;found=1;}}
 assert(found);for(int i=0;i<47;i++)c->busWrite8(c,inv+i*16+4,255);unique.pos=0;for(unsigned j=0;j<sizeof unique;j++)c->busWrite8(c,inv+j,((unsigned char*)&unique)[j]);
 measure("inventory_unique",1);c->deinit(c);
}
