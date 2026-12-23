#include <stdint.h>
#include <string.h>
#include <assert.h>
typedef unsigned char U;
int decode(U *s,int len,U *p,int *ref,int n,int w,int h,uint16_t *tab){
 int i=0,j=4;
 memset(p,255,n);
 if(*s==33){
 int b=(6+s[5])*8;
 while(i<n){
 int a=b/8;assert(a+1<len);
 unsigned x=(s[a]|s[a+1]<<8|(a+2<len?s[a+2]<<16:0))>>(b%8);
 int v=tab[x&1023];b+=v&15;v>>=4;
 if(v<64){assert(v<s[5]);ref[i]=6+v;p[i++]=s[6+v];}
 else{int k=v-64;a=b/8;assert(a<len);x=(s[a]|(a+1<len?s[a+1]<<8:0)|(a+2<len?s[a+2]<<16:0))>>(b%8);b+=k;i+=(1<<k)+(x&((1<<k)-1));}
 }
 }else if(*s==32){
 for(int y=0;y<h;y++){j=8+2*h+2*y;int pos=s[j]+256*s[j+1];for(int t=s[8+2*y];t<s[9+2*y];t++){assert(pos<len&&t<w);ref[y*w+t]=pos;p[y*w+t]=s[pos++];}}i=n;
 }else{
 while(i<n){assert(j<len);int mask=s[j++];for(int m=128;m&&i<n;m>>=1){
 assert(j<len);if(mask&m){int a=s[j++],z=s[j++],k=a>>4;
 if(*s==16)k+=3;else if(k>=2)k++;else{assert(!k);k=a*16+(z>>4)+17;a=z;z=s[j++];}
 int t=i-((a&15)*256+z+1);assert(t>=0);while(k--&&i<n){ref[i]=ref[t];p[i++]=p[t++];}
 }else{ref[i]=j;p[i++]=s[j++];}
 }}
 }
 return i;
}
