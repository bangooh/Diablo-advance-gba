/* Bounds-checked LZ10 and LZ11 (3..272-byte matches) decoder. IRQs stay enabled; unlike
 * general DEFLATE, this needs no Huffman tables or borrowed decode stack. */
#include <stdint.h>
typedef uint32_t AliasWord __attribute__((may_alias));
#include "pose_decode.h"
int campaignFastDecode(uint8_t*out,unsigned size,const uint8_t*src,unsigned bytes){
 if(bytes&&src[0]==33)return decodePose(out,size,src,bytes);
 if(bytes<4||(src[0]!=16&&src[0]!=17)||((unsigned)src[1]|(unsigned)src[2]<<8|(unsigned)src[3]<<16)!=size)return -1;
 unsigned p=4,n=0,format=src[0];
 while(n<size){
  if(p>=bytes)return -1;unsigned flags=src[p++];
  for(unsigned bit=128;bit&&n<size;bit>>=1){
   if(flags&bit){
    if(p+2>bytes)return -1;unsigned a=src[p++],b=src[p++];
    unsigned count,distance;
    if(format==16){count=(a>>4)+3;distance=((a&15)<<8|b)+1;}
    else if(a>>4>=2){count=(a>>4)+1;distance=((a&15)<<8|b)+1;}
    else if(!(a>>4)){if(p>=bytes)return -1;count=((a&15)<<4|(b>>4))+17;distance=((b&15)<<8|src[p++])+1;}
    else return -1;
    if(distance>n||count>size-n)return -1;
    const uint8_t*from=out+n-distance;uint8_t*to=out+n;
    if(distance==1&&count>=8){
     /* Aligned word stores preserve overlap semantics for a repeated byte. */
     unsigned left=count;uint8_t value=from[0];
     while((uintptr_t)to&3){*to++=value;left--;}
     uint32_t word=(uint32_t)value*0x01010101u;
     while(left>=4){*(AliasWord*)to=word;to+=4;left-=4;}
     while(left--)*to++=value;
    }else for(unsigned j=0;j<count;j++)to[j]=from[j];n+=count;
   }else{if(p>=bytes)return -1;out[n++]=src[p++];}
  }
 }
 return 0;
}

