#!/usr/bin/env python3
"""Apply only the Auto Potion feature to the matching campaign-native source tree.
Checks all anchors before writing anything; no assets or ROM are read or changed.
"""
from pathlib import Path
import argparse
import sys

HERE=Path(__file__).resolve().parent
EDITS={
    'expedition.inc': [
        ('#include "campaign/items_adapter.inc"', '#include "campaign/items_adapter.inc"\n#include "auto_potion.inc"'),
        ('static ROM_CODE void resetExpedition(void){', 'static ROM_CODE void resetExpedition(void){\n autoPotionCooldown=0;'),
    ],
    'main.c': [
        ('  advanceMeditation(dt);\n  return;', '  advanceMeditation(dt);\n  autoPotionUpdate(dt);\n  return;'),
        (' advanceMeditation(dt);\n}\n#include "panel.inc"', ' advanceMeditation(dt);\n autoPotionUpdate(dt);\n}\n#include "panel.inc"'),
    ],
    'system_ui.inc': [
        ('"D-pad Rotation","Previous Menu"', '"D-pad Rotation","HP Potion Below","MP Potion Below","Previous Menu"'),
        ('}else if(menuCursor==3)dpadRotation=(dpadRotation+amount+3)%3;', '}else if(menuCursor==3)dpadRotation=(dpadRotation+amount+3)%3;\n  else if(menuCursor==4)autoPotionHP=autoPotionClamp((int)autoPotionHP+amount);\n  else if(menuCursor==5)autoPotionMP=autoPotionClamp((int)autoPotionMP+amount);'),
        ('int y=46+i*15;', 'int y=30+i*15;'),
        ('  if(i==3){unsigned n=0;while(rotation[dpadRotation][n])n++;uiTinyText(210-(n*4-1),y+1,rotation[dpadRotation],UI_GOLD);}',
         '  if(i==3){unsigned n=0;while(rotation[dpadRotation][n])n++;uiTinyText(210-(n*4-1),y+1,rotation[dpadRotation],UI_GOLD);}\n  if(i==4||i==5){\n   static const char *const levels[]={"Off","10%","20%","30%","40%","50%","60%","70%","80%"};\n   unsigned level=i==4?autoPotionHP:autoPotionMP;\n   uiText(181,y,levels[level<=AUTO_POTION_LEVEL_MAX?level:0],UI_GOLD,UI_SHADOW);\n  }'),
        ('activeQuickSlot,confirmAction,systemBrightness,dpadRotation,musicVolume,soundVolume,', 'activeQuickSlot,confirmAction,systemBrightness,dpadRotation,musicVolume,soundVolume,autoPotionHP,autoPotionMP,'),
    ],
    'system_save.inc': [
        ('s->townItems.reserved=campaignWaterQuestState&3;', 's->townItems.reserved=autoPotionPack(campaignWaterQuestState);'),
        ('campaignWaterQuestState=s->townItems.reserved&3;', 'campaignWaterQuestState=s->townItems.reserved&3;autoPotionRestore(s->townItems.reserved);'),
    ]
}

def apply(root, dry_run=False):
    root=Path(root)
    target=root/'auto_potion.inc'
    if target.exists():
        raise ValueError(f'{target}: already exists; refusing to overwrite')
    # Confirm actual item model and ten-slot belt adapter rather than patching the old two-counter engine.
    required={
        'expedition.inc': ('static u8 belt[10];',),
        'campaign/items_adapter.inc': ('townUseBelt(unsigned slot)', 'ITEM_FULL_HEAL', 'ITEM_FULL_MANA', 'ITEM_FULL_REJUV'),
        'system_save.inc': ('u16 reserved;', 's->townItems.reserved=campaignWaterQuestState&3;'),
    }
    for name, patterns in required.items():
        source=(root/name).read_text()
        for pattern in patterns:
            if pattern not in source:
                raise ValueError(f'{name}: incompatible baseline: {pattern}')
    edited={}
    for name,pairs in EDITS.items():
        source=(root/name).read_text()
        for old,new in pairs:
            if source.count(old)!=1:
                raise ValueError(f'{name}: expected 1 anchor, found {source.count(old)}: {old[:100]!r}')
            source=source.replace(old,new,1)
        edited[root/name]=source
    edited[target]=(HERE/'auto_potion.inc').read_text()
    if not dry_run:
        for path,source in edited.items():path.write_text(source)
    print(('CHECKED' if dry_run else 'APPLIED') + ': ' + ', '.join(str(p.relative_to(root)) for p in edited))

if __name__=='__main__':
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('source_tree',type=Path)
    parser.add_argument('--check',action='store_true')
    args=parser.parse_args()
    try:apply(args.source_tree,args.check)
    except (ValueError,OSError) as exc:
        sys.exit(str(exc))
