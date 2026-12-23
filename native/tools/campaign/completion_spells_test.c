/* mGBA ROM regression. Arguments are ROM, symbol table and screenshot folder.
 * Supplies items and selected character stats in RAM. All book, quick-slot,
 * cast, staff, travel and save actions use the normal input paths. */
#define TRAVEL_HELPERS_ONLY 1
#include "travel_test.c"
#include <stddef.h>
#include "../../campaign/port_items/src/adapter.h"
typedef uint8_t u8;
#include "../../magic_defs.h"

enum { A=1,B=2,SELECT=4,START=8,RIGHT=16,LEFT=32,UP=64,DOWN=128,R=256,L=512 };
static unsigned slots,books,items,effects;
static const char *screens;
static unsigned byteAt(unsigned a){return c->busRead8(c,a);}
static unsigned kind(unsigned i){return byteAt(items+sizeof(Item)*i+offsetof(Item,kind));}
static unsigned charges(void){return byteAt(items+offsetof(Item,charges));}
static void bonus(int n){c->busWrite16(c,effects+offsetof(ItemEffects,spell_bonus),n);}
static void inject(unsigned flags){
 Item it={.seed=1234,.kind=ITEM_BOOK_FIRE,.flags=flags};
 for(size_t i=0;i<sizeof it;i++)c->busWrite8(c,items+sizeof it+i,((unsigned char*)&it)[i]);
}
static void start(const char*rom,unsigned cls){
 c=GBACoreCreate();assert(c->init(c));mCoreConfigInit(&c->config,"completion-spells");
 c->setVideoBuffer(c,pixels,240);assert(c->loadROM(c,VFileOpen(rom,O_RDONLY)));
 c->reset(c);rendered(2);key(START);key(A);key(A);
 for(unsigned i=0;i<cls;i++)key(DOWN);
 key(A);key(A);assert(readv("inTown")&&readv("playerClass")==cls);
 assert(byteAt(slots)==FRENZY_SLOT+cls&&readv("magicSelected")==FRENZY_SLOT+cls);
 assert(byteAt(slots+1)==255&&byteAt(slots+2)==255&&byteAt(slots+3)==255);
}
static void dungeon(void){
 int x=readv("dungeonDownX")*256+128,z=readv("dungeonDownZ")*256+128;
 writev("px",x);writev("pz",z);writev("fx",x*256);writev("fz",z*256);
 writev("floorCached",0);key(A);assert(!readv("inTown"));empty();rendered(4);
}
static void use(int staff){
 if(!readv("quickPage")){key(START);key(RIGHT);}
 assert(readv("quickPage")==2);
 if(staff){for(int i=0;i<4;i++)key(DOWN);for(int i=0;i<4;i++)key(RIGHT);}
 key(R);key(A);
}
static void leave(void){if(readv("quickPage")||readv("magicMenu"))key(START);}
static void cast(void){key(B);run(120);}

