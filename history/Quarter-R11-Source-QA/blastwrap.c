#include "blast.h"
#include <string.h>
typedef struct {unsigned char *out;int size;} Block;
static unsigned rd(void *v,unsigned char **p){return 0;}
static int wr(void *v,unsigned char *p,unsigned n){Block *b=v;if(n+b->size>65536)return 1;memcpy(b->out+b->size,p,n);b->size+=n;return 0;}
int expand(unsigned char *p,unsigned n,unsigned char *dest){Block b={dest,0};int e=blast(rd,0,wr,&b,&n,&p);return e?-1:b.size;}
