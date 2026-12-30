typedef unsigned U;
typedef unsigned char B;
typedef unsigned short H;
#define W(a) (*(volatile U*)(a))
#define BYTE(a) (*(volatile B*)(a))
#define T 0x203ffe0
#define ROLE BYTE(T+12)
#define STAGE BYTE(T+22)
#define PX (*(volatile H*)(T+4))
#define PZ (*(volatile H*)(T+6))
#define X W(0x2025f98)
#define Z W(0x2025f94)
#define LIVE (W(T)==0x66334d50 && !W(0x2025fac) && !STAGE)
typedef struct {int x,z,fromX,fromZ,toX,toZ;short hp,max;B type,state,frame,tick,dir,wait,b34,b35,b36,b37,b38,flash;} Mob;
_Static_assert(sizeof(Mob)==40,"stride");
#define mobs ((volatile Mob*)0x2028a54)
// Same scratch as map handoff. Reset on release of the map barrier.
typedef struct {H a[10];B phase,slow,fast,urgent,seq,mask;H dmg;} Stream;
_Static_assert(sizeof(Stream)==28,"overlay");
#define s (*(volatile Stream*)0x203ffc4)
#define pace BYTE(T+29)
#define counter BYTE(T+30)
#define part BYTE(T+31)
// Lobby-only fields are available once the host has loaded the world.
#define corpse BYTE(T+25)
#define remaining BYTE(T+14)
#define backlog BYTE(T+19)
// Persistent bitmap shared by host HP snapshots and guest damage requests.
// Host owns AI. Guest does not step its interpolation origins.
#define dirty ((volatile U*)0x203fc1c)
#define cursor BYTE(0x203fc28)
#define has(i) (dirty[(i)>>5]&(1u<<((i)&31)))
#define mark(i) (dirty[(i)>>5]|=1u<<((i)&31))
#define clear(i) (dirty[(i)>>5]&=~(1u<<((i)&31)))
#define pending(i) (*(volatile H*)(0x2028a5e +40*(i)))
static int closeTo(int x,int z,int a,int b){
 return (unsigned)(x-a+2048)<4096&&(unsigned)(z-b+2048)<4096;
}
