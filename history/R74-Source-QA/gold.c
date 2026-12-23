typedef unsigned U;
typedef struct {unsigned short x,z,value;unsigned char kind,frame;} Drop;
#define W(a) (*(volatile U*)(a))
extern void collect(volatile Drop*);
static int openCell(int x,int z){
 return ((int(*)(int,int,int))0x8035ac4)(x*256+128,z*256+128,1);
}
void gold(void){
 if(!W(0x203a0c0)||!W(0x2028a48)||W(0x2025f70))return;
 int x=W(0x2025f98)>>8,z=W(0x2025f94)>>8;
 for(volatile Drop*d=(volatile Drop*)0x2039fb0;d<(volatile Drop*)0x203a030;d++){
  if(d->kind!=1||!d->value||W(0x2029720)>=2000000000u)continue;
  int u=d->x>>8,v=d->z>>8;
  if((U)(u-x+1)>2||(U)(v-z+1)>2||u>=80||v>=80)continue;
  if((x!=u||z!=v)&&!W(0x2028a10))continue;
  if(!openCell(u,v))continue;
  if(u!=x&&v!=z&&(!openCell(u,z)||!openCell(x,v)))continue;
  collect(d);
 }
}
