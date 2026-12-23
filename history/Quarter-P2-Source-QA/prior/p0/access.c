#define W(addr) (*(volatile unsigned*)(addr))
#define U(addr) (*(volatile unsigned char*)(addr))
#define menu W(0x2025f70)
#define town W(0x2025fac)
#define choice W(0x203ff20)
#define previous W(0x203ff24)
#define travel ((unsigned(*)(void))0x8028e70)
#define cue ((void(*)(unsigned))0x802a038)
static unsigned visited(void){return (U(0x2026624)|(U(0x2026625)<<8))&0x1110;}
static void redraw(void){U(0x203ac6c)=U(0x203ac6d)=0;}
unsigned entrance(void){
 if(town && !menu && visited() && !U(0x203ab14)){
  int dx=W(0x2025f98)-0x1180,dy=W(0x2025f94)-0x3a80;
  if(dx*dx+dy*dy<=34224){
   previous=1023;choice=1;menu=1;redraw();return 1;
  }
 }
 return travel();
}
void panel(void){
 if(!choice){((void(*)(void))0x8064714)();return;}
 static const char*const rows[]={"Cathedral 1","Catacombs 5","Caves 9","Hell 13"};
 #define line ((void(*)(int,const char*,int))0x80267d4)
 #define box ((void(*)(int,int,int,int,int))0x8067df4)
 box(8,8,224,144,34);box(9,9,222,142,37);
 line(19,"Dungeon entrance",34);
 for(unsigned i=0;i<4;i++){
  unsigned y=44+19*i;
  if(!i || (visited()&(1u<<(i*4)))){
   if(choice==i+1){line(y,"<                               >",34);}
   line(y,rows[i],choice==i+1?34:33);
  }else line(y,"Locked",33);
 }
 line(132,"A: Enter    B: Back",34);
}
void input(unsigned dt,unsigned keys){
 if(choice && menu==1 && town){
  unsigned tap=keys&~previous;previous=keys;
  if(tap&3){
   unsigned i=choice-1;
   choice=menu=0;redraw();
   if(!(tap&2) && (!i || (visited()&(1u<<(i*4))))){
    U(0x203ab14)=1+4*i;
    travel();
    U(0x203ab14)=0;
   }
  }else if(tap&192){
   unsigned i=choice-1;
   do{i=(i+((tap&64)?3:1))&3;}while(i && !(visited()&(1u<<(i*4))));
   choice=i+1;redraw();cue(17);
  }
  keys=0;
 }else choice=0;
 ((void(*)(unsigned,unsigned))0x9ff0500)(dt,keys);
}
