typedef unsigned char B;
typedef unsigned short H;
typedef unsigned U;
typedef struct{short x,z;B k,v;H age;} Prop;
#define W(a) (*(volatile U*)(a))
#define V(a) (*(volatile B*)(a))
#define level W(0x2029a98)
#define n W(0x20375c0)
#define P ((Prop*)0x20375ca)
#define M ((B*)0x2020455)
#define seed W(0x2029aa0)
#define GX (W(0x3007124)>>8)
#define GZ (W(0x3007128)>>8)
#define DX W(0x3007134)
#define DZ W(0x3007138)
#define seen ((B*)0x2000810)
#define queue ((H*)0x2002210)
#define room ((B*)0x2000010)
#define H16(a) (*(volatile H*)(a))
#define SEC(x) __attribute__((noinline,section(x)))
static int near(int x,int z,int a,int b,int r){return (U)(x-a+r)<=2u*r&&(U)(z-b+r)<=2u*r;}
// Use the deterministic roster, before enemy slots are initialized.
static int goat(void){
 B ids[6];int count=((int(*)(B*))0x8038148)(ids);
 for(int i=0;i<count;i++)if((U)(ids[i]-38)<4||(U)(ids[i]-46)<4)return 1;
 return 0;
}
static SEC(".extras") int protected(int x,int z){
 int l=level,c=H16(l==1?0x2032696:l==2?0x2032694:l==5?0x202663e:0x2026640);
 if(!c)return 0;
 int b=(c*6554u)>>19,a=c-b*80;
 if(l==1)return near(x,z,a,b,4);
 if(l==2)return near(x,z,a+12,b+7,5);
 if(l==5)return (U)(x-a+3)<24&&(U)(z-b+3)<22;
 return l==9&&near(x,z,a,b,3);
}
static int clear(int x,int z,int r){
 int a=z*80+x;
 if(!(V(0x203409e +(a>>3))&(1<<(a&7))))return 0;
 if(near(x,z,GX,GZ,5)||near(x,z,DX,DZ,5))return 0;
 for(int j=0;j<n;j++)if(near(x,z,P[j].x>>8,P[j].z>>8,r))return 0;
 if(protected(x,z))return 0;
 for(int j=-r;j<=r;j++)for(int i=-r;i<=r;i++)
  if(((int(*)(int,int))0x80352f0)(x+i,z+j))return 0;
 return 1;
}
static int square(int a,int r){
 for(int j=-r;j<=r;j++)for(int i=-r;i<=r;i++)if(M[a+j*80+i]!=1)return 0;
 return 1;
}
static void put(int x,int z,int k){
 if(n>=32)return;
 P[n]=(Prop){x*256+(k==36?34:128),z*256+(k==35?34:128),k,0,0};n++;
 int c=V(0x20375c8);
 if(c<16){H16(0x20376cc+2*c)=z*80+x;V(0x20375c8)=c+1;}
}
static SEC(".extras") int wall(int a,int d){
 int w=81-d;
 for(int j=-1;j<=1;j++){
  int p=a+j*w;
  if(M[p]!=1||M[p-d]!=0||M[p+d]!=1)return 0;
 }
 return 1;
}
static int blocked(int x,int z){
 if(near(x,z,GX,GZ,1)||near(x,z,DX,DZ,1))return 1;
 for(int j=0;j<n;j++)if(P[j].k>=5&&P[j].k<28&&P[j].k!=6&&near(x,z,P[j].x>>8,P[j].z>>8,1))return 1;
 return 0;
}
// At most one theme per room, never move quest objects.
static SEC(".choose") int choose(int count,U mask,int goats,U salt){
 int wide=-1,side=-1,small=-1,kind=0;
 for(int i=0;i<count;i++){
  int j=i+(salt%count);if(j>=count)j-=count;
  int a=queue[j],z=(a*6554u)>>19,x=a-z*80;
  if(x<3||z<3||x>76||z>76||blocked(x,z))return 0;
  if(level<8&&side<0&&!(mask&1)){
   int k=0;
   if((level<4||(x>queue[0]%80&&x<queue[count-1]%80))&&wall(a,80))k=35;
   else if((level<4||(a>=queue[0]+80&&a<=queue[count-1]-80))&&wall(a,1))k=36;
   if(k&&clear(x,z,1)){side=a;kind=k;}
  }
  int inside=level<4||(a>=queue[0]+162&&a<=queue[count-1]-162&&
     x>=2+queue[0]%80&&x+2<=queue[count-1]%80);
  if(inside&&wide<0&&square(a,2)&&clear(x,z,2))wide=a;
  if((level<4||(a>=queue[0]+81&&a<=queue[count-1]-81&&x>queue[0]%80&&x<queue[count-1]%80))&&small<0&&square(a,1)&&clear(x,z,1))small=a;
 }
 int a=side,k=kind;
 if(wide>=0&&goats&&!(mask&2)&&(level>=8||salt%4==0)){k=37;a=wide;}
 else if(wide>=0&&level>=12&&!(mask&4)){k=38;a=wide;}
 else if(side<0||(wide>=0&&(salt&3)==1)){
  if(wide>=0&&!(mask&8)){k=28+((salt>>4)&3);a=wide;}
  else if(small>=0&&!(mask&16)){k=level<4?32:level>=8?33+((salt>>6)&1):32+(((salt>>6)&3)*3/4);a=small;}
 }
 if(a<0||!k)return 0;
 int z=(a*6554u)>>19;put(a-z*80,z,k);
 return k>=35?1<<(k-35-(k>35)):k<32?8:16;
}
static SEC(".choose") int flood(int c){
 int len=1,door=0;
 queue[0]=c;seen[c]=1;
 for(int h=0;h<len;h++){
  int a=queue[h];
  for(int j=0;j<4;j++){
   int t=a+(j==0?1:j==1?-1:j==2?80:-80);
   if((U)t>=6400)continue;
   if(M[t]==2)door=1;
   if(M[t]==1&&!seen[t]){seen[t]=1;queue[len++]=t;}
  }
 }
 return door&&len>=9&&len<=100?len:0;
}
void generate(void){
 if(level>=15||W(0x2025fac)||n>32||!(V(0x202664a)&2))return;
 U mask=0,s=seed^(level*0x9e3779b9u);
 int goats=goat();
 if(level<4){
  for(int i=0;i<6400;i++)seen[i]=0;
  for(int i=81;i<6319&&n<32;i++)if(M[i]==1&&!seen[i]){
   int count=flood(i);
   if(count)mask|=choose(count,mask,goats,s^i);
  }
 }else if(room[0]<=50&&room[4]==2+((level-4)>>2)){
  for(int i=0;i<room[0]&&n<32;i++){
   B*t=room+36+5*i;
   int x=t[0]*2+1,z=t[1]*2+1,w=t[2]*2-3,h=t[3]*2-3,len=0;
   if(w<3||h<3||x+w>79||z+h>79||!t[4])continue;
   for(int j=0;j<h;j++)for(int l=0;l<w;l++){
    int a=(z+j)*80+x+l;if(M[a]==1)queue[len++]=a;
   }
   if(len==w*h)mask|=choose(len,mask,goats,s^t[4]);
  }
 }
 // Hell also contains free-standing cauldrons outside the theme pass.
 if(level>=12&&!(mask&4)){
  int a=s%6400;
  for(int t=0;t<6400;t++){
   a+=101;if(a>=6400)a-=6400;
   int z=(a*6554u)>>19,x=a-z*80;
   if(x>=3&&z>=3&&x<77&&z<77&&M[a]==1&&square(a,2)&&clear(x,z,2)){put(x,z,38);break;}
  }
 }
 for(int i=0;i<(level<4?0x5410:288);i+=4)W(0x2000010+i)=0;
}
typedef struct{int x,y,z,u,v;} Vertex;
typedef struct{B *image;short width,height,cx,cy;} Frame;
SEC(".extras") void paint(Prop*p,int idx){
 int dx=W(0x2025f98)-p->x,dz=W(0x2025f94)-p->z;
 if(dx*dx+dz*dz>=1280*1280)return;
 if(!((int(*)(int,int,int,int))0x806eec4)(W(0x2025f98),W(0x2025f94),p->x,p->z))return;
 Prop tmp={p->x,p->z,27,0,0};
 if(p->k>=37){((void(*)(Prop*,int))0x9ff0f61)(&tmp,p->k==38);return;}
 int v=p->k==36;
 if((v?dx:dz)<=0)return;
 int x=p->x,z=p->z,a=v?0:115,b=v?115:0;
 Vertex q[4]={{x+a,0,z+b,0,41},{x-a,0,z-b,24,41},{x-a,437,z-b,24,0},{x+a,437,z+b,0,0}};
 ((void(*)(Vertex*,int,int))0x805ec71)(q,0,22+v);
 B pix[7*18];Frame f={pix,7,18,3,17};
 for(int i=0;i<126;i++)pix[i]=255;
 for(int i=5;i<18;i++){
  int w=i==17?3:i==15?2:1;
  for(int j=-w;j<=w;j++)pix[i*7+3+j]=i>=12?100:j==1?13:9;
 }
 if(!(W(0x20375c4)&(1u<<idx))){
  pix[3]=pix[10]=pix[17]=pix[24]=pix[31]=13;
  pix[16]=pix[18]=pix[23]=pix[25]=86;
 }
 for(int j=-256;j<=256;j+=512){
  tmp.x=x+(v?50:j);tmp.z=z+(v?j:50);
  ((void(*)(Prop*,Frame*,B*,int))0x805fa24)(&tmp,&f,pix,0);
 }
}
SEC(".extras") const char*bless(U h){
 static const char*const msg[]={"CREEPY SHRINE","EERIE SHRINE","ABANDONED SHRINE","QUIET SHRINE"};
 int i=(h>>8)&3;
 ((void(*)(int,int))0x804a7b8)(i,2);
 return msg[i];
}
