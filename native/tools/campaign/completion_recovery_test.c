/* Run against the previous HP2 ROM and the new build (ROM + symbols pairs).
 * Use mGBA's in-memory Flash throughout. Neither ROM sees the user's save. */
#define SAVE_COMPAT_HELPERS_ONLY 1
#include "save_compat_test.c"

static void unchanged(const void *original){
 void *data=copyFlash();
 assert(!memcmp(data,original,131072));
 free(data);
}
static void swapBanks(unsigned char *data){
 for(unsigned i=0;i<65536;i++){
  unsigned char tmp=data[i];data[i]=data[i+65536];data[i+65536]=tmp;
 }
}
int main(int argc,char**argv){
 assert(argc==5);mLogSetDefaultLogger(&logger);
 boot(argv[1],argv[2]);
 unsigned seed=readv("campaignSeed");
 writev("px",readv("dungeonDownX")*256+128);writev("pz",readv("dungeonDownZ")*256+128);
 writev("fx",readv("px")*256);writev("fz",readv("pz")*256);writev("floorCached",0);
 key(1);assert(!readv("inTown"));empty();
 unsigned hash=mapHash();
 writev("purse",1778);save();
 unsigned live=readv("campaignArchiveBank");
 writev("playerHealth",0);writev("purse",2078);save();
 assert(readv("campaignArchiveBank")!=live);
 unsigned char *oneDead=copyFlash();
 writev("purse",2579);save();assert(readv("campaignArchiveBank")==live);
 unsigned char *twoDead=copyFlash();
 c->deinit(c);
 for(unsigned reversed=0;reversed<2;reversed++){
  boot(argv[3],argv[4]);restoreFlash(oneDead);load();
  assert(!readv("inTown")&&readv("playerHealth")>0&&readv("purse")==1778);
  assert(mapHash()==hash&&readv("campaignSeed")==seed);
  writev("playerHealth",0);save();unchanged(oneDead);c->deinit(c);
  boot(argv[3],argv[4]);restoreFlash(twoDead);load();
  assert(readv("inTown")&&readv("playerHealth")==70&&readv("purse")==2579);
  assert(readv("campaignSeed")==seed&&(readv("campaignArchiveMask")&1));
  unchanged(twoDead);save();load();assert(readv("inTown")&&readv("purse")==2579);
  c->deinit(c);swapBanks(oneDead);swapBanks(twoDead);
 }
 free(oneDead);free(twoDead);
 puts("PASS both bank orders, older living preference, death write guard, newest all-dead rescue and explicit resave");
 return 0;
}
