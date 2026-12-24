#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#define GEN_WORK() ((void)0)
static uint8_t dungeon_workspace[30000];
static uint32_t rnd(uint32_t *s){GEN_WORK();*s^=*s<<13;*s^=*s>>17;*s^=*s<<5;return *s;}
static void carve(uint8_t m[40][40],int x,int y,int w,int h){for(int j=y;j<y+h;j++)for(int i=x;i<x+w;i++)m[j][i]=1;}
static int empty(uint8_t m[40][40],int x,int y,int w,int h){
    if(x<0||y<0||x+w>40||y+h>40)return 0;
    for(int j=y;j<y+h;j++)for(int i=x;i<x+w;i++)if(m[j][i])return 0;return 1;
}
static void branches(uint8_t m[40][40],uint32_t *s,int x,int y,int dir){
    uint8_t (*todo)[5]=(void*)(dungeon_workspace+4000);int n=1;
    todo[0][0]=x;todo[0][1]=y;todo[0][2]=todo[0][3]=10;todo[0][4]=dir;
    while(n){--n;x=todo[n][0];y=todo[n][1];int w=todo[n][2],h=todo[n][3];dir=todo[n][4];
        int vertical=dir?rnd(s)%4!=0:rnd(s)%4==0,a=0,b=0,cw=0,ch=0,rx=0,ry=0;
        for(int tries=0;tries<20;tries++){
            cw=(2+rnd(s)%5)&~1;ch=(2+rnd(s)%5)&~1;
            rx=vertical?x+w/2-cw/2:x-cw;ry=vertical?y-ch:y+h/2-ch/2;
            a=empty(m,rx-1,ry-1,vertical?cw+2:cw+1,vertical?ch+1:ch+2);if(a)break;
        }
        if(a)carve(m,rx,ry,cw,ch);
        int bx=vertical?rx:x+w,by=vertical?y+h:ry;
        b=empty(m,vertical?bx-1:bx,vertical?by:by-1,vertical?cw+2:cw+1,vertical?ch+1:ch+2);
        if(b)carve(m,bx,by,cw,ch);
        /* LIFO: visit the first child before its sibling, as L5roomGen does. */
        if(b&&n<250){todo[n][0]=bx;todo[n][1]=by;todo[n][2]=cw;todo[n][3]=ch;todo[n++][4]=!vertical;}
        if(a&&n<250){todo[n][0]=rx;todo[n][1]=ry;todo[n][2]=cw;todo[n][3]=ch;todo[n++][4]=!vertical;}
    }
}
static void first_rooms(uint8_t m[40][40],uint32_t *s){
    int vertical=rnd(s)&1,on[3]={(int)(rnd(s)&1),(int)(rnd(s)&1),(int)(rnd(s)&1)};
    if(on[0]+on[2]<=1)on[1]=1;
    for(int i=0;i<3;i++)if(on[i])carve(m,vertical?15:1+14*i,vertical?1+14*i:15,10,10);
    int lo=on[0]?1:18,hi=on[2]?39:22;
    if(vertical)carve(m,17,lo,6,hi-lo);else carve(m,lo,17,hi-lo,6);
    for(int i=0;i<3;i++)if(on[i])branches(m,s,vertical?15:1+14*i,vertical?1+14*i:15,!vertical);
}
static int stairs_place(uint8_t m[40][40],uint32_t *s){
    static const uint8_t stairs[4][4]={{22,66,23,22},{63,64,65,2},{13,67,68,13},{13,13,13,13}};
    /* Exact non-Hellfire L5STAIRSUP search footprint: solid, north wall, two floor rows. */
    unsigned chosen=0,count=0;
    for(int y=1;y<35;y++)for(int x=1;x<35;x++){
        int ok=1;for(int j=0;j<4;j++)for(int i=0;i<4;i++)if(m[y+j][x+i]!=(j==0?22:j==1?2:13))ok=0;
        if(ok&&rnd(s)%++count==0)chosen=y*40+x;
    }
    if(!count)return 0;int x=chosen%40,y=chosen/40;
    for(int j=0;j<4;j++)for(int i=0;i<4;i++)m[y+j][x+i]=stairs[j][i];return 1;
}
static int downstairs(uint8_t m[40][40],uint32_t *s){
    int ux=0,uy=0;for(int y=0;y<40;y++)for(int x=0;x<40;x++)if(m[y][x]==64){ux=x;uy=y;}
    unsigned count=0,chosen=0;
    for(int y=1;y<36;y++)for(int x=1;x<36;x++){
        int dx=x-ux,dy=y-uy;if(dx*dx+dy*dy<225)continue;
        int ok=1;for(int j=0;j<3;j++)for(int i=0;i<4;i++)if(m[y+j][x+i]!=13)ok=0;
        if(ok&&rnd(s)%++count==0)chosen=y*40+x;
    }
    if(!count)return 0;int x=chosen%40,y=chosen/40;
    const uint8_t ids[2][3]={{62,57,58},{61,59,60}};
    for(int j=0;j<2;j++)for(int i=0;i<3;i++)m[y+j][x+i]=ids[j][i];return 1;
}
static void cathedral_partitions(uint8_t m[40][40],uint32_t *s){
 for(int vertical=0;vertical<2;vertical++){
  unsigned placed=0;
  for(int y=2;y<38&&placed<4;y++)for(int x=2;x<38&&placed<4;x++){
   unsigned wall=vertical?1:2,c=m[y][x],anchor=wall;
   if(c!=wall&&c!=3&&c!=(vertical?7u:6u))continue;
   if(c==(vertical?7u:6u))anchor=4;
   if(rnd(s)%4)continue;
   int len=1;
   while(x+(vertical?0:len)<38&&y+(vertical?len:0)<38){
    int xx=x+(vertical?0:len),yy=y+(vertical?len:0);
    if(m[yy][xx]!=13||m[yy-(vertical?0:1)][xx-(vertical?1:0)]!=13||m[yy+(vertical?0:1)][xx+(vertical?1:0)]!=13)break;
    len++;
   }
   int ex=x+(vertical?0:len),ey=y+(vertical?len:0);if(ex>=38||ey>=38||len<=2)continue;
   unsigned end=m[ey][ex];if(!((end>=3&&end<=7)||(end>=16&&end<=24&&end!=22)))continue;
   unsigned door=1+rnd(s)%(unsigned)(len-1);m[y][x]=(uint8_t)anchor;
   for(int n=1;n<len;n++)m[y+(vertical?n:0)][x+(vertical?0:n)]=(uint8_t)(n==(int)door?(vertical?25:26):wall);
   placed++;
  }
 }
}
static void cathedral_lamps(uint8_t m[40][40],uint32_t *s){
 unsigned placed=0,start=rnd(s)%1600;
 for(unsigned n=0;n<1600&&placed<4;n++){
  unsigned c=(start+n)%1600;int x=c%40,y=c/40;if(x<2||y<2||x>35||y>35)continue;
  int clear=1;for(int j=-1;j<=2;j++)for(int i=-1;i<=2;i++)if(m[y+j][x+i]!=13)clear=0;
  if(!clear)continue;
  m[y][x]=129;m[y+1][x]=130;m[y+1][x+1]=128;placed++;
 }
}
/* Ordered Cathedral L5tileFix rules from Devilution drlg_l1.cpp.
 * Bounds and stair protection are applied by the caller. */
