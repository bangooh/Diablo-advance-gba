/* Shared by host verification and ARM. The caller supplies the exact cache size. */
#ifndef POSE_CODE
#define POSE_CODE
#endif
static __attribute__((noinline)) int poseSymbols(unsigned char*out,unsigned n,const unsigned char*palette,
 unsigned count,const unsigned char*p,const unsigned char*end){
 static const unsigned short table[1024]={
 #include "pose_table.inc"
 };
 unsigned bits=0,available=0,i=0;
 while(i<n){
  if(available<10){
   if(end-p<2)return -1;
   bits|=(p[0]+256u*p[1])<<available;p+=2;available+=16;
  }
  unsigned v=table[bits&1023],len=v&15,k=v>>4;
  bits>>=len;available-=len;
  if(k<64){
   if(k>=count)return -1;
   out[i++]=palette[k];
  }else{
   k-=64;
   if(available<k){
    if(end-p<2)return -1;
    bits|=(p[0]+256u*p[1])<<available;p+=2;available+=16;
   }
   unsigned run=(1u<<k)+(bits&((1u<<k)-1));
   bits>>=k;available-=k;
   if(run>n-i)return -1;
   if(run>=8){
    while((unsigned long)(out+i)&3u){out[i++]=255;--run;}
    typedef unsigned Word __attribute__((may_alias));
    while(run>=4){*(Word*)(out+i)=~0u;i+=4;run-=4;}
   }
   while(run--){out[i++]=255;}
  }
 }
 return 0;
}
static POSE_CODE int decodePose(unsigned char*out,unsigned size,const unsigned char*s,unsigned bytes){
 if(bytes<8||size!=(s[1]+256u*s[2])||s[5]>64||bytes<8u+s[5])return -1;
 unsigned w=s[3],h=s[4],n=w?w*h:size;
 if(w&&((n+1)&~1u)+2*h!=size)return -1;
 const unsigned char*palette=s+6,*p=palette+s[5],*end=s+bytes;
 if(poseSymbols(out,n,palette,s[5],p,end))return -1;
 if(w){
  if(n&1)out[n]=0;
  unsigned char*b=out+((n+1)&~1u);
  for(unsigned y=0;y<h;y++,out+=w){
   unsigned lo=0,hi=w;
   while(lo<w&&out[lo]==255)lo++;
   while(hi>lo&&out[hi-1]==255)hi--;
   *b++=lo;*b++=hi;
  }
 }
 return 0;
}
