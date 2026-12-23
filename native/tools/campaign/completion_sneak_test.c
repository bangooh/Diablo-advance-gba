/* mGBA, same invocation as completion_raiders_test. Native AI transitions
 * are sampled at hardware events, not just the displayed frames. */
#define RAIDER_HELPERS_ONLY
#include "completion_raiders_test.c"

enum { SPECIAL=5, HIDDEN=34, WEAVER=37, STORM=68, MAELSTROM=71, SLAYER=76, BALROG=79,
       VISIBLE=1, CLOAKED=2, APPEAR=3, VANISH=4 };
static unsigned ticks,hp;
static void fade(unsigned type,unsigned phase){
 unsigned expected=0,first=0,after=phase==APPEAR?VISIBLE:CLOAKED;
 for(unsigned n=0;n<500000;n++){
  c->runLoop(c);
  unsigned goal=byte(RALLY),frame=byte(FRAME);
  assert(byte(STATE)!=ATTACK&&c->busRead32(c,hp)==70);
  if(goal==phase&&byte(STATE)==SPECIAL&&expected<15&&frame==(phase==APPEAR?expected:14-expected)){
   if(!expected)first=c->busRead32(c,ticks);
   assert(c->busRead32(c,ticks)-first==expected);
   expected++;
  }
  if(goal==after&&expected==15){
   assert(c->busRead32(c,ticks)-first==15);return;
  }
 }
 fprintf(stderr,"kind %u phase %u missed frame %u at rally %u state %u pose %u\n",
         type,phase,expected,byte(RALLY),byte(STATE),byte(FRAME));assert(0);
}
static void sneak(unsigned type){
 setup(type,1,16);fade(type,APPEAR);
 /* Retreat by exactly the native threshold. No direct actor state changes. */
 position(x+(6-(type-HIDDEN))*256,z);fade(type,VANISH);
 printf("PASS kind %u appears 0..14 and vanishes 14..0 in 15 ticks each, no attacks during transitions\n",type);
}
static void flash(void){
 setup(HIDDEN,1,16);
 for(unsigned t=0;t<80&&!(byte(RALLY)==APPEAR&&byte(FRAME)>=3);t++)run(1);
 writev("quickPage",5);writev("menuCursor",0);key(1);run(600);
 assert(readv("campaignArchiveBank")&&byte(RALLY)==APPEAR);
 unsigned saved=byte(FRAME);
 c->busWrite8(c,e+RALLY,0);c->busWrite8(c,e+FRAME,0);c->busWrite8(c,e+KIND,0);
 writev("quickPage",8);writev("confirmAction",3);key(1);
 assert(!readv("quickPage")&&byte(KIND)==HIDDEN&&byte(RALLY)==APPEAR&&byte(FRAME)>=saved);
 for(unsigned t=0;t<150&&byte(RALLY)!=VISIBLE;t++)run(1);
 assert(byte(RALLY)==VISIBLE);
 puts("PASS Flash save/load during appearance retains phase and finishes normally");
}
static void solid(void){
 setup(HIDDEN,1,16);writev("dpadRotation",0);writev("yaw",0);
 c->setKeys(c,32);run(36);c->setKeys(c,0);
 assert(byte(RALLY)==APPEAR&&readv("px")<x+256&&readv("px")>=x+135&&readv("pz")==z);
 empty();c->setKeys(c,32);run(20);c->setKeys(c,0);
 assert(readv("px")<x+135);
 puts("PASS moving hero is blocked by fading body, passes through the same lane with actor removed");
}
static void stone(void){
 /* Sorcerer release at tick 8 lands in the middle of the transition.
  * Repeat against the same fully visible enemy as a positive control. */
 setup(HIDDEN,1,16);
 unsigned st=sym(S,"stoneTicks"),failed=readv("magicFailures"),casts=readv("magicCasts");
 writev("playerClass",2);writev("heading",192);writev("yaw",192);
 c->busWrite8(c,sym(S,"activeQuickSlot"),0);writev("magicSelected",6);writev("magicMana",6400);
 c->busWrite8(c,sym(S,"quickSlots"),6);c->busWrite8(c,sym(S,"townBookLevels")+8,1);
 c->setKeys(c,2);
 for(unsigned t=0;t<60&&byte(RALLY)!=APPEAR;t++)run(1);
 assert(byte(RALLY)==APPEAR);
 /* Keep the caster safe from an interruption during the second cast. */
 c->busWrite8(c,e+WAIT,50);
 for(unsigned t=0;t<120&&readv("magicFailures")==failed;t++)run(1);
 c->setKeys(c,0);
 assert(byte(RALLY)==APPEAR&&!c->busRead16(c,st)&&readv("magicFailures")==failed+1&&readv("magicMana")==6400);
 for(unsigned t=0;t<150&&(byte(RALLY)!=VISIBLE||readv("attackActive"));t++)run(1);
 assert(byte(RALLY)==VISIBLE);rendered(2);key(2);
 for(unsigned t=0;t<120&&!c->busRead16(c,st);t++)run(1);
 rendered(1);
 assert(c->busRead16(c,st)&&readv("magicCasts")==casts+1&&readv("magicMana")<6400);
 c->busWrite16(c,st,0);writev("playerClass",0);
 puts("PASS Stone Curse during fade is rejected with mana refunded; the same cast works after appearance");
}
static void stream(unsigned type){
 /* First randomN(10000) for seed 2025 is zero. */
 int flame=type>=SLAYER;
 unsigned spell=flame?20:3,impact=flame?3:8;
 unsigned bolt=sym(S,"magicBolts"),effects=sym(S,"magicEffects");
 setup(type,2,2025);
 /* Isolate the shot from previous trials without replacing its controller. */
 for(unsigned i=0;i<16;i++){c->busWrite8(c,bolt+52*i+45,0);c->busWrite8(c,effects+18*i+13,0);}
 unsigned began=0,fired=0,born=0,power=0,held=0,resumed=0;
 for(unsigned n=0;n<700000;n++){
  c->runLoop(c);
  unsigned state=byte(STATE),frame=byte(FRAME),now=c->busRead32(c,ticks);
  if(state==SPECIAL&&!began){
   began=now;
   /* Suppress the next decision so only one entire stream is measured. */
   c->busWrite8(c,e+WAIT,100);
  }
  if(!began)continue;
  if(!fired&&c->busRead8(c,bolt+45)==spell&&c->busRead8(c,bolt+48)==2){
   assert(state==SPECIAL&&frame==impact&&now-began==impact&&c->busRead16(c,bolt+40)==0);
   fired=now;
  }
  if(flame&&fired&&state==SPECIAL&&frame==3&&now-fired<15)held|=1u<<(now-fired);
  if(flame&&fired&&state==SPECIAL&&frame==4&&!resumed){
   assert(now-fired==15);resumed=now;
  }
  if(flame&&born==3)assert(c->busRead8(c,effects+3*18+13)!=spell);
  if(!power)assert(c->busRead32(c,hp)==70); /* No damage from the controller. */
  if(fired&&born<3){
   unsigned b=effects+18*born;
   if(c->busRead8(c,b+13)==spell&&c->busRead8(c,b+17)==128&&
      c->busRead16(c,b+4)==63&&c->busRead16(c,b+8)==0){
    assert(c->busRead16(c,b)==x+(born+1)*256&&c->busRead16(c,b+2)==z);
    assert(c->busRead16(c,b+6)==(flame?21+born*5:11));
    unsigned p=c->busRead16(c,b+10);
    static const unsigned bounds[8][2]={{16,36},{16,36},{24,48},{24,56},{12,20},{14,22},{18,24},{22,30}};
    unsigned variant=flame?4+type-SLAYER:type-STORM;
    unsigned lo=bounds[variant][0],hi=bounds[variant][1];
    if(!(p>=lo&&p<=hi&&(flame||!(p&1))))fprintf(stderr,"type %u kind %u slot %u power %u expected %u..%u owner %u age %u\n",type,c->busRead8(c,bolt+44),born,p,lo,hi,c->busRead8(c,bolt+48),c->busRead16(c,b+8));
    assert(p>=lo&&p<=hi&&(flame||!(p&1)));
    if(born==1)power=p;
    born++;
   }
  }
  if(now-began>=45)break;
 }
 assert(began&&fired&&born==3&&power&&byte(STATE)==STAND);
 if(flame)assert(resumed&&held==0x7fff&&!c->busRead8(c,bolt+45));
 /* Cell 2 is the hero's tile. Damage carries over in sixty-fourths for
  * precisely 10 lightning or 25 flame ticks on the starting Warrior. */
 unsigned loss=(63+power*(flame?25:10))>>6;
 assert(readv("playerHealth")==70-loss);
 printf("PASS kind %u %s release pose %u, three hazard cells, power %u, exact HP loss %u\n",
        type,flame?"Inferno":"Lightning",impact,power,loss);
}
int main(int argc,char **argv){
 raiderBoot(argc,argv);ticks=sym(S,"logicTicks");hp=sym(S,"playerHealth");
 for(unsigned type=HIDDEN;type<=WEAVER;type++)sneak(type);
 solid();flash();stone();
 for(unsigned type=STORM;type<=MAELSTROM;type++)stream(type);
 for(unsigned type=SLAYER;type<=BALROG;type++)stream(type);
 assert(!readv("campaignInflateFailures"));c->deinit(c);
}
