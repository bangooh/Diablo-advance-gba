"""Exercise the actual split-arena image allocator with pins and evictions."""
from pathlib import Path
import subprocess
r=Path(__file__).resolve().parents[2];s=(r/'campaign/monster_decode.inc').read_text()
body=s[s.index('enum { CAMPAIGN_CACHE_BYTES'):s.index('/* A zero frame')]+s[s.index('static ROM_CODE void campaignEndPins'):s.index('static ROM_CODE u8*campaignDecodeImage')]
prefix=r'''
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <assert.h>
typedef uint8_t u8;typedef uint16_t u16;
#define ROM_CODE
static u8 hwPages[2][38400],campaignMonsterLut[128][256];
static unsigned campaignInflateFailures;
static int campaignInflateTo(const u8*src,unsigned bytes,u8*dest,unsigned size){memcpy(dest,src,size);return 1;}
static void campaignBuildBounds(const u8*s,unsigned w,unsigned h,u16*b){for(unsigned i=0;i<h;i++)b[i]=0;}
'''
suffix=r'''
static u8 sources[100][16384];static unsigned sizes[100];
static unsigned rng=12345;static unsigned next(void){rng=rng*1664525+1013904223;return rng;}
int main(void){
 for(int i=0;i<100;i++){sizes[i]=4+(next()%4095)*4;for(unsigned j=0;j<sizes[i];j++)sources[i][j]=(i*13+j*17)%251;}
 campaignResetImages();unsigned extra=0;
 for(unsigned trial=0;trial<5000;trial++){
  campaignBeginPins();for(unsigned j=0;j<CAMPAIGN_CACHE_ENTRIES;j++)campaignPinned[j]=next()%3==0;
  unsigned i=next()%100;u8*p=campaignImage(sources[i],1,sizes[i],0,255,0);assert(!memcmp(p,sources[i],sizes[i]));
  for(unsigned j=0;j<CAMPAIGN_CACHE_ENTRIES;j++){
   CampaignImageEntry*e=&campaignImages[j];if(!e->source)continue;
   assert(e->offset+e->length<=CAMPAIGN_CACHE_TOTAL);
   assert(e->offset>=CAMPAIGN_CACHE_BYTES||e->offset+e->length<=CAMPAIGN_CACHE_BYTES);
   assert(!memcmp(campaignCachePointer(e->offset),e->source,e->size));if(e->offset>=CAMPAIGN_CACHE_BYTES)extra++;
  }
  campaignEndPins();if(trial%113==0)campaignResetImages();
 }
 assert(extra>0&&!campaignInflateFailures);printf("PASS 5000 cache operations; %u extra-arena residents checked\n",extra);return 0;
}
'''
out=r/'build/combat-fast-test';p=out/'cache_test.c';p.write_text(prefix+body+suffix)
subprocess.run(['cc','-O2','-fsanitize=undefined','-fno-sanitize-recover=all',str(p),'-o',str(out/'cache_test')],check=True);subprocess.run([str(out/'cache_test')],check=True)
