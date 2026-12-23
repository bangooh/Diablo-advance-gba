#define TRAVEL_HELPERS_ONLY 1
#include "travel_test.c"
static void boot(const char*rom,const char*symbols){S=symbols;c=GBACoreCreate();assert(c->init(c));mCoreConfigInit(&c->config,"save-compat");c->setVideoBuffer(c,pixels,240);assert(c->loadROM(c,VFileOpen(rom,O_RDONLY)));c->reset(c);rendered(2);key(8);for(unsigned i=0;i<4;i++)key(1);}
static void save(void){writev("quickPage",5);writev("menuCursor",0);key(1);run(100);assert(readv("campaignArchiveBank"));}
static void load(void){writev("quickPage",8);writev("confirmAction",3);key(1);rendered(2);}
static void selectBank(unsigned bank){c->busWrite8(c,0x0e005555,0xaa);c->busWrite8(c,0x0e002aaa,0x55);c->busWrite8(c,0x0e005555,0xb0);c->busWrite8(c,0x0e000000,bank);}
static void*copyFlash(void){unsigned char*p=malloc(131072);assert(p);for(unsigned bank=0;bank<2;bank++){selectBank(bank);for(unsigned i=0;i<65536;i++)p[bank*65536+i]=c->busRead8(c,0x0e000000+i);}selectBank(0);return p;}
static void restoreFlash(const void*data){save();c->busWrite8(c,0x0e005555,0xaa);c->busWrite8(c,0x0e002aaa,0x55);c->busWrite8(c,0x0e005555,0x80);c->busWrite8(c,0x0e005555,0xaa);c->busWrite8(c,0x0e002aaa,0x55);c->busWrite8(c,0x0e005555,0x10);run(5);const unsigned char*p=data;for(unsigned bank=0;bank<2;bank++){selectBank(bank);for(unsigned i=0;i<65536;i++)if(p[bank*65536+i]!=255){c->busWrite8(c,0x0e005555,0xaa);c->busWrite8(c,0x0e002aaa,0x55);c->busWrite8(c,0x0e005555,0xa0);c->busWrite8(c,0x0e000000+i,p[bank*65536+i]);}}selectBank(0);run(5);}
#ifndef SAVE_COMPAT_HELPERS_ONLY
int main(int argc,char**argv){
 assert(argc==5);mLogSetDefaultLogger(&logger);boot(argv[1],argv[2]);
 writev("px",readv("dungeonDownX")*256+128);writev("pz",readv("dungeonDownZ")*256+128);writev("fx",readv("px")*256);writev("fz",readv("pz")*256);writev("floorCached",0);key(1);assert(!readv("inTown"));empty();writev("kills",777);save();unsigned hash=mapHash();void*data=copyFlash();c->deinit(c);
 boot(argv[3],argv[4]);restoreFlash(data);void*verify=copyFlash();assert(!memcmp(data,verify,131072));free(verify);free(data);load();fprintf(stderr,"town%u floor%u kills%u hash%x expected%x mask%x page%u\n",readv("inTown"),readv("dungeonFloorNumber"),readv("kills"),mapHash(),hash,readv("campaignArchiveMask"),readv("quickPage"));assert(!readv("inTown")&&readv("dungeonFloorNumber")==0&&readv("kills")==777&&mapHash()==hash&&(readv("campaignArchiveMask")&1));puts("PASS previous region-combat Flash save loads in region-decode ROM");
 writev("kills",778);save();data=copyFlash();c->deinit(c);
 boot(argv[1],argv[2]);restoreFlash(data);free(data);load();assert(!readv("inTown")&&readv("kills")==778&&mapHash()==hash&&(readv("campaignArchiveMask")&1));puts("PASS region-decode Flash save loads back in region-combat ROM");c->deinit(c);
}
#endif