static void warrior(const char*rom){
 start(rom,0);
 writev("magicMana",64);key(START);key(SELECT);key(SELECT);key(SELECT);key(R);key(L);
 assert(readv("magicMenu")&&readv("magicMana")==64&&readv("magicLevel")==1);
 key(RIGHT);key(RIGHT);assert(readv("pickerIndex")==1);leave();
 key(START);key(R);key(DOWN);key(A);assert(byteAt(slots)==FRENZY_SLOT);screenshot(40,screens);leave();
 puts("PASS legacy picker controls removed and unlearned book assignment rejected");
 key(SELECT);assert(byteAt(slots)==ROGUE_BARRAGE_SLOT);
 key(SELECT);assert(byteAt(slots)==MEDITATION_SLOT);
 key(SELECT);assert(byteAt(slots)==FRENZY_SLOT);
 inject(SPELL_HEAL);use(0);assert(kind(1)==ITEM_BOOK_FIRE&&!byteAt(books+SPELL_HEAL));leave();
 puts("PASS class switch updates active skill and insufficient Magic preserves book");
 dungeon();writev("magicSelected",0);c->busWrite8(c,slots,0);
 writev("magicLevel",15);writev("magicMana",640);bonus(4);cast();
 assert(!readv("magicCasts")&&readv("magicMana")==640);
 c->deinit(c);puts("PASS unlearned spell blocked even at legacy level 15 plus equipment bonus");
}
static void rogue(const char*rom){
 start(rom,1);c->busWrite8(c,books+SPELL_HEAL,1);key(START);key(SELECT);key(RIGHT);key(A);leave();
 unsigned mana=readv("magicMana");writev("playerHealth",1);cast();
 assert(readv("magicCasts")==1&&readv("magicMana")==mana-7*48&&readv("playerHealth")>1);
 puts("PASS Rogue 25 percent discount retains fractional mana");
 c->deinit(c);
}
static void sorcerer(const char*rom){
 start(rom,2);assert(readv("magicMana")==4480);screenshot(41,screens);
 key(START);key(SELECT);key(RIGHT);key(A);assert(byteAt(slots)==0);screenshot(42,screens);leave();
 cast();assert(!readv("magicCasts")&&readv("magicMana")==4480);
 key(START);key(R);screenshot(43,screens);leave();
 puts("PASS Sorcerer innate Firebolt selectable but offensive casts prohibited in town");
 writev("magicMana",0);inject(SPELL_HEAL);use(0);
 assert(kind(1)==ITEM_EMPTY&&byteAt(books+SPELL_HEAL)==1&&readv("magicMana")==5*64);leave();
 inject(SPELL_HEAL);use(0);
 assert(kind(1)==ITEM_EMPTY&&byteAt(books+SPELL_HEAL)==2&&readv("magicMana")==10*64);leave();
 key(START);key(R);for(int i=0;i<4;i++)key(DOWN);key(A);assert(byteAt(slots)==1);screenshot(44,screens);leave();
 writev("playerHealth",1);cast();
 assert(readv("magicCasts")==1&&readv("magicMana")==6*64&&readv("magicCastLevel")==2&&readv("playerHealth")>1);
 puts("PASS reading restores base MP and Healing 2 works in town for 4 MP");
 inject(SPELL_FIREBOLT);use(0);assert(kind(1)==ITEM_EMPTY&&byteAt(books+SPELL_FIREBOLT)==3);leave();
 key(START);key(R);key(DOWN);key(A);leave();assert(byteAt(slots)==0);
 dungeon();assert(readv("magicSelected")==0&&byteAt(books+SPELL_FIREBOLT)==3);
 writev("magicLevel",15);writev("magicMana",4480);cast();
 assert(readv("magicCasts")==1&&readv("magicMana")==65*64&&readv("magicCastLevel")==3);
 bonus(2);cast();assert(readv("magicMana")==61*64&&readv("magicCastLevel")==5);
 bonus(-3);cast();assert(readv("magicMana")==61*64&&readv("magicCasts")==2);bonus(0);
 puts("PASS starter 2 plus book reaches 3, travel preserves slots, equipment modifies power independently");
 assert(charges()==40);use(1);run(120);
 assert(readv("magicCasts")==3&&readv("magicMana")==61*64&&charges()==39&&!byteAt(books+SPELL_CHARGED));
 inject(128|SPELL_LIGHTNING);use(0);run(120);
 assert(readv("magicCasts")==4&&readv("magicMana")==61*64&&kind(1)==ITEM_EMPTY&&!byteAt(books+SPELL_LIGHTNING));
 inject(128|SPELL_STONE);use(0);run(120);
 assert(readv("magicCasts")==4&&readv("magicMana")==61*64&&kind(1)==ITEM_BOOK_FIRE&&!readv("townPendingSlot"));
 puts("PASS staff spends one charge, scroll consumed only on effect success, neither teaches nor costs normal mana");
}

static void itemsAndCosts(void){
 unsigned usable=effects+offsetof(ItemEffects,usable),mask=byteAt(usable);
 c->busWrite8(c,usable,mask&~(1u<<EQUIP_HAND));use(1);
 assert(charges()==39&&readv("quickPage")==2&&!readv("townPendingSlot"));leave();
 c->busWrite8(c,usable,mask);
 inject(128|SPELL_LIGHTNING);key(START);key(RIGHT);key(R);
 c->setKeys(c,A);
 for(unsigned i=0;i<80&&!readv("townPendingSlot");i++)c->runFrame(c);
 assert(readv("townPendingSlot")==2);
 c->busWrite32(c,items+sizeof(Item),5678);c->setKeys(c,0);run(120);
 assert(!readv("townPendingSlot")&&kind(1)==ITEM_BOOK_FIRE&&readv("magicCasts")==4);
 puts("PASS unusable staff blocked and replacement scroll retained when source changes during casting");

 unsigned flags=effects+offsetof(ItemEffects,special_flags),max=effects+offsetof(ItemEffects,max_mana);
 c->busWrite8(c,flags,ITEM_NOMANA);cast();assert(readv("magicCasts")==4);
 c->busWrite16(c,max,0);writev("magicMana",0);writev("meditationTime",150*16384);rendered(3);
 assert(!readv("meditationTime")&&!readv("magicMana"));
 inject(128|SPELL_BLOOD_STAR);writev("magicShield",1);use(0);
 assert(kind(1)==ITEM_BOOK_FIRE&&readv("quickPage")==2);leave();
 c->busWrite8(c,flags,0);c->busWrite16(c,max,70);writev("magicMana",5*64);
 unsigned hp=readv("playerHealth");use(0);run(120);
 assert(kind(1)==ITEM_EMPTY&&!readv("magicMana")&&readv("playerHealth")==hp);
 assert(readv("magicCasts")==5);
 writev("magicShield",0);writev("magicMana",70*64);
 puts("PASS zero-MP equipment, meditation guard and shielded Blood Star scroll costs");
}

