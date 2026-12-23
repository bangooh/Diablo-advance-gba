#define H(a) (*(volatile unsigned short*)(a))
#define W(a) (*(volatile unsigned*)(a))
#define TRACK W(0x203fe80)
#define KEYS W(0x203fe84)
#define SEEN W(0x203fe88)
#define ALT W(0x203fe8c)
#define WAIT W(0x203fe90)
#define LAST W(0x203fe94)
#define PENDING W(0x203fe98)
#define NOW H(0x4000108)
#define BUSY H(0x2025f68)
#define AGE ((unsigned short)(NOW-H(0x203ac66)))
#define HP ((int)W(0x2028a48))
#define BANK 0x098ebf98u
#define CALL(a) ((void(*)(void))(a))
#define PLAY(id) ((void(*)(unsigned))0x802a038)(id)
static inline unsigned hero(void){
 unsigned c=W(0x2028a2c);
 return c<3?c:0;
}
// Keep the first syllable of a grunt, and prioritize death over combat sounds.
__attribute__((section(".text.gate"))) void gate(unsigned id){
 if(BUSY && LAST>=19 && LAST<28){
    if(LAST>=25 && id<25 && HP<=0) return;
    if(AGE<3000 && id<25) return;
 }
 LAST=id;
 ((void(*)(unsigned))0x9ff0440)(id);
}
__attribute__((section(".text.hit"))) void hit(void){
 unsigned c=hero();
 if(HP<=0){PLAY(25+c);return;}
 if(BUSY && LAST>=19 && LAST<25 && AGE<4900)return;
 PLAY(19+2*c+((ALT>>c)&1));
 ALT^=1u<<c;
}
__attribute__((section(".text.tick"))) void tick(unsigned dt,unsigned keys){
 ((void (*)(unsigned,unsigned))0x08023ff0)(dt,keys);
 unsigned menu=W(0x2025f70),floor=W(0x2029a98);
 unsigned k=(~H(0x4000130))&1023,pressed=k&~KEYS;
 KEYS=k;
 unsigned region=floor<16 ? 2+(floor>>2) : floor==17?3:floor==19?5:2;
 unsigned track=menu==9?0:W(0x2025fac)?1:region;
 unsigned next=BANK+track*0x36000;
 if(TRACK!=next){
  unsigned ime=H(0x4000208);
  H(0x4000208)=0;
  CALL(0x8020404)();
  TRACK=next;
  W(0x2025fc0)=0;
  CALL(0x8020768)();
  H(0x4000208)=ime;
  PENDING=0;
 }
 if(menu==9){
  SEEN=ALT=0;
  if(pressed&0xfb)PLAY((pressed&9)?18:17);
 }
 if(track>=2 && floor<16 && !(floor&3) && HP>0){
  unsigned bit=1u<<(floor>>2);
  if(!(SEEN&bit)){
   if(!PENDING){PENDING=bit;WAIT=NOW;}
   if(!menu && (unsigned short)(NOW-WAIT)>=9800 && !BUSY){
    PLAY(28+hero()*4+(floor>>2));
    SEEN|=bit;
    PENDING=0;
   }
  }
 }else PENDING=0;
}
