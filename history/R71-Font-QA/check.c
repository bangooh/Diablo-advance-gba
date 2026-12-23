#include <stdio.h>
#include <string.h>
#include <assert.h>
#include "font.c"
#include "names.h"
static B buf[240*160];
int main(){
 int checks=0;
 for(int y=128;y<=152;y+=3){
  for(unsigned i=0;i<sizeof(names)/sizeof(names[0])+95;i++){
   char s[23]={0};
   if(i<95)memset(s,32+i,22);
   else if(names[i-95])strncpy(s,names[i-95],22);
   memset(buf,0,sizeof buf);line(buf,y,(B*)s);
   for(int k=0;k<240*160;k++)if(buf[k]){
    int edge=y<134?74:y<139?69:66;
    assert(k%240>=edge&&k%240<242-edge&&k/240>=y&&k/240<=y+5);
   }
   checks++;
  }
 }
 printf("%d bounded raster checks\n",checks);
}
