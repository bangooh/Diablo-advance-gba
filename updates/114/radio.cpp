// No SIO interrupt handler, DMA channel or timer is allocated by this adapter.
#include "rfu/LinkRawWireless.hpp"
using R=LinkRawWireless;
inline void *operator new(__SIZE_TYPE__,void*p)noexcept{return p;}
alignas(R) static unsigned char storage[sizeof(R)];
static bool live,connecting;
static R &rf(){return *reinterpret_cast<R*>(storage);}
static constexpr unsigned GAME=0x5d14;
extern "C" {
void w_radio_stop(){
 if(live){rf().deactivate();rf().~R();live=false;}
}
int w_radio_present(){
 w_radio_stop();
 new(storage) R{};live=true;
 if(rf().activate(false))return 1;
 rf().~R();live=false;return 0;
}
int w_radio_host(){
 return live&&rf().setup(2)&&rf().broadcast("ADVANCE14","PARTY",GAME)&&rf().startHost();
}
int w_radio_search(){
 connecting=false;
 return live&&rf().setup(5)&&rf().broadcastReadStart();
}
int w_radio_find(){
 if(!live)return -1;
 if(!connecting){
  R::BroadcastReadPollResponse r{};
  if(!rf().broadcastReadPoll(r))return -1;
  for(unsigned i=0;i<r.serversSize;i++){
   const auto &s=r.servers[i];
   if(s.gameId!=GAME||s.nextClientNumber>=1)continue;
   unsigned k=0;while(k<9&&s.gameName[k]=="ADVANCE14"[k])++k;
   if(k!=9||s.gameName[k])continue;
   if(!rf().broadcastReadEnd()||!rf().connect(s.id))return -1;
   connecting=true;break;
  }
  return 0;
 }
 R::ConnectionStatus s{};
 if(!rf().keepConnecting(s))return -1;
 if(s.phase==R::ConnectionPhase::STILL_CONNECTING)return 0;
 if(s.phase!=R::ConnectionPhase::SUCCESS||s.assignedClientNumber>=1||!rf().finishConnection())return -1;
 return rf().currentPlayerId();
}
int w_radio_scan(){
 R::PollConnectionsResponse r{};
 if(!live||!rf().pollConnections(r))return -1;
 unsigned m=0;
 for(unsigned i=0;i<r.connectedClientsSize;i++)if(r.connectedClients[i].clientNumber<3)m|=2u<<r.connectedClients[i].clientNumber;
 return m;
}
void w_radio_kick(unsigned n){
 if(live&&n>0&&n<4)rf().disconnectClient(n==1,n==2,n==3,false);
}
int w_radio_send(const unsigned short *data,unsigned words){
 if(!live||(words!=8&&words!=12&&words!=42))return 0;
 unsigned v[21];
 for(unsigned i=0;i<words/2;i++)v[i]=data[2*i]|(unsigned(data[2*i+1])<<16);
 return rf().sendData(v,words/2);
}
// Decode each RFU slot separately. A client never consumes another client's payload.
int w_radio_recv(unsigned short *out,unsigned host){
 R::ReceiveDataResponse r{};
 if(!live||!rf().receiveData(r))return 0;
 unsigned p=0,got=0;
 for(unsigned j=0;j<5;j++){
  unsigned n=r.sentBytes[j];
  if(n%4||p+n/4>r.dataSize)return 0;
  if((host&&j&&j==1&&n==16)||(!host&&!j&&(n==16||n==24||n==84))){
   auto *d=out+(host?j*8:0);
   for(unsigned i=0;i<n/4;i++){unsigned v=r.data[p+i];d[i*2]=v;d[i*2+1]=v>>16;}
   got=host?1:n/2;
  }
  p+=n/4;
 }
 return got;
}
}
using H=unsigned short;
using B=unsigned char;
#define M ((volatile B*)0x203ffe0)
#define IO(x) (*(volatile H*)(0x4000000+x))
extern "C" {
B mode,seq,last,once,armed;
H history[5],incoming[5];
unsigned pending;
int next98(){return pending?int(incoming[--pending]):-1;}
static unsigned guard;
void *memset(void*,int,unsigned);
extern B begin[],finish[];
void setup98(){
 if(guard==0x98344572&&mode)w_radio_stop();
 memset(begin,0,finish-begin);
 guard=0x98344572;
 if(w_radio_present()){mode=1;M[12]=0;}
 else{
 IO(0x134)=0; IO(0x128)=0x6003; IO(0x202)=128;
 M[12]=(IO(0x128)>>2)&1;IO(0x12a)=0x36da;
 }
 M[29]=M[12]?10:5;
}
void stop98(){
 if(guard==0x98344572&&mode)w_radio_stop();
 mode=0;
}
static H sum(H*p,int n=7){
 unsigned s=0xad98;
 for(int i=0;i<n;i++)s=s*33+p[i];
 return s;
}
extern void world(H*,int);
extern int pre(),filter99(int),tx99();
extern B waiting;
int active();void receiveFast(H*);void sendFast(H*);
int pump(){
 int state=pre();if(state<0)return -1;
 if(!mode||guard!=0x98344572)return -2;
 if(mode==1){
 unsigned key=~IO(0x130)&9;
 if(!key)armed=1;
 if(!armed)return -1;
 if(key&1){mode=w_radio_host()?2:6;if(mode==2)pre();}
 else if(key&8){M[12]=1;M[29]=10;mode=w_radio_search()?3:6;}
 }
 if(mode==2||mode==3){
 int k=mode==2?w_radio_scan():w_radio_find();
 if(k<0)mode=6;
 else if(k)mode=4;
 }
 if(mode!=4)return -1;
 (*(volatile H*)(M+8))++;
 H data[42]={};
 unsigned role=M[12];
 int got=w_radio_recv(data,!role);
 H *p=data+(role?0:8);
 // Only the host can send an 84-byte pair of floor records.
 // The client acknowledges its remaining count until the next block arrives.
 if(!state&&(!role||M[19]!=80||got==42)&&!M[22]&&(M[19]||(role&&got==42&&data[0]==0xae02))&&!(M[19]&1)&&M[19]<=80&&!(*(volatile unsigned*)0x2025fac)&&*(volatile unsigned*)M==0x66334d50){
 unsigned k=M[19],old=k;
 H *src=(H*)(0x2028a54+40*(80-k));
 if(!role){
 if(got&&p[0]==0xae91&&p[1]==k-2&&p[7]==sum(p))M[19]=k-=2;
 if(k){
 data[0]=0xae00+k;
 src=(H*)(0x2028a54+40*(80-k));
 for(int j=0;j<40;j++)data[1+j]=src[j];
 data[41]=sum(data,41);
 w_radio_send(data,42);
 }
 }else{
 if(k&&got==42&&data[41]==sum(data,41)&&data[0]==0xae00+k){
 for(int j=0;j<40;j++)src[j]=data[1+j];
 M[19]=k-=2;
 }
 data[0]=0xae91;data[1]=k;data[7]=sum(data);
 w_radio_send(data,8);
 }
 if(k!=old)M[8]=M[9]=0;
 return -1;
 }
 int result=-1;
 if(role&&got==12){
 H saved=p[7];p[7]=0;
 if(saved!=sum(p,12))got=0;
 else if(!(p[1]&32768)&&p[0]==0xad90&&(!once||B(p[1]-last-1)<127))world(p,1);
 p[7]=sum(p);
 }
 if(got&&p[0]==(0xad91^role)&&p[7]==sum(p)&&(!once||(B(p[1]-last-1)<127)||*(volatile H*)(M+8)>44&&last!=B(p[1]))){
 unsigned count=once?B(p[1]-last):1;
 unsigned cap=5;
 if((p[1]&32768)&&(!role||got==12)){receiveFast(p);cap=3;}
 pending=count>cap?cap:count;
 for(unsigned j=0;j<pending;j++)incoming[j]=p[j+2];
 once=1;last=p[1];result=next98();
 }
 for(int j=4;j>0;--j)history[j]=history[j-1];
 history[0]=tx99();
 data[0]=0xad90|role; data[1]=++seq;
 for(int j=0;j<5;j++)data[2+j]=history[j];
 int size=8;
 if(!role&&!state&&!(seq&7)){size=12;data[7]=0;world(data,0);}
 else if(active()){data[1]|=32768;sendFast(data);if(!role)size=12;}
 data[7]=sum(data,size==12?12:7);
 w_radio_send(data,size);
 return filter99(result);
}
static void line(int y,const char*s,int c=1){
 ((void(*)(int,const char*,int))0x9aab945)(y,s,c);
}
int title(){
 if(M[13]){
 line(8,mode?"WIRELESS   2 PLAYERS":"LINK CABLE   2 PLAYERS");
 return 0;
 }
 line(8,"MULTIPLAYER   R114");
 line(29,mode?"WIRELESS ADAPTER":"LINK CABLE",0);
 if(mode==1){
 line(59,"A   HOST OPEN GAME");
 line(80,"START   JOIN GAME");
 }else{
 line(65,!mode?"START   OPEN GAME":mode==2?"A   START OPEN GAME":mode==3?"FINDING PARTY...":mode==6?"LINK ERROR":"WAITING FOR PEER");
 }
 line(114,"SELECT   RESCAN",0);
 line(134,"B   RETURN TO MENU");
 return 1;
}
}
