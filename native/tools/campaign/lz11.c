/* Host LZ11 subset compressor: matches3..272, distances1..4096. */
#include <stdint.h>
#include <string.h>
static int head[65536],previous[38400];
static unsigned hash(const uint8_t*p){return ((unsigned)p[0]*251u+(unsigned)p[1]*31u+p[2])&65535;}
unsigned campaign_lz11(const uint8_t*in,unsigned size,uint8_t*out){
 memset(head,255,sizeof head);out[0]=17;out[1]=size;out[2]=size>>8;out[3]=size>>16;unsigned o=4,p=0;
 while(p<size){unsigned flag=o++;out[flag]=0;
  for(unsigned bit=0;bit<8&&p<size;bit++){
   unsigned best=0,distance=0;
   if(p+3<=size)for(int at=head[hash(in+p)];at>=0&&p-at<=4096;at=previous[at]){
    if(in[at]!=in[p]||in[at+1]!=in[p+1]||in[at+2]!=in[p+2])continue;
    unsigned n=3;while(n<272&&p+n<size&&in[at+n]==in[p+n])n++;
    if(n>best){best=n;distance=p-at;}if(n==272)break;
   }
   unsigned count=1;
   if(best>=3){out[flag]|=128>>bit;unsigned d=distance-1;if(best<=16){out[o++]=((best-1)<<4)|(d>>8);out[o++]=d;}else{unsigned n=best-17;out[o++]=n>>4;out[o++]=((n&15)<<4)|(d>>8);out[o++]=d;}count=best;}
   else out[o++]=in[p];
   for(unsigned k=0;k<count;k++)if(p+k+3<=size){unsigned h=hash(in+p+k);previous[p+k]=head[h];head[h]=p+k;}
   p+=count;
  }
 }
 while(o&3)out[o++]=0;
 return o;
}
