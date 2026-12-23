"""Isolated reproduction test for the R71Font -> R74 compiler boundary."""
from pathlib import Path
import tempfile, zipfile, shutil, subprocess, argparse
from restore import check
p=argparse.ArgumentParser(description=__doc__)
p.add_argument('source_zip',type=Path)
p.add_argument('font_rom',type=Path)
a=p.parse_args()
check(a.source_zip,'fdab3fc36195a379c13e1380c12f8d1b7f9e8bb24e5f6ddb1df6837863116726')
check(a.font_rom,'10cd8c0cf2201b38e353de1773f3761519a3e56ce9116223dd0933d4d4864524')
print('Compiler:',subprocess.check_output(['arm-none-eabi-gcc','-dumpfullversion'],text=True).strip(),flush=True)
with tempfile.TemporaryDirectory() as tmp:
    root=Path(tmp)
    with zipfile.ZipFile(a.source_zip) as z:
        for name in 'build.sh patch.py layout.ld hook.s minimap.c cursor.c gold.c world.c ui.c skills.c drops.c'.split():
            (root/name).write_bytes(z.read(name))
    shutil.copyfile(a.font_rom,root/'QR71Font.gba')
    subprocess.run(['bash','build.sh'],cwd=root,check=True)
    check(root/'QR74.gba','3c3779e2d68715d82e64f96b61541d2635807064d8ebb3031b5a666b4987688a')
