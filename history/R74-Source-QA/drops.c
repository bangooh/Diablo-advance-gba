typedef unsigned U;
typedef unsigned char B;
#define W(a) (*(volatile U*)(a))
#define D ((U*)0x2039fb0)
#define K(i) (((B*)D)[8*(i)+6])
// Map 0 is the town cache. Retain all inactive dungeon references.
int pool(void){
 B used[64];
 for(U i=0;i<64;i++)used[i]=0;
 for(int j=-2;j<20;j++){
  if((j==-1 && W(0x2025fac))||(j>=0&&!W(0x2025fac)&&j==(int)W(0x2029a98)))continue;
  B *p=j==-2?(B*)D+6:j==-1?(B*)0x203a036:(B*)0x2029aac+280+j*404;
  for(int i=0;i<16;i++){
   U k=p[i*8]-8;
   if(k<64)used[k]=1;
  }
 }
 for(int i=0;i<64;i++)if(!used[i])return i;
 return -1;
}
__attribute__((section(".queue"))) int slot(void){
 int first=0;
 for(int i=1;i<16;i++){
  U k=K(i);
  if(!k)return i;
  if(first)continue;
  if(k>=8 && k<72){
   U id=*(B*)(0x203a0fc+(k-8)*16);
   if(id>=86)continue;
  }else if(k>3)continue;
  first=i;
 }
 return first;
}
// Preserve slot zero. Only rotate after a successful placement.
__attribute__((section(".queue"))) void commit(U *record){
 U a=record[0],b=record[1];
 int n=1;
 for(int i=1;i<16;i++){
  U *p=D+2*i;
  if(p==record||!K(i))continue;
  D[n*2]=p[0];D[n*2+1]=p[1];n++;
 }
 D[2*n]=a;D[2*n+1]=b;
 W(0x203a0c0)=n+(K(0)!=0);
 while(++n<16)K(n)=0;
}
