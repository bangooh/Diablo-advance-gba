"""Stage the user's frontend and original town artwork in a private build tree."""
import shutil
import subprocess
import sys
from restore import HERE, check

def build(root, mpq):
    src = HERE/'town'
    tools = root/'tools/campaign'
    tools.mkdir(exist_ok=True)
    for f in (HERE.parent/'native/tools/campaign').iterdir():
        if f.suffix in ('.py','.c','.h'):
            shutil.copyfile(f,tools/f.name)
    (root/'build').mkdir(exist_ok=True)
    (root/'campaign').mkdir(exist_ok=True)
    port = root.parent/'diablo-gba-reference/game-source'
    shutil.copytree(src/'tools',port/'tools')
    shutil.copyfile(root/'extract_assets.py',port/'tools/extract_assets.py')
    credit = port/'source_assets/frontend_stage81'
    credit.mkdir(parents=True)
    shutil.copyfile(src/'credits.json',credit/'credits.json')
    shutil.copytree(root/'reference/gba-ui',port/'source_assets/exocet')
    shutil.copytree(src/'town_lower',root/'source_assets/town_lower')
    shutil.copyfile(src/'facades.py',root/'facades.py')
    shutil.copyfile(src/'palettes.json',root/'source_assets/palettes.json')
    def run(*args):
        subprocess.run([sys.executable,'-B',*args],cwd=root,check=True)
    run('facades.py',mpq)
    run(tools/'build_smithy_detail.py')
    # The reviewed workshop was redrawn after the initial procedural prototype.
    shutil.copyfile(src/'workshop.3bpp', root/'source_assets/town_lower/smithy/workshop.3bpp')
    run(tools/'build_cottage_b.py')
    run(tools/'build_town_frontend.py',mpq,'--defer-rocks','--reserve-window')
    run(tools/'patch_rock_grounding.py',mpq)
    expected = {n:h for h,n in (s.split() for s in (HERE/'private-inputs.sha256').read_text().splitlines())}
    check(root/'campaign/town-bank.bin',expected['campaign/town-bank.bin'])
