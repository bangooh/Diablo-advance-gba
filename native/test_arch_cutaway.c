#define main cutaway_checks
#include "test_cutaway.c"
#undef main
int main(void){
 cutaway_checks();
 px=pz=40*256+128;yaw=0;
 DoorBasis front={px,pz-256,1},back={px,pz+256,1},side={px+1400,pz-256,1};
 assert(doorFrameHidesHero(front));assert(!doorFrameHidesHero(back));assert(!doorFrameHidesHero(side));
 yaw=64;front=(DoorBasis){px-256,pz,0};back=(DoorBasis){px+256,pz,0};
 assert(doorFrameHidesHero(front));assert(!doorFrameHidesHero(back));
 static u8 cells[6400];static u16 pieces[6400];
 memset(cells,1,sizeof cells);dungeonCells=cells;dungeonPieces=pieces;
 int x=40,z=39,cell=z*80+x;cells[cell]=2;pieces[cell]=46;yaw=0;
 memset(openDoors,0,sizeof openDoors);int closed=cellOpen(x,z);
 clear();drawDoor(x,z,sine[yaw],sine[(yaw+64)&255]);assert(!doorOpen(cell)&&cellOpen(x,z)==closed);
 openDoors[cell>>3]|=1<<(cell&7);clear();drawDoor(x,z,sine[yaw],sine[(yaw+64)&255]);assert(doorOpen(cell)&&cellOpen(x,z));
 puts("PASS grouped doorway cut for both orientations, background/side restore, open/closed collision state preserved");
}
