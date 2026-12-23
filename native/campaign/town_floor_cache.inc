/* ROM pattern IDs must never be truncated into 8-bit affine tile IDs.
 * Slot 60 owns tile 240, the permanent black tile used outside the map.
 * Each floor map keeps its own residency plan; VRAM changes only at flip. */
#define TOWN_EMPTY_PATTERN 255
#define TOWN_BLACK_SLOT 60
static u8 hwTownKeys[2][64],hwTownLoaded[64];
static ROM_CODE void hwTownReset(void){
 for(int s=0;s<64;s++)hwTownKeys[0][s]=hwTownKeys[1][s]=hwTownLoaded[s]=TOWN_EMPTY_PATTERN;
}
/* First tile (slot*4) of each pattern in the plan being published. */
static u8 hwTownBase[256];
static ROM_CODE int hwTownPlan(int page,const u8 *patterns,const u8 *needed,volatile u32 *dst){
 u8 slots[TOWN_FLOOR_VARIANTS];
 for(int p=0;p<TOWN_FLOOR_VARIANTS;p++)slots[p]=TOWN_EMPTY_PATTERN;
 for(int s=0;s<64;s++){
  unsigned p=hwTownKeys[page^1][s];
  hwTownKeys[page][s]=(s!=TOWN_BLACK_SLOT&&p<TOWN_FLOOR_VARIANTS&&needed[p])?p:TOWN_EMPTY_PATTERN;
  if(hwTownKeys[page][s]!=TOWN_EMPTY_PATTERN)slots[p]=s;
 }
 for(int p=0,s=0;p<TOWN_FLOOR_VARIANTS;p++)if(needed[p]&&slots[p]==TOWN_EMPTY_PATTERN){
  while(s<64&&(s==TOWN_BLACK_SLOT||hwTownKeys[page][s]!=TOWN_EMPTY_PATTERN))s++;
  if(s==64)return 0; /* The all-position terrain audit proves this unreachable. */
  hwTownKeys[page][s]=p;slots[p]=s++;
 }
 /* Tile = slot*4 + row parity*2 + column parity; empty cells are black.
  * Four map bytes per word: base tiles, plus the parity offsets on the
  * bytes that are not empty (pattern 255). */
 hwTownBase[TOWN_EMPTY_PATTERN]=HW_BLACK_TILE;
 for(int p=0;p<TOWN_FLOOR_VARIANTS;p++)if(needed[p])hwTownBase[p]=slots[p]*4;
 const u32*src=(const u32*)patterns;
 for(int i=0;i<1024;i++){
  const u32 w=src[i],y=~w;
  /* 0x80 in each byte whose pattern is 255 (exact, no borrow between bytes). */
  const u32 empty=~(((y&0x7F7F7F7Fu)+0x7F7F7F7Fu)|y)&0x80808080u;
  const u32 offset=(0x01000100u+((i>>4)&1)*0x02020202u)&~((empty>>7)*255u);
  dst[i]=(hwTownBase[w&255]|hwTownBase[(w>>8)&255]<<8|hwTownBase[(w>>16)&255]<<16|(u32)hwTownBase[w>>24]<<24)+offset;
 }
 return 1;
}
static ROM_CODE void hwTownUpload(int page){
 for(int s=0;s<64;s++){
  unsigned p=hwTownKeys[page][s];
  if(p==TOWN_EMPTY_PATTERN||hwTownLoaded[s]==p)continue;
  const u32 *src=p==TOWN_DARK_PATTERN?townShadowTile:(const u32*)(townBank+townHardwareTilesOffset+p*256);
  volatile u32 *dst=HW_BG2_TILES+s*64;
  for(int i=0;i<64;i++)dst[i]=src[i];
  hwTownLoaded[s]=p;
 }
}
