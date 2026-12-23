/* Diagnostic build only. Timer 3 /1024 supplies a coarse cycle counter.
 * Nested counters (AI, player/monster sprites) must not be summed twice. */
enum { PROF_UPDATE,PROF_AI,PROF_FLOOR_BUILD,PROF_FLOOR_COPY,PROF_SORT,
 PROF_CORPSE,PROF_SHADOW,PROF_LIVE,PROF_PLAYER,PROF_MONSTER,PROF_HUD,
 PROF_WAIT,PROF_WALLS,PROF_PROPS,PROF_GROUND,PROF_GLOW,PROF_SCENERY,PROF_TOWN_ACTORS,PROF_HW_FLOOR,PROF_DECODE,PROF_FACADES,PROF_MAP,PROF_WALL_RASTER,PROF_SCENERY_DECODE,PROF_COUNT };
#if defined(PROFILE_TIMERS) && !defined(HOST_TEST)
static volatile unsigned profileCycles[PROF_COUNT],profileCalls[PROF_COUNT];
static volatile unsigned profileFrames,profileFloorPixels,profileFlags;
/* Timer 3 /1024 is diagnostic-only; timers 0/1 remain audio and 2 gameplay.
 * Unsigned 16-bit subtraction tolerates a wrap for phases shorter than 4s. */
static unsigned profileNow(void){return REG(0x400010c);}
static void profileInit(void){REG(0x400010e)=0;REG(0x400010c)=0;REG(0x400010e)=0x83;}
static __attribute__((section(".romtext"),noinline)) void profileEnd(int which,unsigned begin){
 unsigned delta=(u16)(profileNow()-begin);profileCycles[which]+=delta*1024;profileCalls[which]++;
}
#define PROFILE_BEGIN(name) unsigned profileBegin_##name=profileNow()
#define PROFILE_END(name) profileEnd(PROF_##name,profileBegin_##name)
#define PROFILE_FRAME() (profileFrames++)
#define PROFILE_INIT() profileInit()
#else
#define PROFILE_BEGIN(name)
#define PROFILE_END(name)
#define PROFILE_FRAME()
#define PROFILE_INIT()
#endif
