#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "../../campaign/port_items/src/adapter.h"
int main(void){
 for(unsigned cls=0;cls<3;cls++)for(unsigned seed=1;seed<=16;seed++){
  Inventory bag;items_init(&bag,cls);assert(items_valid(&bag));
  for(unsigned v=0;v<VENDOR_COUNT;v++){
   SmithStock stock;smith_stock_init(&stock,seed,6);assert(vendor_valid(v,&stock));
   for(unsigned slot=0;slot<vendor_count(v,&stock);slot++){
    Item it;unsigned price;int r=vendor_quote(v,&stock,slot,&it,&price);assert(r==SHOP_OK);assert(item_valid(&it));
    Inventory before=bag;SmithStock old=stock;GameGold gold=0;
    r=vendor_buy(v,&stock,slot,&bag,&gold,1);assert(r==SHOP_NO_GOLD);assert(!memcmp(&bag,&before,sizeof bag)&&!memcmp(&stock,&old,sizeof stock)&&!gold);
    gold=2000000000;r=vendor_buy(v,&stock,slot,&bag,&gold,1);
    if(r==SHOP_OK){assert(items_valid(&bag));assert(gold==2000000000-(int)price);}else{assert(r==SHOP_NO_ROOM);assert(gold==2000000000&&!memcmp(&bag,&before,sizeof bag)&&!memcmp(&stock,&old,sizeof stock));}
   }
  }
 }
 Inventory bag;items_init(&bag,0);GameGold gold=100000;Item *weapon=&bag.items[0];item_set_durability(weapon,1);unsigned price;assert(shop_service_quote(SHOP_REPAIR,weapon,&price)==SHOP_OK);assert(shop_service(SHOP_REPAIR,0,&bag,&gold,1)==SHOP_OK);assert(item_durability(weapon)==item_max_durability(weapon));
 assert(items_add(&bag,item_create(ITEM_CAP,31)));assert(port_item_equip(&bag,1,255,255,255)==INV_OK);assert(items_valid(&bag));assert(port_item_equip(&bag,1,255,255,255)==INV_OK);assert(items_valid(&bag));
 Item magic=item_create(ITEM_FALCHION,17);item_generate_magic(&magic,20,1);assert(item_valid(&magic));assert(items_add(&bag,magic));for(unsigned i=0;i<ITEM_SLOTS;i++)if(item_unidentified(&bag.items[i])){assert(shop_service(SHOP_IDENTIFY,i,&bag,&gold,1)==SHOP_OK);assert(!item_unidentified(&bag.items[i]));}
 SmithStock premium;smith_stock_init(&premium,123,6);PremiumRows rows={0};assert(premium_refresh(&premium,&rows,12,1));assert(premium_valid(&premium,&rows));Item quote;unsigned cost;assert(premium_quote(&premium,&rows,0,&quote,&cost)==SHOP_OK);items_init(&bag,0);gold=1000000;assert(premium_buy(&premium,&rows,0,&bag,&gold,1)==SHOP_OK);assert(gold==1000000-(int)cost&&items_valid(&bag)&&premium_valid(&premium,&rows));
 items_init(&bag,2);bag.items[0].charges=1;gold=100000;assert(shop_service(SHOP_RECHARGE,0,&bag,&gold,1)==SHOP_OK);assert(bag.items[0].charges==bag.items[0].max_charges);
 puts("PASS premium refresh/purchase and staff recharge");
 puts("PASS vendor catalog, 3 classes x 16 seeds x 5 vendors, atomic no-gold/full-bag failures, repair, identify, equip/unequip");
}
