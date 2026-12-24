#include <cstdio>
#include <cmath>
#include <algorithm>
#include <cstdint>
using namespace std;
int gain[64],a[64],b[64];
int main(){
 for(int i=0;i<64;i++){
 gain[i]=round(3*pow(2.0,i/7.0));
 b[i]=-round(256*(i>>3)*.136);
 a[i]=round((256-b[i])*(.998-.020*(i%8)*(i%8)));
 }
 FILE*h=fopen("coef.h","w");
 for(auto v:{a,b,gain}){fprintf(h,"static const short %s[]={",v==a?"a":v==b?"b":"gain");for(int i=0;i<64;i++)fprintf(h,"%d,",v[i]);fprintf(h,"};\n");}fclose(h);
 int16_t x[64];int u=0,v=0,prev=0;long long noise=0,power=0;
 FILE*ref=fopen("decoded.raw","wb");
 while(fread(x,2,64,stdin)==64){
 int64_t best=INT64_MAX;int out[64],idx=0;uint32_t bits[4];
 double minerr=1e30,errors[64];
 for(int j=0;j<64;j++){
 int p=u,q=v;double e=0;
 for(auto t:x){int r=t-((a[j]*p+b[j]*q+128)>>8);e+=r*r;q=p;p=t;}
 errors[j]=e;minerr=min(e,minerr);}
 for(int j=0;j<64;j++){
 if(errors[j]>1.45*minerr+100)continue;
 int g=lower_bound(gain,gain+64,sqrt(errors[j]/64)*.47)-gain;
 for(int k=max(0,g-5);k<min(64,g+7);k++){
 int p=u,q=v,s=gain[k],y[64];uint32_t buf[4]={};int64_t e=0;
 for(int i=0;i<64;i++){
 int pred=(a[j]*p+b[j]*q+128)>>8;
 int r=x[i]-pred,d=(r>=0)+(r>=2*s)+(r>=-2*s);
 q=p;p=clamp(pred+(2*d-3)*s,-8128,8127);y[i]=p;buf[i/16]|=unsigned(d)<<(2*(i%16));
 int err=x[i]-p;e+=err*err;if(e>=best)break;
 }
 if(e<best){best=e;idx=j*64+k;copy(buf,buf+4,bits);copy(y,y+64,out);}
 }}
 noise+=best;
 for(int i=0;i<64;i++){power+=x[i]*x[i];int t=out[i];fputc((u+t+64)>>7,ref);fputc((t+32)>>6,ref);v=u;u=t;}
 fwrite(&idx,2,1,stdout);fwrite(bits,4,4,stdout);
 }
 fprintf(stderr,"SNR %.1f dB\n",10*log10(double(power)/noise));
}
