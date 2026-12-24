#define LEVEL W(0x2029a98)
#define TOWN W(0x2025fac)
#define SEED W(0x2029aa0)
#define SECTOR W(0x2029a9c)
#define DIFF W(0x2029a94)
#define MAP (TOWN?31:LEVEL)
#define FLAGS ((volatile B*)0x2026604)
extern void travel(int floor);
typedef struct {U seed,sector;H x,z;B map,diff,hero,check;B flags[12];} World;
// Reuse title preview scratch while in play and invalidate on exit.
#define world (*(volatile World*)0x203ffc4)
#define data ((volatile B*)&world)
#define N 28
_Static_assert(sizeof(World)==N,"world size");
static U checksum(void){
 U v=71;
 for(U i=0;i<N;i++)if(i!=15)v=v*33+data[i];
 return v&255;
}
static void capture(void){
 world.seed=SEED;world.sector=SECTOR;world.x=X;world.z=Z;
 world.map=MAP;world.diff=DIFF;world.hero=CLS;
 for(U i=0;i<6;i++)world.flags[i]=0;
 for(U i=0;i<24;i++)world.flags[i>>2]|=(FLAGS[i]&3)<<((i&3)*2);
 for(U i=6;i<11;i++)world.flags[i]=FLAGS[i+18];
 world.flags[11]=FLAGS[70];world.check=checksum();
 t.stage=1;t.have=0;t.axis=0;t.age=0;
}
static void apply(void){
 if(world.check!=checksum()||world.hero>2||world.diff>2||(world.map>19&&world.map!=31)||world.x>=24576||world.z>=24576){t.exit=1;return;}
 SEED=world.seed;DIFF=world.diff;t.peer=world.hero;
 for(U i=0;i<24;i++)FLAGS[i]=(world.flags[i>>2]>>((i&3)*2))&3;
 for(U i=6;i<11;i++)FLAGS[i+18]=world.flags[i];
 FLAGS[70]=world.flags[11];
 if(MAP!=world.map||SECTOR!=world.sector||(!TOWN&&!t.fresh)){
  ((void(*)(void))0x802e704)();
  travel(world.map==31?-1:world.map);
 }
 FLAGS[70]=world.flags[11];
 if(MAP!=world.map||SECTOR!=world.sector){t.exit=1;return;}
 U x=world.x,z=world.z;
 if(TOWN&&x==0x4380&&z==0x1380){x+=256;z+=256;}
 else if(TOWN&&(x>>8)==17&&(z>>8)>=57&&(z>>8)<=58){x=0x1280;z=0x3880;}
 else{
  const B *cells=(const B*)W(0x300712c);
  for(int i=0;i<4;i++){
   int u=(x>>8)+(i==0)-(i==1),v=(z>>8)+(i==2)-(i==3);
   if((U)u<80&&(U)v<80&&cells[v*80+u]==1){x=u*256+128;z=v*256+128;break;}
  }
 }
 X=x;Z=z;W(0x2032340)=X<<8;W(0x2032344)=Z<<8;
 t.fresh=1;t.stage=N+1;t.age=0;t.have=0;t.axis=0;
}
