#define EN(i) (0x2028a54+40*(i))
#define map ((B*)0x2020455)
#define freeCell ((int(*)(int,int))0x804e300)
#define sound ((void(*)(int))0x802a038)
#define nearDrop ((int(*)(Item*,int,int))0x804935c)
#define drop ((int(*)(int,int,int,U,U,int))0x8041fcc)
#define gearRoll ((void(*)(Item*,int,U,int))0x801b918)
#define enchant ((void(*)(Item*,int,int))0x801cc1c)
static U absd(int a){return a<0?-a:a;}
static int near(int x,int z,int a,int b){return absd(x-a)<=320&&absd(z-b)<=320;}
static U hash(Prop*p){return mix(seed^(level+1)*0x9e3779b9^((p->x>>8)+80*(p->z>>8))*0x45d9f3bu^0x5348524e)|1;}
static int tile(int x,int z){
 if(x<2||z<2||x>=78||z>=78||map[80*z+x]!=1)return 0;
 for(U j=0;j<n;j++)if((P[j].x>>8)==x&&(P[j].z>>8)==z)return 0;
 for(U i=0;i<80;i++)if(*(short*)(EN(i)+24)>0&&(W(EN(i))>>8)==x&&(W(EN(i)+4)>>8)==z)return 0;
 return 1;
}
// Called between theme selection and the native quest pass. Retain every slot index.
static void library(B*tags){
 if(level!=7||!V(0x2026607))return;
 for(U j=0;j<n;j++)if(P[j].k==27){
 for(U i=0;i+2<n;i++)if(tags[i]==6){
 int x=P[i].x>>8,z=P[i].z>>8;
 int dx=P[i+1].x==P[i].x,dz=1-dx;
 // Preserve the quest shelf index and the native home used by dialogue.
 int spots[6][2]={{x+dx,z+dz},{x+dx+dz,z+dz+dx},{x+dx-dz,z+dz-dx},{x+2*dx,z+2*dz},{x+2*dx+dz,z+2*dz+dx},{x+2*dx-dz,z+2*dz-dx}};
 int count=0,book=0,home=0;
 for(int a=0;a<6;a++){
 int u=spots[a][0],v=spots[a][1];
 if(!tile(u,v)||((int(*)(int,int))0x80352f0)(u,v))continue;
 if(!count++)book=u+80*v;else{home=u+80*v;break;}
 }
 if(home){
 P[j].x=P[i].x;P[j].z=P[i].z;
 P[i].x=(book%80)*256+128;P[i].z=(book/80)*256+128;
 *(volatile H*)0x20376ec=home;
 }
 return;
 }
 return;
 }
}
void populate(void){
 if(!(V(0x202664a)&8)||level>=15||n>32){((void(*)(void))0x9a2cc4d)();return;}
 B tags[32]={0};
 for(U j=0;j<n;j++){
 U id=P[j].age-0xfe00;
 if(id<=16)tags[j]=id+1;
 }
 ((void(*)(void))0x9a2cc4d)();
 library(tags);
 for(U j=0;j<n;j++){
 Prop*p=P+j;U h=hash(p);
 switch(tags[j]){
 case 2:break;
 case 3:p->k=45;p->v=2;break;
 case 5:if(j+2<n)for(int q=0;q<3;q++){p[q].k=45;p[q].v=q==0?1:3;}break;
 case 1:if(j+2<n){p[0].v=p[1].v=64;if(h&4)p[2].v=64;}break;
 case 6:p->v=0;break;
 }
 if((tags[j]==5||tags[j]==7||tags[j]==9||tags[j]==16)&&j+2<n){
 // Scatter side props only on free interior tiles near the accepted theme center.
 for(int q=1;q<=2;q++)for(int r=0;r<10;r++){
 int x=(p->x>>8)+(int)roll(&h,3)-1,z=(p->z>>8)+(int)roll(&h,3)-1;
 if(!tile(x,z))continue;
 p[q].x=x*256+128;p[q].z=z*256+128;break;
 }}
 }
}
static int reward(Prop*p){
 U h=hash(p),depth=level+1;
 W(0x200000c)=depth;
 if(p->v==3)return drop(p->x,p->z,0,h,2*depth,1);
 Item item;
 for(int i=0;i<16;i++){
 U k=((U(*)(U,U))0x801b868)(h,depth*2);
 gearRoll(&item,k,h,depth*2);
 enchant(&item,depth*2,0);
 if(item.k>=4&&item.k<78&&get(0x801ae88,&item)&&(p->v!=2||item.e))return nearDrop(&item,p->x,p->z);
 h=mix(h+5);
 }
 return drop(p->x,p->z,4,h,2*depth,1);
}
static void blast(U idx){
 U queue=1u<<idx,done=0;
 while(queue){
 U i=0;while(!(queue&(1u<<i)))i++;
 U bit=1u<<i;queue^=bit;done|=bit;
 Prop*p=P+i;int x=p->x,z=p->z;
 spent|=bit;p->age=1;
 for(U j=0;j<n&&j<32;j++){
 if(((done|spent)>>j)&1)continue;
 Prop*q=P+j;
 if(q->k==3&&q->v==64&&near(x,z,q->x,q->z))queue|=1u<<j;
 }
 for(U m=0;m<80;m++){
 if(*(short*)(EN(m)+24)<=0||!near(x,z,W(EN(m)),W(EN(m)+4)))continue;
 if(((int(*)(int))0x803b994)(m))continue;
 ((void(*)(int,int))0x8040e10)(m,64*(1+((hash(p)^m)&3)));
 }
 if(near(x,z,W(0x2025f98),W(0x2025f94))&&HP){
 U dmg=1+(hash(p)%4);
 ((int(*)(int,int,int))0x803f3e4)(dmg,0,0);
 }
 }
 sound(8);
}
int interact(U i){
 if(i<32&&P[i].k==3&&P[i].v==64){blast(i);return 1;}
 return ((int(*)(int))0x9a2c8d8)(i);
}
// Reuse the existing trigger bits and Rogue detection; fire along an open lane.
void fireTrap(U damage,U slot){
 short*t=(short*)0x300714c+2*slot;
 int x=t[0],z=t[1],tx=256*x+128,tz=256*z+128;
 // Keep the arrival and interaction area of both stairs safe.
 if(near(tx,tz,W(0x3007134)*256+128,W(0x3007138)*256+128)||near(tx,tz,W(0x3007124),W(0x3007128)))return;
 U h=mix(seed^slot^(level<<10));
 static const signed char dir[]={1,0,-1,0,1};
 for(int a=0;a<4;a++){
 int k=(a+h)&3,dx=dir[k],dz=dir[k+1];
 for(int step=1;step<=6;step++){
 int xx=x+step*dx,zz=z+step*dz;
 if((U)xx>=80||(U)zz>=80)break;
 int v=map[zz*80+xx];
 if(v==1)continue;
 if(v!=0||step<2)break;
 int sx=tx+dx*(step*256-176),sz=tz+dz*(step*256-176);
 int spell=level<4?1:level<8?3:12;
 B*b=((B*(*)(int,int,int,int,int,int,int,int))0x804463c)(spell,1,damage,sx,sz,tx,tz,48);
 if(b){b[48]=1;return;}
 break;
 }}
 ((void(*)(int,int,int))0x803f3e4)(damage,0,0);
}
