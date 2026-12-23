/* Cathedral room planner adapted from the project's existing GBA port:
 * dungeon.c (L1 room branches, stairs, partitions, lamps) and dungeon_visual.c. */
#include "cathedral_rules.h"
#include "generated_dungeon_tiles.h"

static u8 roomWork[250][5];
static u8 roomPlan[40][40], macroPlan[40][40];
static u8 runtimeCells[6400];
#if HW_FLOOR && CAMPAIGN_NATIVE
#define runtimeFloor baseDungeonFloor
#else
static u8 runtimeFloor[6400];
#endif

static u16 runtimePieces[6400], connectQueue[6400];
#if HW_FLOOR && CAMPAIGN_NATIVE
/* After the flood, the first 7680 bytes hold town walls or dungeon
 * palettes. Leave the upper 5120 bytes to the inflate stack. */
static const u8 *floorPaletteKeys[2];
static void invalidateFloorColors(void){floorPaletteKeys[0]=floorPaletteKeys[1]=0;}
#endif
static u8 connectedCells[800];
static unsigned dungeonSeed, builtDungeonSeed;
static int builtDungeonFloor;

static int dungeonFloorVariant(int index){
#if HW_FLOOR && CAMPAIGN_NATIVE
 if(dungeonFloorNumber>=4)return 0;
 if(dungeonSeed){unsigned p=dungeonPieces[index];return p<sizeof generatedPieceFloor?generatedPieceFloor[p]:0;}
#endif
 return dungeonFloor[index];
}
#if HW_FLOOR && CAMPAIGN_NATIVE
ROM_CODE int prepareCampaignTerrain(unsigned floor,unsigned seed,int *up,int *down);
static ROM_CODE void campaignFloorTiles(void);
#endif
static int dungeonSpawnX FAST_DATA=START_X,dungeonSpawnZ FAST_DATA=START_Z;
static int dungeonDownX FAST_DATA=DOWN_X,dungeonDownZ FAST_DATA=DOWN_Z;