static const signed char wall_rules[][5]={
{2,1,0,22,23},
{13,1,0,22,18},
{13,1,0,2,7},
{6,1,0,22,24},
{1,0,1,22,24},
{13,0,1,1,6},
{13,0,1,22,19},
{13,1,0,19,21},
{13,1,0,22,20},
{7,1,0,22,23},
{13,1,0,24,21},
{19,1,0,22,20},
{2,1,0,19,21},
{19,1,0,1,6},
{7,1,0,19,21},
{2,1,0,1,6},
{3,1,0,22,24},
{21,1,0,1,6},
{7,1,0,1,6},
{7,1,0,24,21},
{4,1,0,16,17},
{7,1,0,13,17},
{2,1,0,24,21},
{2,1,0,13,17},
{23,-1,0,22,19},
{19,-1,0,23,21},
{6,-1,0,22,24},
{6,-1,0,23,21},
{1,0,1,2,7},
{6,0,1,18,21},
{18,0,1,2,7},
{6,0,1,2,7},
{21,0,1,2,7},
{6,0,1,22,24},
{6,0,1,13,16},
{1,0,1,13,16},
{13,0,1,16,17},
{6,0,-1,22,7},
{6,0,-1,22,24},
{7,0,-1,24,21},
{18,0,-1,24,21},
{4,0,1,2,7},
{2,1,0,19,21},
{18,0,1,22,20},
};

static void fix(uint8_t m[40][40]){
 const int limits[4]={0,7,41,44};
 for(int pass=0;pass<3;pass++)for(int y=0;y<40;y++)for(int x=0;x<40;x++)
 for(int r=limits[pass];r<limits[pass+1];r++){
 const signed char*v=wall_rules[r];int nx=x+v[1],ny=y+v[2];
 if(nx>=0&&ny>=0&&nx<40&&ny<40&&m[y][x]==v[0]&&m[ny][nx]==v[3])m[ny][nx]=v[4];
 }
}
int main(int argc,char**argv){
 uint32_t s=argc>1?strtoul(argv[1],0,0):20261205;
 uint8_t m[40][40],plan[40][40];
 static const uint8_t conv[16]={22,13,1,13,2,13,13,13,4,13,1,13,2,13,16,13};
 for(int attempt=0;attempt<200000;attempt++){
 for(int y=0;y<40;y++)for(int x=0;x<40;x++)m[y][x]=0;
 first_rooms(m,&s);int area=0;
 for(int y=0;y<40;y++)for(int x=0;x<40;x++)area+=m[y][x];
 if(area<533)continue;
 for(int y=0;y<40;y++)for(int x=0;x<40;x++)plan[y][x]=22;
 for(int y=0;y<39;y++)for(int x=0;x<39;x++)plan[y][x]=conv[m[y][x]+2*m[y][x+1]+4*m[y+1][x]+8*m[y+1][x+1]];
 fix(plan);cathedral_partitions(plan,&s);
 if(!stairs_place(plan,&s)||!downstairs(plan,&s))continue;
 int chamber=0;
 for(int y=1;y<31&&!chamber;y++)for(int x=1;x<31&&!chamber;x++){
 int clear=1;for(int j=0;j<9;j++)for(int i=0;i<9;i++)if(plan[y+j][x+i]!=13)clear=0;
 if(clear){plan[y+3][x+3]=plan[y+3][x+6]=plan[y+6][x+3]=plan[y+6][x+6]=15;chamber=1;}
 }
 cathedral_lamps(plan,&s);fwrite(plan,1,1600,stdout);return 0;
 }return 1;
}
