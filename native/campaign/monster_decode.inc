#include "sprite_bounds.h"
#define POSE_CODE ROM_CODE
#include "pose_decode.h"
#undef POSE_CODE
#include "vendor/tinf/tinf.h"
static unsigned campaignInflateFailures;
int campaignFastDecode(u8*,unsigned,const u8*,unsigned);
int campaignDecodeRows(u8*,unsigned,const u8*,unsigned);
static volatile unsigned campaignInflateFault[6];
typedef struct {u8*dest;unsigned size;const u8*source;unsigned bytes;int result;} CampaignInflateCall;
static ROM_CODE void campaignInflateWorker(void*arg){CampaignInflateCall*c=arg;c->result=tinf_uncompress(c->dest,&c->size,c->source,c->bytes);}
/* Bottom7680 bytes of connectQueue keep three shaded wall faces. The
 * upper5120 bytes are a decode stack, never overlapping cached textures. */
static ROM_CODE int campaignInflateTo(const u8*src,unsigned bytes,u8*dest,unsigned size){
 /* IRQ mode has its own IWRAM stack. Keep VBlank enabled while the
  * inflater uses the EWRAM stack: floor HBlank DMA must restart every
  * video frame, even when one decode spans several VBlanks. */
 CampaignInflateCall call={dest,size,src,bytes,0};
 if((bytes&32768)&&src[0]==33)call.result=decodePose(dest,size,src,bytes&32767);
 else if(bytes&32768)call.result=src[0]==32?campaignDecodeRows(dest,size,src,bytes&32767):campaignFastDecode(dest,size,src,bytes&32767);
 else campaignWithStack(campaignInflateWorker,&call,(u8*)connectQueue+sizeof connectQueue);
 if(call.result!=TINF_OK||call.size!=size){for(unsigned i=0;i<size;i++)dest[i]=255;campaignInflateFailures++;campaignInflateFault[0]=(unsigned)src;campaignInflateFault[1]=bytes;campaignInflateFault[2]=(unsigned)dest;campaignInflateFault[3]=size;campaignInflateFault[4]=call.size;campaignInflateFault[5]=call.result;return 0;}
 return 1;
}
/* Native BG0 is copied to VRAM at VBlank; one software page is sufficient
 * if writers wait for the outstanding copy. The second page is a persistent
 * 37.5 KiB decoded-frame arena, never displayed or repainted by the HUD.
 * Another 8 KiB of EWRAM extends the cache without crossing either arena. */
enum { CAMPAIGN_CACHE_BYTES=38400, CAMPAIGN_CACHE_EXTRA=8192, CAMPAIGN_CACHE_TOTAL=CAMPAIGN_CACHE_BYTES+CAMPAIGN_CACHE_EXTRA, CAMPAIGN_CACHE_ENTRIES=64 };
static u8 campaignExtraImages[CAMPAIGN_CACHE_EXTRA] __attribute__((aligned(4)));
/* Logical offsets span two physical arenas; an image never crosses them. */
static ROM_CODE unsigned campaignCacheFit(unsigned at,unsigned length){
 if(at<CAMPAIGN_CACHE_BYTES&&at+length>CAMPAIGN_CACHE_BYTES)at=CAMPAIGN_CACHE_BYTES;
 if(at>=CAMPAIGN_CACHE_BYTES&&(length>CAMPAIGN_CACHE_EXTRA||at+length>CAMPAIGN_CACHE_TOTAL))at=0;
 return at;
}
static ROM_CODE u8*campaignCachePointer(unsigned at){return at<CAMPAIGN_CACHE_BYTES?(u8*)hwPages[1]+at:campaignExtraImages+(at-CAMPAIGN_CACHE_BYTES);}
typedef struct {const u8*source;u16 offset,size,tag,escape,width,length;} CampaignImageEntry;
static CampaignImageEntry campaignImages[CAMPAIGN_CACHE_ENTRIES];
static u8 campaignPinned[CAMPAIGN_CACHE_ENTRIES];
static unsigned campaignPinActive,campaignPinFallbacks,campaignPinSkips;
/* The pinned intervals never overlap. Store their slot indices in address
 * order so that an unsuccessful allocation examines each interval once
 * per pass, even when a dozen poses have filled the arena. */
