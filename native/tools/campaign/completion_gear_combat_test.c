/* Same build and arguments as completion_gear_test.c. For deterministic
 * shield tests inject the last step of one incoming projectile at the
 * stationary hero's location and hold facing, damage and RNG constant. */
#define GEAR_HELPERS_ONLY 1
#include "completion_gear_test.c"
#include <math.h>
enum { SHOT_BYTES=56, SHOT_ACTIVE=51 };
static void impact(int vz,unsigned frames,int blocked){
 unsigned p=sym(S,"projectiles"),hp=readv("playerHealth");
 for(unsigned i=0;i<SHOT_BYTES;i+=4)c->busWrite32(c,p+i,0);
 c->busWrite32(c,p,readv("px")*256);c->busWrite32(c,p+4,readv("pz")*256);
 c->busWrite32(c,p+12,vz);c->busWrite32(c,p+36,-1);
 c->busWrite32(c,p+40,1);c->busWrite16(c,p+44,-1);c->busWrite8(c,p+SHOT_ACTIVE,2);
 assert(!readv("campaignRecoveryTicks")&&!readv("blockImpact"));
 writev("heading",0);writev("moving",0);
 for(unsigned n=0;n<100;n++)if((((n*1664525u+1013904223u)>>8)%100)<50){writev("rng",n);break;}
 for(unsigned i=0;i<20&&c->busRead8(c,p+SHOT_ACTIVE);i++)c->runFrame(c);
 assert(c->busRead8(c,p+SHOT_ACTIVE)==0);
 unsigned ticks=(frames*16384+19)/20;
 assert(readv("playerHealth")==hp-(blocked?0:1));
 assert(readv("campaignRecoveryTicks")==ticks&&readv("blockImpact")== (blocked?ticks:0));
 rendered(30);
}
static void reactions(void){
 set_item(1,gear(ITEM_RING_5,1,"harmony",0));use(1,0);
 set_item(2,gear(ITEM_BUCKLER,2,"blocking",0));use(2,0);assert((effects().combat_flags&112)==112);
 key(8);assert(readv("quickPage")==0);
 key(4);assert(readv("playerClass")==1);
 impact(1,4,0); /* positive z travels from behind the hero */
 impact(-1,2,1);
 key(8);key(16);assert(readv("quickPage")==2);use(1,4);use(5,4);key(8);
 impact(-1,7,0);
 puts("PASS Rogue hit recovery (7 -> 4 frames), frontal fast block (2 frames), rear hit bypass");
}
static unsigned shot(void){
 unsigned p=sym(S,"projectiles");
 for(int i=0;i<8;i++)c->busWrite8(c,p+SHOT_BYTES*i+SHOT_ACTIVE,0);
 unsigned before=readv("projectileShots");
 writev("attackActive",0);writev("heading",0);writev("aNeedsRelease",0);c->setKeys(c,1);
 for(int i=0;i<150&&readv("projectileShots")==before;i++)c->runFrame(c);
 c->setKeys(c,0);assert(readv("projectileShots")==before+1);
 int vx=c->busRead32(c,p+8),vz=c->busRead32(c,p+12);
 rendered(3);
 return sqrt((double)vx*vx+(double)vz*vz)+0.5;
}
static void arrows(void){
 /* Reset to give both bow runs the same reproducible inventory. */
 key(8);key(16);assert(readv("quickPage")==2);
 Item r=gear(ITEM_SHORT_BOW,2,0,0);
 unsigned id=0;while(id<ITEM_UNIQUE_COUNT&&strcmp(item_uniques[id].name,"The Rift Bow"))id++;
 assert(id<ITEM_UNIQUE_COUNT&&item_make_unique(&r,id));r.enchant|=0x8000;
 assert(item_has_power(&r,62)&&item_valid(&r));set_item(1,r);use(2,0);
 assert(effects().special_flags&ITEM_RANDOM_ARROW);
 key(8);assert(readv("quickPage")==0);
 unsigned x=readv("dungeonDownX")*256+128,z=readv("dungeonDownZ")*256+128;
 writev("px",x);writev("pz",z);writev("fx",x*256);writev("fz",z*256);
 writev("floorCached",0);key(1);empty();assert(!readv("inTown"));writev("worldPropCount",0);
 unsigned x0=0,z0=0,map=readv("dungeonCells");
 for(unsigned zz=3;zz<70&&!x0;zz++)for(unsigned xx=3;xx<76&&!x0;xx++){
  int ok=1;
  for(unsigned a=0;a<5;a++)for(int b=-1;b<=1;b++)if(c->busRead8(c,map+(zz+a)*80+xx+b)!=1)ok=0;
  if(ok){x0=xx*256+128;z0=zz*256+128;}
 }
 assert(x0);
 writev("px",x0);writev("pz",z0);writev("fx",x0*256);writev("fz",z0*256);
 writev("yaw",0);writev("heading",0);rendered(4);assert(effects().special_flags&ITEM_RANDOM_ARROW);
 unsigned min=~0u,max=0;
 for(int n=0;n<8;n++){unsigned speed=shot();if(speed<min)min=speed;if(speed>max)max=speed;}
 assert(min<max&&min>=28900&&max<85200);
 writev("attackActive",0);key(8);key(16);assert(readv("quickPage")==2);
 set_item(2,gear(ITEM_SHORT_BOW,4,0,0));use(4,0);assert(!(effects().special_flags&ITEM_RANDOM_ARROW));key(8);
 unsigned speed=shot();assert(speed>57850&&speed<58000);
 printf("PASS Rift Bow speed %u..%u, ordinary bow restored %u\n",min,max,speed);
}
int main(int argc,char**argv){
 open_gear_fixture(argc,argv);reactions();c->deinit(c);
 open_gear_fixture(argc,argv);key(8);key(4);assert(readv("playerClass")==1);arrows();c->deinit(c);
}
