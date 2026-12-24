/* Host-only size-oriented LZ11 parser. Runtime format/decoder are unchanged.
 * Token cost includes one flag bit; final padded size decides acceptance. */
#include <stdint.h>
#include <string.h>
static int head[65536],prev[38400];
static uint16_t lengths[38400],distances[38400],chosen[38400];
static unsigned cost[38401];
static unsigned hash(const uint8_t*p){return (p[0]*251u+p[1]*31u+p[2])&65535;}
unsigned campaign_lz11_opt(const uint8_t*in,unsigned size,uint8_t*out){
 if(!size||size>38400)return 0;
 memset(head,255,sizeof head);
 for(unsigned p=0;p<size;p++){
  unsigned best=0,d=0;
  if(p+3<=size){unsigned h=hash(in+p);
   for(int at=head[h];at>=0&&p-(unsigned)at<=4096;at=prev[at]){
    if(in[at]!=in[p]||in[at+1]!=in[p+1]||in[at+2]!=in[p+2])continue;
    unsigned n=3;while(n<272&&p+n<size&&in[at+n]==in[p+n])n++;
    if(n>best){best=n;d=p-at;}if(n==272||p+n==size)break;
   }
   prev[p]=head[h];head[h]=p;
  }
  lengths[p]=best;distances[p]=d;
 }
 cost[size]=0;
 for(unsigned p=size;p-->0;){unsigned v=9+cost[p+1],take=1;
  for(unsigned n=3;n<=lengths[p];n++){unsigned c=(n<=16?17:25)+cost[p+n];if(c<v){v=c;take=n;}}
  cost[p]=v;chosen[p]=take;
 }
 unsigned o=4,p=0;out[0]=17;out[1]=size;out[2]=size>>8;out[3]=size>>16;
 while(p<size){unsigned f=o++;out[f]=0;
  for(unsigned bit=0;bit<8&&p<size;bit++){
   unsigned n=chosen[p];if(n==1)out[o++]=in[p];else{
    out[f]|=128>>bit;unsigned d=distances[p]-1;
    if(n<=16){out[o++]=((n-1)<<4)|(d>>8);out[o++]=d;}
    else{unsigned k=n-17;out[o++]=k>>4;out[o++]=((k&15)<<4)|(d>>8);out[o++]=d;}
   }p+=n;
  }
 }while(o&3)out[o++]=0;return o;
}
