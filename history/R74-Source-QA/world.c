typedef unsigned U;
typedef unsigned char B;
#define W(a) (*(volatile U*)(a))
typedef struct {int x,z,fx,fz,tx,tz;short hp,max;B type,state,rest[10];} Mob;
_Static_assert(sizeof(Mob)==40,"size");
extern void gold(void);
#define GAP 104
static void walls(const B *map){
 for(Mob*m=(Mob*)0x2028a54;m<(Mob*)0x20296d4;m++){
  if(m->hp<=0 && m->state!=4)continue;
  int x=m->x,z=m->z;
  if((U)(x-256)>=78*256||(U)(z-256)>=78*256)continue;
  int a=x&255,b=z&255;
  int dx=a<GAP?-1:a>256-GAP, dz=b<GAP?-1:b>256-GAP;
  if(!(dx|dz))continue;
  const B*c=map+(x>>8)+(z>>8)*80;
  if(!*c)continue;
  int sx=dx&&!c[dx],sz=dz&&!c[dz*80];
  if(dx&&dz&&!sx&&!sz&&!c[dx+80*dz]){
   if((a-128)*dx<(b-128)*dz)sx=1;else sz=1;
  }
  if(sx)m->x=x-a+128+dx*(128-GAP);
  if(sz)m->z=z-b+128+dz*(128-GAP);
 }
}
void update(void){
 if(!W(0x2025fac)&&!W(0x2025f70)&&W(0x300712c))walls((const B*)W(0x300712c));
 gold();
}
// Recover the travel angle from successive world positions when available.
__attribute__((section(".aim"))) int travel(const int*p){
 const short*s=(const short*)0x80942d0;
 int x=(p[0]-p[2])>>8,z=(p[1]-p[3])>>8;
 int dir=((const B*)p)[47];
 if(!(x|z)||x>512||x< -512||z>512||z< -512)return dir;
 int best=0;
 for(int i=0;i<256;i+=16){
  int d=x*s[i]+z*s[(i+64)&255];
  if(d>best){best=d;dir=i;}
 }
 return dir;
}
