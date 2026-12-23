"""Recreate generated campaign banks from the user's DIABDAT.MPQ."""
from pathlib import Path
import sys,subprocess
R=Path(__file__).resolve().parents[2]
mpq=Path(sys.argv[1]).resolve()
(R/'build/campaign16').mkdir(parents=True,exist_ok=True)
# The pinned world-generation sources are already vendored. Only raw inputs
# missing from a clean checkout need extraction; never replace edited sources.
sys.path[:0]=[str(R/'tools'),str(R/'tools/vendor/mpyq')]
import mpyq
from mpq_read import read_mpq
arc=mpyq.MPQArchive(str(mpq),listfile=False)
for script,args in [('build_magic_assets.py',[str(mpq)]),('source_sprite_audit.py',[str(mpq),'--magic-only']),('clean_sprite_fringe.py',['--magic-only']),('tools/campaign/preserve_magic_actor_art.py',[])]:
 subprocess.run([sys.executable,str(R/script),*args],cwd=R,check=True)
for region in (2,3,4):
 for name in [f'L{region}.{ext}' for ext in ['CEL','MIN','SOL','TIL']]+[f'L{region}_1.PAL']:
  dst=R/f'campaign-assets/Levels/L{region}Data/{name}';dst.parent.mkdir(parents=True,exist_ok=True);dst.write_bytes(read_mpq(arc,f'Levels\\L{region}Data\\{name}'))
for name in ['diab1','diab2a','diab2b','diab3a','diab3b','diab4a','diab4b']:
 (R/f'campaign-assets/Levels/L4Data/{name}.DUN').write_bytes(read_mpq(arc,f'Levels\\L4Data\\{name}.DUN'))
for script,args in [('build_terrain_tables.py',[]),('build_region_art.py',[]),('cache_raw_walls.py',[]),('build_monster_bank.py',[str(mpq)]),('compact_monster_palette.py',['--apply']),('reduce_monster_frames.py',[]),('pack_fast_frames.py',[]),('retier_combat_frames.py',[]),('scale_large_monsters.py',[]),('pack_monster_strips.py',[]),('pack_monster_bounds.py',[]),('pack_direct_rows.py',[]),('pack_caster_hot_frame.py',[]),('build_roster.py',[]),('build_quest_regions.py',[str(mpq)]),('build_quest_props.py',[str(mpq)]),('compress_shared_art.py',[]),('fast_magic_frames.py',[]),('fast_magic_frames.py',['--bank','ranged']),('pack_magic_rows.py',[]),('pack_native16_hot.py',[]),('pack_latency_frames.py',[]),('pack_boss_frames.py',[]),('build_town_frontend.py',[str(mpq)])]:
 subprocess.run([sys.executable,str(R/'tools/campaign'/script),*args],cwd=R,check=True)

# Deterministic native-town bank: only the retained dungeon props and well.
prop_builder='build_runtime_plain.py'
subprocess.run([sys.executable,str(R/'tools/props'/prop_builder)],cwd=R,check=True)