static unsigned rnd(unsigned *s){*s^=*s<<13;*s^=*s>>17;*s^=*s<<5;return *s;}
static ROM_CODE void carve(u8 m[40][40],int x,int y,int w,int h){for(int j=y;j<y+h;j++)for(int i=x;i<x+w;i++)m[j][i]=1;}
static ROM_CODE int roomAreaEmpty(u8 m[40][40],int x,int y,int w,int h){
    if(x<0||y<0||x+w>40||y+h>40)return 0;
    for(int j=y;j<y+h;j++)for(int i=x;i<x+w;i++)if(m[j][i])return 0;return 1;
}
/* Iterative equivalent of L5roomGen; bounded explicit worklist replaces recursion. */
static ROM_CODE void branches(u8 m[40][40],unsigned *s,int x,int y,int dir){
    u8 (*todo)[5]=roomWork;int n=1;
    todo[0][0]=x;todo[0][1]=y;todo[0][2]=todo[0][3]=10;todo[0][4]=dir;
    while(n){--n;x=todo[n][0];y=todo[n][1];int w=todo[n][2],h=todo[n][3];dir=todo[n][4];
        int vertical=dir?rnd(s)%4!=0:rnd(s)%4==0,a=0,b=0,cw=0,ch=0,rx=0,ry=0;
        for(int tries=0;tries<20;tries++){
            cw=(2+rnd(s)%5)&~1;ch=(2+rnd(s)%5)&~1;
            rx=vertical?x+w/2-cw/2:x-cw;ry=vertical?y-ch:y+h/2-ch/2;
            a=roomAreaEmpty(m,rx-1,ry-1,vertical?cw+2:cw+1,vertical?ch+1:ch+2);if(a)break;
        }
        if(a)carve(m,rx,ry,cw,ch);
        int bx=vertical?rx:x+w,by=vertical?y+h:ry;
        b=roomAreaEmpty(m,vertical?bx-1:bx,vertical?by:by-1,vertical?cw+2:cw+1,vertical?ch+1:ch+2);
        if(b)carve(m,bx,by,cw,ch);
        /* LIFO: visit the first child before its sibling, as L5roomGen does. */
        if(b&&n<250){todo[n][0]=bx;todo[n][1]=by;todo[n][2]=cw;todo[n][3]=ch;todo[n++][4]=!vertical;}
        if(a&&n<250){todo[n][0]=rx;todo[n][1]=ry;todo[n][2]=cw;todo[n][3]=ch;todo[n++][4]=!vertical;}
    }
}
static ROM_CODE void first_rooms(u8 m[40][40],unsigned *s){
    int vertical=rnd(s)&1,on[3]={(int)(rnd(s)&1),(int)(rnd(s)&1),(int)(rnd(s)&1)};
    if(on[0]+on[2]<=1)on[1]=1;
    for(int i=0;i<3;i++)if(on[i])carve(m,vertical?15:1+14*i,vertical?1+14*i:15,10,10);
    int lo=on[0]?1:18,hi=on[2]?39:22;
    if(vertical)carve(m,17,lo,6,hi-lo);else carve(m,lo,17,hi-lo,6);
    for(int i=0;i<3;i++)if(on[i])branches(m,s,vertical?15:1+14*i,vertical?1+14*i:15,!vertical);
}
static ROM_CODE int stairs_place(u8 m[40][40],unsigned *s){
    static const u8 stairs[4][4]={{22,66,23,22},{63,64,65,2},{13,67,68,13},{13,13,13,13}};
    /* Exact non-Hellfire L5STAIRSUP search footprint: solid, north wall, two floor rows. */
    unsigned chosen=0,count=0;
    for(int y=1;y<35;y++)for(int x=1;x<35;x++){
        int ok=1;for(int j=0;j<4;j++)for(int i=0;i<4;i++)if(m[y+j][x+i]!=(j==0?22:j==1?2:13))ok=0;
        if(ok&&rnd(s)%++count==0)chosen=y*40+x;
    }
    if(!count)return 0;int x=chosen%40,y=chosen/40;
    for(int j=0;j<4;j++)for(int i=0;i<4;i++)m[y+j][x+i]=stairs[j][i];return 1;
}
static ROM_CODE int downstairs(u8 m[40][40],unsigned *s){
    int ux=0,uy=0;for(int y=0;y<40;y++)for(int x=0;x<40;x++)if(m[y][x]==64){ux=x;uy=y;}
    unsigned count=0,chosen=0;
    for(int y=1;y<36;y++)for(int x=1;x<36;x++){
        int dx=x-ux,dy=y-uy;if(dx*dx+dy*dy<225)continue;
        int ok=1;for(int j=0;j<3;j++)for(int i=0;i<4;i++)if(m[y+j][x+i]!=13)ok=0;
        if(ok&&rnd(s)%++count==0)chosen=y*40+x;
    }
    if(!count)return 0;int x=chosen%40,y=chosen/40;
    const u8 ids[2][3]={{62,57,58},{61,59,60}};
    for(int j=0;j<2;j++)for(int i=0;i<3;i++)m[y+j][x+i]=ids[j][i];return 1;
}

static ROM_CODE void cathedral_partitions(u8 m[40][40],unsigned *s){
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
   unsigned door=1+rnd(s)%(unsigned)(len-1);m[y][x]=(u8)anchor;
   for(int n=1;n<len;n++)m[y+(vertical?n:0)][x+(vertical?0:n)]=(u8)(n==(int)door?(vertical?25:26):wall);
   placed++;
  }
 }
}
/* Retail LAMPS miniset129,0 /130,128. Extra untouched-floor clearance
 * prevents a solid candlestick from closing any one-cell quest passage. */
static ROM_CODE void cathedral_lamps(u8 m[40][40],unsigned *s){
 unsigned placed=0,start=rnd(s)%1600;
 for(unsigned n=0;n<1600&&placed<4;n++){
  unsigned c=(start+n)%1600;int x=c%40,y=c/40;if(x<2||y<2||x>35||y>35)continue;
  int clear=1;for(int j=-1;j<=2;j++)for(int i=-1;i<=2;i++)if(m[y+j][x+i]!=13)clear=0;
  if(!clear)continue;
  m[y][x]=129;m[y+1][x]=130;m[y+1][x+1]=128;placed++;
 }
}