static void fullBook(void){
 unsigned learned=0,guardian=0;
 for(unsigned i=0;i<SHIELD_LOADOUT_SLOT;i++){
  unsigned id=magicList[i];if(!spell_defs[id].book)continue;
  c->busWrite8(c,books+id,15);learned++;
  if(id==SPELL_GUARDIAN)guardian=i;
 }
 assert(guardian&&learned>12);
 /* At the cap even a fully qualified reader keeps the book. */
 inject(SPELL_FIREBOLT);c->busWrite16(c,effects+offsetof(ItemEffects,stats)+2,255);use(0);
 assert(kind(1)==ITEM_BOOK_FIRE&&byteAt(books+SPELL_FIREBOLT)==15);leave();
 key(START);key(SELECT);key(R);assert(byteAt(sym(S,"activeQuickSlot"))==1);
 /* The new slot is empty. Walk left from Clear to every learned spell, then the skill. */
 assert(readv("pickerIndex")==learned+1);screenshot(45,screens);
 for(int i=SHIELD_LOADOUT_SLOT-1;i>=0;i--){
  if(!spell_defs[magicList[i]].book)continue;
  key(LEFT);key(A);assert(byteAt(slots+1)==i&&readv("magicSelected")==i);
  if(i==(int)guardian)screenshot(46,screens);
 }
 key(LEFT);key(A);assert(byteAt(slots+1)==MEDITATION_SLOT);
 key(L);assert(readv("magicSelected")==0);leave();
 key(START);key(R);key(R);key(R);key(UP);key(A);
 assert(readv("spellPage")==2&&readv("spellRow")==6);
 assert(byteAt(slots)==guardian&&readv("magicSelected")==guardian);screenshot(47,screens);
 key(SELECT);assert(readv("magicSelected")==MEDITATION_SLOT);
 for(unsigned i=0;i<3;i++)key(SELECT);
 assert(readv("magicSelected")==guardian);leave();
 printf("PASS all %u learnable spells in picker, class skill, level cap, Guardian on page 3 and four slot changes\n",learned);

 /* Simulate an old snapshot with a foreign skill, a debug slot and an out-of-range slot. */
 c->busWrite8(c,slots+1,FRENZY_SLOT);c->busWrite8(c,slots+2,BLOCK_TEST_SLOT);c->busWrite8(c,slots+3,254);
 key(START);key(UP);key(A);run(600);
 c->busWrite8(c,books+SPELL_GUARDIAN,0);writev("magicSelected",0);writev("magicLevel",15);
 writev("quickPage",8);writev("confirmAction",3);key(A);run(100);
 assert(byteAt(books+SPELL_GUARDIAN)==15&&readv("magicSelected")==guardian&&readv("magicLevel")==1);
 assert(byteAt(slots+1)==MEDITATION_SLOT&&byteAt(slots+2)==255&&byteAt(slots+3)==255);
 puts("PASS learned levels and Guardian survive Flash, legacy and invalid slots sanitized");
}
int main(int argc,char**argv){
 assert(argc==4);setbuf(stdout,NULL);S=argv[2];screens=argv[3];mLogSetDefaultLogger(&logger);
 slots=sym(S,"quickSlots");books=sym(S,"townBookLevels");items=sym(S,"townInventory");effects=sym(S,"townEffects");
 warrior(argv[1]);rogue(argv[1]);sorcerer(argv[1]);itemsAndCosts();fullBook();
 assert(!readv("campaignInflateFailures"));c->deinit(c);return 0;
}
