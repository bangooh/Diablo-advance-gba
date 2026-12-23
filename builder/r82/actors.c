/* R81 ARM7TDMI ABI. Positions and collision remain in the original engine. */
typedef unsigned U;
typedef unsigned char Byte;
typedef unsigned short H;
typedef struct {int x,y,d;} Point;
typedef struct {U at;H bytes;Byte w,h;short x,y;} Frame;
typedef struct {U at,pal;H w,h;short x,y,fx,fy;} Sprite;
typedef struct {U at;Byte w,h;short x,y,pad;} Spell;
#define W(a) (*(volatile U*)(a))
#define B(a) (*(volatile Byte*)(a))
#define T 0x203ffe0
#define image ((const Byte*(*)(const Byte*,U,U,U,U,U))0x8038cc4)
#define blit ((void(*)(const Byte*,int,int,int,int,int,int,int,int,const H*))0x86fd2c8)
#define span ((void(*)(int,int,int,int))0x806ef50)
#define offsets (*(const H*volatile*)0x203c180)
static int zoom(int depth){
    if(depth<300)depth=300;
    return (686*256+depth/2)/depth;
}
static int scaled(int value,int z){return (value*z+128)>>8;}
static void draw(Point p,int z,const Frame *f,const Byte *bank,int solid){
    unsigned size=f->w*f->h;
    const Byte *src=(const Byte*)((U)bank+f->at);
    const H *bounds;
    if(f->bytes){
        if((U)bank==0x08000000)src=image(src,f->bytes,((size+1)&~1u)+2*f->h,0,255,0);
        else src=image(src,f->bytes,size,0,255,f->w);
        bounds=(const H*)(src+((size+1)&~1u));
    }else{
        bounds=(const H*)src;
        offsets=bounds+f->h;
    }
    blit(src,f->w,f->h,p.x-scaled(f->x,z),p.y-scaled(f->y,z),
        scaled(f->w,z),scaled(f->h,z),0,solid,bounds);
    offsets=0;
}
static void impact(Point p,U c,U tier,U dir,U phase){
    const Frame *poses=(const Frame*)0x0871ca78;
    draw(p,zoom(p.d),poses+((c*3+tier)*8+dir)*3+phase,(const Byte*)0x08000000,0);
}
void localHit(void){
    U dir=(4+((W(0x2028a50)-W(0x2028a4c)+16)>>5))&7;
    int t=W(0x2028a14);
    impact((Point){120,102,686},W(0x2028a2c),B(0x2025f7c),dir,t>1466?0:t>733?1:2);
}
void battle(U shadow,Point p){
    U v=*(volatile H*)(T+20),c=B(T+23),a=(v>>5)&7,n=(v>>8)&3,f=v&31;
    U dir=(((B(T+16)-W(0x2028a4c)+16)>>5)+4)&7;
    if(n>2||a>6||c>2)return;
    int z=zoom(p.d);
    if(shadow){
        int r=scaled(8,z);
        span(p.y,p.x-r,p.x+r+1,145);
        span(p.y+1,p.x-r-1,p.x+r+2,145);
        return;
    }
    if(a!=6 && (v&1024)){impact(p,c,n,dir,1);return;}
    U dead=a==6;
    if(dead){a=0;f=0;}
    U count=a>=3?20-4*c:a==1?8:a==0?(c?8:10):c==1?12:16;
    if(f>=count)return;
    U i=dir*count+f;
    if(n||(!c&&a<3)){
        U clip=(c*2+n)*6+a;
        const Frame *fr=(const Frame*)0x81244fc+((const H*)0x813043c)[clip]+i;
        draw(p,z,fr,(const Byte*)0x9aaccb4,dead);
    }else if(a<3){
        U clip=(c==2&&a==2)?0x829f134:0x8130490+((c-1)*3+a)*4;
        const Sprite *s=(const Sprite*)0x8120474+*(const H*)clip+i;
        const Byte *pixels=((const Byte*(*)(const Sprite*))0x8050794)(s);
        blit(pixels,s->w,s->h,p.x-scaled(s->x,z),p.y-scaled(s->y,z),
             scaled(s->w,z),scaled(s->h,z),0,dead,(const H*)0x821e6ea+s->pal);
    }else{
        U k=B(0x823823c+c*3+a-3);
        const Spell *s=(const Spell*)0x8117540+((const H*)0x81143c4)[k*2]+i;
        ((void(*)(const Spell*,int,int,int,int,int))0x806efb4)(s,p.x-scaled(s->x,z),
            p.y-scaled(s->y,z),scaled(s->w,z),scaled(s->h,z),0);
    }
    if((v&2048)&&a<3)((void(*)(int,int,int,int))0x8060d90)(p.x,p.y,p.d,scaled(99,z));
}
/* The original town caller keeps the projected point in its argument frame. */
void town(const Byte *src,int w,int h,int left,int top,int dw,int dh,int shade,int white,
          const H *bounds,int unused,int x,int y,Point p){
    int z=zoom(p.d);
    blit(src,w,h,x-scaled(x-left,z),y-scaled(y-top,z),scaled(dw,z),scaled(dh,z),shade,white,bounds);
}
/* Called after the native floor palette pass on entry or save restoration. */
void warm(void){
    if(W(0x2025fac)||W(0x2029a98)!=18)return;
    const U m=0x2028a54+79*40;
    if(B(m+28)!=54||*(volatile short*)(m+24)<=0)return;
    U state=B(m+29),f=B(m+30);
    if(state>=6)return;
    const Byte *anim=(const Byte*)(0x80b6476+54*38+14+state*4);
    U count=anim[2],dir=(((B(m+32)-W(0x2028a4c)+16)>>5)+4)&7;
    if(f>=count)return;
    U first=*(const H*)anim+dir*count;
    const U *frames=(const U*)0x80b89e4;
    U last=0;
    for(U j=0;j<4 && f+j<count;j++){
        const U *fr=frames+4*(first+f+j);
        if(fr[0]==last)continue;
        ((const Byte*(*)(const U*))0x8038c48)(fr);
        last=fr[0];
    }
}
