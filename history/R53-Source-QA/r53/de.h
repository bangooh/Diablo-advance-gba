// Quarter R49 FLASH1M transport adapted from RED6.
typedef unsigned char B;
typedef unsigned short H;
typedef unsigned int U;
typedef volatile B V;
#define M16(x) (*(volatile H*)(x))
#define M32(x) (*(volatile U*)(x))
#define IO(x) M16(0x04000000u+(x))
#define BUS ((V*)0x0e000000u)
#define STATUS M32(0x02030b00u)
#define DEVICE M32(0x02030b04u)
#define NOC __attribute__((noinline))
#define FAR __attribute__((long_call))
#define KSIZE 92
typedef union { U u[KSIZE/4]; B b[KSIZE]; } Kernel;
#define ACTIVE (*(Kernel *volatile *)0x02030b08u)
typedef struct { H ctl,reload; } Saved;
#define ONE ((B(*)(V*))(ACTIVE->b+1))
#define COPY ((void(*)(V*,B*,U))(ACTIVE->b+5))
#define COMPARE ((U(*)(V*,const B*,U))(ACTIVE->b+25))
#define FNV ((U(*)(const volatile B*,U,U))(ACTIVE->b+57))
extern const U kimage[];
extern void FAR select_bank(U b);
extern int FAR start_io(Saved *s);
extern void FAR end_io(Saved *s);
extern int FAR store_sector(U s,const B*buf);
