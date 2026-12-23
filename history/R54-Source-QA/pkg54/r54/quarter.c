#include "de.h"
#include "history.h"
#define SNAP ((B*)0x0202ba3c)
#define FIELD(off) M32((U)SNAP+(off))
#define MASK FIELD(0x3bac)
#define HASH(i) FIELD(0x3bb0+4*(i))
#define FRESH M32(0x0203aa10)
#define SOURCE M32(0x0203aa14)
#define MON ((B*)0x02016810)
#define PAGE (SNAP+0x4000)
#define IME IO(0x208)
#define WAIT IO(0x204)
#define SEED 2166136261u
#define REC(i) (0x3c05+2400*(i))
#define CODE(addr) ((void(*)(void))(addr))
extern int identify(void),seal(void);

static void prep(Kernel*k){
 for(U i=0;i<KSIZE/4;i++)k->u[i]=kimage[i];
 ACTIVE=k;
}
static void bank(U b){select_bank(b);(void)ONE(BUS);}
int check_id(void){
 Kernel k;U w=WAIT;WAIT=w|3;
 prep(&k);
 int ok=identify();
 if(!ok&&DEVICE==0x1b32)select_bank(1);
 if(!ok)ok=identify();
 select_bank(0);ACTIVE=0;WAIT=w;
 return ok;
}
int snapshot(U b){
 CODE(0x802e664)();
 bank(b);
 if(ONE(BUS)!=0xa7)return 0;
 COPY(BUS+1,SNAP,0x3c04);
 return 1;
}
U record_hash(U i){return FNV(BUS+REC(i),2400,SEED);}
static int read_slot(U b){return ((int(*)(U))0x802db94)(b);}
// Match R48's living-hero preference and wraparound generation comparison.
// Last 384 bytes per bank are outside the 20 region records.
#define TAIL 0xfe80
#define MAGIC 0x49333551u
#define EXT ((U*)(PAGE+TAIL-0xf000))
static void pack_history(void){
 U *p=EXT;p[0]=MAGIC;p[1]=FIELD(4);p[2]=FIELD(0x3c00);
 for(U i=0;i<SPECIES;i++)p[3+i]=HISTORY[i];
 p[94]=FNV((B*)p,376,SEED);
}
static void load_history(U n){
 bank(n);U *p=EXT;
 for(int t=0;t<3;t++){
  COPY(BUS+TAIL,(B*)p,380);
  if(p[0]==MAGIC&&p[1]==FIELD(4)&&p[2]==FIELD(0x3c00)&&p[94]==FNV((B*)p,376,SEED)){
   for(U i=0;i<SPECIES;i++)HISTORY[i]=p[3+i];
   return;
  }
 }
 for(U i=0;i<SPECIES;i++)HISTORY[i]=0;
}
static int choose(int load){
 Kernel k;U wait=WAIT;WAIT=wait|3;prep(&k);
 U seen=0,prev=4,h0=0,h1=0;
 int last=-2,out=-2;
 for(int t=0;t<5;t++){
  int a=read_slot(0);U g=FIELD(4),live=(int)FIELD(28)>0,x=a?FIELD(0x3c00):0;
  int b=read_slot(1);U y=b?FIELD(0x3c00):0;
  U mask=a|(b<<1);seen|=mask;
  int slot=-1;
  if(a||b){
   U alive=(int)FIELD(28)>0;
   slot=(!a||(b&&(live!=alive?alive:(int)(FIELD(4)-g)>0)))?1:0;
  }
  if((mask||t==4)&&mask==seen&&mask==prev&&last==slot&&x==h0&&y==h1){
   if(slot!=0||(read_slot(0)&&FIELD(0x3c00)==x)){out=slot;break;}
   prev=4;continue;
  }
  h0=x;h1=y;prev=mask;last=slot;
 }
 if(load&&out>=0)load_history(out);
 select_bank(0);ACTIVE=0;WAIT=wait;
 if(out==-2)STATUS=910;
 return out;
}
int stable(void){return choose(0);}
int restore(void){return choose(1);}
int preflight(void){
 int n=stable();U old=M32(0x02029aa8);
 if(old&&old!=(U)(n+1)){STATUS=910;return -2;}
 return n;
}
static U min(U a,U b){return a<b?a:b;}
static U max(U a,U b){return a>b?a:b;}
static int assemble(U pos,U target){
 U end=pos+4096;
 for(U j=0;j<4096;j++)PAGE[j]=255;
 if(pos<0x3c05){
  U start=max(1,pos);
  for(U j=start;j<min(0x3c05,end);j++)PAGE[j-pos]=SNAP[j-1];
 }
 if(pos==0xf000)pack_history();
 int selected=0;
 for(U i=0;i<20;i++){
  if(!(MASK&(1u<<i)))continue;
  U rec=REC(i),lo=max(rec,pos),hi=min(rec+2400,end);
  if(lo>=hi)continue;
  if(FRESH==i+1){
   for(U j=lo;j<hi;j++)PAGE[j-pos]=MON[j-rec];
  }else{
   if(SOURCE!=2-target)return 0;
   if(!selected){bank(SOURCE-1);selected=1;}
   COPY(BUS+lo,PAGE+lo-pos,hi-lo);
  }
 }
 return 1;
}
static int verify(U target,int committed){
 bank(target);
 pack_history();if(COMPARE(BUS+TAIL,(B*)EXT,380))return 0;
 if(committed&&ONE(BUS)!=0xa7)return 0;
 U start=committed?1:4096;
 if(COMPARE(BUS+start,SNAP+start-1,0x3c05-start))return 0;
 for(U i=0;i<20;i++)if((MASK&(1u<<i))&&record_hash(i)!=HASH(i))return 0;
 return 1;
}
static int commit(U target){
 U bits=0x800f;
 if(target>1||MASK>>20||FRESH>20||FIELD(0)!=0x4451383e||FNV(SNAP,0x3c00,SEED)!=FIELD(0x3c00))return 0;
 for(U i=0;i<20;i++)if(MASK&(1u<<i))
  bits|=(1u<<(REC(i)>>12))|(1u<<((REC(i)+2399)>>12));
 for(U s=1;s<16;s++)if(bits&(1u<<s)){
  if(!assemble(s*4096,target)){STATUS=913;return 0;}
  if(!store_sector(target*16+s,PAGE))return 0;
 }
 int hits=0;
 for(int i=0;i<5&&hits<2;i++)hits=verify(target,0)?hits+1:0;
 if(hits<2){STATUS=913;return 0;}
 if(!assemble(0,target)||!store_sector(target*16,PAGE))return 0;
 bank(target);
 if(COMPARE(BUS+1,SNAP,4095)||!seal()){STATUS=914;return 0;}
 if(!verify(target,1)&&(!verify(target,1)||!verify(target,1))){STATUS=915;return 0;}
 STATUS=4;return 1;
}
int write_slot(U target){
 Kernel k;Saved s;
 U ime=IME,w=WAIT;IME=0;CODE(0x8020404)();WAIT=w|3;
 prep(&k);STATUS=1;
 int ok=0;
 if(start_io(&s)){ok=commit(target);end_io(&s);}
 select_bank(0);ACTIVE=0;WAIT=w;CODE(0x8020768)();IME=ime;
 return ok;
}
