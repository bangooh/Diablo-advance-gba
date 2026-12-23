typedef struct{int x,y,z,u,v;} V;
typedef struct{short x,z;unsigned char kind,variant;unsigned short age;} Prop;
typedef void (*Draw)(V*,int,int);
static void __attribute__((section(".draw"),noinline)) draw(V *q,int m){if(m!=22)for(int i=0;i<4;i++){int x=q[i].x;q[i].x=m==23?q[i].z:-q[i].z;q[i].z=x;} ((Draw)0x805ec71)(q,0,m);}
static void face(int m,int x,int z,int dx,int dz,int upper,int u,int w){
 int h=41;
 V q[]={{x,0,z,u,h},{x+dx,0,z+dz,u+w,h},{x+dx,upper,z+dz,u+w,0},{x,upper,z,u,0}};
 draw(q,m);
}
void __attribute__((section(".entry"))) box(Prop *p,int active,int shade,int type){
 int m=20+2*(type!=0)+active;
 int px=*(int*)0x2025f98,pz=*(int*)0x2025f94;
 int yaw=*(int*)0x2028a4c;
 short *s=(short*)0x80942d0;
 int ex=px-(s[yaw&255]*510>>8),ez=pz-(s[(yaw+64)&255]*510>>8);
 int w=type?268:250,d=type?110:96,h=type?342:306;
 if(type!=1){int t=ex;ex=ez;ez=type?t:-t;}
 int x=(type!=1?p->z:p->x)-w/2,z=(type==2?p->x:type?p->z:-p->x+72)-d/2;
 if(ez<=z)face(m,x,z,w,0,h,0,24);
 if(ez>=z+d)face(m,x+w,z+d,-w,0,h,24,8);
 if(ex<=x)face(m,x,z+d,0,-d,h,24,8);
 if(ex>=x+w)face(m,x+w,z,0,d,h,24,8);
 V q[]={{x,h,z,0,49},{x+w,h,z,24,49},{x+w,h,z+d,24,41},{x,h,z+d,0,41}};
 draw(q,m);
}
