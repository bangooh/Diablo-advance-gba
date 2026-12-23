"""Portable host logic checks, followed by current-ROM native terrain tests."""
from pathlib import Path
import os,shutil,subprocess,sys
R=Path(__file__).resolve().parent
(R/'build').mkdir(exist_ok=True)
banks=['monster_bank.s','ranged_bank.s','floor_rotation_bank.s','floor_light_bank.s',
       'fireflight_bank.s','magic_bank.s','masonry_bank.s','door_texture_bank.s']
if sys.platform=='darwin':banks=['monster_bank_host.s']
else:
 host=R/'build/host-banks.s'
 host.write_text('\n'.join(line for name in banks for line in (R/name).read_text().splitlines() if not line.startswith('@'))+'\n.section .note.GNU-stack,"",@progbits\n')
 obj=R/'build/host-banks.o'
 subprocess.run([os.environ.get('CC','cc'),'-c',str(host),'-o',str(obj)],cwd=R,check=True)
 banks=[str(obj)]
for name in ['test_block','test_meditation','test_rogue','test_magic','test_magic_pixels','test_magic_terrain','test_fireflight','test_terrain','test_monsters','test_render_equivalence','test_collision','test_ranged','test_ground_corpses','test_tangent_slide','test_idle_grounding','test_floor_rotations','test_system_ui','test_expedition','test_environment','test_environment_visuals','test_stairs_lamps','test_stair_aperture']:
 exe=R/'build'/name
 subprocess.run([os.environ.get('CC') or shutil.which('clang') or 'cc','-std=c11','-O1','-g0','-fsanitize=undefined','-fno-sanitize-recover=undefined',name+'.c',*banks,'-o',str(exe)],cwd=R,check=True)
 p=subprocess.run([str(exe)],cwd=R,capture_output=True,text=True)
 (R/'build'/(name+'.log')).write_text(p.stdout+p.stderr);print(p.stdout+p.stderr,flush=True);exe.unlink();p.check_returncode()
p=subprocess.run([sys.executable,'audit_idle_feet.py'],cwd=R,capture_output=True,text=True)
(R/'build/idle-feet-audit.log').write_text(p.stdout+p.stderr);print(p.stdout+p.stderr,flush=True);p.check_returncode()
subprocess.run([sys.executable,'capture_terrain.py'],cwd=R,check=True)
