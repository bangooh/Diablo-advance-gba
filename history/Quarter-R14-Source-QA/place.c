static int openPath(int,int,int,int);
typedef struct{short x,z;unsigned char kind,variant;unsigned short age;} Prop;
extern void box(Prop*,int,int,int);
static void shrine(Prop*,int,int,int);
#define I(a) (*(int*)(a))
void __attribute__((section(".place"))) place(void){
 int level=I(0x2029a98);
 if((unsigned)level>=16)return;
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
  p.x=x*256+(swap?220:128);p.z=z*256+(swap?128:220);
  int dx=px-p.x,dz=pz-p.z;
  if((swap?dx:dz)<0&&dx*dx+dz*dz<1280*1280&&openPath(p.x,p.z,dx,dz))shrine(&p,swap,0,1+swap);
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
typedef unsigned char U;
typedef struct{U *image;short width,height,cx,cy;} Frame;
static void __attribute__((noinline,section(".round"))) roundProp(Prop*p,int pot){
 U pixels[1452];
 const U *src=(U*)(pot?0x8203ea9:0x81f7648);
 int width=pot?38:44,height=pot?29:33;
 Frame f={pixels,width,height,width/2,height-5};
 for(int i=0;i<width*height;i+=2){
   int v=src[16+i/2];
   pixels[i]=src[v&15];pixels[i+1]=src[v>>4];
 }
 ((void(*)(Prop*,Frame*,U*,int))0x805fa24)(p,&f,pixels,0);
}
static void __attribute__((noinline,section(".choose"))) shrine(Prop*p,int swap,int shade,int type){
 int level=I(0x2029a98);
 if(level<8){box(p,swap,0,type);return;}
 if(swap)p->x-=92;else p->z-=92;
 p->kind=27;p->variant=0;p->age=0;
 roundProp(p,level>=12);
}
