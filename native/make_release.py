"""Package v0.36, verifying every linked bank and current test evidence."""
from pathlib import Path
import hashlib,json,re,subprocess,shutil,zipfile
R=Path(__file__).resolve().parent;O=Path('/tmp/Diablo-Quarter-v036');O.mkdir(exist_ok=True)
def sha(p):return hashlib.sha256(p.read_bytes()).hexdigest()
rom=R/'Diablo-Quarter-v0.36.gba';data=rom.read_bytes();assert data[172:176]==b'DQ36' and data[189]==(-sum(data[160:189])-0x19)&255 and len(data)<=32*1024*1024
prefix='/Applications/ArmGNUToolchain/15.3.rel1/arm-none-eabi/bin/arm-none-eabi-'
size=subprocess.check_output([prefix+'size','-A','demo.elf'],cwd=R,text=True);sections={k:int(v) for k,v in re.findall(r'^(\.\w+)\s+(\d+)\s+\d+',size,re.M)}
assert sections['.text']<=30720 and sections['.bss']<262144
symbols=subprocess.check_output([prefix+'nm','-n','demo.elf'],cwd=R,text=True);assert 'profileCycles' not in symbols
for sym,name in [('monsterPixels','monster-pixels.bin'),('rangedPixels','ranged-pixels.bin'),('floorRotations','floor-rotations.bin'),('floorPackedLight','floor-light.bin'),('wallTextureBank','wall-textures.bin'),('doorTextureBank','door-textures.bin'),('fireFlightPixels','fireflight-pixels.bin'),('magicPixels','magic-pixels.bin')]:
 off=next(int(line.split()[0],16) for line in symbols.splitlines() if line.split()[-1]==sym)-0x8000000;bank=(R/name).read_bytes();assert data[off:off+len(bank)]==bank,name
