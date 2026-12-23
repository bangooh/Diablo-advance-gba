# Quarter R78 빌드 경로 복원 기록

R78 판정 기준은 33,554,432바이트 및 SHA-256 07fbc5dc5b4282ec693f0db71909eb6521dd61c90cabf5fec802224cb282ff6a 이다. 현재 복원 범위는 엔진 기점인 Sight의 재컴파일과 중간 버전 검증이다. 이 패키지로 R78을 생성할 수는 없다.

## 확인한 경로

- Sight → Audio R1 → Voice R2 → 오디오 R3부터 Wounded R7 → 0.8.1 → P0 → P1 → P1 R2 → P2 → P3 → P3 R2 이후 패치로 이어진다. 초기 오디오 R3와 후기 P3 R3는 파일명이 같아 후기 파일을 archives/p3에 두었다.
- R44 빌드 파일은 로컬 quarter-r33/r44/build.py에 있다. SHA-256은 dad47ff4945ec19c531f01913b23d0e1165aa7b5dac255cfb502490ef4ddf406 이다.
- R50은 R49와 R41을 함께 참조한다. R54는 R51HQ, R60은 R58, R74는 R71Font에서 시작한다. 단순 번호 순서로 적용하면 실패한다.
- archive-index.csv에는 QA와 중복본을 포함한 90개 압축 파일의 해시와 스크립트 후보를 기록했다. 파일 존재만 확인한 구간도 있다. 전체 단계의 재현 여부는 미확인이다. 원본 압축 파일은 맥의 R78-Audit/archives에 보관했다.
- R75 이후 기존 MPQ 빌더는 별도 폴더 Quarter-R78/Quarter-MPQ에 있다. 이 경로는 R75 롬을 요구한다.

## Sight 재현

맥 프로젝트 루트에서 실행한다. Python 환경에는 ziglang 0.15.2, Pillow, NumPy가 필요하다. 시스템 cc, patch 및 ARM binutils도 필요하다. 대상 폴더는 새 경로여야 한다. 신뢰하는 로컬 프로젝트의 빌드 스크립트만 사용한다.

```sh
export PATH="/Applications/ArmGNUToolchain/15.3.rel1/arm-none-eabi/bin:$PATH"
.build-venv/bin/python R78-Audit/kit/restore.py diablo-quarter-gba-campaign-completion "$HOME/Downloads/DIABDAT.MPQ" R78-Audit/recheck
```

기존 롬과 ELF를 복사하지 않는다. R33 변경점 6개를 역적용한 후 기준 해시와 대조한다. 벽면 982개, 지형표 6개, 화염 투사체 224프레임을 MPQ에서 생성한다. 변환 데이터와 최종 Sight를 각각 검증한다. 통과 기록은 sight-test.txt에 있다.

private-inputs.sha256은 로컬에서 가져온 주요 사전 변환 입력의 목록이다. 몬스터·장비·마을·마법·원거리·음원·팔레트 등은 MPQ에서 동일 바이트로 재생성하는 절차가 더 필요하다. 목록은 전체 파일 의존성을 포괄하지 않는다. 생성한 롬과 에셋, QA 압축본은 공개 저장소에서 제외한다.

## R74 독립 검사

```sh
.build-venv/bin/python R78-Audit/kit/verify74.py R78-Audit/archives/R74-Source-QA.zip Quarter-R76/QR71Font.gba
```

소스 ZIP과 입력 해시를 먼저 검사하고 임시 폴더에서만 빌드한다. 당시 빌드 기록은 GNU Arm Embedded GCC 14.2.1이다. 설치된 15.3.1에서는 입력이 일치해도 결과 해시가 d43028c874d9f06d3aabe00f3dc053d52df66f20e4ca7ea296ce1f5e1f537654 로 달라 검사를 실패 처리했다. 14.2.1에서 재검증하기 전에는 컴파일러만이 원인이라고 확정할 수 없다.
