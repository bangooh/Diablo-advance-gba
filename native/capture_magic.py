from pathlib import Path
import os,shlex,subprocess
R=Path(__file__).resolve().parent
nm=os.environ.get('ARM_NM','/Applications/ArmGNUToolchain/15.3.rel1/arm-none-eabi/bin/arm-none-eabi-nm')
cc=shlex.split(os.environ.get('CC','clang'))
cflags=shlex.split(os.environ.get('MGBA_CFLAGS','-I/tmp/mgba-0.10.5/include -I/tmp/mgba-build/include'))
libs=shlex.split(os.environ.get('MGBA_LIBS','-L/tmp/mgba-build -lmgba -Wl,-rpath,/tmp/mgba-build'))
s=subprocess.check_output([nm,'-n','demo.elf'],cwd=R,text=True)
names=set('px pz fx fz yaw heading enemies rng playerClass playerHealth floorCached renderFrames magicSelected magicCasts magicMana magicMessage magicMenu magicCursor quickPage'.split());h=[]
for line in s.splitlines():
 f=line.split()
 if len(f)==3 and f[2] in names:h.append('#define S_'+f[2]+' 0x'+f[0]);names.remove(f[2])
assert not names,names
(R/'build/magic-symbols.h').write_text('\n'.join(h)+'\n')
subprocess.run([*cc,'-O2',*cflags,'magic_emulator_test.c',*libs,'-o','build/magic-emulator-test'],cwd=R,check=True)
with (R/'build/magic-emulator-test.log').open('w') as f:
 p=subprocess.Popen(['build/magic-emulator-test'],cwd=R,stdout=subprocess.PIPE,stderr=subprocess.STDOUT,text=True)
 for line in p.stdout:print(line,end='',flush=True);f.write(line);f.flush()
 assert p.wait()==0