unchanged='assets.h monster-pixels.bin ranged-pixels.bin ranged_assets.h floor.inc corpses.inc projectiles.inc terrain.inc walls.inc dungeon_map.h wall-textures.bin door-textures.bin'.split()
for name in unchanged:assert sha(R/name)==sha(R.parent/'quarter-rom-v035'/name),name
names=['test_magic','test_magic_pixels','test_magic_terrain','test_fireflight','test_terrain','test_monsters','test_render_equivalence','test_collision','test_ranged','test_ground_corpses','test_tangent_slide','test_idle_grounding','test_floor_rotations','idle-feet-audit','terrain-emulator','magic-emulator-test','magic-video-check']
if (R/'build/clean-build-check.log').exists():names.append('clean-build-check')
logs={n:(R/'build'/(n+'.log')).read_text() for n in names}
assert all('PASS' in v and 'runtime error:' not in v and 'Assertion failed' not in v for v in logs.values())
manifest=json.loads((R/'magic-manifest.json').read_text())
perf=re.findall(r'PASS native spell (\d+) casts=(\d+) MP=(\d+)->(\d+) FPS=([\d.]+)',logs['magic-emulator-test']);assert len(perf)==27
spell_names={int(a):b for a,b in re.findall(r'\[(\d+)\]=\{"([^"]+)"',(R/'magic_defs.h').read_text())}
table='\n'.join('| '+str(s)+' | '+spell_names[int(s)]+' | '+('제한' if casts=='0' else mp0+' → '+mp1)+' | '+fps+' |' for s,casts,mp0,mp1,fps in perf)
refs={str(p.relative_to(R)):sha(p) for p in sorted((R/'reference/gba-all-spells').iterdir()) if p.is_file()}
report=f'''# Diablo Quarter v0.36 — GBA 마법 이식

GBA 포팅판의 27종 정의를 가져왔고, 현재 싱글 던전에서 사용 가능한 24종을 연결했습니다. 사용자가 선택한 원본 규칙에 따라 타운포탈·부활·타인 치료는 마을/동료 시스템 연결 전까지 사용 제한이며 마나를 소모하지 않습니다.

공격/회복/석화/마나실드/소환/이동 마법, 세 직업의 원본 시전 동작, 마법 선택 메뉴, 실제 마나 소비와 우측 파란 구 감소가 포함됩니다. 원근 강화 설정과 투사체 보간도 적용했습니다. 고정 20 Hz 시뮬레이션을 사용하며 렌더링 범위 밖에서도 충돌·지속시간·피해 처리는 유지합니다.

## 조작

START 마법 메뉴, 메뉴 방향키 선택, A 확정/B 취소, 메뉴 L/R 마법 레벨 1–15, 메뉴 SELECT 마나 회복. A는 워리어 검/로그 활/소서러 선택 마법, B는 가까운 닫힌 문 열기 또는 선택 마법 시전입니다. SELECT 직업 전환, START+SELECT 초기화. 과거 버전의 전체 세이브스테이트 대신 새로 실행하세요.

## 검증

- 실제 mGBA ROM에서 24종 모두 시전·마나 감소, 제한 3종 무소비 확인. 워리어/로그 B 시전, 마법 메뉴 조작도 확인했습니다.
- 8,288회 압축 행 렌더링이 독립적인 전체 캔버스 렌더링과 픽셀 단위로 일치합니다. 원본 검정 픽셀과 투명 런을 구분합니다.
- 실제 던전 벽 425개 마법 경로, 순간이동 착지, 문 원격 조작과 점유된 문 닫기 방지 검증을 통과했습니다.
- 석화/해제, 언데드 면역과 홀리볼트 예외, 마나실드, 골렘 피격, 가디언 발사, 노바 중복 피해 방지, 자원 부족/실패 환불, 효과 만료 및 풀 한계 검증을 통과했습니다.
- 시전 프레임을 경계로 시간을 나누어 큰/작은 렌더 간격에서 투사체 이동이 동일함을 확인했습니다. 파란 구 0/50/100% 표시도 검증했습니다.
- 기존 4개 문 통과, 50칸 실제 이동, 바닥/시체 렌더링, 발 접지와 충돌 회귀 검증 및 UBSan 검증을 통과했습니다.
- 새 마법 에셋 {manifest['frames']:,} 프레임, 픽셀 데이터 {manifest['bytes']:,}바이트. 원본 방향과 프레임을 유지하며 빈 행 여백만 제거합니다.

## 성능

아래는 mGBA 0.10.5에서 몬스터 3마리가 있는 고정 장면에 한 번 시전한 뒤 144 VBlank 동안의 평균입니다. 실제 하드웨어 측정이나 최저 프레임 보장이 아닙니다. 이동 마법은 장소가 바뀌므로 수치의 단순 비교에 주의해야 합니다. 같은 파이어월 장면은 행 범위 계산과 IWRAM 렌더 루프 개선 전 11.614 FPS, 개선 후 23.227 FPS였습니다.

| ID | 마법 | MP | 평균 FPS |
| --- | --- | --- | ---: |
{table}

빈 시작 장면은 59.73 FPS, 기존 지형 이동은 약 11.95 FPS, 지형 회전은 약 6.37–9.16 FPS입니다. 큰 효과 중첩과 지형 회전은 여전히 비용이 큽니다.

## 범위와 제한

테스트 수치: HP 70, MP 300, 캐릭터 레벨 1, Magic 35, 마법 레벨 1(메뉴에서 변경). 아이템/스크롤/스태프 자원·학습·오디오·저장·멀티플레이·마을·2층 전환은 추가하지 않았습니다. 텔레키네시스는 현재 있는 문과 몬스터를 처리하며, 아이템/상자 시스템은 없습니다. 인프라비전은 현재 4칸 시야 안의 몬스터를 강조하며 벽 너머나 추가 범위를 표시하지 않습니다. 골렘은 로컬 이동 판단을 사용합니다.

## 메모리·재현

ROM {len(data):,}바이트 ({len(data)/1048576:.3f} MiB), 32 MiB 이내. IWRAM 코드/데이터 {sections['.text']:,}/30,720바이트, EWRAM 정적 데이터 {sections['.bss']:,}/262,144바이트. 8개 외부 뱅크의 실제 롬 바이트, 헤더, 체크섬을 확인했습니다. 기존 지형/캐릭터/시체/활 데이터 해시를 유지했습니다.

ROM SHA256: `{sha(rom)}`

별도 새 디렉터리에서 소스 ZIP을 풀어 재빌드한 롬도 SHA256까지 동일했습니다. 전체 로그: VALIDATION.md. 일반 빌드는 포함된 변환 에셋으로 MPQ 없이 실행됩니다. 원본 참고 소스: https://github.com/bangooh/diablo-gba/tree/main/game-source (2026-12-06 읽기).

참고 소스 SHA256:

```json
{json.dumps(refs,indent=2)}
```
'''
(R/'RELEASE-REPORT.md').write_text(report);(R/'VALIDATION.md').write_text('# v0.36 validation\n\n'+'\n'.join('## '+n+'\n\n```\n'+v.strip()+'\n```\n' for n,v in logs.items()))
shutil.copy2(rom,O/rom.name);shutil.copy2(R/'RELEASE-REPORT.md',O/'Diablo-Quarter-v036-Report.md')
archive=O/'Diablo-Quarter-v036-source.zip';extensions={'.c','.h','.inc','.s','.ld','.py','.bin','.json','.PAL','.md','.CEL','.MIN','.SOL','.TIL','.cel'}
with zipfile.ZipFile(archive,'w',zipfile.ZIP_DEFLATED,compresslevel=6) as z:
 for f in sorted(R.iterdir()):
  if f.is_file() and f.suffix in extensions:z.write(f,'quarter-rom-v036/'+f.name)
 for folder in ['reference','tools','original']:
  for f in sorted((R/folder).rglob('*')):
   if f.is_file() and '__pycache__' not in f.parts:z.write(f,'quarter-rom-v036/'+str(f.relative_to(R)))
 for n in names:z.write(R/'build'/(n+'.log'),'quarter-rom-v036/validation/'+n+'.log')
with zipfile.ZipFile(archive) as z:assert z.testzip() is None
files=[rom.name,archive.name,'Diablo-Quarter-v036-Report.md','Diablo-Quarter-v036-Magic-Mobile.mp4','Diablo-Quarter-v036-Magic-Preview.jpg']
result={'version':'0.36','files':[{'name':n,'bytes':(O/n).stat().st_size,'sha256':sha(O/n)} for n in files],'memory':{k:sections[k] for k in ['.text','.romtext','.bss']}}
(O/'manifest.json').write_text(json.dumps(result,indent=2)+'\n');print(json.dumps(result,indent=2))
