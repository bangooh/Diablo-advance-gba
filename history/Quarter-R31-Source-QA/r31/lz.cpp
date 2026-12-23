#include <vector>
#include <cstdint>
#include <algorithm>
using namespace std;
extern "C" int encode(const uint8_t *p, int n, uint8_t *out){
 // Minimize encoded length, including flag bytes. Only forms used by the ROM.
 vector<int> dp(8*(n+1)),choice(8*n),prev(n),head(65536,-1),dist(n);
 for(int i=0;i+2<n;i++){
  int key=(p[i]*257+p[i+1]*17+p[i+2])&65535;
  prev[i]=head[key];head[key]=i;
 }
 for(int i=n-1;i>=0;i--){
  int best=2,limit=min(n-i,272);
  if(limit>=3)for(int j=prev[i];j>=max(0,i-4096);j=prev[j]){
   if(p[i+best]!=p[j+best])continue;
   int k=0;while(k<limit&&p[i+k]==p[j+k])k++;
   if(k>best){best=k;dist[i]=i-j-1;if(k==limit)break;}
  }
  for(int f=0;f<8;f++){
   int next=(f+1)%8,s=1+dp[8*(i+1)+next],len=1;
   for(int k=3;k<=best;k++){
    int val=(k<=16?2:3)+dp[8*(i+k)+next];
    if(val<=s){s=val;len=k;}
   }
   choice[8*i+f]=len;dp[8*i+f]=s+(f==0);
  }
 }
 int offset=0,pos=0;
 for(int i=0,f=0;i<n;f=(f+1)%8){
  if(!f){pos=offset;out[offset++]=0;}
  int k=choice[8*i+f],v=dist[i];
  if(k==1)out[offset++]=p[i];
  else{
   out[pos]|=128>>f;
   if(k>16){out[offset++]=(k-17)>>4;out[offset++]=((k-17)<<4)|(v>>8);}
   else out[offset++]=((k-1)<<4)|(v>>8);
   out[offset++]=v;
  }
  i+=k;
 }
 return offset;
}
