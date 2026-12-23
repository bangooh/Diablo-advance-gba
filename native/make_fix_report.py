from pathlib import Path
import json,math
ROOT=Path(__file__).resolve().parent
audit=json.loads((ROOT/'translation-audit.json').read_text())
def read(path):return {r['scene']:r for r in map(json.loads,path.read_text().splitlines())}
old=read(ROOT/'reference/v024-bench-release.jsonl');new=read(ROOT/'build/bench-release.jsonl')
names={'start_idle':'시작 위치 정지','moving':'이동 · 몬스터 제외','rotating':'회전 · 몬스터 제외','six_monsters_idle':'정지 · 근처 몬스터 6마리'}
table='\n'.join(f"| {name} | {old[key]['fps']:.2f} | {new[key]['fps']:.2f} |" for key,name in names.items())
replay=list(map(json.loads,(ROOT/'build/state-replay.jsonl').read_text().splitlines()))
escape=next(r for r in replay if r['version']==25 and r['keys']==160)
blocked=next(r for r in replay if r['version']==24 and r['keys']==160)
assert blocked['dx']==blocked['dz']==0 and math.hypot(escape['dx'],escape['dz'])>128
text=f'''# Diablo Quarter v0.25 — 이동 막힘과 스켈레톤 방패 수정

검증일: 2026-12-05

## 7시 방향 이동이 막힌 원인

제공된 `Diablo-Quarter-v0.24.ss1`의 실제 상태를 읽었다. PNG 안의 `gbAs` 청크에서 추출한 상태의 ROM CRC32는 `0x92247575`로 기존 v0.24 ROM과 일치한다. 플레이어는 (17,489, 6,649), 체력 31, 공격 동작은 비활성이었다.

몬스터 7번(Fallen One, spear)은 (17,580, 6,722)에 있었다. 플레이어와의 거리는 **116.66 월드 단위(약 0.46칸)**로, 기존 충돌 반경 **135 단위(약 0.53칸)** 안에 이미 들어와 있었다. 기존 이동 코드는 다음 위치가 반경 안이면 무조건 거부해, 서로 겹친 상태에서 빠져나가는 이동까지 막았다. 원본 상태를 그대로 불러온 8방향 시험에서는 모든 방향의 이동량이 0이었다. 체력을 계속 회복해도 같았으므로 사망이나 공격 대기 때문에 멈춘 상황이 아니다.

몬스터는 한 칸 이동을 시작할 때 목적지를 검사하지만, 이후 보간된 위치에는 플레이어의 새 위치를 검사하지 않았다. 플레이어가 움직이는 동안 이미 예약된 몬스터 이동이 이어지면 충돌 반경 안으로 들어올 수 있는 구조였다. 저장 상태만으로 그 직전 입력의 전체 이력을 복원한 것은 아니며, 해당 침범 경로는 별도의 회귀 시험으로 재현했다.

### 수정과 같은 장면 재생

- 기존 겹침에서는 몬스터와의 거리가 줄지 않는 이동을 허용한다. 정상 상태에서 몬스터 안으로 들어가는 이동과 겹침을 더 깊게 만드는 이동은 막는다.
- 실제 대각선 목적지를 먼저 검사하고, 막힐 때만 축별 미끄러짐을 적용한다.
- 몬스터 걷기의 각 보간 위치에서 플레이어와의 거리를 다시 검사한다. 기존 150단위 접근 제한 안으로 들어오는 다음 위치는 적용하지 않고 걷기를 멈춘다.
- 게임 상태의 좌표·방향·체력·애니메이션·난수·몬스터 80마리를 두 ROM에 각각 복원해 7시 방향을 2초간 입력했다. 이전은 **이동 0**, 수정 후에는 **X +{escape['dx']}, Z {escape['dz']}**, 약 **{math.hypot(escape['dx'],escape['dz'])/256:.2f}칸** 이동했다.
- 이전 세이브스테이트에는 이전 IWRAM 실행 코드도 포함된다. 따라서 새 ROM에는 게임 데이터만 옮기고 새 코드로 실행했으며, 새 ROM에서 바로 불러올 수 있는 별도 v0.25 세이브스테이트를 저장했다. 이를 독립적으로 다시 불러와 7시 방향 탈출도 확인했다.

원본 상태의 직접 재생과 게임 데이터 복원 재생은 하드웨어 타이머·실행 위치가 다르다. 7시 방향은 두 방식의 기존 ROM에서 모두 막혔으며, 모든 방향이 자유롭게 이동하도록 충돌을 해제한 수정은 아니다. 비교 GIF는 게임 데이터 복원 재생을 6 VBlank마다 캡처한 결과다.

## 원인과 수정

원본 `reference/monster.cpp`의 `InitMonsterTRN()`은 색상 변환표(TRN)의 출력값이 255이면 0으로 바꾼 후 `Cl2ApplyTrans()`를 호출한다. 기존 변환기는 이 전처리를 빠뜨리고 255를 L1 팔레트의 흰색으로 변환했다.

스켈레톤의 `White.TRN`은 원본 색 번호 239와 255를 출력값 255로 지정한다. 이를 원본 규칙대로 불투명 검정 0으로 정규화한 다음 GBA 팔레트로 변환하도록 수정했다. 따라서 방패 안쪽과 일부 테두리의 가짜 흰색이 검정으로 복원된다. CL2의 투명 구간은 별도로 처리하며, 투명 인덱스 255와 이 TRN 원본 출력값을 혼동하지 않는다.

## 전체 에셋 대조

- 전체 **{audit['frames_checked']:,}프레임**을 원본 MPQ와 픽셀 단위로 대조했다.
- 스켈레톤 캡틴: **316프레임, 14,874픽셀** 수정.
- 도끼 스켈레톤: **29프레임, 89픽셀** 수정.
- 합계 **{audit['affected_frames']:,}프레임, {audit['changed_pixels']:,}픽셀**만 흰색 팔레트 번호 9에서 검정 0으로 바뀌었다.
- **{audit['transparent_pixels_preserved']:,}개 투명 픽셀**, 그 외 색상, 프레임 크기, 크롭 위치, 기준점 및 픽셀 뱅크 오프셋은 유지됐다.
- 밝기 기반 발 접점 추정은 사망 프레임 2개에서만 달라졌다. 해당 프레임은 접점 그림자를 출력하지 않는다. 일반 대기·이동·공격 프레임의 접점은 유지됐다.

수정한 픽셀 뱅크 SHA256: `{audit['pixel_bank_sha256']}`

## 실제 ROM 확인

이전 v0.24와 수정 v0.25를 같은 위치, 같은 대기 프레임, 같은 방향으로 고정하고 mGBA에서 각각 실행했다. 방향 5에서는 방패 안쪽, 방향 1에서는 방패 테두리의 흰색 오류가 검정으로 수정된 것을 확인했다. 비교 이미지는 실제 ROM 캡처를 정수 배율로 확대한 것이다.

| 장면 | v0.24 FPS | v0.25 FPS |
|---|---:|---:|
{table}

각 성능 표본은 mGBA 0.10.5에서 1,200 VBlank 동안 화면 교체 횟수를 센 결과다. 실기 측정은 하지 않았다. 기존 최적화, 인식 거리 10칸, 표시 거리 4칸, 체력 3배와 정지 L/R 방향 전환은 그대로 적용된다.

## 검증

- 변환표의 255만 0으로 정규화하고 나머지 항목을 유지하는 검사 통과.
- 원본 MPQ에서 복호화·해석한 전체 몬스터 픽셀과 결과 뱅크 비교 통과. 변경 전 뱅크와도 비교해 의도한 픽셀만 바뀌었음을 확인했다.
- UBSan, 624개 바닥 조건 및 30,016개 스프라이트 조건 검사 통과. 스프라이트 비교는 수정된 에셋을 두 렌더러에 동일하게 넣어 출력 알고리즘을 검사하며, 이번 의도적 색상 변경은 별도의 MPQ 대조에서 검사한다.
- 실제 ROM 부팅·6종 전투·시체·검정/투명 구분·체력 구·거리 경계·L/R 회전 검사 통과.
- `.incbin` 캐시가 옛 뱅크를 재사용하지 않도록 새 뱅크 해시를 반영했고, 최종 ROM에 포함된 전체 뱅크도 바이트 단위로 확인했다.

재현 자료: `audit_monster_translation.py`, `translation-audit.json`, `capture_shield.py`, `shield_capture.c`, `validation/`의 실행 로그.

이동 재현 자료: `test_collision.c`, `replay_savestate.py`, `state_replay.c`, `state-world-fixture.json`, `validation/state-probe.jsonl`, `validation/state-replay.jsonl`.

## 시체가 떠 보이는 현상 — 원인 분석

현재 `drawMonster()`는 살아 있는 몬스터와 시체 모두 `project(x, 0, z)`로 높이 0의 기준점을 구한 뒤, 같은 세로 스프라이트 방식으로 그린다. 시체를 지면에 눕혀 투영하거나 별도의 접지 기준점으로 보정하는 처리는 없다. 사망 프레임의 원본 하단 여백까지 포함한 `ay` 기준점을 사용하므로, 실제 보이는 픽셀이 월드 바닥 기준점보다 위에 놓일 수 있다.

마지막 사망 프레임 8방향의 하단 여백을 조사하면 좀비 0~7픽셀, 창 Fallen 1~4픽셀, 도끼 스켈레톤 0~1픽셀, 검 Fallen 0~5픽셀, 스캐빈저 13~21픽셀, 스켈레톤 캡틴 0~7픽셀이다. 스캐빈저는 플레이어와 같은 깊이에서 약 15~24 화면 픽셀의 기준점 차이가 된다. 이 수치는 원본 이미지 여백이며 실제 물리적 높이가 아니다.

살아 있는 몬스터에는 별도의 발 접점 그림자를 추가하지만, 시체에는 그 그림자를 추가하지 않는다. 원본 에셋에 들어 있는 검정 픽셀은 유지되어 있다. 시체의 접지 기준점과 바닥 투영을 종류·방향별로 검토하는 것이 다음 수정 대상이다. v0.25에는 이 시체 표현 변경을 적용하지 않았으며, 현재 요청에 대해서는 원인만 분석했다. 원시 수치는 `validation/corpse-anchor-audit.json`에 있다.
'''
(ROOT/'FIX-REPORT.md').write_text(text)
print('Wrote shield translation fix report')
