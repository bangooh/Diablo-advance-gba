/* Cell value 3 means open terrain containing sub-tile geometry. The ROM
 * bins cover object bounds, so movement checks only overlapping cells. */
static ROM_CODE int townFineBlocks(int x,int z,int radius){
 int x0=(x-radius)>>8,x1=(x+radius)>>8,z0=(z-radius)>>8,z1=(z+radius)>>8;
 if(x0<0||z0<0||x1>=80||z1>=80)return 1;
 for(int zz=z0;zz<=z1;zz++)for(int xx=x0;xx<=x1;xx++){
  int cell=zz*80+xx;if(dungeonCells[cell]!=3)continue;
  for(unsigned j=townFineOffsets[cell];j<townFineOffsets[cell+1];j++){
   const short*p=townFineObjects[townFineIndices[j]];
   if(!p[0]){
    if(x+radius>p[1]&&x-radius<p[3]&&z+radius>p[2]&&z-radius<p[4])return 1;
   }else{
    int dx=x-p[1],dz=z-p[2];if(dx<0)dx=-dx;if(dz<0)dz=-dz;
    dx=dx>radius?dx-radius:0;dz=dz>radius?dz-radius:0;
    if(dx*dx+dz*dz<p[3]*p[3])return 1;
   }
  }
 }
 return 0;
}
