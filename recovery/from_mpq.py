"""Reconstruct and verify the selected historical revision from a private MPQ."""
import argparse
import os
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile

from export_assets import export, ROOT
from restore import HERE, check, verify_list

BANKS = ('system_art.h', 'panel_assets.h', 'audio-pcm.bin', 'floor-light.bin',
         'door-textures.bin', 'masonry-textures.bin')

def native_inputs(mpq, dest):
    expected = {name: digest for digest, name in
                (line.split() for line in (HERE/'private-inputs.sha256').read_text().splitlines())}
    src = ROOT/'native'
    dest.mkdir()
    for name in ('camera.h', 'floor_camera.py', 'build_floor_light.py', 'build_masonry.py',
                 'build_doorframe.py', 'build_monsters.py', 'build_audio.py', 'extract_assets.py'):
        shutil.copyfile(src/name, dest/name)
    shutil.copytree(ROOT/'builder/codec', dest/'tools', ignore=shutil.ignore_patterns('__pycache__'))
    shutil.copyfile(HERE/'renderer/palette.h', dest/'assets.h')
    shutil.copyfile(HERE/'renderer/shades.h', dest/'shades.h')
    shutil.copyfile(HERE/'panel.py', dest/'panel.py')
    def run(*args):
        subprocess.run([sys.executable, *args], cwd=dest, check=True)
    run('build_floor_light.py')
    run('build_masonry.py')
    run('-c', 'import build_doorframe; build_doorframe.main(materials_only=True)')
    run('-c', "import sys,runpy; sys.path.insert(0,'tools'); runpy.run_path('panel.py')", mpq)
    run('build_audio.py', mpq)
    for script in ('build_system_art','clean_sprite_fringe','source_sprite_audit','build_idle_feet'):
        shutil.copyfile(src/(script+'.py'), dest/(script+'.py'))
    shutil.copytree(src/'reference/gba-ui', dest/'reference/gba-ui')
    run('build_system_art.py', mpq)
    run('clean_sprite_fringe.py', '--ground-only')
    run('source_sprite_audit.py', mpq, '--bank', 'ground')
    run('clean_sprite_fringe.py', '--ground-only')
    for name in BANKS:
        check(dest/name, expected[name])

def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('mpq', type=Path)
    p.add_argument('output', type=Path)
    p.add_argument('--campaign', action='store_true', help='Also reconstruct armor, monster, ranged and magic banks')
    p.add_argument('--town', action='store_true', help='Also reconstruct town and frontend data')
    p.add_argument('--runtime', action='store_true', help='Build town plus verified quest and prop headers (requires NumPy)')
    p.add_argument('--sight', action='store_true', help='Build and verify the complete historical Sight prerequisite')
    p.add_argument('--r32', action='store_true', help='Build and verify the complete R32 test revision')
    p.add_argument('--r43', action='store_true', help='Build and verify the complete R43 revision')
    p.add_argument('--r82', action='store_true', help='Build the complete R82 ROM with no base image')
    args = p.parse_args()
    tool_path = os.environ['PATH']
    if args.r82:
        args.r43 = True
    if args.r43 or args.r32:
        if not os.environ.get('ARM14_BIN'):
            p.error('Set ARM14_BIN to the Arm GNU 14.2.Rel1 bin directory.')
        if not (Path(os.environ['ARM14_BIN'])/'arm-none-eabi-gcc').is_file():
            p.error('ARM14_BIN is missing arm-none-eabi-gcc.')
        os.environ['ARM14_BIN'] = str(Path(os.environ['ARM14_BIN']).resolve())
    if args.r43:
        args.r32 = True
    if args.r32:
        args.sight = True
    if args.sight:
        args.runtime = args.campaign = True
    mpq = args.mpq.resolve(strict=True)
    out = args.output.resolve()
    if not __debug__ or out.exists() or ROOT in out.parents:
        p.error('Use normal Python and a new output directory outside the repository.')
    out.parent.mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory(dir=out.parent) as temp:
        work = Path(temp)
        stage = work/'result'
        export(mpq, stage)
        native_inputs(mpq, work/'native')
        shutil.copyfile(HERE/'renderer/campaign.h', stage/'assets.h')
        shutil.copyfile(HERE/'renderer/shades.h', stage/'shades.h')
        shutil.copyfile(work/'native/audio_assets.h', stage/'audio_assets.h')
        if args.town or args.runtime:
            import town_bank
            town_bank.build(work/'native', mpq)
            if args.runtime:
                import runtime
                runtime.build(work/'native', mpq)
                for line in (HERE/'runtime.sha256').read_text().splitlines():
                    name = line.split()[1]
                    (stage/name).parent.mkdir(exist_ok=True,parents=True)
                    (work/'native'/name).rename(stage/name)
            for name in ('town-bank.bin','town_assets.h','town_bank.s'):
                (work/'native/campaign'/name).rename(stage/'campaign'/name)
        for name in BANKS:
            (work/'native'/name).rename(stage/name)
        subprocess.run([sys.executable, ROOT/'builder/r82/parts.py', mpq, stage/'actors'], check=True)
        verify_list(stage, 'actors.sha256')
        if args.campaign:
            subprocess.run([sys.executable, '-B', HERE/'campaign_banks.py', mpq, work/'banks'], check=True)
            for bank in (work/'banks').rglob('*'):
                if not bank.is_file():
                    continue
                target = stage/bank.relative_to(work/'banks')
                target.parent.mkdir(exist_ok=True, parents=True)
                if target.exists():
                    raise FileExistsError(target)
                bank.rename(target)
        if args.sight:
            import sight
            sight.link(stage, work/'link')
        if args.r32:
            if os.environ.get('ARM14_BIN'):
                os.environ['PATH'] = os.environ['ARM14_BIN'] + os.pathsep + os.environ['PATH']
            import audio_stages, performance
            audio = work/'audio'
            wounded = audio_stages.build(stage, audio, mpq)
            p2 = performance.performance(work, audio, wounded, mpq)
            r10 = performance.revisions(work, p2, mpq)
            r21 = performance.dungeons(work, r10, mpq)
            r32 = performance.graphics(work, r21, mpq)
            check(r32,'888ea685e78c3a4bf7ff12a957d0980195e192f28136c7ed1e992fa378caae7e')
            r32.rename(stage/'R32.gba')
        if args.r43:
            import gameplay
            result = gameplay.build(work/'game', stage/'R32.gba', stage, mpq, through_51=args.r82)
            if not args.r82:
                result.rename(stage/'R43.gba')
        if args.r82:
            import features
            r76 = features.build(work/'features', result)
            os.environ['PATH'] = tool_path
            builder = ROOT/'builder'
            def run(script, *inputs):
                subprocess.run([sys.executable, '-B', builder/script, *inputs], cwd=work, check=True)
            run('build77.py',r76,work/'77.gba')
            run('build78.py',work/'77.gba',work/'78.gba')
            run('r82/title80.py',work/'78.gba',work/'80.gba')
            run('r82/boss81.py',work/'80.gba',work/'81.gba')
            final=work/'Diablo-Advance-R82.gba'
            run('r82/build.py',work/'81.gba',mpq,final)
            run('r82/verify.py',work/'81.gba',final)
            check(final,'bc0b63c0dc58369dfdecb371e1d1d29c82e8a9c3d3bcbeeb9a314477dead88bf')
            release=work/'verified'
            release.mkdir()
            final.rename(release/final.name)
            stage=release
        stage.rename(out)
    print('Verified output:',out)

if __name__ == '__main__':
    main()
