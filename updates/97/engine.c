typedef unsigned char B;
typedef unsigned short H;
typedef unsigned U;
typedef struct{short x,z;B k,v;H age;} Prop;
#define W(a) (*(volatile U*)(a))
#define V(a) (*(volatile B*)(a))
#define level W(0x2029a98)
#define n W(0x20375c0)
#define P ((Prop*)0x20375ca)
#define SEC(s) __attribute__((section(s),noinline))
#define HP W(0x2028a48)
#define MP W(0x2039f80)
#define online (W(0x203ffe0)==0x66334d50)
#define spent W(0x20375c4)
#define seed W(0x2029aa0)
#define hero W(0x2028a2c)
#define mix ((U(*)(U))0x801b840)
#define hurt() ((void(*)(int))0x9ff0750)(hero==1?15:hero==2?16:7)
static int reward(Prop*);
#define OUT V(0x2037712)
#define IN V(0x2037713)
#define apply() ((void(*)(void))0x8027880)()
#define stat(i,d) ((void(*)(int,int))0x804a7b8)(i,d)
#define maxMana() ((int(*)(void))0x80398e0)()
#define maxLife() ((int(*)(void))0x803763c)()
#define cast(s) ((int(*)(int,int))0x804e6cc)(s,2+2*(level>>2))
typedef struct{U itemseed;B k,d,pos,f,c,m;H e,w,r;} Item;
#define bag ((Item*)0x2029790)
#define get(addr,i) ((int(*)(Item*))(addr))(i)
static U roll(U*h,U m){*h=*h*1664525+1013904223;return (*h>>16)*m>>16;}
static void restore(void){HP=maxLife(); MP=maxMana();}
static void alter(int a,int plus){for(int i=0;i<4;i++)stat(i,i==a?plus:-1);}
SEC(".more") U choose(U h,U k){
 for(;;){
 U i=roll(&h,26);
 if(i==7&&level>=8)continue;
 if(i==8&&k>=37)continue;
 if(online?(i==2||i==3||i==8):(i==18||i==25))continue;
 return i;
 }}
SEC(".cross") void tick(void){
 if(!online){
 if(OUT||IN||V(0x2037727)||V(0x2037739)){
 OUT=IN=V(0x2037727)=V(0x2037739)=V(0x2037725)=0;
 }}
 if(!HP||W(0x2025fac))return;
 U t=IN;
 if(t){IN=0;if(online){if(t==1)restore();else alter(t-2,1);}}
 
 for(U j=0;j<n&&j<32;j++){
 Prop*p=P+j;
 if(p->k==45&&!(spent&(1u<<j))&&!p->age){
 if(reward(p))spent|=1u<<j;
 else p->age=1;
 }
 if(p->k!=42||p->x>>8!=W(0x2025f98)>>8||(p->z>>8)-1!=W(0x2025f94)>>8)continue;
 int resist=*(short*)0x2037764;
 U d=6+2*(level>>2);
 if(resist>0)d-=d*(resist>100?100:resist)/100;
 d+=p->v&63;p->v=d&63;
 if(d>=64){HP--;hurt();}break;
 }}
