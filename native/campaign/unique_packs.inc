/* Fixed slots keep links reconstructible from the saved type alone. */
static ROM_CODE int packSlot(void){return dungeonFloorNumber==15?sizeof campaignFinalGuards/4:60;}
static ROM_CODE int followLeader(int i){
 Enemy*m=&enemies[i],*l=&enemies[packSlot()];
 if(l->health<=0||m->type!=l->type+UNIQUE_COUNT||m->fear||campaignHidden(m))return 0;
 if(distanceSq(m->x,m->z,l->x,l->z)<=1024*1024)return 0;
 return startWalk(i,direction(l->x-m->x,l->z-m->z));
}
static ROM_CODE int placePackActor(int slot,int type,int x,int z){
 if((unsigned)x>=80||(unsigned)z>=80||dungeonCells[z*80+x]!=1||questReserved(x,z))return 0;
 x=x*256+128;z=z*256+128;
 if(distanceSq(x,z,px,pz)<START_SAFE_RADIUS*START_SAFE_RADIUS||propBlocks(x,z,40)||occupied(x,z,slot))return 0;
 Enemy*m=&enemies[slot];*m=(Enemy){.type=type,.x=x,.z=z,.heading=128,.wait=20};
 m->maxHealth=m->health=campaignHP(type);return 1;
}
static ROM_CODE void campaignUniqueSpawn(void){
 if(!(questWorldVersion&2))return;
 unsigned s=item_seed(dungeonSeed^((dungeonFloorNumber+1)*0x9e3779b9u)),n=0,id=0;
 for(unsigned j=0;j<UNIQUE_COUNT;j++)if(uniqueFloors[j]==dungeonFloorNumber+1){
  if((rnd(&s)>>4)%++n==0)id=j;
 }
 if(!n)return;
 int first=packSlot(),x=0,z=0;
 unsigned saved=rng;rng=s;
 unsigned c=rnd(&s)%6400;
 for(int try=0;try<6400;try++){
  x=c%80;z=c/80;
  if(placePackActor(first,UNIQUE_FIRST+id,x,z))break;
  if(try==6399){rng=saved;return;}
  c+=101;if(c>=6400)c-=6400;
 }
 if(uniqueFlags[id]&1){
  unsigned k=rnd(&s)%49;
  for(int j=0,num=0;j<49&&num<8;j++,k=(k+17)%49){
   int a=x+(int)(k%7)-3,b=z+(int)(k/7)-3;
   if((unsigned)a>=80||(unsigned)b>=80||!clearShot(x*256+128,z*256+128,a*256+128,b*256+128))continue;
   if(placePackActor(first+1+num,MEMBER_FIRST+id,a,b))num++;
  }
 }
 rng=saved;
}
