// Chebyshev clearance from the nearest tagged rectangle, capped at R.
#define R 56
#ifndef MASK
#define MASK ((const unsigned char*)0x0871b758)
#endif
static int gap(int x,int z){
 if((unsigned)(x-R)>=20480-2*R||(unsigned)(z-R)>=20480-2*R)return R;
 int best=R;
 for(int j=(z-R)>>8;j<=(z+R-1)>>8;j++){
  for(int i=(x-R)>>8;i<=(x+R-1)>>8;i++){
   int k=j*80+i;
   if(!(MASK[k>>3]&(1<<(k&7))))continue;
   int dx=__builtin_abs(x-(i*256+128))-128;
   int dz=__builtin_abs(z-(j*256+128))-128;
   int d=dx>dz?dx:dz;
   if(d<=0)return 0;
   if(d<best)best=d;
  }
 }
 return best;
}
int blocked(int x,int z,int ox,int oz){
 int u=x&255,v=z&255;
 if(u>=R&&u<=256-R&&v>=R&&v<=256-R)return 0;
 int next=gap(x,z);
 return next<R && next<gap(ox,oz);
}
