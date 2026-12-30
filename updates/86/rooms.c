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
#define SEC(x) __attribute__((noinline,section(x)))
#define clear ((int(*)(int,int,int))0x9a2aad1)
#define square ((int(*)(int,int))0x9a2aa11)
#define wall ((int(*)(int,int))0x9a2d949)
#define put ((void(*)(int,int,int))0x9a2aa49)
#define old ((int(*)(int,U,int,U))0x9a2a6b1)
#define version V(0x202664a)
#define enemy(i) (0x2028a54+40*(i))
enum { BARREL,SHRINE,PIT,SKEL,TREASURE,LIBRARY,TORTURE,BLOOD,DECAP,PURE,ARMOR,GOAT,CAULDRON,MURKY,TEARS,CROSS,RACK };
static int skeleton(int k){return (U)(k-14)<4||(U)(k-26)<8;}
static int isGoat(int k){return (U)(k-38)<4||(U)(k-46)<4;}
static int zOf(int a){return (a*6554u)>>19;}
static void add(int a,int k,int tag){
 if(n>=32)return;
 int z=zOf(a); put(a-z*80,z,k);
 if(tag>=0)P[n-1].age=0xfe00+tag;
}
static const B kinds[]={3,35,1,39,1,32,40,28,41,29,33,37,38,30,31,42,34};
static const B sizes[]={1,0,1,2,1,0,1,2,1,2,1,2,2,2,2,1,1};
static SEC(".more") int haveSkel(void){
 B list[6];int count=((int(*)(B*))0x8038148)(list);
 for(int i=0;i<count;i++)if(skeleton(list[i]))return 1;
 return 0;
}
SEC(".rooms") int selectRoom(int len,U mask,int goats,U salt){
 if(!(version&8))return old(len,mask,goats,salt);
 int l=level;
 int spots[3]={0,0,0},dir=0;
 U h=((U(*)(U))0x801b840)(salt);
 int start=h%len;
 for(int i=0;i<len;i++){
  int j=i+start;if(j>=len)j-=len;
  int a=queue[j],z=zOf(a),x=a-80*z;
  if(x<3||z<3||x>76||z>76)return 0;
  if(((int(*)(int,int))0x80352f0)(x,z))return 0;
  if((U)(x-GX+1)<3&&(U)(z-GZ+1)<3)return 0;
  if((U)(x-DX+1)<3&&(U)(z-DZ+1)<3)return 0;
  int left=queue[0],right=queue[len-1];
  int u=l<4?3:x-(left-zOf(left)*80),v=l<4?3:(right-zOf(right)*80)-x;
  int t=l<4?3:z-zOf(left),b=l<4?3:zOf(right)-z;
  if(l<8&&!spots[0]){
   int d=u&&v&&wall(a,80)?1:t&&b&&wall(a,1)?80:0;
   if(d&&clear(x,z,1)){spots[0]=a;dir=d;}
  }
  for(int r=1;r<=2;r++)if(!spots[r]&&u>=r&&v>=r&&t>=r&&b>=r&&square(a,r)&&clear(x,z,r))spots[r]=a;
 }
 // Interleave special rooms with general themes to retain variety on sparse GBA maps.
 static const B preferred[]={GOAT,SHRINE,SKEL,LIBRARY};
 for(int j=0;j<18;j++){
  int id=j==0?preferred[h&3]:((h>>8)+j)%17;
  if(!j&&l>=12&&spots[2])id=CAULDRON;
  U bit=1u<<(id+3);
  int a=spots[sizes[id]];
  if(!a||(mask&bit))continue;
  if((id==ARMOR||id==RACK)&&l<4)continue;
  if(id==SKEL&&(l>=8||!haveSkel()))continue;
  if(id==GOAT&&!goats)continue;
  if(id==CAULDRON&&l<12)continue;
  int need=id==SKEL?5:id==BARREL||id==TREASURE||id==LIBRARY||id==TORTURE||id==DECAP||id==CROSS?3:1;
  if(n+need>32)continue;
  int k=kinds[id]+(id==SHRINE&&dir==80);
  add(a,k,id);
  int d=(h&128)?1:80;
  if(id==SKEL){
   add(a-160,32,-1);add(a+160,32,-1);
   add(a-81,43,-1);add(a-79,43,-1);
  }else if(id==LIBRARY){
   add(a-dir,44,-1);add(a+dir,44,-1);
  }else if(id==BARREL||id==TREASURE||id==TORTURE||id==DECAP||id==CROSS){
   add(a-d,k,-1);add(a+d,k,-1);
  }
  return bit|(id==CAULDRON?4:0);
 }
 return 0;
}
// Place already initialized regular actors before quest actors and unique packs.
SEC(".actors") void guards(void){
 if(!(version&8)||level>=15)return;
 B taken[78]; for(int i=0;i<78;i++)taken[i]=0;
 for(int p=0;p<n;p++){
  int id=P[p].age-0xfe00;
  if((U)id>16)continue;
  P[p].age=0;
  if(id==CAULDRON)P[p].v=1;
  if(id==TREASURE||id==PIT)P[p].v=id==PIT?2:1;
  int x=(P[p].x&~255)+128,z=(P[p].z&~255)+128;
  int left=id==GOAT?8:id==SKEL||id==PIT?5:2;
  for(U q=0;q<9&&left;q++){
   int xx=x+((q%3)-1)*256,zz=z+((q/3)-1)*256;
   if(q==4||M[(zz>>8)*80+(xx>>8)]!=1)continue;
   int busy=0;
   for(int i=0;i<n;i++)if((P[i].x>>8)==xx>>8&&(P[i].z>>8)==zz>>8)busy=1;
   for(int i=0;i<80;i++)if((int)W(enemy(i))==xx&&(int)W(enemy(i)+4)==zz)busy=1;
   if(busy)continue;
   for(int i=18;i<78;i++){ if((i>=60&&i<72)||taken[i])continue;
    int k=V(enemy(i)+28);
    if((id==GOAT&&!isGoat(k))||(id==SKEL&&!skeleton(k))||!(*(volatile H*)(enemy(i)+24)))continue;
    W(enemy(i))=xx;W(enemy(i)+4)=zz;
    taken[i]=1;left--;break;
   }
  }
 }
}
