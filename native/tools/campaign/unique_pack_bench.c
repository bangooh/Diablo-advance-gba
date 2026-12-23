/* mGBA. Keep native generated actors and map. Start adjacent to a spawned
 * pack, hold A and restore hero health once per VBlank for 1200 VBlanks by default. */
#define RAIDER_HELPERS_ONLY
#include "completion_raiders_test.c"
int main(int argc,char**argv){
 raiderBoot(argc,argv);
 unsigned q=sym(S,"campaignQuests");c->busWrite8(c,q+7,0);c->busWrite8(c,q+11,0);
 /* Pin B2 onward even when ROM timing changes the menu seed. */
 const unsigned char states[32]={0,1,1,0,0,1,1,0,1,1,1,0,1,0,1,1,2};
 for(unsigned j=0;j<32;j++)c->busWrite8(c,q+j,states[j]);
 writev("campaignSeed",0x7937ceec);writev("dungeonSeed",0x7937ceec);
 unsigned goal=atoi(getenv("PACK_FLOOR"));assert(goal>=2&&goal<=13);for(unsigned f=2;f<=goal;f++){
  travel(0);if(f!=goal)continue;
  unsigned lead=e+60*40,type=byte(60*40+KIND),map=readv("dungeonCells");
  if(byte(68*40+KIND)!=type+72)continue;
  int a=c->busRead32(c,lead)>>8,b=c->busRead32(c,lead+4)>>8;
  int best=-1,sx=0,sz=0,dir=0;
  for(int d=0;d<4;d++){
   int u=a+(d==1?-1:d==3?1:0),v=b+(d==0?-1:d==2?1:0);
   if((unsigned)u>=80||(unsigned)v>=80||c->busRead8(c,map+v*80+u)!=1)continue;
   int score=0;
   for(unsigned j=0;j<80;j++)if(c->busRead16(c,e+40*j+24)){
    int dx=(int)(c->busRead32(c,e+40*j)>>8)-u,dz=(int)(c->busRead32(c,e+40*j+4)>>8)-v;
    if(!dx&&!dz)score-=100;
    if(j>=60&&j<=68&&dx*dx+dz*dz<16)score++;
   }
   for(int j=0;j<(int)readv("worldPropCount");j++){
    unsigned p=sym(S,"worldProps")+8*j;
    if(c->busRead16(c,p)>>8==u&&c->busRead16(c,p+2)>>8==v)score-=100;
   }
   if(score>best){best=score;sx=u;sz=v;dir=d*64;}
  }
  if(best<0)continue;
  int followers=getenv("FOLLOWERS")?atoi(getenv("FOLLOWERS")):8;
  assert(followers>=0&&followers<=8);
  for(int i=61+followers;i<=68;i++)c->busWrite16(c,e+40*i+24,0);
  unsigned miss=readv("campaignCacheMisses"),hit=readv("campaignCacheHits"),strips=readv("campaignStripRequests"),fallback=readv("campaignPinFallbacks");
  position(256*sx+128,256*sz+128);writev("yaw",dir);writev("heading",dir);
  unsigned rf=readv("renderFrames"),last=rf,mx=0,gap=0,hits=readv("hits"),dmg=0,peak=0;
  const int duration=getenv("PACK_VBLANKS")?atoi(getenv("PACK_VBLANKS")):1200;
  assert(duration>180 && duration<=36000);
  for(int n=0;n<duration;n++){
   writev("playerHealth",70);c->setKeys(c,n%180<6?0:1);c->runFrame(c);
   unsigned now=readv("renderFrames"),hp=readv("playerHealth"),active=readv("activeMonsters");
   if(active>peak)peak=active;
   if(hp<70)dmg+=70-hp;
   gap++;if(last!=now){if(gap>mx)mx=gap;last=now;gap=0;}
   if(n==180)screenshot(f,argv[3]);
   assert(readv("dungeonFloorNumber")==f-1&&!readv("campaignInflateFailures"));
  }
  printf("PACK %u %u %d %d %.3f %.2f %u %u %u\n",f,type,sx,sz,(last-rf)*59.7275/duration,mx*1000/59.7275,readv("hits")-hits,dmg,peak);
  printf("CACHE %d %u %u %u %u %u\n",followers,last-rf,readv("campaignCacheMisses")-miss,readv("campaignCacheHits")-hit,readv("campaignStripRequests")-strips,readv("campaignPinFallbacks")-fallback);
  c->setKeys(c,0);writev("playerHealth",70);
 }
 c->deinit(c);
}
