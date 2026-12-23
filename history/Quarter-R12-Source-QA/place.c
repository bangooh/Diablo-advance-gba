static int openPath(int,int,int,int);
typedef struct{short x,z;unsigned char kind,variant;unsigned short age;} Prop;
extern void box(Prop*,int,int,int);
#define I(a) (*(int*)(a))
void __attribute__((section(".place"))) place(void){
 int level=I(0x2029a98);
 if((unsigned)level>=8)return;
 int cx=I(0x3007124)>>8,cz=I(0x3007128)>>8;
 int px=I(0x2025f98),pz=I(0x2025f94);
 if((unsigned)((px>>8)-cx+19)>38||(unsigned)((pz>>8)-cz+19)>38)return;
 for(int r=3;r<=13;r++)for(int i=-r;i<r;i++)for(int j=0;j<4;j++){
  int x=cx+(j&1?i:j&2?-r:r),z=cz+(j&1?j&2?-r:r:i);
  if((unsigned)(x-2)>75||(unsigned)(z-2)>75)continue;
  unsigned char *a=(unsigned char*)0x2020455+z*80+x;
  if(*a!=1)continue;
  int swap=a[80]!=0,d=swap?1:80,w=81-d;
  if(a[d]||a[d+w]||a[d-w]||a[w]!=1||a[-w]!=1||a[-d]!=1||a[-d+w]!=1||a[-d-w]!=1)continue;
  if((unsigned)(x-I(0x3007134)+3)<=6&&(unsigned)(z-I(0x3007138)+3)<=6)continue;
  Prop *b=(Prop*)0x20375ca;
  int n=I(0x20375c0);
  while(n>0){
    if((unsigned)((b->x>>8)-x+1)<=2&&(unsigned)((b->z>>8)-z+1)<=2)break;
    n--;b++;
  }
  if(n)continue;
  Prop p;
  p.x=x*256+(swap?193:128);p.z=z*256+(swap?128:193);
  int dx=px-p.x,dz=pz-p.z;
  if((swap?dx:dz)<0&&dx*dx+dz*dz<1280*1280&&openPath(p.x,p.z,dx,dz))box(&p,swap,0,1+swap);
  return;
 }
}
static int __attribute__((noinline,section(".sight"))) openPath(int x,int z,int dx,int dz){
 for(int i=1;i<8;i++){
  int u=(x*8+i*dx)>>11,v=(z*8+i*dz)>>11;
  if(((unsigned char*)0x2020455)[v*80+u]!=1)return 0;
 }
 return 1;
}
