typedef struct {unsigned at; U16 size;Byte w,h;short ax,ay; signed char fx,fy;U16 reserved;} Frame;
#define V(a) (*(volatile unsigned*)(a))
#define B(a) (*(volatile Byte*)(a))
#define original ((void(*)(int))0x0805206c)
#define project ((Point(*)(int,int,int))0x0806eecc)
#define decode ((Byte*(*)(const Byte*,unsigned,unsigned,unsigned,unsigned,unsigned))0x08038cc4)
#define span ((void(*)(int,int,int,int))0x0806ef50)
#define paint ((void(*)(Byte*,int,int,int,int,int,int,int,int,const U16*))0x086fd2c8)
static void remote(U shadow,Point p){
 U c=1-t.role,tier=0;
 U dir=(((t.dir-V(0x02028a4c)+16)>>5)+4)&7;
 if(!shadow){t.angles|=1u<<dir;t.lastDir=dir;}
 if(!shadow&&t.walking)t.walkframe+=160;
 U frame=t.walking?dir*8+((t.walkframe>>9)&7):64+dir*4+((V(0x0202970c)/20)&3);
 const Frame *f=(const Frame*)TABLE+((c*3+tier)*96+frame);
 if(shadow){
  int x=p.x+f->fx,y=p.y+f->fy;
  span(y,x-8,x+9,152);span(y+1,x-9,x+10,152);span(y+2,x-7,x+8,152);return;
 }
 int size=f->w*f->h;
 Byte *pixels=decode((const Byte*)f->at,f->size,size,0,255,f->w);
 paint(pixels,f->w,f->h,p.x-f->ax,p.y-f->ay,f->w,f->h,0,0,(const U16*)(pixels+((size+1)&~1)));
}
