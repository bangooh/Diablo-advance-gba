using B=unsigned char;
using H=unsigned short;
using U=unsigned;
struct Frame{B*img;short w,h,x,y;};
struct Prop{short x,z;B k,v;H age;};
extern "C" void sprite99(int x,int z,int i){
 auto p=((B**)0x823a574)[i];
 int w=*p++,h=*p++,n=w*h;
 B buf[508],*b=buf;
 
 
 int mask=0,c=0;
 while(b<buf+n){
 int v=256;
 while(v>=256){
 if(!mask){c=*p++;mask=128;}
 v=((H*)0x823a636)[v-256+!!(mask&c)];mask>>=1;
 }
 if(v<=170)*b++=v;
 else for(;v>170;v--)*b++=255;
 }
 Prop t={(short)x,(short)z,27,0,0};
 Frame f={buf,(short)w,(short)h,short(w/2),short(h-1)};
 ((void(*)(Prop*,Frame*,B*,int))0x805fa24)(&t,&f,buf,0);
}
#define M ((volatile B*)0x203ffe0)
#define W(a) (*(volatile U*)(a))
#define IO(x) (*(volatile H*)(0x4000000+x))
#define LIVE (W(0x203ffe0)==0x66334d50)
extern "C" {
extern B mode,last,once,seq;
extern H history[5];
extern U pending;
int w_radio_present(),w_radio_search(),w_radio_host();
void w_radio_stop();
B waiting,invite,age,parts,slot;
static H hello(){
 unsigned i=slot++&3;
 return 0x3800+(i<<8)+B(W(0x2029aa0)>>(8*i));
}
static void wipe(){
 pending=once=parts=0;
 for(int i=0;i<5;i++)history[i]=0;
}
static void restart(){
 wipe();
 if(mode){
 w_radio_stop();
 mode=6;
 if(w_radio_present()){
 if(M[12])mode=w_radio_search()?3:6;
 else mode=w_radio_host()?2:6;
 }
 }
}
static void park(){
 M[8]=M[9]=M[19]=M[26]=M[27]=0;
 M[22]=M[12];
 W(0x203ffe4)=0;
 W(0x203ffc4)=0;
}
static void snapshot(){
 if(!W(0x2025fac))((void(*)())0x845c001)();
 ((void(*)())0x9aab7f5)();
 waiting=invite=age=0;wipe();
}
static int accept(int word){
 if(!LIVE)return word;
 if(waiting){
 if(!M[12]){
 if((word&0xff00)==0x2000||word==0x36da){invite=1;age=0;}
 if((word&0xfc00)==0x3800){
 unsigned i=(word>>8)&3;
 if(B(word)==B(W(0x2029aa0)>>(8*i)))parts|=1<<i;
 else parts=0;
 }
 if(parts==15||(invite&&(word&0xff00)==0x1000)){
 snapshot();return -1;
 }
 }else if((word&0xff00)==0xc000){
 waiting=age=0;wipe();return word;
 }
 return -1;
 }
 return word;
}
int pre(){
 if(!LIVE){
 if(!M[13]&&((mode==2&&!(IO(0x130)&1))||(!mode&&!(IO(0x130)&8)))){
 M[12]=M[8]=M[9]=0;waiting=1;M[13]=M[14]=1;M[19]=3;
 }
 return 0;
 }
 if(!waiting&&((M[8]>80&&!M[22])||M[9]||M[26]>6)&&!(~IO(0x130)&12)){
 waiting=1;age=invite=0;park();restart();
 }
 if(!waiting)return 0;
 if((IO(0x130)&12)==0){M[26]=9;return 1;}
 park();
 if(M[12]){
 auto line=(void(*)(int,const char*,int))0x9aab945;
 line(10,"RECONNECT",1);
 line(26,"B EXIT",1);
 }
 if(M[12]&&!(IO(0x130)&2)){M[26]=9;return 1;}
 if((mode||!invite)&&++age==160){
 age=invite=0;
 if(mode)restart();
 }
 if(mode)return 1;
 // During a cable interruption keep sending discovery words.
 H s=IO(0x128);
 if(IO(0x202)&128){
 H value=IO(0x120+2*!M[12]);IO(0x202)=128;
 if(!(s&64)&&value!=65535){
 if(M[12]&&(value&0xff00)==0xc000){waiting=0;IO(0x202)=128;return -1;}
 accept(value);
 }
 }
 IO(0x12a)=M[12]?hello():invite?0x36db:0x36da;
 if(!M[12]&&!(s&128)&&(s&8))IO(0x128)=0x6083;
 return -1;
}
int filter99(int word){return accept(word);}
int tx99(){
 if(waiting&&LIVE)return M[12]?hello():invite?0x36db:0x36da;
 return ((H(*)())0x9aab961)();
}
}
// Hash the immutable map identity. Never share bits across maps.
static U tag(){
 U v=W(0x2029aa0)^W(0x2029a98);
 auto p=(Prop*)0x20375ca;
 U n=W(0x20375c0);
 for(U j=0;j<n&&j<32;j++)v=(v*33+p[j].x)*33+p[j].z+257*p[j].k;
 return v^n;
}
extern "C" void world(H*d,int rx){
 if(!rx)d[8]=d[9]=d[10]=d[11]=0;
 if(!LIVE||waiting||M[22]||M[19]||W(0x2025fac))return;
 U t=tag(),v=W(0x20375c4);
 if(rx){
 if((d[8]|U(d[9])<<16)==t)W(0x20375c4)=v|d[10]|(U(d[11])<<16);
 }else{d[8]=t;d[9]=t>>16;d[10]=v;d[11]=v>>16;}
}
