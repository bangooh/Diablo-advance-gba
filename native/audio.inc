/* Cathedral PCM on the GBA's Direct Sound FIFOs. FIFO A streams music;
 * FIFO B plays event clips. Timer 0 clocks both, Timer 1 wraps music, and
 * Timer 2 remains the game clock. */
#include "audio_assets.h"
static unsigned musicVolume FAST_DATA=5,soundVolume FAST_DATA=5;
enum { AUDIO_COMBAT, AUDIO_WORLD };
#ifdef HOST_TEST
static void audioPlay(int sample,int channel){(void)sample;(void)channel;}
#else
enum { AUDIO_MUSIC_IRQ=1<<4, AUDIO_RESET_A=1<<11, AUDIO_RESET_B=1<<15 };
#define AUDIO_REG32(a) (*(volatile unsigned*)(a))
static volatile unsigned audioMusicPos,audioIrqs,audioCueCount;
static unsigned musicBlock;
static u16 effectStarted,effectDuration;
static int audioStarted;

static u16 audioControl(void){
 return (musicVolume?0x0300:0)|(soundVolume?0x3000:0)
      |(musicVolume>5?4:0)|(soundVolume>5?8:0);
}
static ROM_CODE void audioApplyLevels(void){
 if(audioStarted)REG(0x04000082)=audioControl();
}
static void audioQueue(const signed char *data,unsigned fifo,unsigned dma){
 /* The ROM bank aligns each PCM segment and supplies silence after it. */
 const unsigned *words=(const unsigned*)data;
 for(int i=0;i<8;i++)AUDIO_REG32(fifo)=words[i];
 AUDIO_REG32(dma)=(unsigned)(data+32);
 AUDIO_REG32(dma+4)=fifo;
 AUDIO_REG32(dma+8)=0xb6400004;
}
static void audioMusicTimer(void){
 unsigned remaining=audioSamples[AUDIO_DUNGEON].length-audioMusicPos;
 musicBlock=remaining>65520?65520:remaining;
 REG(0x04000104)=(u16)(0-musicBlock);
 REG(0x04000106)=0xc4;
}
static ROM_CODE void audioIrq(void){
 if(!(REG(0x04000202)&AUDIO_MUSIC_IRQ))return;
 REG(0x04000202)=AUDIO_MUSIC_IRQ;
 REG(0x03007ff8)|=AUDIO_MUSIC_IRQ;
 REG(0x04000106)=0;
 audioIrqs++;
 audioMusicPos+=musicBlock;
 if(audioMusicPos>=audioSamples[AUDIO_DUNGEON].length){
  REG(0x04000102)=0;
  AUDIO_REG32(0x040000c4)=0;
  REG(0x04000082)=audioControl()|AUDIO_RESET_A;
  audioMusicPos=0;
  audioQueue(audioPcm+audioSamples[AUDIO_DUNGEON].offset,0x040000a0,0x040000bc);
  REG(0x04000100)=0xf555;REG(0x04000102)=0x80;
 }
 audioMusicTimer();
}
/* One handler for every IRQ: VBlank performs a requested page flip. */
static ROM_CODE void gameIrq(void){
 if(REG(0x04000202)&1){
  REG(0x04000202)=1;REG(0x03007ff8)|=1;
#if HW_FLOOR
  if(flipPending){hwFlip(flipDisplay&1,flipDisplay>>1);flipPending=0;}
  else hwVBlank();
#else
  if(flipPending){REG(0x4000000)=flipDisplay;flipPending=0;}
#endif
 }
 audioIrq();
}
static ROM_CODE void audioPlay(int sample,int channel){
 (void)channel;
 if(!audioStarted||!soundVolume)return;
 u16 ime=REG(0x04000208);REG(0x04000208)=0;
 AUDIO_REG32(0x040000d0)=0;
 REG(0x04000082)=audioControl()|AUDIO_RESET_B;
 audioQueue(audioPcm+audioSamples[sample].offset,0x040000a4,0x040000c8);
 effectStarted=REG(0x04000108);
 effectDuration=(audioSamples[sample].length*8+2)/3;
 audioCueCount++;
 REG(0x04000208)=ime;
}
static ROM_CODE void audioUpdate(void){
 if(effectDuration&&(u16)(REG(0x04000108)-effectStarted)>=effectDuration){
  AUDIO_REG32(0x040000d0)=0;effectDuration=0;
 }
}
static ROM_CODE void audioSuspend(void){
 if(!audioStarted)return;
 if(musicBlock){
  unsigned elapsed=(u16)(REG(0x04000104)+(u16)musicBlock);
  if(REG(0x04000202)&AUDIO_MUSIC_IRQ)elapsed+=musicBlock;
  unsigned length=audioSamples[AUDIO_DUNGEON].length;
  unsigned position=audioMusicPos+elapsed;
  if(position>=length)position-=length;
  audioMusicPos=position&~3u;
 }
 REG(0x04000102)=0;REG(0x04000106)=0;
 AUDIO_REG32(0x040000c4)=0;AUDIO_REG32(0x040000d0)=0;
 effectDuration=0;musicBlock=0;
 REG(0x04000082)=audioControl()|AUDIO_RESET_A|AUDIO_RESET_B;
 REG(0x04000202)=AUDIO_MUSIC_IRQ;
}
static ROM_CODE void audioResume(void){
 if(!audioStarted)return;
 audioQueue(audioPcm+audioSamples[AUDIO_DUNGEON].offset+audioMusicPos,0x040000a0,0x040000bc);
 REG(0x04000100)=0xf555;audioMusicTimer();REG(0x04000102)=0x80;
}
static ROM_CODE void audioInit(void){
 REG(0x04000208)=0;
 *(void (**)(void))0x03007ffc=gameIrq;
 REG(0x04000084)=0x0080;
 audioStarted=1;
 audioSuspend();
 REG(0x04000200)|=AUDIO_MUSIC_IRQ;
 audioResume();
 REG(0x04000208)=1;
}
#endif
