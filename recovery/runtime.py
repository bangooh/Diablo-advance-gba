"""Rebuild the native campaign's prop, light and quest headers."""
import shutil
import subprocess
import sys
from restore import HERE, verify_list, mpyq, read_mpq

def build(root, mpq):
    for name in ('dungeon.json','roster.json'):
        shutil.copyfile(HERE/'recipes'/name,root/name)
    for name in ('magic_colors.h','build_prop_sprites.py','build_additive_palette.py',
                 'build_lamp_flames.py','build_life_flask.py','build_mana_flask.py',
                 'build_sarc_textures.py','build_chest_textures.py'):
        shutil.copyfile(HERE.parent/'native'/name,root/name)
    arc = mpyq.MPQArchive(str(mpq),listfile=False)
    try:
        (root/'L1.PAL').write_bytes(read_mpq(arc,r'Levels\L1Data\L1.PAL'))
    finally:
        arc.file.close()
    def run(tool, *args):
        subprocess.run([sys.executable,'-B',tool+'.py',*args],cwd=root,check=True)
    for name in ('lamp_flames','life_flask','mana_flask','prop_sprites'):
        run('build_'+name,mpq)
    for name in ('additive_palette','chest_textures','sarc_textures','doorframe'):
        run('build_'+name)
    for name in ('small_chests','fountain_props','quest_props'):
        run('tools/campaign/build_'+name,mpq)
    for name in ('panel_spans','town_collision','town_floor_bands'):
        run('tools/campaign/build_'+name)
    shutil.copyfile(HERE/'levels.py',root/'levels.py')
    run('levels',mpq)
    for name in ('quest_early','quest_relics','quest_regions'):
        run('tools/campaign/build_'+name,mpq)
    shutil.copytree(HERE/'models',root/'source_assets',dirs_exist_ok=True)
    (root/'tools/props').mkdir(exist_ok=True)
    for script in ('prepare_review','build_runtime_plain'):
        name = 'tools/props/'+script+'.py'
        shutil.copyfile(HERE.parent/'native'/name,root/name)
    run('tools/props/prepare_review', mpq, '--active-only')
    run('tools/props/build_runtime_plain')
    for name in ('floor.py','floor.json','layout_host.c','build_layout.py'):
        shutil.copyfile(HERE/'renderer'/name,root/name)
    for name in ('build_generated_dungeon.py','build_floor_rotations.py'):
        shutil.copyfile(HERE.parent/'native'/name,root/name)
    run('floor',mpq)
    run('build_generated_dungeon')
    shutil.copyfile(HERE/'renderer/campaign.h',root/'assets.h')
    run('build_floor_rotations','--sight')
    import interface
    interface.build(root,mpq)
    verify_list(root,'runtime.sha256')
