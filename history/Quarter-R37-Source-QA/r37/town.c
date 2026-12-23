typedef unsigned char Byte;
typedef unsigned short U16;
typedef struct {int x,y,d;} Point;
typedef struct {unsigned at; U16 size;Byte w,h;short ax,ay; signed char fx,fy;U16 reserved;} Frame;
#define V(a) (*(volatile unsigned*)(a))
#define B(a) (*(volatile Byte*)(a))
#define original ((void(*)(int))0x0805206c)
#define project ((Point(*)(int,int,int))0x0806eecc)
#define decode ((Byte*(*)(const Byte*,unsigned,unsigned,unsigned,unsigned,unsigned))0x08038cc4)
#define span ((void(*)(int,int,int,int))0x0806ef50)
#define paint ((void(*)(Byte*,int,int,int,int,int,int,int,int,const U16*))0x086fd2c8)
void town(int shadow){
 unsigned c=V(0x02028a2c), tier=B(0x02025f7c);
 if(c>2||tier>2||B(0x020296d4)||B(0x02028a24)||B(0x02028a28)||!V(0x02028a48)){original(shadow);return;}
 unsigned dir=(((V(0x02028a50)-V(0x02028a4c)+16)>>5)+4)&7;
 unsigned frame=B(0x02028a10)?dir*8+((V(0x02028a34)>>9)&7):64+dir*4+((V(0x0202970c)/20)&3);
 const Frame *f=(const Frame*)TABLE+((c*3+tier)*96+frame);
 Point p=project(V(0x02025f98),0,V(0x02025f94));
 if(shadow){
  int x=p.x+f->fx,y=p.y+f->fy;
  span(y,x-8,x+9,152);span(y+1,x-9,x+10,152);span(y+2,x-7,x+8,152);return;
 }
 int size=f->w*f->h;
 Byte *pixels=decode((const Byte*)f->at,f->size,size,0,255,f->w);
 paint(pixels,f->w,f->h,p.x-f->ax,p.y-f->ay,f->w,f->h,0,0,(const U16*)(pixels+((size+1)&~1)));
}