static u8 pinOrder[CAMPAIGN_CACHE_ENTRIES];
static unsigned pinCount;
static ROM_CODE void pinImage(unsigned i){
 if(campaignPinned[i])return;
 unsigned at=campaignImages[i].offset,j=pinCount++;
 while(j&&campaignImages[pinOrder[j-1]].offset>at){pinOrder[j]=pinOrder[j-1];--j;}
 pinOrder[j]=i;campaignPinned[i]=1;
}
static ROM_CODE void unpinImage(unsigned i){
 if(!campaignPinned[i])return;
 campaignPinned[i]=0;
 for(unsigned j=0;j<pinCount;j++)if(pinOrder[j]==i){
  --pinCount;
  for(;j<pinCount;j++)pinOrder[j]=pinOrder[j+1];
  break;
 }
}
static ROM_CODE void campaignBeginPins(void){
 pinCount=0;
 for(unsigned i=0;i<CAMPAIGN_CACHE_ENTRIES;i++)campaignPinned[i]=0;
 campaignPinActive=1;
}
/* A zero frame byte count points at independent 32-row descriptors. */
enum { CAMPAIGN_STRIP_ROWS=32 };
typedef struct {u32 offset;u16 bytes,rows;} CampaignStrip;
static ROM_CODE void campaignPinFrame(const MonsterFrame*f,unsigned first,unsigned last){
 const u8*source=monsterPixels+f->offset;
 if(campaignFrameBytes[f-monsterFrames]){
  if((campaignFrameBytes[f-monsterFrames]&32768)&&source[0]==32)return;
  for(unsigned i=0;i<CAMPAIGN_CACHE_ENTRIES;i++)if(campaignImages[i].source==source&&!campaignImages[i].tag)pinImage(i);
 }else{
  const CampaignStrip*strips=(const CampaignStrip*)source;
  for(unsigned band=first/32;band<=last/32;band++){
   const u8*p=monsterPixels+strips[band].offset;
   for(unsigned i=0;i<CAMPAIGN_CACHE_ENTRIES;i++)if(campaignImages[i].source==p&&!campaignImages[i].tag)pinImage(i);
  }
 }
}
static ROM_CODE void campaignEndPins(void){campaignPinActive=0;}

