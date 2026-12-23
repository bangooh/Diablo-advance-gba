/* Cathedral surfaces use shared source-art materials and the scene depth buffer. */
static ROM_CODE const u8*cathedralMaterial(unsigned id){
 static const u8 dark[2560]={[0 ... 2559]=167};
 if(id==3)return dark;
 unsigned key=0x30000000u+id,slot;
 for(slot=0;slot<3;slot++)if(campaignFaceKeys[slot]==key)break;
 if(slot==3){
  slot=campaignFaceCursor++%3;u8*out=(u8*)connectQueue+slot*2560;const unsigned*f=cathedralMaterials[id];
  campaignInflateTo(townBank+f[0],f[1]|32768,out,1280);
  int shade=id==0?2:id==1?1:0;
  for(int i=1279;i>=0;i--){unsigned p=out[i];out[2*i]=townShades[shade][cathedralPalette[p&15]];out[2*i+1]=townShades[shade][cathedralPalette[p>>4]];}
  campaignFaceKeys[slot]=key;
 }
 return (u8*)connectQueue+slot*2560;
}
static ROM_CODE void drawCathedral(void){
 for(unsigned i=0;i<sizeof cathedralFaces/sizeof cathedralFaces[0];i++){
  const short*f=cathedralFaces[i];int minX=32767,minZ=32767,maxX=0,maxZ=0;
  for(int k=0;k<4;k++){int x=f[1+k*3],z=f[3+k*3];if(x<minX)minX=x;if(x>maxX)maxX=x;if(z<minZ)minZ=z;if(z>maxZ)maxZ=z;}
  int x=px<minX?minX:px>maxX?maxX:px,z=pz<minZ?minZ:pz>maxZ?maxZ:pz;
  if(distanceSq(px,pz,x,z)>=TOWN_VISIBILITY_RADIUS_SQ)continue;
  WallVertex q[4];for(int k=0;k<4;k++)q[k]=wallVertex(f[1+k*3],f[2+k*3],f[3+k*3],f[13+k*2],f[14+k*2]);
  if(wallOutside(q))continue;
  wallTextureWrap=f[0]==0;wallPolygon(q,cathedralMaterial(f[0]),1);wallTextureWrap=0;
 }
}
