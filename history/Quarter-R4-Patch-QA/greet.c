typedef void (*Action)(unsigned);
void greet(unsigned npc){
 unsigned last=*(volatile unsigned*)0x203fe94;
 if(last>=40 && last<48 && *(volatile unsigned short*)0x2025f68){
  *(volatile unsigned*)0x40000d0=0;
  *(volatile unsigned short*)0x2025f68=0;
  *(volatile unsigned short*)0x4000082|=0x8000;
 }
 ((Action)0x80495fc)(npc);
 if(npc<9 && npc!=2 && *(volatile unsigned*)0x2025fac &&
     *(volatile unsigned*)0x2025f70==10 && *(volatile unsigned*)0x2029700==npc){
  ((Action)0x802a038)(40+npc-(npc>2));
 }
}
// Keep the original effect timeout active even when a shop frame stalls.
void service(void){
 ((void(*)(void))0x8024ba8)();
 ((void(*)(void))0x9a2a328)();
}
