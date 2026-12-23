"""Refresh mGBA test symbol addresses after building both ELF files."""
from pathlib import Path
import os, re, shutil, subprocess
ROOT=Path(__file__).resolve().parent
nm=os.environ.get('ARM_NM') or shutil.which('arm-none-eabi-nm') or str(ROOT.parent/'toolchain/root/usr/bin/arm-none-eabi-nm')
for name,elf in [('door_capture.c','preview.elf'),('door_angle.c','preview.elf'),('door_collision.c','demo.elf'),('dungeon_test.c','demo.elf'),('range_bench.c','demo.elf'),('range_capture.c','preview.elf')]:
    output=subprocess.check_output([nm,str(ROOT/elf)],text=True)
    symbols={b:int(a,16) for a,t,b in (line.split() for line in output.splitlines() if len(line.split())==3)}
    path=ROOT/name
    text=re.sub(r'#define S_(\w+) 0x[0-9a-f]+',lambda m:'#define S_'+m[1]+' 0x'+format(symbols[m[1]],'08x'),path.read_text())
    path.write_text(text)
    print(name,'updated from',elf)
