/* Host compressor for standard Nintendo LZ77 streams (BIOS SWI0x11).
 * Greedy18-byte matches within the specified4096-byte window. */
#include <stdint.h>
#include <string.h>
static int head[65536],previous[38400];
static unsigned hash(const uint8_t*p){return ((unsigned)p[0]*251u+(unsigned)p[1]*31u+p[2])&65535;}
unsigned campaign_lz77(const uint8_t*in,unsigned size,uint8_t*out){
 memset(head,255,sizeof head);out[0]=16;out[1]=size;out[2]=size>>8;out[3]=size>>16;unsigned o=4,p=0;
 while(p<size){unsigned flag=o++;out[flag]=0;
  for(unsigned bit=0;bit<8&&p<size;bit++){
   unsigned best=0,distance=0;
   if(p+3<=size)for(int at=head[hash(in+p)];at>=0&&p-at<=4096;at=previous[at]){
    if(in[at]!=in[p]||in[at+1]!=in[p+1]||in[at+2]!=in[p+2])continue;
    unsigned n=3;while(n<18&&p+n<size&&in[at+n]==in[p+n])n++;
    if(n>best){best=n;distance=p-at;}if(n==18)break;
   }
   unsigned count=1;
   if(best>=3){out[flag]|=128>>bit;unsigned token=((best-3)<<12)|(distance-1);out[o++]=token>>8;out[o++]=token;count=best;}
   else out[o++]=in[p];
   for(unsigned k=0;k<count;k++)if(p+k+3<=size){unsigned h=hash(in+p+k);previous[p+k]=head[h];head[h]=p+k;}
   p+=count;
  }
 }
 while(o&3)out[o++]=0;
 return o;
}
/* Port-style bounded XOR runs, generalized from packed4bpp to source8bpp. */
unsigned campaign_xor(const uint8_t*a,const uint8_t*b,unsigned size,uint8_t*out){
 unsigned p=0,o=0;
 while(p<size){
  if(a[p]==b[p]){unsigned begin=p;while(p<size&&a[p]==b[p]&&p-begin<128)p++;out[o++]=128+(p-begin-1);}
  else{unsigned flag=o++,count=0;while(p<size&&count<128){if(p+2<size&&a[p]==b[p]&&a[p+1]==b[p+1]&&a[p+2]==b[p+2])break;out[o++]=a[p]^b[p];p++;count++;}out[flag]=count-1;}
 }
 return o;
}
