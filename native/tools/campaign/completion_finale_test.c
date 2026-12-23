#define TRAVEL_HELPERS_ONLY 1
#include "travel_test.c"
static int reachable(unsigned start,unsigned target){
 unsigned cells=readv("dungeonCells");unsigned char visited[6400]={0};int queue[6400],head=0,tail=0;queue[tail++]=start;visited[start]=1;
 while(head<tail){int n=queue[head++];if(n==(int)target)return 1;int ns[4]={n-80,n+80,n-1,n+1};for(int j=0;j<4;j++){int v=ns[j];if(v<0||v>=6400||visited[v]||!c->busRead8(c,cells+v))continue;if(j>=2&&v/80!=n/80)continue;visited[v]=1;queue[tail++]=v;}}
 return 0;
}
static void position(int x,int z){writev("px",x);writev("pz",z);writev("fx",x*256);writev("fz",z*256);writev("floorCached",0);writev("meleeLock",-1);writev("aNeedsRelease",0);writev("attackActive",0);writev("playerHealth",10000);}
int main(int argc,char**argv){assert(argc==4);S=argv[2];mLogSetDefaultLogger(&logger);c=GBACoreCreate();assert(c->init(c));mCoreConfigInit(&c->config,"finale16");c->setVideoBuffer(c,pixels,240);assert(c->loadROM(c,VFileOpen(argv[1],O_RDONLY)));c->reset(c);rendered(2);key(8);for(int k=0;k<4;k++)key(1);assert(readv("inTown"));writev("px",readv("dungeonDownX")*256+128);writev("pz",readv("dungeonDownZ")*256+128);writev("fx",readv("px")*256);writev("fz",readv("pz")*256);writev("quickPage",0);writev("floorCached",0);key(1);assert(!readv("inTown"));
 for(unsigned floor=2;floor<=16;floor++){if(floor==16){unsigned q=sym(S,"campaignQuests");c->busWrite8(c,q+15,3);c->busWrite8(c,q+31,7);}travel(0);}
 unsigned es=sym(S,"enemies"),count=0,boss=80;
 for(int i=0;i<80;i++){unsigned at=es+i*40;if(c->busRead16(c,at+24)>0){unsigned type=c->busRead8(c,at+28);
  if(i<59){assert(type<105);count++;if(type==96){assert(boss==80);boss=i;}}
  else if(i==59)assert(type>=105&&type<177);
  else assert(i<=67&&type>=177&&type<249&&type==c->busRead8(c,es+59*40+28)+72);}}
 assert(count==59&&boss<80);assert(readv("worldPropCount")==4);
 unsigned bx=c->busRead32(c,es+boss*40),bz=c->busRead32(c,es+boss*40+4),target=(bz>>8)*80+(bx>>8),start=(readv("pz")>>8)*80+(readv("px")>>8);
 assert(!reachable(start,target));puts("PASS 59 native guards, one Diablo, four levers, sealed boss chamber");
 /* Suppress combat while independently exercising all four actual A interactions. */
 empty();
 for(int i=0;i<4;i++){
  unsigned p=sym(S,"worldProps")+i*8;int x=c->busRead16(c,p),z=c->busRead16(c,p+2),done=0;
  for(int d=0;d<4&&!done;d++){
   int xx=x+(d==0?220:d==1?-220:0),zz=z+(d==2?220:d==3?-220:0);unsigned cell=(zz>>8)*80+(xx>>8);
   if(!c->busRead8(c,readv("dungeonCells")+cell)||!reachable(start,cell))continue;
   position(xx,zz);c->setKeys(c,0);run(20);key(1);done=!!(readv("spentProps")&(1u<<i));
  }
  assert(done);if(i<3)assert(!reachable(start,target));printf("PASS lever%d mask%x\n",i+1,readv("spentProps"));
 }
 assert(reachable(start,target));puts("PASS fourth lever opens native Diablo chamber path");
 unsigned hash=mapHash();travel(1);travel(0);assert((readv("spentProps")&15)==15&&mapHash()==hash);puts("PASS opened seals survive floor revisit");
 /* Exercise normal melee hit -> die ->140 logic-tick ending. */
 empty();unsigned at=es+boss*40;c->busWrite32(c,at,bx);c->busWrite32(c,at+4,bz);c->busWrite16(c,at+24,1);c->busWrite16(c,at+26,1);c->busWrite8(c,at+28,96);c->busWrite8(c,at+29,0);c->busWrite8(c,at+33,255);
 int done=0;for(int d=0;d<4&&!done;d++){
  int x=bx+(d==0?256:d==1?-256:0),z=bz+(d==2?256:d==3?-256:0);if(!c->busRead8(c,readv("dungeonCells")+(z>>8)*80+(x>>8)))continue;
  position(x,z);writev("playerClass",0);writev("heading",d==0?192:d==1?64:d==2?128:0);c->setKeys(c,0);run(20);c->setKeys(c,1);
  for(int t=0;t<2000&&!readv("campaignEndingTicks");t++){writev("playerHealth",10000);c->runFrame(c);}c->setKeys(c,0);done=readv("campaignEndingTicks")!=0;
 }
 assert(done);for(int t=0;t<3000&&readv("campaignEndingTicks")<141;t++)c->runFrame(c);assert(readv("campaignEndingTicks")==141);assert(readv("spentProps")&0x80000000u);assert(!readv("campaignInflateFailures"));run(90);screenshot(16,argv[3]);puts("PASS real melee kill,140-tick ending, completion bit and zero codec failures");
 unsigned savedX=readv("px"),savedZ=readv("pz"),savedMap=mapHash(),savedProps=readv("spentProps");
 assert(savedProps==0xc000000fu); /* Four seals, boss awakened and defeated. */
 writev("quickPage",5);writev("menuCursor",0);key(1);run(600);
 unsigned notice=readv("systemNotice");char message[64];for(int i=0;i<63;i++){message[i]=c->busRead8(c,notice+i);if(!message[i])break;}message[63]=0;printf("save result: %s\n",message);assert(!strcmp(message,"Game saved"));
 writev("spentProps",0);writev("campaignEndingTicks",0);writev("px",1000);writev("quickPage",8);writev("confirmAction",3);key(1);run(1000);
 assert(readv("dungeonFloorNumber")==15&&readv("spentProps")==savedProps&&readv("campaignEndingTicks")==141);assert(readv("px")==savedX&&readv("pz")==savedZ&&mapHash()==savedMap);puts("PASS Flash save/load restores final floor, gates, boss awakening, completion and exact position");c->deinit(c);
}
