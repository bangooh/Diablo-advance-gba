from pad import *
import shutil
p='Quarter-R27-Warrior-F04.sav'
shutil.copy('Quarter-R25-Warrior-F04.sav',p)
begin('q27door',p);seq(Path('p27/four.keys').read_text());print(info(),rd(0x37700));core.stop()
begin('q27fresh',p);seq(load);print(info(),rd(0x37700));pic('door');assert rd(0x29a98)==3 and rd(0x28a48)==25 and rd(0x37700)==3058
seq('14:8 24 14:20 48');pic('stats');core.stop()
