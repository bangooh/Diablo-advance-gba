#include <stdio.h>
#include <math.h>
#include <stdint.h>
#include <string.h>
#include <assert.h>
typedef unsigned char U;
typedef struct {uint32_t off;uint16_t w,h,x,y;} Frame;
static U src[30000],dst[30000];
static Frame f[4];
static U at(int i,int x,int y){
 return x<0||y<0||x>=f[i].w||y>=f[i].h?255:src[f[i].off+y*f[i].w+x];
}
int main(int argc,char **argv){
 FILE *rom=fopen(argv[1],"rb");assert(rom);
 fseek(rom,0x1d0630,0);assert(fread(f,12,4,rom)==4);
 assert(fread(src,1,21117,rom)==21117);fclose(rom);
 const double pitch=.422618;
 Frame g[4]={{0,75,83,37,73},{7200,116,36,58,21},{0x1f96b0+20986-0x1d0660,98,47,49,34},{13232,65,59,32,45}};
 fwrite(g,12,4,stdout);
 for(int i=0;i<4;i++){
 int W=g[i].w,H=g[i].h;
 memset(dst,255,sizeof(dst));
 for(int x=0;x<W;x++){
 if(i==1){
 // Undo the 2:1 floor projection, yaw the long axis to horizontal,
 // and project the original lip and its vertical face separately.
 int last=-1,edge=0,ys=0;
 for(int y=0;y<H;y++){
 double u=x-57.5,v=(y-14.5)/pitch;
 int sx=lround(48.5+(u+v)*M_SQRT1_2),sy=lround(23.5+(v-u)*.5*M_SQRT1_2);
 int bot=53;while(bot>=0&&at(1,sx,bot)==255)bot--;
 if(sy>bot-6||at(1,sx,sy)==255)continue;
 dst[y*W+x]=at(1,sx,sy);last=y;edge=sx;ys=bot-6;
 }
 if(last>=0)for(int j=1;j<=6&&last+j<H;j++)dst[(last+j)*W+x]=at(1,edge,ys+j);
 }else{
 int a=i==0?49:i==2?0:12;
 int bottom=i==0?81:i==2?49:44;
 int span=bottom-a,deep=span+H-f[i].h-(i==3?5:0);
 for(int y=0;y<H;y++){
 int z=y-(i==3?5:0);
 int sy=z<a?z:z>=a+deep?z-deep+span:a+(z-a)*span/deep;
 if(i==3 && y<30 && at(i,x,y)!=255)sy=y;
 dst[y*W+x]=at(i,x,sy);
 }
 }
 }
 fwrite(dst,1,W*H,stdout);
 }
}
