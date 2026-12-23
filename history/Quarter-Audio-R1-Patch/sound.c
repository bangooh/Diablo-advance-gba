#define H(a) (*(volatile unsigned short*)(a))
#define W(a) (*(volatile unsigned*)(a))
#define TRACK W(0x203fe80)
#define KEYS W(0x203fe84)
#define BANK 0x098ebf98u
#define CALL(a) ((void(*)(void))(a))
__attribute__((section(".text"))) void tick(unsigned dt,unsigned keys){
 ((void (*)(unsigned,unsigned))0x08023ff0)(dt,keys);
 unsigned menu=W(0x2025f70),floor=W(0x2029a98);
 unsigned k=(~H(0x4000130))&1023,pressed=k&~KEYS;
 KEYS=k;
 unsigned region= floor<16 ? 2+(floor>>2) : floor==17?3:floor==19?5:2;
 unsigned next=BANK+((menu==9?0:W(0x2025fac)?1:region)<<18);
 if(TRACK!=next){
  unsigned ime=H(0x4000208);
  H(0x4000208)=0;
  CALL(0x8020404)();
  TRACK=next;
  W(0x2025fc0)=0;
  CALL(0x8020768)();
  H(0x4000208)=ime;
 }
 if(menu==9 && (pressed&0xfb))
   ((void(*)(unsigned))0x802a038)((pressed&9)?18:17);
}
