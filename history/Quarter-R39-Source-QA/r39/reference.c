// Use the same square test as terrainFits. Only tagged solid building tiles
// contribute. At a seam, compare with the whole wall, not each tile.
#define R 56
static int overlaps(int x,int z,int r){
 const unsigned char *mask=(const unsigned char*)0x0871b758;
 if((unsigned)(x-r)>=20480-2*r||(unsigned)(z-r)>=20480-2*r)return 0;
 for(int j=(z-r)>>8;j<=(z+r-1)>>8;j++)
  for(int i=(x-r)>>8;i<=(x+r-1)>>8;i++){
   int k=j*80+i;
   if(mask[k>>3]&(1<<(k&7)))return 1;
  }
 return 0;
}
int blocked(int x,int z,int ox,int oz){
 int u=x&255,v=z&255;
 if(u>=R&&u<=256-R&&v>=R&&v<=256-R)return 0;
 if(!overlaps(x,z,R))return 0;
 if(!overlaps(ox,oz,R))return 1;
 // Loaded inside the buffer. Permit retreat and tangent movement.
 int lo=0,hi=R;
 while(hi-lo>1){
  int mid=(lo+hi)>>1;
  if(overlaps(ox,oz,mid))hi=mid;else lo=mid;
 }
 return lo&&overlaps(x,z,lo);
}