static unsigned campaignImageCursor,campaignCacheHits,campaignCacheMisses,campaignCacheWarm;
static ROM_CODE void campaignResetImages(void){
 for(unsigned i=0;i<CAMPAIGN_CACHE_ENTRIES;i++)campaignImages[i].source=0;
 campaignImageCursor=campaignCacheWarm=campaignPinActive=0;
}
static ROM_CODE u8*campaignImage(const u8*src,unsigned bytes,unsigned size,unsigned tag,unsigned escape,unsigned width){
 for(unsigned i=0;i<CAMPAIGN_CACHE_ENTRIES;i++){
  CampaignImageEntry*e=&campaignImages[i];
  if(e->source==src&&e->size==size&&e->tag==tag&&e->escape==escape&&e->width==width){campaignCacheHits++;if(campaignPinActive)pinImage(i);return campaignCachePointer(e->offset);}
 }
 campaignCacheMisses++;
 /* All generated banks are checked against this bound by the codec tests. */
 if(size>CAMPAIGN_CACHE_BYTES){campaignInflateFailures++;return (u8*)hwPages[1];}
 unsigned length=((size+1)&~1u)+(width?2*(size/width):0);length=(length+3)&~3u;
 if(length>CAMPAIGN_CACHE_BYTES){campaignInflateFailures++;return (u8*)hwPages[1];}
 unsigned at=campaignCacheFit(campaignImageCursor,length);
 unsigned original=at;
 if(campaignPinActive&&pinCount){
  for(unsigned pass=0;pass<2;pass++){
   unsigned wrapped=0;
   for(unsigned j=0;j<pinCount;j++){
    const CampaignImageEntry*e=&campaignImages[pinOrder[j]];
    if(e->offset>=at+length)break;
    unsigned end=e->offset+e->length;
    if(end<=at)continue;
    campaignPinSkips++;
    at=campaignCacheFit(end,length);
    if(!at){wrapped=1;break;}
   }
   if(!wrapped)break;
   if(pass){at=original;campaignPinFallbacks++;}
  }
 }
 unsigned slot=CAMPAIGN_CACHE_ENTRIES;
 for(unsigned i=0;i<CAMPAIGN_CACHE_ENTRIES;i++){
  CampaignImageEntry*e=&campaignImages[i];
  if(e->source&&at<e->offset+e->length&&e->offset<at+length){if(campaignPinActive)unpinImage(i);e->source=0;}
  if(!e->source)slot=i;
 }
 if(slot==CAMPAIGN_CACHE_ENTRIES){
  for(unsigned i=0;i<CAMPAIGN_CACHE_ENTRIES;i++)if(!campaignPinActive||!campaignPinned[i]){slot=i;break;}
  if(slot==CAMPAIGN_CACHE_ENTRIES){slot=0;campaignPinFallbacks++;}
 }
 if(campaignPinActive&&campaignPinned[slot])unpinImage(slot);
 u8*dest=campaignCachePointer(at);
 if(!campaignInflateTo(src,bytes,dest,size))return dest;
 if(tag){const u8*lut=campaignMonsterLut[tag-1];for(unsigned i=0;i<size;i++)if(dest[i]!=255)dest[i]=lut[dest[i]==escape?255:dest[i]];}
 if(width){
  u16*rows=(u16*)(dest+((size+1)&~1u));
  campaignBuildBounds(dest,width,size/width,rows);
 }
 campaignImages[slot]=(CampaignImageEntry){src,at,size,tag,escape,width,length};if(campaignPinActive)pinImage(slot);campaignImageCursor=at+length;
 return dest;
}
static ROM_CODE u8*campaignDecodeImage(const u8*src,unsigned bytes,unsigned size){return campaignImage(src,bytes,size,0,255,0);}
static unsigned campaignStripRequests,campaignStripBytes;
static ROM_CODE const u8*monsterStripImage(const MonsterFrame*sp,unsigned band){
 const CampaignStrip*strip=(const CampaignStrip*)(monsterPixels+sp->offset)+band;
 campaignStripRequests++;campaignStripBytes+=sp->w*strip->rows;
 return campaignImage(monsterPixels+strip->offset,strip->bytes,((sp->w*strip->rows+1)&~1u)+2*strip->rows,0,255,0);
}
static ROM_CODE const u8*monsterRawImage(const MonsterFrame*sp){
 unsigned index=sp-monsterFrames;
 unsigned size=sp->w*sp->h;
 if(campaignFrameBytes[index]&32768)size=((size+1)&~1u)+2*sp->h;
 return campaignImage(monsterPixels+sp->offset,campaignFrameBytes[index],size,0,255,0);
}
static ROM_CODE const u8*monsterImage(const MonsterFrame*sp,unsigned kind){
 unsigned index=sp-monsterFrames;
 unsigned size=sp->w*sp->h;
 if(campaignFrameBytes[index]&32768)size=((size+1)&~1u)+2*sp->h;
 return campaignImage(monsterPixels+sp->offset,campaignFrameBytes[index],size,kind>=6?kind+1:0,campaignFrameEscape[index],0);
}
#include "ranged_codec.h"
static ROM_CODE const u8*rangedImage(const RangedFrame*sp){
 unsigned index=sp-rangedFrames;
 return campaignDecodeImage(rangedPixels+campaignRangedOffsets[index],campaignRangedSizes[index],sp->w*sp->h);
}

#if CAMPAIGN_CODEC_TEST
volatile unsigned campaignCodecDone,campaignCodecIndex,campaignCodecPhase;
static ROM_CODE void campaignTestCodec(void){
 for(unsigned phase=0;phase<3;phase++)for(unsigned i=0;i<sizeof campaignWallSizes/sizeof campaignWallSizes[0];i++){
  campaignCodecPhase=phase;campaignCodecIndex=i;
  u8*out=phase?(u8*)connectQueue+(phase-1)*5120:(u8*)hwPages[0];
  if(campaignWallSizes[i]){if(!campaignInflateTo(campaignWallPixels+campaignWallOffsets[i],campaignWallSizes[i],out,2560)){campaignCodecDone=2;return;}}else for(unsigned j=0;j<2560;j++)out[j]=campaignWallPixels[campaignWallOffsets[i]+j];
 }
 campaignCodecDone=1;
}
#endif