static B potion(B k){return k==1||k==2?3:k==78||k==79?80:k;}
static int higher(int a,int b){return a>b?a:b;}
static void gear(U id,U h){
 int chosen=-1,count=0;
 for(int j=0;j<47+(chosen>=0);j++){
 Item*i=bag+(j==47?chosen:j);
 if(i->k==255)continue;
 if(id==12){i->k=potion(i->k);continue;}
 if(id==24){if(i->e)i->e|=32768;continue;}
 int t=V(0x807b01c+36*V(0x807c60c+i->k)+21);
 if(t<1||t>10)continue;
 int staff=t==10,weapon=t<=4||staff;
 if(id==5){if(staff)i->c=i->m;continue;}
 if(id==1&&i->pos<40)continue;
 if(id==3&&!weapon)continue;
 Item old=*i;
 int max=get(0x801b374,i),cur=get(0x801b664,i);
 int damage=get(0x801b434,i),ac=get(0x819d970,i);
 if(id==6||id==1){
 if(!max||max>=65535||(staff&&max>=255))continue;
 if(id==6){i->d=max;if(!staff)i->m=max>>8;continue;}
 if(j<47&&roll(&h,++count)==0)chosen=j;
 int step=j==47?-20:10; // final pass over one uniformly chosen item
 max=higher(1,max+step);cur=higher(1,cur+step);
 if(staff&&max>254)max=254;
 if(cur>max)cur=max;
 i->d=cur;if(!staff)i->m=cur>>8;
 }else if(weapon)damage=higher(get(0x801b49c,i),damage+(id==3?1:-1));
 else ac+=2;
 i->f|=64;
 if(staff)i->w=(max&255)|(damage<<8);
 else{
 i->w=max;
 if(weapon)i->c=damage;
 else{i->f=(i->f&127)|(ac<0?128:0);i->c=ac<0?-ac:ac;}
 }
 if(!get(0x801ae88,i))*i=old;
 }
 apply();
}
SEC(".gold") void gold(U h){
 int cells=40;
 for(Item*i=bag;i<bag+47;i++)if(i->k!=255&&i->pos<40){
 B*p=(B*)(0x807c678+20*i->k);cells-=p[5]*p[6];
 }
 U a=W(0x2029720),v=5*(1+(level>>2));
 while(cells-->0)a+=v+roll(&h,2*v);
 W(0x2029720)=a>2000000000?2000000000:a;
}
static const char names[][22]={"MYSTERIOUS SHRINE","HIDDEN SHRINE","GLOOMY SHRINE","WEIRD SHRINE","MAGICAL SHRINE","STONE SHRINE","RELIGIOUS SHRINE","ENCHANTED SHRINE","THAUMATURGIC SHRINE","FASCINATING SHRINE","CRYPTIC SHRINE","MAGICAL SHRINE","ELDRITCH SHRINE","EERIE SHRINE","DIVINE SHRINE","HOLY SHRINE","SACRED SHRINE","SPIRITUAL SHRINE","SPOOKY SHRINE","ABANDONED SHRINE","CREEPY SHRINE","QUIET SHRINE","SECLUDED SHRINE","ORNATE SHRINE","GLIMMERING SHRINE","TAINTED SHRINE"};
const char*effect(U h,Prop*p){
 U id=choose(h,p->k);
 B*book=(B*)0x203a0d0;
 h=((U(*)(U))0x801b840)(h^0x73859b21);
 U a=roll(&h,4);
 switch(id){
 case 0:alter(a,5);break;
 case 12:for(B*b=(B*)0x203a0b3;b<(B*)0x203a0bd;b++)*b=potion(*b);
 case 1:case 2:case 3:case 5:case 6:case 24:gear(id,h);break;
 case 4:case 11:cast(11);break;
 case 7:{
 if(W(0x2028a2c)==2&&book[1]<2)book[1]=2;
 U count=0,k=0;
 for(int j=1;j<=36;j++)if(book[j]&&roll(&h,++count)==0)k=j;
 if(count>=2){
 for(int j=1;j<=36;j++)if(book[j]&&book[j]<15)book[j]++;
 book[k]-=2;
 }break;}
 case 8:for(U j=0;j<n&&j<32;j++)if(P[j].k==1&&(spent&(1u<<j))){spent&=~(1u<<j);P[j].age=0;}break;
 case 9:case 16:case 23:{
 B*b=book+(id==9?1:id==16?30:31);
 if(id==9&&W(0x2028a2c)==2&&*b<2)*b=2;
 *b=*b>=13?15:*b+2;
 H*m=(H*)(0x2037706+20*W(0x2028a2c));
 U loss=*m/10;
 *m-=loss; MP=MP>loss?MP-loss:0;apply();break;}
 case 10:cast(18);MP=maxMana();break;
 case 13:case 19:case 20:case 21:stat(id==13?1:id==19?2:id==20?0:3,2);break;
 case 14:restore();for(int j=0;j<2;j++){
 Item i;((void(*)(Item*,int,U))0x801bc04)(&i,level<3?78+j:80,h+j);
 ((int(*)(Item*,int,int))0x804935c)(&i,p->x,p->z);}break;
 case 15:{
 // Try the entire dungeon with the native walkability/occupancy test.
 for(int j=0;j<256;j++){
 U x=384+256*roll(&h,78),z=384+256*roll(&h,78);
 if((x!=W(0x2025f98)||z!=W(0x2025f94))&&((int(*)(U,U))0x804e300)(x,z)){
 W(0x2025f98)=x;W(0x2025f94)=z;W(0x2032340)=x<<8;W(0x2032344)=z<<8;
 V(0x2024f58)=0;break;}
 if(j==255)cast(10);
 }break;}
 case 17:gold(h);break;
 case 18:case 25:OUT=id==18?1:2+a;break;
 case 22:for(U j=0;j<800;j++)V(0x203a688+j)=255;break;
 }
 static const char *const msg[]={
"STATS REDISTRIBUTED","DURABILITY SHIFTED","ARMOR UP DAMAGE DOWN","WEAPON DAMAGE UP","MANA SHIELD","STAVES RECHARGED","EQUIPMENT REPAIRED","SPELL LEVELS SHIFTED","CHESTS RESTORED","FIREBOLT UP MANA DOWN","NOVA AND FULL MANA","MANA SHIELD","POTIONS TRANSMUTED","MAGIC +2","LIFE AND MANA FULL","TELEPORTED","CHARGED BOLT UP","GOLD GRANTED","ALLIES RESTORED","DEXTERITY +2","STRENGTH +2","VITALITY +2","MAP REVEALED","HOLY BOLT UP","ITEMS IDENTIFIED","ALLIES TAINTED"};
 return msg[id];
}
void *memcpy(void*d,const void*s,U l){for(U j=0;j<l;j++)((B*)d)[j]=((B*)s)[j];return d;}
const char*label(U j){
 Prop*p=P+j;
 if(p->k==35||p->k==36){
 U l=((U(*)(void))0x8041f68)();
 U a=(p->x>>8)+80*(p->z>>8);
 return names[choose(mix(seed^(l*0x9e3779b9u)^(a*0x45d9f3bu)^0x5348524e)|1,p->k)];
 }
 if(p->k==3&&p->v==0x40)return "EXPLOSIVE BARREL";
 return ((const char**)0x9a2d89c)[p->k];
}
#include "world.inc"
#include "art.inc"
void*memset(void*d,int v,U len){for(U i=0;i<len;i++)((B*)d)[i]=v;return d;}
