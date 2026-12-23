set -eu
D=$(mktemp -d)
{
echo '#include <stdio.h>
static unsigned char data[800];
static int reads;
#define MASK data'
sed 's/(const unsigned char\*)0x0871b758/data/;s/int blocked/int baseline/;s/if(mask/reads++;if(mask/' r39/reference.c
sed 's/if(!(MASK/reads++;if(!(MASK/' r39/wall.c
cat <<'C'
int main(){
 if(fread(data,1,800,fopen("r39/mask.bin","rb"))!=800)return 2;
 long total=0,old=0,new=0,stops=0;
 for(int k=0;k<6400;k++)if(data[k>>3]&(1<<(k&7))){
 for(int side=0;side<4;side++)for(int h=-56;h<=312;h+=4)
 for(int r=0;r<=57;r++)for(int dir=0;dir<9;dir++){
 int a=side&1?256+r:-r;
 int x=k%80*256+(side<2?a:h),z=k/80*256+(side<2?h:a);
 int ox=x+(dir%3-1)*7,oz=z+(dir/3-1)*7;
 reads=0;int b=baseline(x,z,ox,oz);old+=reads;
 reads=0;int c=blocked(x,z,ox,oz);new+=reads;
 if(b!=c){printf("FAIL %d %d %d %d",x,z,ox,oz);return 1;}
 total++;stops+=b;
 }}
 printf("Matched %ld, blocked %ld, mask checks %ld -> %ld\n",total,stops,old,new);
}
C
} | cc -x c -O2 - -o "$D/check"
"$D/check"
