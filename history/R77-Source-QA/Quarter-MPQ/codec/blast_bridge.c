#include "vendor/blast/blast.h"
#include <string.h>
struct Stream { const unsigned char *input; unsigned size,used; unsigned char *output; unsigned capacity,written; };
static unsigned get(void *arg,unsigned char **buf) { struct Stream *s=arg; if(s->used)return 0;*buf=(unsigned char *)s->input;s->used=1;return s->size; }
static int put(void *arg,unsigned char *buf,unsigned size) { struct Stream *s=arg;if(size>s->capacity-s->written)return 1;memcpy(s->output+s->written,buf,size);s->written+=size;return 0; }
int fps_explode(const void *input,unsigned size,void *output,unsigned capacity,unsigned *written) {
 struct Stream s={input,size,0,output,capacity,0};int result=blast(get,&s,put,&s,0,0);*written=s.written;return result;
}