static ROM_CODE void fixGeneratedWalls(void){
 static const int limits[]={0,7,41,44};
 for(int pass=0;pass<3;pass++)for(int y=0;y<40;y++)for(int x=0;x<40;x++){
  for(int r=limits[pass];r<limits[pass+1];r++){
   const signed char *rule=wall_rules[r];
   int nx=x+rule[1],ny=y+rule[2];
   if((unsigned)nx>=40||(unsigned)ny>=40)continue;
   if(macroPlan[y][x]==rule[0]&&macroPlan[ny][nx]==rule[3])macroPlan[ny][nx]=rule[4];
  }
 }
}
#if HW_FLOOR && CAMPAIGN_NATIVE
#include "campaign/water_map.inc"
#include "campaign/quest_rooms.inc"
#endif
static ROM_CODE int commitGeneratedPlan(void){
 int start=-1,down=-1;
 for(int y=0;y<40;y++)for(int x=0;x<40;x++){
  unsigned id=macroPlan[y][x];
  if(id==64)start=(y*2+2)*80+x*2+2;
  if(id==59)down=(y*2+1)*80+x*2+1;
  for(int q=0;q<4;q++){
   int tx=x*2+(q&1),tz=y*2+(q>>1),at=tz*80+tx;
   /* Only the complete L1 table contains Rnd6 and Banner macro pieces. */
   unsigned p=(campaignButcherOrigin||campaignBannerOrigin||id>=131)?questL1Macros[id][q]:generatedMacroPieces[id][q];
   unsigned c=p==44||p==46||(p==214&&campaignButcherOrigin)?2:((id>=128&&id<=130)||!generatedPieceSolid[p]);
   if(!tx||!tz||tx==79||tz==79)c=0;
   runtimeCells[at]=c;
#if !(HW_FLOOR && CAMPAIGN_NATIVE)
   runtimeFloor[at]=generatedPieceFloor[p];
#endif
   runtimePieces[at]=p;
  }
 }
 if((unsigned)start>=6400||(unsigned)down>=6400||runtimeCells[start]!=1||runtimeCells[down]!=1)return 0;
 for(int i=0;i<800;i++)connectedCells[i]=0;
 int head=0,tail=1,total=0,spawns=0;
#if HW_FLOOR && CAMPAIGN_NATIVE
 invalidateFloorColors();
#endif
 connectQueue[0]=start;connectedCells[start>>3]|=1<<(start&7);
 static const signed char dx[]={-1,1,0,0},dz[]={0,0,-1,1};
 for(int i=0;i<6400;i++)total+=runtimeCells[i]!=0;
 if(total<=1600)return 0;
 while(head<tail){
  int at=connectQueue[head++],x=at%80,z=at/80;
  int xd=x-start%80,zd=z-start/80;
  if(runtimeCells[at]==1&&xd*xd+zd*zd>=121)spawns++;
  for(int n=0;n<4;n++){
   int nx=x+dx[n],nz=z+dz[n];
   if((unsigned)nx>=80||(unsigned)nz>=80)continue;
   int next=nz*80+nx,bit=1<<(next&7);
   if(!runtimeCells[next]||(connectedCells[next>>3]&bit))continue;
   connectedCells[next>>3]|=bit;connectQueue[tail++]=next;
  }
 }
 if(dungeonFloorNumber==2&&campaignKingOrigin){
  int ox=campaignKingOrigin%80,oz=campaignKingOrigin/80,access=0;
  for(int c=0;c<6400;c++)if(runtimeCells[c]&&!(connectedCells[c>>3]&(1<<(c&7)))){int dx=c%80-ox,dz=c/80-oz;if(dx>=-2&&dz>=-2&&dx<=16&&dz<=16)total--;}
  for(int z=oz+6;z<=oz+8;z++)for(int x=ox+11;x<=ox+13;x++){int c=z*80+x;access|=connectedCells[c>>3]&(1<<(c&7));}
  if(!access||!(connectedCells[down>>3]&(1<<(down&7))))return 0;
 }
 if(campaignBannerOrigin){
  int actor=campaignBannerOrigin+12*80+8;
  if(!(connectedCells[actor>>3]&(1<<(actor&7))))return 0;
  for(int c=0;c<6400;c++)if(runtimeCells[c]&&!(connectedCells[c>>3]&(1<<(c&7)))&&questClosedCell(c%80,c/80))total--;
 }
 if(campaignButcherOrigin){
  int actor=campaignButcherOrigin+4*80+4;
  if(!(connectedCells[actor>>3]&(1<<(actor&7))))return 0;
 }
 if(tail!=total||spawns<120)return 0;
 dungeonSpawnX=(start%80)*256+128;dungeonSpawnZ=(start/80)*256+128;
 dungeonDownX=down%80;dungeonDownZ=down/80;
 return 1;
}
static ROM_CODE int buildDungeon(unsigned seed){
 static const u8 conv[]={22,13,1,13,2,13,13,13,4,13,1,13,2,13,16,13};
 unsigned rng=seed;
 int banner=questNativeRooms()&&dungeonFloorNumber==3&&campaignQuests.state[7];
 int butcher=questNativeRooms()&&dungeonFloorNumber==1&&campaignQuests.state[6];
 for(int tries=0;tries<256;tries++){
  campaignButcherOrigin=campaignBannerOrigin=0;
  for(int y=0;y<40;y++)for(int x=0;x<40;x++)roomPlan[y][x]=0;
  first_rooms(roomPlan,&rng);
  if(banner||butcher)carve(roomPlan,13,13,14,14);
  int area=0;
  for(int y=0;y<40;y++)for(int x=0;x<40;x++){area+=roomPlan[y][x];macroPlan[y][x]=22;}
  if(area<533)continue;
  for(int y=0;y<39;y++)for(int x=0;x<39;x++)
   macroPlan[y][x]=conv[roomPlan[y][x]+2*roomPlan[y][x+1]+4*roomPlan[y+1][x]+8*roomPlan[y+1][x+1]];
  fixGeneratedWalls();
  cathedral_partitions(macroPlan,&rng);
  if(banner&&!questPlaceBanner())continue;
  if(!stairs_place(macroPlan,&rng)||(!banner&&!downstairs(macroPlan,&rng)))continue;
  if(butcher&&!questPlaceButcher(&rng))continue;
  int chamber=0;
  for(int y=1;y<31&&!chamber;y++)for(int x=1;x<31&&!chamber;x++){
   int clear=1;
   for(int j=0;j<9;j++)for(int i=0;i<9;i++)if(macroPlan[y+j][x+i]!=13)clear=0;
   if(clear){macroPlan[y+3][x+3]=macroPlan[y+3][x+6]=macroPlan[y+6][x+3]=macroPlan[y+6][x+6]=15;chamber=1;}
  }
  if(!campaignPlaceWaterEntry()||!campaignPlaceKingEntry())continue;
  cathedral_lamps(macroPlan,&rng);
  if(commitGeneratedPlan()){questOpenBanner();return 1;}
 }
 return 0;
}
static ROM_CODE int selectDungeon(void){
#if HW_FLOOR && CAMPAIGN_NATIVE
 if(inTown){
  /* Cleared-town trial: remove invisible building/prop collision, keeping
   * source vegetation, the well, river and outer boundary constraints. */
  for(int i=0;i<6400;i++)runtimeCells[i]=townBuildingIds[i]?1:townCells[i];
  for(unsigned i=0;i<sizeof townScenery/sizeof townScenery[0];i++){
   const u16*s=townScenery[i];int x=s[0],z=s[1];
   if(x>0&&x<79&&z>0&&z<79&&!townKeepsCathedral(s[0],s[1]))runtimeCells[z*80+x]=1;
  }
  for(unsigned i=0;i<sizeof townScenery/sizeof townScenery[0];i++){
   const u16*s=townScenery[i];if(townKeepsCathedral(s[0],s[1]))runtimeCells[s[1]*80+s[0]]=townCells[s[1]*80+s[0]];
  }
  for(int z=56;z<80;z++)for(int x=0;x<24;x++)runtimeCells[z*80+x]=townCells[z*80+x];
  for(int z=16;z<18;z++)for(int x=52;x<54;x++)runtimeCells[z*80+x]=0;
  /* Match the restored source-footprint facades, preserving NPC alcoves. */
  for(int i=0;i<6400;i++)if(townBuildingIds[i])runtimeCells[i]=townCells[i];
  for(int z=61;z<=65;z++)for(int x=60;x<65;x++)runtimeCells[townWorldCellZ(z-8)*80+x-8]=1;
  /* Removed boulders release their collision as well as their artwork. */
  for(unsigned i=0;i<sizeof townRemovedRockCells/sizeof townRemovedRockCells[0];i++)runtimeCells[townRemovedRockCells[i]]=1;
  /* Native tree/rock artwork and collision share the original SOL footprint. */
  for(int i=0;i<6400;i++)if(townNativePropCells[i])runtimeCells[i]=0;
  /* Replace only the selected rock/fence SOL cells; retain other obstacles. */
  for(unsigned i=0;i<sizeof townFineReleasedCells/sizeof townFineReleasedCells[0];i++)runtimeCells[townFineReleasedCells[i]]=1;
  for(int i=0;i<6400;i++){
   if(townWaterCells[i])runtimeCells[i]=0;
   else if(runtimeCells[i]&&townFineOffsets[i]!=townFineOffsets[i+1])runtimeCells[i]=3;
  }
  /* Original cows occupy their source anchor and neighboring hoof tiles. */
  static const signed char cowDx[3]={0,-1,-1},cowDz[3]={1,0,1};
  for(int i=0;i<3;i++){
   int x=townNpcs[9+i][0],z=townNpcs[9+i][1];
   runtimeCells[z*80+x]=0;runtimeCells[(z+cowDz[i])*80+x]=0;
   runtimeCells[z*80+x+cowDx[i]]=0;runtimeCells[(z+cowDz[i])*80+x+cowDx[i]]=0;
  }
  dungeonCells=runtimeCells;dungeonPieces=townPieces;dungeonFloor=runtimeFloor;
  dungeonSpawnX=(75-8)*256+128;dungeonSpawnZ=townWorldCellZ(68-8)*256+128;
  dungeonDownX=25-8;dungeonDownZ=townWorldCellZ(29-8);
  builtDungeonFloor=-1;floorGridX=floorGridZ=-1000;floorCached=0;campaignFloorTiles();return 1;
 }
#endif
 if(dungeonSeed==builtDungeonSeed&&dungeonFloorNumber==builtDungeonFloor)return 1;
 campaignRelicOrigin=campaignWarlordOrigin=campaignButcherOrigin=campaignBannerOrigin=0;
#if HW_FLOOR && CAMPAIGN_NATIVE
 if(dungeonFloorNumber==19){campaignPrepareVile();campaignFloorTiles();return 1;}
 if(dungeonFloorNumber==18){campaignPrepareKing();campaignFloorTiles();return 1;}
 if(dungeonFloorNumber==17){campaignPrepareBone();campaignFloorTiles();return 1;}
 if(dungeonFloorNumber==16){if(!campaignPrepareWater())return 0;campaignFloorTiles();return 1;}
 if(dungeonFloorNumber>=4){
  int up[2],down[2];
  if(!prepareCampaignTerrain(dungeonFloorNumber+1,dungeonSeed,up,down))return 0;
  int first=campaignNearestOpen(runtimeCells,up[0],up[1]);
  int last=dungeonFloorNumber==15?-1:campaignNearestOpen(runtimeCells,down[0],down[1]);
  if(first<0||(dungeonFloorNumber<15&&last<0))return 0;
  dungeonSpawnX=(first%80)*256+128;dungeonSpawnZ=(first/80)*256+128;
  dungeonDownX=last<0?-100:last%80;dungeonDownZ=last<0?-100:last/80;
  dungeonCells=runtimeCells;dungeonPieces=runtimePieces;dungeonFloor=runtimeFloor;
 }else
#endif
 if(dungeonSeed&&buildDungeon(dungeonSeed)){
  dungeonCells=runtimeCells;dungeonPieces=runtimePieces;dungeonFloor=runtimeFloor;
 }else{
  campaignButcherOrigin=campaignBannerOrigin=0;campaignWaterEntry=campaignKingOrigin=0;
  dungeonSeed=0;dungeonCells=baseDungeonCells;dungeonPieces=baseDungeonPieces;dungeonFloor=baseDungeonFloor;
  dungeonSpawnX=START_X;dungeonSpawnZ=START_Z;dungeonDownX=DOWN_X;dungeonDownZ=DOWN_Z;
 }
 builtDungeonSeed=dungeonSeed;builtDungeonFloor=dungeonFloorNumber;
 floorGridX=floorGridZ=-1000;floorCached=0;
#if HW_FLOOR && CAMPAIGN_NATIVE
 campaignFloorTiles();
#endif
 return 1;
}
