#!/usr/bin/env python3
"""Test the new policy against the existing native belt consumer and its real
potion-healing branch, extracted from the supplied source tree at test time.
Other inventory handlers are stubbed out, and no asset data is needed.
"""
from pathlib import Path
import subprocess, tempfile, sys
root=Path(sys.argv[1]).resolve()
package=Path(__file__).resolve().parents[1]
source=(root/'campaign/items_adapter.inc').read_text()
def function_prefix(signature,stop):
    start=source.index(signature)
    return source[start:source.index(stop,start)]
# Use exact existing potion logic and existing complete belt-consumption function.
potion=function_prefix('static ROM_CODE int townUseRecord(', ' if(kind>=ITEM_ELIXIR_STRENGTH')+' return 0;\n}\n'
belt=function_prefix('static ROM_CODE int townUseBelt(', '\n/* Port durability')
harness='''
#include <assert.h>
#include <stdio.h>
#include <string.h>
typedef unsigned char u8;
#define ROM_CODE
#include "item_kinds.h"
#define ITEM_EMPTY 255
#define ITEM_SLOTS 40
static int maxHP=70,maxMP=19200;
#define PLAYER_MAX_HP maxHP
#define PLAYER_MAX_MANA maxMP
static int playerHealth,magicMana,playerClass,quickPage,magicMenu;
static unsigned logicTicks;
static u8 belt[10];
enum { FIELD=0 };
typedef struct { unsigned kind; } Item;
static Item item_create(unsigned kind,unsigned seed){(void)seed;return (Item){kind};}
static unsigned item_seed(unsigned value){return value?value:1;}
'''+potion+belt+'\n#include "auto_potion.inc"\n'+'''
static void setup(unsigned h,unsigned m,int hp,int mp){
 memset(belt,0,sizeof belt);autoPotionRestore(0);autoPotionHP=h;autoPotionMP=m;playerHealth=hp;magicMana=mp;
}
int main(void){
 assert(autoPotionClamp(9)==8&&autoPotionPack(3)==3);
 for(int cls=0;cls<3;cls++){
  playerClass=cls;
  setup(8,8,7,200);belt[0]=ITEM_REJUV;belt[1]=ITEM_HEAL;belt[9]=ITEM_MANA;
  autoPotionUpdate(0);assert(playerHealth>7&&playerHealth<=70&&magicMana==200&&belt[1]==0&&belt[9]==ITEM_MANA&&belt[0]==ITEM_REJUV);
  playerHealth=70;autoPotionUpdate(16384);assert(playerHealth==70&&magicMana>200&&magicMana<=19200&&belt[9]==0&&belt[0]==ITEM_REJUV);
  playerHealth=7;magicMana=200;autoPotionUpdate(16384);assert(playerHealth>7&&magicMana>200&&belt[0]==0);
  setup(8,8,1,0);belt[0]=ITEM_FULL_REJUV;belt[4]=ITEM_FULL_HEAL;belt[8]=ITEM_FULL_MANA;
  autoPotionUpdate(0);assert(playerHealth==70&&magicMana==0&&belt[4]==0&&belt[0]==ITEM_FULL_REJUV);
  autoPotionUpdate(16384);assert(magicMana==19200&&belt[8]==0&&belt[0]==ITEM_FULL_REJUV);
  playerHealth=1;magicMana=0;autoPotionUpdate(16384);assert(playerHealth==70&&magicMana==19200&&belt[0]==0);
  setup(8,8,1,19200);belt[3]=ITEM_REJUV;belt[7]=ITEM_FULL_MANA;
  autoPotionUpdate(0);assert(playerHealth==1&&belt[3]==ITEM_REJUV&&belt[7]==ITEM_FULL_MANA);
  setup(8,8,70,0);belt[3]=ITEM_FULL_REJUV;belt[7]=ITEM_FULL_HEAL;
  autoPotionUpdate(0);assert(magicMana==0&&belt[3]==ITEM_FULL_REJUV&&belt[7]==ITEM_FULL_HEAL);
 }
 puts("PASS: real native belt consumer and recovery branch, 3 classes, 24 scenarios");
 return 0;
}
'''
with tempfile.TemporaryDirectory() as temp:
    temp=Path(temp);(temp/'adapter.c').write_text(harness)
    subprocess.run(['gcc','-std=c11','-O2','-Wall','-Wextra','-Werror','-Wno-unused-parameter','-Wno-sign-compare','-Wno-misleading-indentation','-fsanitize=undefined','-I',str(package),'-I',str(root/'campaign/port_items/generated'),str(temp/'adapter.c'),'-o',str(temp/'adapter')],check=True)
    subprocess.run([str(temp/'adapter')],check=True)
