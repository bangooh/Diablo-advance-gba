"""Run the port's text and inventory importers inside the private staging area."""
import os
import shutil
import subprocess
import sys
from restore import HERE

def build(root, mpq):
    port = root.parent/'diablo-gba-reference/game-source'
    shutil.copytree(HERE/'interface', port, dirs_exist_ok=True)
    env = dict(os.environ, PYTHONPATH=str(root/'tools'))
    out = root/'campaign/port_items/generated'
    out.mkdir(exist_ok=True,parents=True)
    def run(tool,*args):
        subprocess.run([sys.executable,'-B',tool,*args],cwd=port,env=env,check=True)
    run('tools/stage53_dialogue_catalog.py')
    run('tools/pack_town_dialogue_font.py')
    run('tools/inventory.py',mpq)
    for f in ('icons.h','dialogue_text.inc','town_dialogue.h','town_dialogue_font.h'):
        shutil.copyfile(port/'generated'/f,out/f)
    run(root/'tools/campaign/build_port_ui.py',mpq,'--art-only')
