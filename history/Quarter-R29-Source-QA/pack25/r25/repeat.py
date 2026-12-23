from pad import *
import shutil
p='Quarter-R25-Warrior-F04.sav'
shutil.copy('Quarter-R24-Warrior-F03.sav',p)
begin('r25f4',p);seq(Path('r25/pass19').read_text());print(info());pic('enter');assert rd(0x29a98)==3 and rd(0x28a48)>0
seq(save);pic('saved');core.stop()
begin('r25reload',p);seq(load);print(info());pic('reload');assert rd(0x29a98)==3 and rd(0x28a48)>0;core.stop()
