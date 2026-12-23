/* Match the lowest pixel actually sampled by the sprite scaler. At small
 * sizes the last source row can be skipped, so its nominal contact is below
 * the visible boot (particularly noticeable on seated Farnham). */
static Point townNpcFootPoint(const u8*pixels,int sw,int sh,int left,int top,int w,int h){
 int sx=divi(sw*65536,w),sy=divi(sh*65536,h);
 for(int y=h-1;y>=0;y--){
  const u8*row=pixels+((y*sy)>>16)*sw;int first=-1,last=0;
  for(int x=0;x<w;x++)if(row[(x*sx)>>16]!=255){if(first<0)first=x;last=x;}
  if(first>=0){Point p={left+(first+last)/2,top+y,0};return p;}
 }
 Point p={left+w/2,top+h-1,0};return p;
}
/* Town actors retain source positions and render with the outdoor palette. */
static ROM_CODE void drawTownActors(void){
#if HW_FLOOR && CAMPAIGN_NATIVE
 int order[13],depth[13],count=1;order[0]=-1;depth[0]=CAMERA_ACTIVE_DEPTH;
 for(int i=0;i<12;i++){
  if(i==2&&!questWounded())continue;
  int x=townNpcs[i][0]*256+128,z=townNpcs[i][1]*256+128;
  if(distanceSq(px,pz,x,z)>=TOWN_VISIBILITY_RADIUS_SQ)continue;
  int d=project(x,0,z).d,j=count++;
  while(j&&depth[j-1]<d){order[j]=order[j-1];depth[j]=depth[j-1];j--;}
  order[j]=i;depth[j]=d;
 }
 for(int j=0;j<count;j++){
  setActorDepth(depth[j]);int i=order[j];
  if(i<0){spriteTint=townShades[0];spriteSourcePalette=townPlayerLut;spriteSourceEscape=255;drawPlayer(1);drawPlayer(0);spriteTint=0;spriteSourcePalette=0;continue;}
  int x=townNpcs[i][0]*256+128,z=townNpcs[i][1]*256+128;Point p=project(x,0,z);
  unsigned frame=townNpcs[i][2]+(logicTicks/2)%townNpcs[i][3];
  if(i>=9)frame=TOWN_COW_FIRST+((townCowDirections[i-9]+((yaw+16)>>5))&7)*12+(logicTicks/3+i)%12;
  const unsigned*f=townNpcFrames[frame];
  /* Match actor source-pixel scale; retain native NPC height differences. */
  int scale=divi(49*CAMERA_FOCAL*65536,10*CAMERA_FOCAL_UNIT*p.d),w=f[2]*scale>>16,h=f[3]*scale>>16;
  int left=p.x-((int)f[4]*scale>>16),top=p.y-((int)f[5]*scale>>16);
  if(left>=240||left+w<=0||top>=VIEW_HEIGHT||top+h<=0||w<=0||h<=0)continue;
  /* Share the persistent decoded-frame arena without evicting the player. */
  const u8*pixels=campaignDecodeImage(townBank+f[0],f[1]|32768,f[2]*f[3]);
  contactShadow(townNpcFootPoint(pixels,f[2],f[3],left,top,w,h),divi(7*scale,65536));
  int shade=divi(root(distanceSq(px,pz,x,z))*5,TOWN_VISIBILITY_RADIUS);
  spriteTint=townShades[shade];
  blitBounded(pixels,f[2],f[3],left,top,w,h,shade,0,0);spriteTint=0;
 }
 actorDepth=0;
#endif
}
static ROM_CODE int useTown(void){
#if HW_FLOOR && CAMPAIGN_NATIVE
 if(useStairs()||takeNearbyDrop())return 1;
 int near=-1,best=380*380;
 for(int i=0;i<9;i++){if(i==2&&!questWounded())continue;int d=distanceSq(px,pz,townNpcs[i][0]*256+128,townNpcs[i][1]*256+128);if(d<best){best=d;near=i;}}
 if(near>=0){openTownNpc(near);return 1;}
#endif
 return 0;
}
