# W09 Content 에셋 이동표

2026-12-08 작업 전 UE 패키지 1,640개 각각의 실제 도착지와 처리 결과다. 옛 경로로 검색하면 현재 열 에셋 또는 복원 여부를 확인할 수 있다. [실행 맵과 검증 결과](W09_Encounter_Release_KR.md)

정리 시작 시점의 백업 식별자는 D:의 `2026-12-08-W09-Fresh-Content`이다. 원래 파일의 SHA-256과 보관 위치는 `before/checkpoint.json`에, 제거 시점 사본은 `retirement.json`에 있다. 이동 건수는 고유한 출발 패키지를 세었다. 이관 중 만들어졌다가 제거된 리디렉터까지 포함하는 제거 건수와는 집계 기준이 다르다.

| 결과 | 원래 패키지 수 |
| --- | ---: |
| 이동 | 1,212 |
| 유지 | 338 |
| D: 보관 후 프로젝트 제거 | 69 |
| 이동 · 옛 리디렉터 D: 보관 후 제거 | 9 |
| 대표본 통합 · 이전 파일 D: 보관 | 7 |
| 이동 · 구형 패링 보관 후보 | 2 |
| 원본 철자 유지 | 1 |
| 이동 · Q 대시 전용 복제본은 위 분리표 참조 | 1 |
| 비교본 D: 보관 후 제거 | 1 |

## 원본 프로젝트 이관 · 2026-12-08

원본의 이전 경로 1,764개는 D: 복원본 해시 및 최종 참조를 확인한 뒤 정리했다. 정리된 Content의 패키지 수는 1,573개다. 정리본과의 패키지별 참조 차이는 0개다. 아래 표는 기능별 경로를 확인할 때 사용한다.

원본 패키지 2,099개 중 335개는 같은 경로에 남았고, 843개는 이동 기록을 최종 도착 경로까지 연결했다. 나머지 921개는 복원 목록에 출발 경로와 SHA-256을 기록했다. 각 원본의 실제 D: 복원 파일과 기존 참조자는 `checkpoints/branch-alignment/original-content-routes.json`에서 찾을 수 있다.

<a id="slash-swing-w09"></a>

## 2027-01-01 · 슬래시 풍절음 2회 적용판

기계형 적 3종의 일반 피격음을 04번으로 통일한 직전판과 이번 판 모두 패키지는 1,429개다. 두 판에서 달라진 파일은 `Content/04_Montage/Stellar/Skills/Slash/AM_Stellar_BetaSlash.uasset` 하나다. 기존 시퀀스와 타격창을 유지하고 0.7333초에 두 번째 Skill SFX 알림을 추가했다.

[W09 복원 명세](../../../Scripts/Release/encounters-content-hashes.json)에서 이 몽타주의 SHA-256 앞 8자리가 직전판 `42106933`에서 승인판 `824F1D07`로 바뀌었다. 설치와 갱신은 [README의 실행 절차](../../../README.md#프로젝트-실행)를 따른다.

## 무기·FX·몽타주 최종 배치

작업 위치는 `w09-encounters-fresh/Portfolio`, 기준 커밋은 `acd6ad24`다. 사용자가 먼저 옮긴 시퀀스 13개를 포함해 2,245개 파일의 변경 전 복원을 확인했다. Git 기준점 이후의 로컬 편집을 포함한다. [파일 해시와 증분 백업 위치](</D:/UE5_Archive/ProjectStellar/2026-12-08-W09-Weapon-FX-Final/before/checkpoint.json>)

| 대상 | 현재 편집 위치 | 확인한 내용 |
| --- | --- | --- |
| 일반 공격 1~4타 | `04_Montage/Stellar/Attack/Combo01` | 네 몽타주의 상대 경로가 시퀀스와 일치한다. 4타는 `03_Animation/Stellar/Attack/Combo01/AS_Stellar_Combo_01_04_RM`을 읽는다. |
| 2번 슬래시 | `03_Animation/Stellar/Skills/Slash/AS_Stellar_BetaSlash` · `04_Montage/Stellar/Skills/Slash/AM_Stellar_BetaSlash` | 평타 4타에서 복제한 전용 시퀀스다. 슬래시 몽타주의 세 구간이 모두 이 에셋을 읽는다. |
| 공용 피격·가드 이동 | `04_Montage/Stellar/Damage/Hit/AM_Stellar_Hit_Shared` · `03_Animation/Stellar/Defense/Guard/Locomotion` | 피격 몽타주 이름을 공용 시퀀스와 맞췄다. 여덟 가드 이동 시퀀스의 소비자는 블렌드스페이스다. |
| 검·라이플 5종 | `06_Weapon/{Sword,SciFiSword,AnnihilatorGreatsword,GivatSword,Rifle}` | 무기 BP와 해당 메시·마테리얼·텍스처를 종류별로 모았다. 탄은 `Rifle/Projectiles`에 있다. 대검 스켈레톤의 미리보기 메시는 기존 `SKM_Greatsword_Annihilator`를 가리킨다. |
| GivatSword 출처 | 기존 `/Game/Fab/GIVAT_sword_` | 출처와 원래 패키지명은 누적 이동표에서 추적한다. Blade·Guard·Handle의 메시 3개, MI 3개, 텍스처 6개는 `SM_`·`MI_`·`T_GivatSword_` 규칙을 사용한다. |
| 방어·회수 FX | `07_FX/Shared/Defense/{Guard,Parry,Shared}` · `07_FX/Stellar/Skills/Shared/Niagara` | 가드·패링 발동 시스템을 분리하고 두 기능의 공용 재질·텍스처·음향을 모았다. 회수 번개 `NS_Stellar_Skill_BladeLightning_Recovery`는 트리플렛·슬래시·쇼크웨이브가 공유한다. |
| 기타 FX·음향 | `07_FX/Shared/Damage/Hit/Camera` · `07_FX/Shared/WeaponSwing/Audio` | 캐릭터들이 공유하는 피격 카메라와 휘두름 소리를 용도별로 배치했다. |

`07_FX`의 470개 중 24개를 이동·개명하고 446개는 현 위치에 유지했다. 공급 팩 185개 중 183개는 두 정식 맵과 프로파일링 맵 26개의 의존성에 포함된다. 맵에서 도달하지 않는 항목까지 편집·재사용 보관 사유와 함께 기록했다. [90개 이동·개명 경로](</D:/UE5_Archive/ProjectStellar/2026-12-08-W09-Weapon-FX-Final/evidence/f14-routes.json>) · [사용자가 먼저 정리한 시퀀스 13개](</D:/UE5_Archive/ProjectStellar/2026-12-08-W09-Weapon-FX-Final/evidence/f14-user-animation-paths.json>) · [FX 480개별 참조자·정식 맵과 프로파일링 도달성·복원 위치](</D:/UE5_Archive/ProjectStellar/2026-12-08-W09-Weapon-FX-Final/evidence/f14-fx-audit.json>)

옛 루트 `Movement_VFX`·`SlashFX_SoftTofu`의 리디렉터 9개, `SlashTrail_SoftTofu`의 세이버 비교본 1개를 D:에 보관했다. 프로젝트 내부 저장 참조·코드·설정을 확인하고 세 루트를 비웠다. 이전 복원본에서 비교본과 정식 세이버를 각각 로드하고 리디렉터의 목적지도 확인했다. 정식 세이버는 `07_FX/Shared/WeaponTrail/Niagara/NS_SlashTrail_LightSaber_Loop`이며, 정식 궤적 데이터의 카운터 러시·카운터 콤보에서 사용한다. [옛 루트 10개의 원본 파일·의존성 복원표](</D:/UE5_Archive/ProjectStellar/2026-12-08-W09-Weapon-FX-Final/evidence/f14-retirement.json>)

## 기능별 최종 폴더와 검증 · 2026-12-08

| 기능 | 이동 패키지 | 현재 편집 위치와 적용 기준 |
| --- | ---: | --- |
| Q 대시와 베타 스킬 | 8 | Q의 `AM_Stellar_GroundDash`는 `04_Montage/Stellar/Rush/GroundDash`에 있다. `03_Animation`과 `04_Montage`의 Stellar 스킬을 `Skills/Triplet·Slash·Shockwave·ShieldBreaker`로 분류했다. 이 단계에서는 슬래시와 평타 4타가 시퀀스를 공유했다. 이후 슬래시를 전용 시퀀스로 분리했다. |
| 피격·회피·처형 | 70 | 각 소유자의 `Damage/Hit·Stagger·Death`, `Dodge/Normal·Perfect`, `Execution/Standard·Lethal`을 사용한다. Ranger의 `AS_Ranger_Death_Ironsights_02`는 사망 몽타주의 참조를 확인해 `Damage/Death`로 옮겼다. |
| 이동과 블렌드스페이스 | 101 | 시퀀스는 `Locomotion/Idle·Walk·Run·Sprint·Air`에 둔다. Ranger의 Aim은 서 있는 조준 자세, Striker의 Jog는 Run에 분류했다. 블렌드스페이스 14개는 소유자 아래 `Locomotion` 또는 `Defense/Guard`에 두고 축·샘플 좌표·연결 시퀀스를 대조했다. |
| FX와 무기 궤적 데이터 | 10 | Stellar의 `Counter/Rush`, `Rush/GroundDash`, `Skills/Triplet`을 사용한다. 슬래시·쇼크웨이브·트리플렛이 공유하는 번개는 `07_FX/Stellar/Skills/Shared/Niagara`, 백색 피격은 `07_FX/Shared/SlashHit/Niagara`에 각각 한 벌 있다. 궤적 데이터는 `09_DataAsset/<Annihilator·Stellar·Shared>/WeaponTrail`로 분류했다. |

189개 패키지를 옮기고 원래 이름을 유지했다. 아래 누적 이동표는 원래 패키지의 현재 도착지를 보여준다. 이번 이동의 직전 경로와 도착지는 전용 이동 목록에서 확인할 수 있다. [189개 실제 이동 경로](</D:/UE5_Archive/ProjectStellar/2026-12-08-W09-Feature-Folders/evidence/f13-routes.json>) · [두 맵 PIE·Cook·복원](W09_Encounter_Release_KR.md#기능별-폴더-정리-이후의-최종-검증)

**당시 보존했던 삭제 후보 23개.** Stellar 구형 좌상 2개, `Developers/StellarReview/Parry` 시안 11개, 옛 루트 FX 10개의 파일 해시가 이동 전과 일치했다. 두 정식 맵과 프로파일링 맵의 의존성을 추적해 이들 패키지로 이어지는 경로가 0개임을 확인했다. 구형 좌상 시퀀스는 구형 몽타주에서 읽고, 시안끼리도 참조가 있어 개별 삭제 판단 시 직접 참조자 표를 함께 본다. 이번 이동 중 생성된 무참조 리디렉터 12개는 D:에 보관하고 빈 출발 폴더 10개를 정리했다. [보존 후보별 직접 참조자](</D:/UE5_Archive/ProjectStellar/2026-12-08-W09-Feature-Folders/evidence/f13-preserved.json>)

## Defense 후속 이동 · Guard와 Parry

`03_Animation`과 `04_Montage`에서 Stellar와 Quinn의 Defense 46개를 정리했다. 가드 30개는 `Defense/Guard`, 패링 16개는 `Defense/Parry`에 있다. 아래 누적 이동표의 **현재 패키지** 열은 이번 이관까지 반영한 위치다.

| 대상 | 직전 경로 또는 이름 | 현재 경로 또는 이름 |
| --- | --- | --- |
| 가드 시퀀스 24개와 몽타주 6개 | 각 소유자의 `Defense/` | 각 소유자의 `Defense/Guard/`. 에셋 이름 유지 |
| Stellar 네 방향의 접촉·회수 시퀀스 8개 | 좌하·우상·우하 접촉 `_Settle`, 좌상 접촉 `_Impact`, 네 방향 회수 `_Recovery` | `03_Animation/Stellar/Defense/Parry/AS_Stellar_Parry_<방향>_Impact` 또는 `_Recovery` |
| Stellar 실전 패링 몽타주 4개 | `04_Montage/Stellar/Defense/AM_Stellar_Parry_<방향>` | `04_Montage/Stellar/Defense/Parry/AM_Stellar_Parry_<방향>`. 접촉 다음에 회수를 재생 |
| Stellar·Quinn의 단일 클립 좌상 2쌍 | 각 소유자의 `Defense/` | 각 소유자의 `Defense/Parry/`. 기존 이름 유지 |

### 구형 좌상 사용처

| 현재 패키지 | 저장된 직접 참조자 | 판단 |
| --- | --- | --- |
| `/Game/03_Animation/Stellar/Defense/Parry/AS_Stellar_Parry_Sword_UpL_Short` | `AM_Stellar_Parry_Sword_UpL` 한 개 | 구형 몽타주와 함께 보존한 제거 후보 |
| `/Game/04_Montage/Stellar/Defense/Parry/AM_Stellar_Parry_Sword_UpL` | 0개 | 두 정식 맵·프로파일링 맵에서 미사용. 두 전투 맵의 좌상은 `AM_Stellar_Parry_UpL` |
| `/Game/03_Animation/Quinn/Defense/Parry/AS_Quinn_Parry_Sword_UpL_Short` | `AM_Quinn_Parry_Sword_UpL` 한 개 | Quinn 몽타주의 시퀀스로 사용 |
| `/Game/04_Montage/Quinn/Defense/Parry/AM_Quinn_Parry_Sword_UpL` | `BP_AIPerf_CPlayer`, `BP_AIPerf_CPlayer_Edit`, `BP_Player_Quinn` | Quinn 플레이어·프로파일링에서 사용하므로 유지 |

저장·재시작 후 46개 에셋의 타입과 직접 참조자, 보스전·드로이드전·프로파일링 26개 맵의 의존성을 이동 전과 대조했다. Stellar의 패링 시퀀스는 네 방향과 구형 Short까지 프레임별 본 자세를 대조했고, 몽타주는 슬롯·구간·속도·노티파이를 대조했다. 모두 일치했다. 코드·설정·에디터 스크립트에서 구형 좌상 두 쌍을 문자열로 직접 불러오는 곳도 발견되지 않았다.

최종 보스전 101 연속 패링과 회수 후 첫 평타, 드로이드 일반전의 단발과 탄 반사 PIE가 통과했다. 정식·프로파일링 참조 패키지 중 이번에 변경된 58개를 별도 폴더에 복원했다. 원복 시 `D:/UE5_Archive/ProjectStellar/2026-12-08-W09-Defense-Guard-Parry/before` 아래의 원래 경로와 SHA-256을 사용한다. [이동 전·후 검증](</D:/UE5_Archive/ProjectStellar/2026-12-08-W09-Defense-Guard-Parry/evidence/def10-validation.json>) · [보스 101](</D:/UE5_Archive/ProjectStellar/2026-12-08-W09-Defense-Guard-Parry/evidence/motion9-def10.json>) · [탄 반사·단발](</D:/UE5_Archive/ProjectStellar/2026-12-08-W09-Defense-Guard-Parry/evidence/def10-rifle.log>) · [복원 결과](</D:/UE5_Archive/ProjectStellar/2026-12-08-W09-Defense-Guard-Parry/restore-result.txt>)

## Q 대시와 카운터 러시의 전용 시퀀스

| 기능 | 현재 몽타주 | 실제로 재생하는 시퀀스 |
| --- | --- | --- |
| Q 대시 | `/Game/04_Montage/Stellar/Rush/GroundDash/AM_Stellar_GroundDash` | `/Game/03_Animation/Stellar/Rush/GroundDash/AS_Stellar_GroundDash_Locked` |
| 저스트 회피 후 카운터 러시 | `/Game/04_Montage/Stellar/Counter/Rush/AM_Stellar_CounterRush` | `/Game/03_Animation/Stellar/Counter/Rush/AS_Stellar_CounterRush_Locked` |
| 후속 카운터 콤보 | `/Game/04_Montage/Stellar/Counter/Combo/AM_Stellar_CounterAttack_Combo` | `/Game/03_Animation/Stellar/Counter/Combo`의 `AS_Stellar_Combo_03_01_RM`부터 `03_04_RM`까지 4개를 차례로 재생 |

직전 버전에서 두 대시가 공유하던 `/Game/03_Animation/Stellar/Counter/Rush/AS_Stellar_Rush_Locked`의 모션을 Q 전용 시퀀스로 복제하고 원래 패키지를 카운터 러시 전용 이름으로 옮겼다. 언리얼 에디터를 새로 열어 확인한 결과, 각 시퀀스를 직접 참조하는 패키지는 표의 해당 몽타주 하나씩이다. 보스전과 드로이드 일반전에서 공용 플레이어의 GroundDash·CounterRush·CounterAttack 액션도 표의 몽타주를 읽었다. [분리 전 공유본 기록](</D:/UE5_Archive/ProjectStellar/2026-12-08-W09-Counter-Rush-Combo/evidence/shared-sequence.json>) · [분리 후 직접 참조와 맵별 연결](</D:/UE5_Archive/ProjectStellar/2026-12-08-W09-Dash-Independent-Sequences/evidence/dash12-reloaded.json>)

두 시퀀스의 F0~95 본 자세와 루트 설정은 분리 전과 일치한다. 두 몽타주의 FullBody 세그먼트는 0~1.583초를 1회 사용하며 세그먼트 속도는 1.0, 몽타주 Rate Scale은 0.8이다. 노티파이의 시작 시각·지속 시간과 후속 콤보의 구성도 대조했다. 에디터 빌드와 자동 검사 5건이 통과했다. D:의 별도 폴더에서 전용 시퀀스 2개와 몽타주 2개를 복원했고, 현재 체크아웃의 런타임 패키지 1,355개가 복원 목록과 일치했다. 분리 전 패키지는 같은 백업의 `before/Content`에 있다. [자동 검사](</D:/UE5_Archive/ProjectStellar/2026-12-08-W09-Dash-Independent-Sequences/evidence/dash12-tests.log>) · [복원 결과](</D:/UE5_Archive/ProjectStellar/2026-12-08-W09-Dash-Independent-Sequences/restore-result.txt>)

## 00_Profiling · 52개

| 이전 패키지 | 현재 패키지 | 종류 | 결과 |
| --- | --- | --- | --- |
| `/Game/00_Profiling/00_AI_Performance/00_Common/BP_AIPerf_FixedCamera` | `/Game/00_Profiling/00_AI_Performance/00_Common/BP_AIPerf_FixedCamera` | Blueprint | 유지 |
| `/Game/00_Profiling/00_AI_Performance/00_Common/BP_AIProfilingLabel` | `/Game/00_Profiling/00_AI_Performance/00_Common/BP_AIProfilingLabel` | Blueprint | 유지 |
| `/Game/00_Profiling/00_AI_Performance/00_Common/GM_AIProfiling` | `/Game/00_Profiling/00_AI_Performance/00_Common/GM_AIProfiling` | Blueprint | 유지 |
| `/Game/00_Profiling/00_AI_Performance/00_Map/00_Baseline/MAP_AIPerf_Baseline_40Enemy` | `/Game/00_Profiling/00_AI_Performance/00_Map/00_Baseline/MAP_AIPerf_Baseline_40Enemy` | World | 유지 |
| `/Game/00_Profiling/00_AI_Performance/00_Map/00_Baseline/MAP_AIPerf_Baseline_80Enemy` | `/Game/00_Profiling/00_AI_Performance/00_Map/00_Baseline/MAP_AIPerf_Baseline_80Enemy` | World | 유지 |
| `/Game/00_Profiling/00_AI_Performance/00_Map/01_RenderCoverage/MAP_AIPerf_RenderCoverage_40Enemy` | `/Game/00_Profiling/00_AI_Performance/00_Map/01_RenderCoverage/MAP_AIPerf_RenderCoverage_40Enemy` | World | 유지 |
| `/Game/00_Profiling/00_AI_Performance/00_Map/01_RenderCoverage/MAP_AIPerf_RenderCoverage_80Enemy` | `/Game/00_Profiling/00_AI_Performance/00_Map/01_RenderCoverage/MAP_AIPerf_RenderCoverage_80Enemy` | World | 유지 |
| `/Game/00_Profiling/00_AI_Performance/00_Map/02_ObjectManagement/MAP_AIPerf_WeaponActor_40Enemy` | `/Game/00_Profiling/00_AI_Performance/00_Map/02_ObjectManagement/MAP_AIPerf_WeaponActor_40Enemy` | World | 유지 |
| `/Game/00_Profiling/00_AI_Performance/00_Map/02_ObjectManagement/MAP_AIPerf_WeaponActor_80Enemy` | `/Game/00_Profiling/00_AI_Performance/00_Map/02_ObjectManagement/MAP_AIPerf_WeaponActor_80Enemy` | World | 유지 |
| `/Game/00_Profiling/00_AI_Performance/00_Map/03_Perception/MAP_AIPerf_Perception_40Enemy` | `/Game/00_Profiling/00_AI_Performance/00_Map/03_Perception/MAP_AIPerf_Perception_40Enemy` | World | 유지 |
| `/Game/00_Profiling/00_AI_Performance/00_Map/03_Perception/MAP_AIPerf_Perception_80Enemy` | `/Game/00_Profiling/00_AI_Performance/00_Map/03_Perception/MAP_AIPerf_Perception_80Enemy` | World | 유지 |
| `/Game/00_Profiling/00_AI_Performance/00_Map/04_AnimationLOD/MAP_AIPerf_AnimationLOD_40Enemy` | `/Game/00_Profiling/00_AI_Performance/00_Map/04_AnimationLOD/MAP_AIPerf_AnimationLOD_40Enemy` | World | 유지 |
| `/Game/00_Profiling/00_AI_Performance/00_Map/04_AnimationLOD/MAP_AIPerf_AnimationLOD_80Enemy` | `/Game/00_Profiling/00_AI_Performance/00_Map/04_AnimationLOD/MAP_AIPerf_AnimationLOD_80Enemy` | World | 유지 |
| `/Game/00_Profiling/00_AI_Performance/00_Map/05_MovementNav/MAP_AIPerf_MovementNav_40Enemy` | `/Game/00_Profiling/00_AI_Performance/00_Map/05_MovementNav/MAP_AIPerf_MovementNav_40Enemy` | World | 유지 |
| `/Game/00_Profiling/00_AI_Performance/00_Map/05_MovementNav/MAP_AIPerf_MovementNav_80Enemy` | `/Game/00_Profiling/00_AI_Performance/00_Map/05_MovementNav/MAP_AIPerf_MovementNav_80Enemy` | World | 유지 |
| `/Game/00_Profiling/00_AI_Performance/00_Map/06_BTUpdateInterval/MAP_AIPerf_BTUpdateInterval_40Enemy` | `/Game/00_Profiling/00_AI_Performance/00_Map/06_BTUpdateInterval/MAP_AIPerf_BTUpdateInterval_40Enemy` | World | 유지 |
| `/Game/00_Profiling/00_AI_Performance/00_Map/06_BTUpdateInterval/MAP_AIPerf_BTUpdateInterval_80Enemy` | `/Game/00_Profiling/00_AI_Performance/00_Map/06_BTUpdateInterval/MAP_AIPerf_BTUpdateInterval_80Enemy` | World | 유지 |
| `/Game/00_Profiling/00_AI_Performance/00_Map/07_AlertCap/MAP_AIPerf_AlertCap_40Enemy` | `/Game/00_Profiling/00_AI_Performance/00_Map/07_AlertCap/MAP_AIPerf_AlertCap_40Enemy` | World | 유지 |
| `/Game/00_Profiling/00_AI_Performance/00_Map/07_AlertCap/MAP_AIPerf_AlertCap_80Enemy` | `/Game/00_Profiling/00_AI_Performance/00_Map/07_AlertCap/MAP_AIPerf_AlertCap_80Enemy` | World | 유지 |
| `/Game/00_Profiling/00_AI_Performance/00_Map/08_ObserveIntent/MAP_AIPerf_ObserveIntent_40Enemy` | `/Game/00_Profiling/00_AI_Performance/00_Map/08_ObserveIntent/MAP_AIPerf_ObserveIntent_40Enemy` | World | 유지 |
| `/Game/00_Profiling/00_AI_Performance/00_Map/08_ObserveIntent/MAP_AIPerf_ObserveIntent_80Enemy` | `/Game/00_Profiling/00_AI_Performance/00_Map/08_ObserveIntent/MAP_AIPerf_ObserveIntent_80Enemy` | World | 유지 |
| `/Game/00_Profiling/00_AI_Performance/00_Map/09_CombatCollision/MAP_AIPerf_CombatCollision_40Enemy` | `/Game/00_Profiling/00_AI_Performance/00_Map/09_CombatCollision/MAP_AIPerf_CombatCollision_40Enemy` | World | 유지 |
| `/Game/00_Profiling/00_AI_Performance/00_Map/09_CombatCollision/MAP_AIPerf_CombatCollision_80Enemy` | `/Game/00_Profiling/00_AI_Performance/00_Map/09_CombatCollision/MAP_AIPerf_CombatCollision_80Enemy` | World | 유지 |
| `/Game/00_Profiling/00_AI_Performance/00_Map/10_CombatFeedback/MAP_AIPerf_CombatFeedback_40Enemy` | `/Game/00_Profiling/00_AI_Performance/00_Map/10_CombatFeedback/MAP_AIPerf_CombatFeedback_40Enemy` | World | 유지 |
| `/Game/00_Profiling/00_AI_Performance/00_Map/10_CombatFeedback/MAP_AIPerf_CombatFeedback_80Enemy` | `/Game/00_Profiling/00_AI_Performance/00_Map/10_CombatFeedback/MAP_AIPerf_CombatFeedback_80Enemy` | World | 유지 |
| `/Game/00_Profiling/00_AI_Performance/00_Map/11_EnemyActorTick/MAP_AIPerf_EnemyActorTick_40Enemy` | `/Game/00_Profiling/00_AI_Performance/00_Map/11_EnemyActorTick/MAP_AIPerf_EnemyActorTick_40Enemy` | World | 유지 |
| `/Game/00_Profiling/00_AI_Performance/00_Map/11_EnemyActorTick/MAP_AIPerf_EnemyActorTick_80Enemy` | `/Game/00_Profiling/00_AI_Performance/00_Map/11_EnemyActorTick/MAP_AIPerf_EnemyActorTick_80Enemy` | World | 유지 |
| `/Game/00_Profiling/00_AI_Performance/00_Map/12_StatePolicy/MAP_AIPerf_StatePolicy_40Enemy` | `/Game/00_Profiling/00_AI_Performance/00_Map/12_StatePolicy/MAP_AIPerf_StatePolicy_40Enemy` | World | 유지 |
| `/Game/00_Profiling/00_AI_Performance/00_Map/12_StatePolicy/MAP_AIPerf_StatePolicy_80Enemy` | `/Game/00_Profiling/00_AI_Performance/00_Map/12_StatePolicy/MAP_AIPerf_StatePolicy_80Enemy` | World | 유지 |
| `/Game/00_Profiling/00_AI_Performance/00_Map/GM_AIPerf_Default` | `/Game/00_Profiling/00_AI_Performance/00_Map/GM_AIPerf_Default` | Blueprint | 유지 |
| `/Game/00_Profiling/00_AI_Performance/01_Character/01_Player/BP_AIPerf_CPlayer` | `/Game/00_Profiling/00_AI_Performance/01_Character/01_Player/BP_AIPerf_CPlayer` | Blueprint | 유지 |
| `/Game/00_Profiling/00_AI_Performance/01_Character/01_Player/BP_AIPerf_CPlayer_Edit` | `/Game/00_Profiling/00_AI_Performance/01_Character/01_Player/BP_AIPerf_CPlayer_Edit` | Blueprint | 유지 |
| `/Game/00_Profiling/00_AI_Performance/01_Character/02_Enemy/BP_AIPerf_Enemy` | `/Game/00_Profiling/00_AI_Performance/01_Character/02_Enemy/BP_AIPerf_Enemy` | Blueprint | 유지 |
| `/Game/00_Profiling/00_AI_Performance/01_Character/02_Enemy/BP_AIPerf_RenderCoverage_Enemy` | `/Game/00_Profiling/00_AI_Performance/01_Character/02_Enemy/BP_AIPerf_RenderCoverage_Enemy` | Blueprint | 유지 |
| `/Game/00_Profiling/00_AI_Performance/02_Controller/01_Player/BP_AIPerf_CPlayerController` | `/Game/00_Profiling/00_AI_Performance/02_Controller/01_Player/BP_AIPerf_CPlayerController` | Blueprint | 유지 |
| `/Game/00_Profiling/00_AI_Performance/02_Controller/02_Enemy/AI/BehaviorTree/BT_AIPerf_Default` | `/Game/00_Profiling/00_AI_Performance/02_Controller/02_Enemy/AI/BehaviorTree/BT_AIPerf_Default` | BehaviorTree | 유지 |
| `/Game/00_Profiling/00_AI_Performance/02_Controller/02_Enemy/AI/BehaviorTree/State/BT_AIPerf_Alert` | `/Game/00_Profiling/00_AI_Performance/02_Controller/02_Enemy/AI/BehaviorTree/State/BT_AIPerf_Alert` | BehaviorTree | 유지 |
| `/Game/00_Profiling/00_AI_Performance/02_Controller/02_Enemy/AI/BehaviorTree/State/BT_AIPerf_Chase` | `/Game/00_Profiling/00_AI_Performance/02_Controller/02_Enemy/AI/BehaviorTree/State/BT_AIPerf_Chase` | BehaviorTree | 유지 |
| `/Game/00_Profiling/00_AI_Performance/02_Controller/02_Enemy/AI/BehaviorTree/State/BT_AIPerf_Dead` | `/Game/00_Profiling/00_AI_Performance/02_Controller/02_Enemy/AI/BehaviorTree/State/BT_AIPerf_Dead` | BehaviorTree | 유지 |
| `/Game/00_Profiling/00_AI_Performance/02_Controller/02_Enemy/AI/BehaviorTree/State/BT_AIPerf_Engage` | `/Game/00_Profiling/00_AI_Performance/02_Controller/02_Enemy/AI/BehaviorTree/State/BT_AIPerf_Engage` | BehaviorTree | 유지 |
| `/Game/00_Profiling/00_AI_Performance/02_Controller/02_Enemy/AI/BehaviorTree/State/BT_AIPerf_HitReact` | `/Game/00_Profiling/00_AI_Performance/02_Controller/02_Enemy/AI/BehaviorTree/State/BT_AIPerf_HitReact` | BehaviorTree | 유지 |
| `/Game/00_Profiling/00_AI_Performance/02_Controller/02_Enemy/AI/BehaviorTree/State/BT_AIPerf_Idle` | `/Game/00_Profiling/00_AI_Performance/02_Controller/02_Enemy/AI/BehaviorTree/State/BT_AIPerf_Idle` | BehaviorTree | 유지 |
| `/Game/00_Profiling/00_AI_Performance/02_Controller/02_Enemy/AI/BehaviorTree/State/BT_AIPerf_Investigate` | `/Game/00_Profiling/00_AI_Performance/02_Controller/02_Enemy/AI/BehaviorTree/State/BT_AIPerf_Investigate` | BehaviorTree | 유지 |
| `/Game/00_Profiling/00_AI_Performance/02_Controller/02_Enemy/AI/BehaviorTree/State/BT_AIPerf_Observe` | `/Game/00_Profiling/00_AI_Performance/02_Controller/02_Enemy/AI/BehaviorTree/State/BT_AIPerf_Observe` | BehaviorTree | 유지 |
| `/Game/00_Profiling/00_AI_Performance/02_Controller/02_Enemy/AI/BehaviorTree/State/Sub/SBT_AIPerf_Attack` | `/Game/00_Profiling/00_AI_Performance/02_Controller/02_Enemy/AI/BehaviorTree/State/Sub/SBT_AIPerf_Attack` | BehaviorTree | 유지 |
| `/Game/00_Profiling/00_AI_Performance/02_Controller/02_Enemy/AI/BehaviorTree/State/Sub/SBT_AIPerf_Engage_Positioning` | `/Game/00_Profiling/00_AI_Performance/02_Controller/02_Enemy/AI/BehaviorTree/State/Sub/SBT_AIPerf_Engage_Positioning` | BehaviorTree | 유지 |
| `/Game/00_Profiling/00_AI_Performance/02_Controller/02_Enemy/AI/Blackboard/BB_AIPerf_Default` | `/Game/00_Profiling/00_AI_Performance/02_Controller/02_Enemy/AI/Blackboard/BB_AIPerf_Default` | BlackboardData | 유지 |
| `/Game/00_Profiling/00_AI_Performance/02_Controller/02_Enemy/AI/PatrolPath/Default/BP_AIPerf_PatrolPath_Default` | `/Game/00_Profiling/00_AI_Performance/02_Controller/02_Enemy/AI/PatrolPath/Default/BP_AIPerf_PatrolPath_Default` | Blueprint | 유지 |
| `/Game/00_Profiling/00_AI_Performance/02_Controller/02_Enemy/AI/PatrolPath/Default/BP_AIPerf_PatrolPoint_Default` | `/Game/00_Profiling/00_AI_Performance/02_Controller/02_Enemy/AI/PatrolPath/Default/BP_AIPerf_PatrolPoint_Default` | Blueprint | 유지 |
| `/Game/00_Profiling/00_AI_Performance/02_Controller/02_Enemy/BP_AIPerf_CAIController` | `/Game/00_Profiling/00_AI_Performance/02_Controller/02_Enemy/BP_AIPerf_CAIController` | Blueprint | 유지 |
| `/Game/00_Profiling/00_AI_Performance/03_Animation/ABP_AIPerf_Character` | `/Game/00_Profiling/00_AI_Performance/03_Animation/ABP_AIPerf_Character` | AnimBlueprint | 유지 |
| `/Game/00_Profiling/00_AI_Performance/99_Environment/Materials/M_AIPerf_Tiles_Black` | `/Game/00_Profiling/00_AI_Performance/99_Environment/Materials/MI_AIPerf_Tiles_Black` | MaterialInstanceConstant | 이동 |

## 01_Character · 281개

| 이전 패키지 | 현재 패키지 | 종류 | 결과 |
| --- | --- | --- | --- |
| `/Game/01_Character/01_Player/BP_CPlayer` | D: 백업 | Blueprint | D: 보관 후 프로젝트 제거 |
| `/Game/01_Character/01_Player/BP_CPlayer_Stellar` | D: 백업 | Blueprint | D: 보관 후 프로젝트 제거 |
| `/Game/01_Character/01_Player/Quinn/BP_CPlayer` | `/Game/01_Character/01_Player/Quinn/BP_Player_Quinn` | Blueprint | 이동 |
| `/Game/01_Character/01_Player/Stellar/ABP_Character_Stellar` | `/Game/01_Character/01_Player/Stellar/ABP_Stellar` | AnimBlueprint | 대표본 통합 · 이전 파일 D: 보관 |
| `/Game/01_Character/01_Player/Stellar/BP_CPlayer_Stellar` | `/Game/01_Character/01_Player/Stellar/BP_Player_Stellar` | Blueprint | 대표본 통합 · 이전 파일 D: 보관 |
| `/Game/01_Character/01_Player/Stellar/BP_CPlayer_Stellar_Annihilator` | `/Game/01_Character/01_Player/Stellar/BP_Player_Stellar` | Blueprint | 대표본 통합 · 이전 파일 D: 보관 |
| `/Game/01_Character/01_Player/Stellar/BP_CPlayer_Stellar_DroidEncounter` | `/Game/01_Character/01_Player/Stellar/BP_Player_Stellar` | Blueprint | 대표본 통합 · 이전 파일 D: 보관 |
| `/Game/01_Character/01_Player/Stellar/BP_CPlayer_Stellar_EncounterBase` | `/Game/01_Character/01_Player/Stellar/BP_Player_Stellar` | Blueprint | 대표본 통합 · 이전 파일 D: 보관 |
| `/Game/01_Character/02_Enemy/BP_CEnemy` | D: 백업 | Blueprint | D: 보관 후 프로젝트 제거 |
| `/Game/01_Character/02_Enemy/Droids/Military/ABP_Military_Rifle` | `/Game/01_Character/02_Enemy/Droids/Ranger/ABP_Ranger` | AnimBlueprint | 이동 |
| `/Game/01_Character/02_Enemy/Droids/Military/BP_Military_Rifleman` | `/Game/01_Character/02_Enemy/Droids/Ranger/BP_Enemy_Ranger` | Blueprint | 이동 |
| `/Game/01_Character/02_Enemy/Droids/White/ABP_White_Melee` | `/Game/01_Character/02_Enemy/Droids/Striker/ABP_Striker` | AnimBlueprint | 이동 |
| `/Game/01_Character/02_Enemy/Droids/White/BP_White_Droid` | `/Game/01_Character/02_Enemy/Droids/Striker/BP_Enemy_Striker` | Blueprint | 이동 |
| `/Game/01_Character/02_Enemy/Quinn/ABP_Character` | `/Game/01_Character/01_Player/Quinn/ABP_Quinn` | AnimBlueprint | 이동 |
| `/Game/01_Character/02_Enemy/Quinn/BP_CEnemy` | `/Game/01_Character/02_Enemy/Quinn/BP_Enemy_Quinn` | Blueprint | 이동 |
| `/Game/01_Character/03_Boss/Annihilator/ABP_Annihilator_Encounter` | `/Game/01_Character/03_Boss/Annihilator/ABP_Annihilator` | AnimBlueprint | 대표본 통합 · 이전 파일 D: 보관 |
| `/Game/01_Character/03_Boss/Annihilator/ABP_Character_Annihilator` | `/Game/01_Character/03_Boss/Annihilator/ABP_Annihilator` | AnimBlueprint | 대표본 통합 · 이전 파일 D: 보관 |
| `/Game/01_Character/03_Boss/Annihilator/BP_CEnemy_Annihilator` | `/Game/01_Character/03_Boss/Annihilator/BP_Boss_Annihilator` | Blueprint | 이동 |
| `/Game/01_Character/Asset/Annihilator/Materials/MI_AnnihilatorBody_Dissolve` | `/Game/01_Character/Asset/Annihilator/Materials/MI_AnnihilatorBody_Dissolve` | MaterialInstanceConstant | 유지 |
| `/Game/01_Character/Asset/Annihilator/Materials/M_AnnihilatorBody_Dissolve` | `/Game/01_Character/Asset/Annihilator/Materials/M_AnnihilatorBody_Dissolve` | Material | 유지 |
| `/Game/01_Character/Asset/Annihilator/Materials/Robot` | `/Game/01_Character/Asset/Annihilator/Materials/MI_Robot` | MaterialInstanceConstant | 이동 |
| `/Game/01_Character/Asset/Annihilator/Mesh/Robot_Annihilator` | `/Game/01_Character/Asset/Annihilator/Mesh/SKM_Robot_Annihilator` | SkeletalMesh | 이동 |
| `/Game/01_Character/Asset/Annihilator/Mesh/Robot_Annihilator_PhysicsAsset` | `/Game/01_Character/Asset/Annihilator/Mesh/PA_Robot_Annihilator` | PhysicsAsset | 이동 |
| `/Game/01_Character/Asset/Annihilator/Mesh/Robot_Annihilator_Skeleton` | `/Game/01_Character/Asset/Annihilator/Mesh/SKEL_Robot_Annihilator` | Skeleton | 이동 |
| `/Game/01_Character/Asset/Annihilator/Textures/Robot_Ambient_Occlusion` | `/Game/01_Character/Asset/Annihilator/Textures/T_Robot_Ambient_Occlusion` | Texture2D | 이동 |
| `/Game/01_Character/Asset/Annihilator/Textures/Robot_BaseColor` | `/Game/01_Character/Asset/Annihilator/Textures/T_Robot_BaseColor` | Texture2D | 이동 |
| `/Game/01_Character/Asset/Annihilator/Textures/Robot_Metallic` | `/Game/01_Character/Asset/Annihilator/Textures/T_Robot_Metallic` | Texture2D | 이동 |
| `/Game/01_Character/Asset/Annihilator/Textures/Robot_Normal` | `/Game/01_Character/Asset/Annihilator/Textures/T_Robot_Normal` | Texture2D | 이동 |
| `/Game/01_Character/Asset/Annihilator/Textures/Robot_Roughness` | `/Game/01_Character/Asset/Annihilator/Textures/T_Robot_Roughness` | Texture2D | 이동 |
| `/Game/01_Character/Asset/Mannequin/Materials/Functions/CA_Mannequin` | `/Game/01_Character/Asset/Mannequin/Materials/Functions/CA_Mannequin` | CurveLinearColorAtlas | 유지 |
| `/Game/01_Character/Asset/Mannequin/Materials/Functions/ChromaticCurve` | `/Game/01_Character/Asset/Mannequin/Materials/Functions/CC_ChromaticCurve` | CurveLinearColor | 이동 |
| `/Game/01_Character/Asset/Mannequin/Materials/Functions/MF_Diffraction` | `/Game/01_Character/Asset/Mannequin/Materials/Functions/MF_Diffraction` | MaterialFunction | 유지 |
| `/Game/01_Character/Asset/Mannequin/Materials/Functions/MF_logo3layers` | `/Game/01_Character/Asset/Mannequin/Materials/Functions/MF_logo3layers` | MaterialFunction | 원본 철자 유지 |
| `/Game/01_Character/Asset/Mannequin/Materials/Functions/ML_BaseColorFallOff` | `/Game/01_Character/Asset/Mannequin/Materials/Functions/MF_ML_BaseColorFallOff` | MaterialFunction | 이동 |
| `/Game/01_Character/Asset/Mannequin/Materials/Instances/Quinn/MI_Quinn_01` | `/Game/01_Character/Asset/Mannequin/Materials/Instances/Quinn/MI_Quinn_01` | MaterialInstanceConstant | 유지 |
| `/Game/01_Character/Asset/Mannequin/Materials/Instances/Quinn/MI_Quinn_01_Dissolve` | `/Game/01_Character/Asset/Mannequin/Materials/Instances/Quinn/MI_Quinn_01_Dissolve` | MaterialInstanceConstant | 유지 |
| `/Game/01_Character/Asset/Mannequin/Materials/Instances/Quinn/MI_Quinn_02` | `/Game/01_Character/Asset/Mannequin/Materials/Instances/Quinn/MI_Quinn_02` | MaterialInstanceConstant | 유지 |
| `/Game/01_Character/Asset/Mannequin/Materials/Instances/Quinn/MI_Quinn_02_Dissolve` | `/Game/01_Character/Asset/Mannequin/Materials/Instances/Quinn/MI_Quinn_02_Dissolve` | MaterialInstanceConstant | 유지 |
| `/Game/01_Character/Asset/Mannequin/Materials/M_Mannequin` | `/Game/01_Character/Asset/Mannequin/Materials/M_Mannequin` | Material | 유지 |
| `/Game/01_Character/Asset/Mannequin/Materials/M_Mannequin_Dissolve` | `/Game/01_Character/Asset/Mannequin/Materials/M_Mannequin_Dissolve` | Material | 유지 |
| `/Game/01_Character/Asset/Mannequin/Mesh/PA_Mannequin_Portfolio` | `/Game/01_Character/Asset/Mannequin/Mesh/PA_Mannequin_Portfolio` | PhysicsAsset | 유지 |
| `/Game/01_Character/Asset/Mannequin/Mesh/SKM_Quinn_Portfolio` | `/Game/01_Character/Asset/Mannequin/Mesh/SKM_Quinn_Portfolio` | SkeletalMesh | 유지 |
| `/Game/01_Character/Asset/Mannequin/Mesh/SKM_Quinn_Portfolio_Skeleton` | `/Game/01_Character/Asset/Mannequin/Mesh/SKEL_Quinn_Portfolio` | Skeleton | 이동 |
| `/Game/01_Character/Asset/Mannequin/Textures/Manny/T_Manny_01_ASAOPMASK_MSK` | `/Game/01_Character/Asset/Mannequin/Textures/Manny/T_Manny_01_ASAOPMASK_MSK` | Texture2D | 유지 |
| `/Game/01_Character/Asset/Mannequin/Textures/Manny/T_Manny_01_BN` | `/Game/01_Character/Asset/Mannequin/Textures/Manny/T_Manny_01_BN` | Texture2D | 유지 |
| `/Game/01_Character/Asset/Mannequin/Textures/Manny/T_Manny_01_CCRCCPlastic_MSK` | `/Game/01_Character/Asset/Mannequin/Textures/Manny/T_Manny_01_CCRCCPlastic_MSK` | Texture2D | 유지 |
| `/Game/01_Character/Asset/Mannequin/Textures/Manny/T_Manny_01_D` | `/Game/01_Character/Asset/Mannequin/Textures/Manny/T_Manny_01_D` | Texture2D | 유지 |
| `/Game/01_Character/Asset/Mannequin/Textures/Manny/T_Manny_01_MSR_MSK` | `/Game/01_Character/Asset/Mannequin/Textures/Manny/T_Manny_01_MSR_MSK` | Texture2D | 유지 |
| `/Game/01_Character/Asset/Mannequin/Textures/Manny/T_Manny_01_N` | `/Game/01_Character/Asset/Mannequin/Textures/Manny/T_Manny_01_N` | Texture2D | 유지 |
| `/Game/01_Character/Asset/Mannequin/Textures/Manny/T_Manny_01_Tan` | `/Game/01_Character/Asset/Mannequin/Textures/Manny/T_Manny_01_Tan` | Texture2D | 유지 |
| `/Game/01_Character/Asset/Mannequin/Textures/Manny/T_Manny_02_ASAOPMASK_MSK` | `/Game/01_Character/Asset/Mannequin/Textures/Manny/T_Manny_02_ASAOPMASK_MSK` | Texture2D | 유지 |
| `/Game/01_Character/Asset/Mannequin/Textures/Manny/T_Manny_02_BN` | `/Game/01_Character/Asset/Mannequin/Textures/Manny/T_Manny_02_BN` | Texture2D | 유지 |
| `/Game/01_Character/Asset/Mannequin/Textures/Manny/T_Manny_02_CCRCCPlastic_MSK` | `/Game/01_Character/Asset/Mannequin/Textures/Manny/T_Manny_02_CCRCCPlastic_MSK` | Texture2D | 유지 |
| `/Game/01_Character/Asset/Mannequin/Textures/Manny/T_Manny_02_D` | `/Game/01_Character/Asset/Mannequin/Textures/Manny/T_Manny_02_D` | Texture2D | 유지 |
| `/Game/01_Character/Asset/Mannequin/Textures/Manny/T_Manny_02_MSR_MSK` | `/Game/01_Character/Asset/Mannequin/Textures/Manny/T_Manny_02_MSR_MSK` | Texture2D | 유지 |
| `/Game/01_Character/Asset/Mannequin/Textures/Manny/T_Manny_02_N` | `/Game/01_Character/Asset/Mannequin/Textures/Manny/T_Manny_02_N` | Texture2D | 유지 |
| `/Game/01_Character/Asset/Mannequin/Textures/Manny/T_Manny_02_Tan` | `/Game/01_Character/Asset/Mannequin/Textures/Manny/T_Manny_02_Tan` | Texture2D | 유지 |
| `/Game/01_Character/Asset/Mannequin/Textures/Quinn/T_Quinn_01ID_BN` | `/Game/01_Character/Asset/Mannequin/Textures/Quinn/T_Quinn_01ID_BN` | Texture2D | 유지 |
| `/Game/01_Character/Asset/Mannequin/Textures/Quinn/T_Quinn_01ID_D` | `/Game/01_Character/Asset/Mannequin/Textures/Quinn/T_Quinn_01ID_D` | Texture2D | 유지 |
| `/Game/01_Character/Asset/Mannequin/Textures/Quinn/T_Quinn_01ID_MSR_MSK` | `/Game/01_Character/Asset/Mannequin/Textures/Quinn/T_Quinn_01ID_MSR_MSK` | Texture2D | 유지 |
| `/Game/01_Character/Asset/Mannequin/Textures/Quinn/T_Quinn_01ID_N` | `/Game/01_Character/Asset/Mannequin/Textures/Quinn/T_Quinn_01ID_N` | Texture2D | 유지 |
| `/Game/01_Character/Asset/Mannequin/Textures/Quinn/T_Quinn_01ID_Tan` | `/Game/01_Character/Asset/Mannequin/Textures/Quinn/T_Quinn_01ID_Tan` | Texture2D | 유지 |
| `/Game/01_Character/Asset/Mannequin/Textures/Quinn/T_Quinn_01_ASAOMASK_MSK` | `/Game/01_Character/Asset/Mannequin/Textures/Quinn/T_Quinn_01_ASAOMASK_MSK` | Texture2D | 유지 |
| `/Game/01_Character/Asset/Mannequin/Textures/Quinn/T_Quinn_01_CCRCCPlastic_MSK` | `/Game/01_Character/Asset/Mannequin/Textures/Quinn/T_Quinn_01_CCRCCPlastic_MSK` | Texture2D | 유지 |
| `/Game/01_Character/Asset/Mannequin/Textures/Quinn/T_Quinn_02ID_BN` | `/Game/01_Character/Asset/Mannequin/Textures/Quinn/T_Quinn_02ID_BN` | Texture2D | 유지 |
| `/Game/01_Character/Asset/Mannequin/Textures/Quinn/T_Quinn_02ID_D` | `/Game/01_Character/Asset/Mannequin/Textures/Quinn/T_Quinn_02ID_D` | Texture2D | 유지 |
| `/Game/01_Character/Asset/Mannequin/Textures/Quinn/T_Quinn_02ID_MSR_MSK` | `/Game/01_Character/Asset/Mannequin/Textures/Quinn/T_Quinn_02ID_MSR_MSK` | Texture2D | 유지 |
| `/Game/01_Character/Asset/Mannequin/Textures/Quinn/T_Quinn_02ID_N` | `/Game/01_Character/Asset/Mannequin/Textures/Quinn/T_Quinn_02ID_N` | Texture2D | 유지 |
| `/Game/01_Character/Asset/Mannequin/Textures/Quinn/T_Quinn_02ID_Tan` | `/Game/01_Character/Asset/Mannequin/Textures/Quinn/T_Quinn_02ID_Tan` | Texture2D | 유지 |
| `/Game/01_Character/Asset/Mannequin/Textures/Quinn/T_Quinn_02_ASAOMASK_MSK` | `/Game/01_Character/Asset/Mannequin/Textures/Quinn/T_Quinn_02_ASAOMASK_MSK` | Texture2D | 유지 |
| `/Game/01_Character/Asset/Mannequin/Textures/Quinn/T_Quinn_02_CCRCCPlastic_MSK` | `/Game/01_Character/Asset/Mannequin/Textures/Quinn/T_Quinn_02_CCRCCPlastic_MSK` | Texture2D | 유지 |
| `/Game/01_Character/Asset/Mannequin/Textures/Shared/T_UE_Logo_M` | `/Game/01_Character/Asset/Mannequin/Textures/Shared/T_UE_Logo_M` | Texture2D | 유지 |
| `/Game/01_Character/Asset/StellarGirlCeleste/Materials/Body/MI_CELESTE_BODY_01` | `/Game/01_Character/Asset/StellarGirlCeleste/Materials/Body/MI_CELESTE_BODY_01` | MaterialInstanceConstant | 유지 |
| `/Game/01_Character/Asset/StellarGirlCeleste/Materials/Body/MI_CELESTE_BODY_02` | `/Game/01_Character/Asset/StellarGirlCeleste/Materials/Body/MI_CELESTE_BODY_02` | MaterialInstanceConstant | 유지 |
| `/Game/01_Character/Asset/StellarGirlCeleste/Materials/Body/MI_CELESTE_CARUNCLE_01` | `/Game/01_Character/Asset/StellarGirlCeleste/Materials/Body/MI_CELESTE_CARUNCLE_01` | MaterialInstanceConstant | 유지 |
| `/Game/01_Character/Asset/StellarGirlCeleste/Materials/Body/MI_CELESTE_EYES_Alternative_01` | `/Game/01_Character/Asset/StellarGirlCeleste/Materials/Body/MI_CELESTE_EYES_Alternative_01` | MaterialInstanceConstant | 유지 |
| `/Game/01_Character/Asset/StellarGirlCeleste/Materials/Body/MI_CELESTE_EYES_Alternative_02` | `/Game/01_Character/Asset/StellarGirlCeleste/Materials/Body/MI_CELESTE_EYES_Alternative_02` | MaterialInstanceConstant | 유지 |
| `/Game/01_Character/Asset/StellarGirlCeleste/Materials/Body/MI_CELESTE_EYES_Arcane` | `/Game/01_Character/Asset/StellarGirlCeleste/Materials/Body/MI_CELESTE_EYES_Arcane` | MaterialInstanceConstant | 유지 |
| `/Game/01_Character/Asset/StellarGirlCeleste/Materials/Body/MI_CELESTE_EYES_Blue` | `/Game/01_Character/Asset/StellarGirlCeleste/Materials/Body/MI_CELESTE_EYES_Blue` | MaterialInstanceConstant | 유지 |
| `/Game/01_Character/Asset/StellarGirlCeleste/Materials/Body/MI_CELESTE_EYES_Brown` | `/Game/01_Character/Asset/StellarGirlCeleste/Materials/Body/MI_CELESTE_EYES_Brown` | MaterialInstanceConstant | 유지 |
| `/Game/01_Character/Asset/StellarGirlCeleste/Materials/Body/MI_CELESTE_EYES_Cosmic_01` | `/Game/01_Character/Asset/StellarGirlCeleste/Materials/Body/MI_CELESTE_EYES_Cosmic_01` | MaterialInstanceConstant | 유지 |
| `/Game/01_Character/Asset/StellarGirlCeleste/Materials/Body/MI_CELESTE_EYES_Cosmic_02` | `/Game/01_Character/Asset/StellarGirlCeleste/Materials/Body/MI_CELESTE_EYES_Cosmic_02` | MaterialInstanceConstant | 유지 |
| `/Game/01_Character/Asset/StellarGirlCeleste/Materials/Body/MI_CELESTE_EYES_Cosmic_03` | `/Game/01_Character/Asset/StellarGirlCeleste/Materials/Body/MI_CELESTE_EYES_Cosmic_03` | MaterialInstanceConstant | 유지 |
| `/Game/01_Character/Asset/StellarGirlCeleste/Materials/Body/MI_CELESTE_EYES_Cosmic_04` | `/Game/01_Character/Asset/StellarGirlCeleste/Materials/Body/MI_CELESTE_EYES_Cosmic_04` | MaterialInstanceConstant | 유지 |
| `/Game/01_Character/Asset/StellarGirlCeleste/Materials/Body/MI_CELESTE_EYES_Cosmic_05` | `/Game/01_Character/Asset/StellarGirlCeleste/Materials/Body/MI_CELESTE_EYES_Cosmic_05` | MaterialInstanceConstant | 유지 |
| `/Game/01_Character/Asset/StellarGirlCeleste/Materials/Body/MI_CELESTE_EYES_Gray` | `/Game/01_Character/Asset/StellarGirlCeleste/Materials/Body/MI_CELESTE_EYES_Gray` | MaterialInstanceConstant | 유지 |
| `/Game/01_Character/Asset/StellarGirlCeleste/Materials/Body/MI_CELESTE_EYES_Green_01` | `/Game/01_Character/Asset/StellarGirlCeleste/Materials/Body/MI_CELESTE_EYES_Green_01` | MaterialInstanceConstant | 유지 |
| `/Game/01_Character/Asset/StellarGirlCeleste/Materials/Body/MI_CELESTE_EYES_Green_02` | `/Game/01_Character/Asset/StellarGirlCeleste/Materials/Body/MI_CELESTE_EYES_Green_02` | MaterialInstanceConstant | 유지 |
| `/Game/01_Character/Asset/StellarGirlCeleste/Materials/Body/MI_CELESTE_EYES_Green_03` | `/Game/01_Character/Asset/StellarGirlCeleste/Materials/Body/MI_CELESTE_EYES_Green_03` | MaterialInstanceConstant | 유지 |
| `/Game/01_Character/Asset/StellarGirlCeleste/Materials/Body/MI_CELESTE_EYES_Purple_01` | `/Game/01_Character/Asset/StellarGirlCeleste/Materials/Body/MI_CELESTE_EYES_Purple_01` | MaterialInstanceConstant | 유지 |
| `/Game/01_Character/Asset/StellarGirlCeleste/Materials/Body/MI_CELESTE_EYES_Purple_02` | `/Game/01_Character/Asset/StellarGirlCeleste/Materials/Body/MI_CELESTE_EYES_Purple_02` | MaterialInstanceConstant | 유지 |
| `/Game/01_Character/Asset/StellarGirlCeleste/Materials/Body/MI_CELESTE_EYES_Red_01` | `/Game/01_Character/Asset/StellarGirlCeleste/Materials/Body/MI_CELESTE_EYES_Red_01` | MaterialInstanceConstant | 유지 |
| `/Game/01_Character/Asset/StellarGirlCeleste/Materials/Body/MI_CELESTE_EYES_Red_02` | `/Game/01_Character/Asset/StellarGirlCeleste/Materials/Body/MI_CELESTE_EYES_Red_02` | MaterialInstanceConstant | 유지 |
| `/Game/01_Character/Asset/StellarGirlCeleste/Materials/Body/MI_CELESTE_EYES_Yellow_01` | `/Game/01_Character/Asset/StellarGirlCeleste/Materials/Body/MI_CELESTE_EYES_Yellow_01` | MaterialInstanceConstant | 유지 |
| `/Game/01_Character/Asset/StellarGirlCeleste/Materials/Body/MI_CELESTE_EYES_Yellow_02` | `/Game/01_Character/Asset/StellarGirlCeleste/Materials/Body/MI_CELESTE_EYES_Yellow_02` | MaterialInstanceConstant | 유지 |
| `/Game/01_Character/Asset/StellarGirlCeleste/Materials/Body/MI_CELESTE_HEAD_01` | `/Game/01_Character/Asset/StellarGirlCeleste/Materials/Body/MI_CELESTE_HEAD_01` | MaterialInstanceConstant | 유지 |
| `/Game/01_Character/Asset/StellarGirlCeleste/Materials/Body/MI_CELESTE_HEAD_02` | `/Game/01_Character/Asset/StellarGirlCeleste/Materials/Body/MI_CELESTE_HEAD_02` | MaterialInstanceConstant | 유지 |
| `/Game/01_Character/Asset/StellarGirlCeleste/Materials/Body/M_CELESTE_BODY` | `/Game/01_Character/Asset/StellarGirlCeleste/Materials/Body/M_CELESTE_BODY` | Material | 유지 |
| `/Game/01_Character/Asset/StellarGirlCeleste/Materials/Body/M_CELESTE_CARUNCLE` | `/Game/01_Character/Asset/StellarGirlCeleste/Materials/Body/M_CELESTE_CARUNCLE` | Material | 유지 |
| `/Game/01_Character/Asset/StellarGirlCeleste/Materials/Body/M_CELESTE_EYES` | `/Game/01_Character/Asset/StellarGirlCeleste/Materials/Body/M_CELESTE_EYES` | Material | 유지 |
| `/Game/01_Character/Asset/StellarGirlCeleste/Materials/Body/M_CELESTE_HEAD` | `/Game/01_Character/Asset/StellarGirlCeleste/Materials/Body/M_CELESTE_HEAD` | Material | 유지 |
| `/Game/01_Character/Asset/StellarGirlCeleste/Materials/Body/M_CELESTE_LASHES` | `/Game/01_Character/Asset/StellarGirlCeleste/Materials/Body/M_CELESTE_LASHES` | Material | 유지 |
| `/Game/01_Character/Asset/StellarGirlCeleste/Materials/Body/M_CELESTE_TEAR` | `/Game/01_Character/Asset/StellarGirlCeleste/Materials/Body/M_CELESTE_TEAR` | Material | 유지 |
| `/Game/01_Character/Asset/StellarGirlCeleste/Materials/Body/M_CELESTE_Teeth` | `/Game/01_Character/Asset/StellarGirlCeleste/Materials/Body/M_CELESTE_Teeth` | Material | 유지 |
| `/Game/01_Character/Asset/StellarGirlCeleste/Materials/Clothes/MI_CELESTE_CLOTH_01` | `/Game/01_Character/Asset/StellarGirlCeleste/Materials/Clothes/MI_CELESTE_CLOTH_01` | MaterialInstanceConstant | 유지 |
| `/Game/01_Character/Asset/StellarGirlCeleste/Materials/Clothes/MI_CELESTE_CLOTH_02` | `/Game/01_Character/Asset/StellarGirlCeleste/Materials/Clothes/MI_CELESTE_CLOTH_02` | MaterialInstanceConstant | 유지 |
| `/Game/01_Character/Asset/StellarGirlCeleste/Materials/Clothes/MI_CELESTE_CLOTH_03` | `/Game/01_Character/Asset/StellarGirlCeleste/Materials/Clothes/MI_CELESTE_CLOTH_03` | MaterialInstanceConstant | 유지 |
| `/Game/01_Character/Asset/StellarGirlCeleste/Materials/Clothes/MI_CELESTE_CLOTH_04` | `/Game/01_Character/Asset/StellarGirlCeleste/Materials/Clothes/MI_CELESTE_CLOTH_04` | MaterialInstanceConstant | 유지 |
| `/Game/01_Character/Asset/StellarGirlCeleste/Materials/Clothes/MI_CELESTE_CLOTH_05` | `/Game/01_Character/Asset/StellarGirlCeleste/Materials/Clothes/MI_CELESTE_CLOTH_05` | MaterialInstanceConstant | 유지 |
| `/Game/01_Character/Asset/StellarGirlCeleste/Materials/Clothes/MI_CELESTE_CLOTH_06` | `/Game/01_Character/Asset/StellarGirlCeleste/Materials/Clothes/MI_CELESTE_CLOTH_06` | MaterialInstanceConstant | 유지 |
| `/Game/01_Character/Asset/StellarGirlCeleste/Materials/Clothes/MI_CELESTE_CLOTH_07` | `/Game/01_Character/Asset/StellarGirlCeleste/Materials/Clothes/MI_CELESTE_CLOTH_07` | MaterialInstanceConstant | 유지 |
| `/Game/01_Character/Asset/StellarGirlCeleste/Materials/Clothes/MI_CELESTE_SUIT_01` | `/Game/01_Character/Asset/StellarGirlCeleste/Materials/Clothes/MI_CELESTE_SUIT_01` | MaterialInstanceConstant | 유지 |
| `/Game/01_Character/Asset/StellarGirlCeleste/Materials/Clothes/MI_CELESTE_SUIT_02` | `/Game/01_Character/Asset/StellarGirlCeleste/Materials/Clothes/MI_CELESTE_SUIT_02` | MaterialInstanceConstant | 유지 |
| `/Game/01_Character/Asset/StellarGirlCeleste/Materials/Clothes/MI_CELESTE_SUIT_03` | `/Game/01_Character/Asset/StellarGirlCeleste/Materials/Clothes/MI_CELESTE_SUIT_03` | MaterialInstanceConstant | 유지 |
| `/Game/01_Character/Asset/StellarGirlCeleste/Materials/Clothes/MI_CELESTE_SUIT_04` | `/Game/01_Character/Asset/StellarGirlCeleste/Materials/Clothes/MI_CELESTE_SUIT_04` | MaterialInstanceConstant | 유지 |
| `/Game/01_Character/Asset/StellarGirlCeleste/Materials/Clothes/MI_CELESTE_SUIT_05` | `/Game/01_Character/Asset/StellarGirlCeleste/Materials/Clothes/MI_CELESTE_SUIT_05` | MaterialInstanceConstant | 유지 |
| `/Game/01_Character/Asset/StellarGirlCeleste/Materials/Clothes/MI_CELESTE_SUIT_06` | `/Game/01_Character/Asset/StellarGirlCeleste/Materials/Clothes/MI_CELESTE_SUIT_06` | MaterialInstanceConstant | 유지 |
| `/Game/01_Character/Asset/StellarGirlCeleste/Materials/Clothes/MI_CELESTE_SUIT_Custom_01` | `/Game/01_Character/Asset/StellarGirlCeleste/Materials/Clothes/MI_CELESTE_SUIT_Custom_01` | MaterialInstanceConstant | 유지 |
| `/Game/01_Character/Asset/StellarGirlCeleste/Materials/Clothes/M_CELESTE_CLOTH` | `/Game/01_Character/Asset/StellarGirlCeleste/Materials/Clothes/M_CELESTE_CLOTH` | Material | 유지 |
| `/Game/01_Character/Asset/StellarGirlCeleste/Materials/Clothes/M_CELESTE_SUIT` | `/Game/01_Character/Asset/StellarGirlCeleste/Materials/Clothes/M_CELESTE_SUIT` | Material | 유지 |
| `/Game/01_Character/Asset/StellarGirlCeleste/Materials/Hair/MI_CELESTE_Hair_01` | `/Game/01_Character/Asset/StellarGirlCeleste/Materials/Hair/MI_CELESTE_Hair_01` | MaterialInstanceConstant | 유지 |
| `/Game/01_Character/Asset/StellarGirlCeleste/Materials/Hair/MI_CELESTE_Hair_02` | `/Game/01_Character/Asset/StellarGirlCeleste/Materials/Hair/MI_CELESTE_Hair_02` | MaterialInstanceConstant | 유지 |
| `/Game/01_Character/Asset/StellarGirlCeleste/Materials/Hair/MI_CELESTE_Hair_03` | `/Game/01_Character/Asset/StellarGirlCeleste/Materials/Hair/MI_CELESTE_Hair_03` | MaterialInstanceConstant | 유지 |
| `/Game/01_Character/Asset/StellarGirlCeleste/Materials/Hair/MI_CELESTE_Hair_04` | `/Game/01_Character/Asset/StellarGirlCeleste/Materials/Hair/MI_CELESTE_Hair_04` | MaterialInstanceConstant | 유지 |
| `/Game/01_Character/Asset/StellarGirlCeleste/Materials/Hair/MI_CELESTE_Hair_05` | `/Game/01_Character/Asset/StellarGirlCeleste/Materials/Hair/MI_CELESTE_Hair_05` | MaterialInstanceConstant | 유지 |
| `/Game/01_Character/Asset/StellarGirlCeleste/Materials/Hair/MI_CELESTE_Hair_06` | `/Game/01_Character/Asset/StellarGirlCeleste/Materials/Hair/MI_CELESTE_Hair_06` | MaterialInstanceConstant | 유지 |
| `/Game/01_Character/Asset/StellarGirlCeleste/Materials/Hair/MI_CELESTE_Hair_07` | `/Game/01_Character/Asset/StellarGirlCeleste/Materials/Hair/MI_CELESTE_Hair_07` | MaterialInstanceConstant | 유지 |
| `/Game/01_Character/Asset/StellarGirlCeleste/Materials/Hair/MI_CELESTE_Hair_08` | `/Game/01_Character/Asset/StellarGirlCeleste/Materials/Hair/MI_CELESTE_Hair_08` | MaterialInstanceConstant | 유지 |
| `/Game/01_Character/Asset/StellarGirlCeleste/Materials/Hair/MI_CELESTE_Hair_09` | `/Game/01_Character/Asset/StellarGirlCeleste/Materials/Hair/MI_CELESTE_Hair_09` | MaterialInstanceConstant | 유지 |
| `/Game/01_Character/Asset/StellarGirlCeleste/Materials/Hair/MI_CELESTE_Hair_10` | `/Game/01_Character/Asset/StellarGirlCeleste/Materials/Hair/MI_CELESTE_Hair_10` | MaterialInstanceConstant | 유지 |
| `/Game/01_Character/Asset/StellarGirlCeleste/Materials/Hair/MI_CELESTE_Hair_11` | `/Game/01_Character/Asset/StellarGirlCeleste/Materials/Hair/MI_CELESTE_Hair_11` | MaterialInstanceConstant | 유지 |
| `/Game/01_Character/Asset/StellarGirlCeleste/Materials/Hair/MI_CELESTE_Hair_12` | `/Game/01_Character/Asset/StellarGirlCeleste/Materials/Hair/MI_CELESTE_Hair_12` | MaterialInstanceConstant | 유지 |
| `/Game/01_Character/Asset/StellarGirlCeleste/Materials/Hair/MI_CELESTE_Hair_13` | `/Game/01_Character/Asset/StellarGirlCeleste/Materials/Hair/MI_CELESTE_Hair_13` | MaterialInstanceConstant | 유지 |
| `/Game/01_Character/Asset/StellarGirlCeleste/Materials/Hair/MI_CELESTE_Hair_14` | `/Game/01_Character/Asset/StellarGirlCeleste/Materials/Hair/MI_CELESTE_Hair_14` | MaterialInstanceConstant | 유지 |
| `/Game/01_Character/Asset/StellarGirlCeleste/Materials/Hair/M_CELESTE_Hair_Master` | `/Game/01_Character/Asset/StellarGirlCeleste/Materials/Hair/M_CELESTE_Hair_Master` | Material | 유지 |
| `/Game/01_Character/Asset/StellarGirlCeleste/Mesh/PA_CELESTE_PhysicsAsset` | `/Game/01_Character/Asset/StellarGirlCeleste/Mesh/PA_CELESTE_PhysicsAsset` | PhysicsAsset | 유지 |
| `/Game/01_Character/Asset/StellarGirlCeleste/Mesh/SKEL_CELESTE_Skeleton` | `/Game/01_Character/Asset/StellarGirlCeleste/Mesh/SKEL_CELESTE_Skeleton` | Skeleton | 유지 |
| `/Game/01_Character/Asset/StellarGirlCeleste/Mesh/SK_Celeste_01` | `/Game/01_Character/Asset/StellarGirlCeleste/Mesh/SK_Celeste_01` | SkeletalMesh | 유지 |
| `/Game/01_Character/Asset/StellarGirlCeleste/Mesh/SK_Celeste_02` | `/Game/01_Character/Asset/StellarGirlCeleste/Mesh/SK_Celeste_02` | SkeletalMesh | 유지 |
| `/Game/01_Character/Asset/StellarGirlCeleste/Mesh/SK_Celeste_03` | `/Game/01_Character/Asset/StellarGirlCeleste/Mesh/SK_Celeste_03` | SkeletalMesh | 유지 |
| `/Game/01_Character/Asset/StellarGirlCeleste/Mesh/SK_Celeste_04` | `/Game/01_Character/Asset/StellarGirlCeleste/Mesh/SK_Celeste_04` | SkeletalMesh | 유지 |
| `/Game/01_Character/Asset/StellarGirlCeleste/Mesh/SeparatedMesh/SK_CELESTE_BODY_NECK` | `/Game/01_Character/Asset/StellarGirlCeleste/Mesh/SeparatedMesh/SK_CELESTE_BODY_NECK` | SkeletalMesh | 유지 |
| `/Game/01_Character/Asset/StellarGirlCeleste/Mesh/SeparatedMesh/SK_CELESTE_BODY_NECK_Physics` | `/Game/01_Character/Asset/StellarGirlCeleste/Mesh/SeparatedMesh/SK_CELESTE_BODY_NECK_Physics` | PhysicsAsset | 유지 |
| `/Game/01_Character/Asset/StellarGirlCeleste/Mesh/SeparatedMesh/SK_CELESTE_CARUNCLE_01` | `/Game/01_Character/Asset/StellarGirlCeleste/Mesh/SeparatedMesh/SK_CELESTE_CARUNCLE_01` | SkeletalMesh | 유지 |
| `/Game/01_Character/Asset/StellarGirlCeleste/Mesh/SeparatedMesh/SK_CELESTE_CARUNCLE_01_Physics` | `/Game/01_Character/Asset/StellarGirlCeleste/Mesh/SeparatedMesh/SK_CELESTE_CARUNCLE_01_Physics` | PhysicsAsset | 유지 |
| `/Game/01_Character/Asset/StellarGirlCeleste/Mesh/SeparatedMesh/SK_CELESTE_CLOTH` | `/Game/01_Character/Asset/StellarGirlCeleste/Mesh/SeparatedMesh/SK_CELESTE_CLOTH` | SkeletalMesh | 유지 |
| `/Game/01_Character/Asset/StellarGirlCeleste/Mesh/SeparatedMesh/SK_CELESTE_CLOTH_Physics` | `/Game/01_Character/Asset/StellarGirlCeleste/Mesh/SeparatedMesh/SK_CELESTE_CLOTH_Physics` | PhysicsAsset | 유지 |
| `/Game/01_Character/Asset/StellarGirlCeleste/Mesh/SeparatedMesh/SK_CELESTE_EYES_01` | `/Game/01_Character/Asset/StellarGirlCeleste/Mesh/SeparatedMesh/SK_CELESTE_EYES_01` | SkeletalMesh | 유지 |
| `/Game/01_Character/Asset/StellarGirlCeleste/Mesh/SeparatedMesh/SK_CELESTE_EYES_01_Physics` | `/Game/01_Character/Asset/StellarGirlCeleste/Mesh/SeparatedMesh/SK_CELESTE_EYES_01_Physics` | PhysicsAsset | 유지 |
| `/Game/01_Character/Asset/StellarGirlCeleste/Mesh/SeparatedMesh/SK_CELESTE_HAIR_01` | `/Game/01_Character/Asset/StellarGirlCeleste/Mesh/SeparatedMesh/SK_CELESTE_HAIR_01` | SkeletalMesh | 유지 |
| `/Game/01_Character/Asset/StellarGirlCeleste/Mesh/SeparatedMesh/SK_CELESTE_HAIR_01_Physics` | `/Game/01_Character/Asset/StellarGirlCeleste/Mesh/SeparatedMesh/SK_CELESTE_HAIR_01_Physics` | PhysicsAsset | 유지 |
| `/Game/01_Character/Asset/StellarGirlCeleste/Mesh/SeparatedMesh/SK_CELESTE_HAIR_02` | `/Game/01_Character/Asset/StellarGirlCeleste/Mesh/SeparatedMesh/SK_CELESTE_HAIR_02` | SkeletalMesh | 유지 |
| `/Game/01_Character/Asset/StellarGirlCeleste/Mesh/SeparatedMesh/SK_CELESTE_HAIR_02_Physics` | `/Game/01_Character/Asset/StellarGirlCeleste/Mesh/SeparatedMesh/SK_CELESTE_HAIR_02_Physics` | PhysicsAsset | 유지 |
| `/Game/01_Character/Asset/StellarGirlCeleste/Mesh/SeparatedMesh/SK_CELESTE_HAIR_03` | `/Game/01_Character/Asset/StellarGirlCeleste/Mesh/SeparatedMesh/SK_CELESTE_HAIR_03` | SkeletalMesh | 유지 |
| `/Game/01_Character/Asset/StellarGirlCeleste/Mesh/SeparatedMesh/SK_CELESTE_HAIR_03_Physics` | `/Game/01_Character/Asset/StellarGirlCeleste/Mesh/SeparatedMesh/SK_CELESTE_HAIR_03_Physics` | PhysicsAsset | 유지 |
| `/Game/01_Character/Asset/StellarGirlCeleste/Mesh/SeparatedMesh/SK_CELESTE_HAIR_BANGS_01` | `/Game/01_Character/Asset/StellarGirlCeleste/Mesh/SeparatedMesh/SK_CELESTE_HAIR_BANGS_01` | SkeletalMesh | 유지 |
| `/Game/01_Character/Asset/StellarGirlCeleste/Mesh/SeparatedMesh/SK_CELESTE_HAIR_BANGS_01_Physics` | `/Game/01_Character/Asset/StellarGirlCeleste/Mesh/SeparatedMesh/SK_CELESTE_HAIR_BANGS_01_Physics` | PhysicsAsset | 유지 |
| `/Game/01_Character/Asset/StellarGirlCeleste/Mesh/SeparatedMesh/SK_CELESTE_HEAD_01` | `/Game/01_Character/Asset/StellarGirlCeleste/Mesh/SeparatedMesh/SK_CELESTE_HEAD_01` | SkeletalMesh | 유지 |
| `/Game/01_Character/Asset/StellarGirlCeleste/Mesh/SeparatedMesh/SK_CELESTE_HEAD_01_Physics` | `/Game/01_Character/Asset/StellarGirlCeleste/Mesh/SeparatedMesh/SK_CELESTE_HEAD_01_Physics` | PhysicsAsset | 유지 |
| `/Game/01_Character/Asset/StellarGirlCeleste/Mesh/SeparatedMesh/SK_CELESTE_LASHES_01` | `/Game/01_Character/Asset/StellarGirlCeleste/Mesh/SeparatedMesh/SK_CELESTE_LASHES_01` | SkeletalMesh | 유지 |
| `/Game/01_Character/Asset/StellarGirlCeleste/Mesh/SeparatedMesh/SK_CELESTE_LASHES_01_Physics` | `/Game/01_Character/Asset/StellarGirlCeleste/Mesh/SeparatedMesh/SK_CELESTE_LASHES_01_Physics` | PhysicsAsset | 유지 |
| `/Game/01_Character/Asset/StellarGirlCeleste/Mesh/SeparatedMesh/SK_CELESTE_SUIT` | `/Game/01_Character/Asset/StellarGirlCeleste/Mesh/SeparatedMesh/SK_CELESTE_SUIT` | SkeletalMesh | 유지 |
| `/Game/01_Character/Asset/StellarGirlCeleste/Mesh/SeparatedMesh/SK_CELESTE_SUIT_Physics` | `/Game/01_Character/Asset/StellarGirlCeleste/Mesh/SeparatedMesh/SK_CELESTE_SUIT_Physics` | PhysicsAsset | 유지 |
| `/Game/01_Character/Asset/StellarGirlCeleste/Mesh/SeparatedMesh/SK_CELESTE_TEETH_01` | `/Game/01_Character/Asset/StellarGirlCeleste/Mesh/SeparatedMesh/SK_CELESTE_TEETH_01` | SkeletalMesh | 유지 |
| `/Game/01_Character/Asset/StellarGirlCeleste/Mesh/SeparatedMesh/SK_CELESTE_TEETH_01_Physics` | `/Game/01_Character/Asset/StellarGirlCeleste/Mesh/SeparatedMesh/SK_CELESTE_TEETH_01_Physics` | PhysicsAsset | 유지 |
| `/Game/01_Character/Asset/StellarGirlCeleste/Textures/Eyes/T_EYES_AO` | `/Game/01_Character/Asset/StellarGirlCeleste/Textures/Eyes/T_EYES_AO` | Texture2D | 유지 |
| `/Game/01_Character/Asset/StellarGirlCeleste/Textures/Eyes/T_EYES_BASECOLOR_ARCANE` | `/Game/01_Character/Asset/StellarGirlCeleste/Textures/Eyes/T_EYES_BASECOLOR_ARCANE` | Texture2D | 유지 |
| `/Game/01_Character/Asset/StellarGirlCeleste/Textures/Eyes/T_EYES_BASECOLOR_BLUE` | `/Game/01_Character/Asset/StellarGirlCeleste/Textures/Eyes/T_EYES_BASECOLOR_BLUE` | Texture2D | 유지 |
| `/Game/01_Character/Asset/StellarGirlCeleste/Textures/Eyes/T_EYES_BASECOLOR_BROWN` | `/Game/01_Character/Asset/StellarGirlCeleste/Textures/Eyes/T_EYES_BASECOLOR_BROWN` | Texture2D | 유지 |
| `/Game/01_Character/Asset/StellarGirlCeleste/Textures/Eyes/T_EYES_BASECOLOR_COSMIC_01` | `/Game/01_Character/Asset/StellarGirlCeleste/Textures/Eyes/T_EYES_BASECOLOR_COSMIC_01` | Texture2D | 유지 |
| `/Game/01_Character/Asset/StellarGirlCeleste/Textures/Eyes/T_EYES_BASECOLOR_COSMIC_02` | `/Game/01_Character/Asset/StellarGirlCeleste/Textures/Eyes/T_EYES_BASECOLOR_COSMIC_02` | Texture2D | 유지 |
| `/Game/01_Character/Asset/StellarGirlCeleste/Textures/Eyes/T_EYES_BASECOLOR_COSMIC_03` | `/Game/01_Character/Asset/StellarGirlCeleste/Textures/Eyes/T_EYES_BASECOLOR_COSMIC_03` | Texture2D | 유지 |
| `/Game/01_Character/Asset/StellarGirlCeleste/Textures/Eyes/T_EYES_BASECOLOR_COSMIC_04` | `/Game/01_Character/Asset/StellarGirlCeleste/Textures/Eyes/T_EYES_BASECOLOR_COSMIC_04` | Texture2D | 유지 |
| `/Game/01_Character/Asset/StellarGirlCeleste/Textures/Eyes/T_EYES_BASECOLOR_COSMIC_05` | `/Game/01_Character/Asset/StellarGirlCeleste/Textures/Eyes/T_EYES_BASECOLOR_COSMIC_05` | Texture2D | 유지 |
| `/Game/01_Character/Asset/StellarGirlCeleste/Textures/Eyes/T_EYES_BASECOLOR_GRAY` | `/Game/01_Character/Asset/StellarGirlCeleste/Textures/Eyes/T_EYES_BASECOLOR_GRAY` | Texture2D | 유지 |
| `/Game/01_Character/Asset/StellarGirlCeleste/Textures/Eyes/T_EYES_BASECOLOR_GREEN` | `/Game/01_Character/Asset/StellarGirlCeleste/Textures/Eyes/T_EYES_BASECOLOR_GREEN` | Texture2D | 유지 |
| `/Game/01_Character/Asset/StellarGirlCeleste/Textures/Eyes/T_EYES_BASECOLOR_GREEN_02` | `/Game/01_Character/Asset/StellarGirlCeleste/Textures/Eyes/T_EYES_BASECOLOR_GREEN_02` | Texture2D | 유지 |
| `/Game/01_Character/Asset/StellarGirlCeleste/Textures/Eyes/T_EYES_BASECOLOR_GREEN_03` | `/Game/01_Character/Asset/StellarGirlCeleste/Textures/Eyes/T_EYES_BASECOLOR_GREEN_03` | Texture2D | 유지 |
| `/Game/01_Character/Asset/StellarGirlCeleste/Textures/Eyes/T_EYES_BASECOLOR_PURPLE_01` | `/Game/01_Character/Asset/StellarGirlCeleste/Textures/Eyes/T_EYES_BASECOLOR_PURPLE_01` | Texture2D | 유지 |
| `/Game/01_Character/Asset/StellarGirlCeleste/Textures/Eyes/T_EYES_BASECOLOR_PURPLE_02` | `/Game/01_Character/Asset/StellarGirlCeleste/Textures/Eyes/T_EYES_BASECOLOR_PURPLE_02` | Texture2D | 유지 |
| `/Game/01_Character/Asset/StellarGirlCeleste/Textures/Eyes/T_EYES_BASECOLOR_RED_01` | `/Game/01_Character/Asset/StellarGirlCeleste/Textures/Eyes/T_EYES_BASECOLOR_RED_01` | Texture2D | 유지 |
| `/Game/01_Character/Asset/StellarGirlCeleste/Textures/Eyes/T_EYES_BASECOLOR_RED_02` | `/Game/01_Character/Asset/StellarGirlCeleste/Textures/Eyes/T_EYES_BASECOLOR_RED_02` | Texture2D | 유지 |
| `/Game/01_Character/Asset/StellarGirlCeleste/Textures/Eyes/T_EYES_BASECOLOR_YELLOW_01` | `/Game/01_Character/Asset/StellarGirlCeleste/Textures/Eyes/T_EYES_BASECOLOR_YELLOW_01` | Texture2D | 유지 |
| `/Game/01_Character/Asset/StellarGirlCeleste/Textures/Eyes/T_EYES_BASECOLOR_YELLOW_02` | `/Game/01_Character/Asset/StellarGirlCeleste/Textures/Eyes/T_EYES_BASECOLOR_YELLOW_02` | Texture2D | 유지 |
| `/Game/01_Character/Asset/StellarGirlCeleste/Textures/Eyes/T_EYES_BaseColor_ALTERNATIVE_01` | `/Game/01_Character/Asset/StellarGirlCeleste/Textures/Eyes/T_EYES_BaseColor_ALTERNATIVE_01` | Texture2D | 유지 |
| `/Game/01_Character/Asset/StellarGirlCeleste/Textures/Eyes/T_EYES_BaseColor_ALTERNATIVE_02` | `/Game/01_Character/Asset/StellarGirlCeleste/Textures/Eyes/T_EYES_BaseColor_ALTERNATIVE_02` | Texture2D | 유지 |
| `/Game/01_Character/Asset/StellarGirlCeleste/Textures/Eyes/T_EYES_BaseColor_ALTERNATIVE_03` | `/Game/01_Character/Asset/StellarGirlCeleste/Textures/Eyes/T_EYES_BaseColor_ALTERNATIVE_03` | Texture2D | 유지 |
| `/Game/01_Character/Asset/StellarGirlCeleste/Textures/Eyes/T_EYES_BaseColor_ALTERNATIVE_04` | `/Game/01_Character/Asset/StellarGirlCeleste/Textures/Eyes/T_EYES_BaseColor_ALTERNATIVE_04` | Texture2D | 유지 |
| `/Game/01_Character/Asset/StellarGirlCeleste/Textures/Eyes/T_EYES_DETAIL_NORMAL_MASK` | `/Game/01_Character/Asset/StellarGirlCeleste/Textures/Eyes/T_EYES_DETAIL_NORMAL_MASK` | Texture2D | 유지 |
| `/Game/01_Character/Asset/StellarGirlCeleste/Textures/Eyes/T_EYES_EMISSIVE` | `/Game/01_Character/Asset/StellarGirlCeleste/Textures/Eyes/T_EYES_EMISSIVE` | Texture2D | 유지 |
| `/Game/01_Character/Asset/StellarGirlCeleste/Textures/Eyes/T_EYES_EMISSIVE_COSMIC` | `/Game/01_Character/Asset/StellarGirlCeleste/Textures/Eyes/T_EYES_EMISSIVE_COSMIC` | Texture2D | 유지 |
| `/Game/01_Character/Asset/StellarGirlCeleste/Textures/Eyes/T_EYES_GLOSS` | `/Game/01_Character/Asset/StellarGirlCeleste/Textures/Eyes/T_EYES_GLOSS` | Texture2D | 유지 |
| `/Game/01_Character/Asset/StellarGirlCeleste/Textures/Eyes/T_EYES_HEATMAP` | `/Game/01_Character/Asset/StellarGirlCeleste/Textures/Eyes/T_EYES_HEATMAP` | Texture2D | 유지 |
| `/Game/01_Character/Asset/StellarGirlCeleste/Textures/Eyes/T_EYES_HEIGHT` | `/Game/01_Character/Asset/StellarGirlCeleste/Textures/Eyes/T_EYES_HEIGHT` | Texture2D | 유지 |
| `/Game/01_Character/Asset/StellarGirlCeleste/Textures/Eyes/T_EYES_MATID` | `/Game/01_Character/Asset/StellarGirlCeleste/Textures/Eyes/T_EYES_MATID` | Texture2D | 유지 |
| `/Game/01_Character/Asset/StellarGirlCeleste/Textures/Eyes/T_EYES_NORMAL` | `/Game/01_Character/Asset/StellarGirlCeleste/Textures/Eyes/T_EYES_NORMAL` | Texture2D | 유지 |
| `/Game/01_Character/Asset/StellarGirlCeleste/Textures/Eyes/T_EYES_PARALLAX` | `/Game/01_Character/Asset/StellarGirlCeleste/Textures/Eyes/T_EYES_PARALLAX` | Texture2D | 유지 |
| `/Game/01_Character/Asset/StellarGirlCeleste/Textures/Hair/T_HAIR_WAVY_BaseColor_Black` | `/Game/01_Character/Asset/StellarGirlCeleste/Textures/Hair/T_HAIR_WAVY_BaseColor_Black` | Texture2D | 유지 |
| `/Game/01_Character/Asset/StellarGirlCeleste/Textures/Hair/T_HAIR_WAVY_BaseColor_Black_Ombre` | `/Game/01_Character/Asset/StellarGirlCeleste/Textures/Hair/T_HAIR_WAVY_BaseColor_Black_Ombre` | Texture2D | 유지 |
| `/Game/01_Character/Asset/StellarGirlCeleste/Textures/Hair/T_HAIR_WAVY_BaseColor_Blonde` | `/Game/01_Character/Asset/StellarGirlCeleste/Textures/Hair/T_HAIR_WAVY_BaseColor_Blonde` | Texture2D | 유지 |
| `/Game/01_Character/Asset/StellarGirlCeleste/Textures/Hair/T_HAIR_WAVY_BaseColor_Blue` | `/Game/01_Character/Asset/StellarGirlCeleste/Textures/Hair/T_HAIR_WAVY_BaseColor_Blue` | Texture2D | 유지 |
| `/Game/01_Character/Asset/StellarGirlCeleste/Textures/Hair/T_HAIR_WAVY_BaseColor_Blue_Ombre` | `/Game/01_Character/Asset/StellarGirlCeleste/Textures/Hair/T_HAIR_WAVY_BaseColor_Blue_Ombre` | Texture2D | 유지 |
| `/Game/01_Character/Asset/StellarGirlCeleste/Textures/Hair/T_HAIR_WAVY_BaseColor_Green` | `/Game/01_Character/Asset/StellarGirlCeleste/Textures/Hair/T_HAIR_WAVY_BaseColor_Green` | Texture2D | 유지 |
| `/Game/01_Character/Asset/StellarGirlCeleste/Textures/Hair/T_HAIR_WAVY_BaseColor_Natural` | `/Game/01_Character/Asset/StellarGirlCeleste/Textures/Hair/T_HAIR_WAVY_BaseColor_Natural` | Texture2D | 유지 |
| `/Game/01_Character/Asset/StellarGirlCeleste/Textures/Hair/T_HAIR_WAVY_BaseColor_Orange_Ombre` | `/Game/01_Character/Asset/StellarGirlCeleste/Textures/Hair/T_HAIR_WAVY_BaseColor_Orange_Ombre` | Texture2D | 유지 |
| `/Game/01_Character/Asset/StellarGirlCeleste/Textures/Hair/T_HAIR_WAVY_BaseColor_Red` | `/Game/01_Character/Asset/StellarGirlCeleste/Textures/Hair/T_HAIR_WAVY_BaseColor_Red` | Texture2D | 유지 |
| `/Game/01_Character/Asset/StellarGirlCeleste/Textures/Hair/T_HAIR_WAVY_BaseColor_Red_Ombre` | `/Game/01_Character/Asset/StellarGirlCeleste/Textures/Hair/T_HAIR_WAVY_BaseColor_Red_Ombre` | Texture2D | 유지 |
| `/Game/01_Character/Asset/StellarGirlCeleste/Textures/Hair/T_HAIR_WAVY_BaseColor_White` | `/Game/01_Character/Asset/StellarGirlCeleste/Textures/Hair/T_HAIR_WAVY_BaseColor_White` | Texture2D | 유지 |
| `/Game/01_Character/Asset/StellarGirlCeleste/Textures/Hair/T_HAIR_WAVY_ID` | `/Game/01_Character/Asset/StellarGirlCeleste/Textures/Hair/T_HAIR_WAVY_ID` | Texture2D | 유지 |
| `/Game/01_Character/Asset/StellarGirlCeleste/Textures/Hair/T_HAIR_WAVY_alpha` | `/Game/01_Character/Asset/StellarGirlCeleste/Textures/Hair/T_HAIR_WAVY_alpha` | Texture2D | 유지 |
| `/Game/01_Character/Asset/StellarGirlCeleste/Textures/Hair/T_HAIR_WAVY_alpha_0` | `/Game/01_Character/Asset/StellarGirlCeleste/Textures/Hair/T_HAIR_WAVY_alpha_0` | Texture2D | 유지 |
| `/Game/01_Character/Asset/StellarGirlCeleste/Textures/Hair/T_HAIR_WAVY_alpha_2` | `/Game/01_Character/Asset/StellarGirlCeleste/Textures/Hair/T_HAIR_WAVY_alpha_2` | Texture2D | 유지 |
| `/Game/01_Character/Asset/StellarGirlCeleste/Textures/Hair/T_HAIR_WAVY_alpha_2_tga` | `/Game/01_Character/Asset/StellarGirlCeleste/Textures/Hair/T_HAIR_WAVY_alpha_2_tga` | Texture2D | 유지 |
| `/Game/01_Character/Asset/StellarGirlCeleste/Textures/Hair/T_HAIR_WAVY_alpha_3` | `/Game/01_Character/Asset/StellarGirlCeleste/Textures/Hair/T_HAIR_WAVY_alpha_3` | Texture2D | 유지 |
| `/Game/01_Character/Asset/StellarGirlCeleste/Textures/Hair/T_HAIR_WAVY_alpha_channel` | `/Game/01_Character/Asset/StellarGirlCeleste/Textures/Hair/T_HAIR_WAVY_alpha_channel` | Texture2D | 유지 |
| `/Game/01_Character/Asset/StellarGirlCeleste/Textures/Hair/T_HAIR_WAVY_ambient` | `/Game/01_Character/Asset/StellarGirlCeleste/Textures/Hair/T_HAIR_WAVY_ambient` | Texture2D | 유지 |
| `/Game/01_Character/Asset/StellarGirlCeleste/Textures/Hair/T_HAIR_WAVY_depth` | `/Game/01_Character/Asset/StellarGirlCeleste/Textures/Hair/T_HAIR_WAVY_depth` | Texture2D | 유지 |
| `/Game/01_Character/Asset/StellarGirlCeleste/Textures/Hair/T_HAIR_WAVY_direction` | `/Game/01_Character/Asset/StellarGirlCeleste/Textures/Hair/T_HAIR_WAVY_direction` | Texture2D | 유지 |
| `/Game/01_Character/Asset/StellarGirlCeleste/Textures/Hair/T_HAIR_WAVY_normal` | `/Game/01_Character/Asset/StellarGirlCeleste/Textures/Hair/T_HAIR_WAVY_normal` | Texture2D | 유지 |
| `/Game/01_Character/Asset/StellarGirlCeleste/Textures/Hair/T_HAIR_WAVY_normal_LongHair` | `/Game/01_Character/Asset/StellarGirlCeleste/Textures/Hair/T_HAIR_WAVY_normal_LongHair` | Texture2D | 유지 |
| `/Game/01_Character/Asset/StellarGirlCeleste/Textures/Hair/T_HAIR_WAVY_root` | `/Game/01_Character/Asset/StellarGirlCeleste/Textures/Hair/T_HAIR_WAVY_root` | Texture2D | 유지 |
| `/Game/01_Character/Asset/StellarGirlCeleste/Textures/Hair/T_HAIR_WAVY_specular` | `/Game/01_Character/Asset/StellarGirlCeleste/Textures/Hair/T_HAIR_WAVY_specular` | Texture2D | 유지 |
| `/Game/01_Character/Asset/StellarGirlCeleste/Textures/Hair/T_HAIR_WAVY_translucency` | `/Game/01_Character/Asset/StellarGirlCeleste/Textures/Hair/T_HAIR_WAVY_translucency` | Texture2D | 유지 |
| `/Game/01_Character/Asset/StellarGirlCeleste/Textures/Hair/T_HAIR_WAVY_wind` | `/Game/01_Character/Asset/StellarGirlCeleste/Textures/Hair/T_HAIR_WAVY_wind` | Texture2D | 유지 |
| `/Game/01_Character/Asset/StellarGirlCeleste/Textures/T_CELESTE_BODY_BaseColor` | `/Game/01_Character/Asset/StellarGirlCeleste/Textures/T_CELESTE_BODY_BaseColor` | Texture2D | 유지 |
| `/Game/01_Character/Asset/StellarGirlCeleste/Textures/T_CELESTE_BODY_MatID` | `/Game/01_Character/Asset/StellarGirlCeleste/Textures/T_CELESTE_BODY_MatID` | Texture2D | 유지 |
| `/Game/01_Character/Asset/StellarGirlCeleste/Textures/T_CELESTE_BODY_Normal` | `/Game/01_Character/Asset/StellarGirlCeleste/Textures/T_CELESTE_BODY_Normal` | Texture2D | 유지 |
| `/Game/01_Character/Asset/StellarGirlCeleste/Textures/T_CELESTE_BODY_Roughness` | `/Game/01_Character/Asset/StellarGirlCeleste/Textures/T_CELESTE_BODY_Roughness` | Texture2D | 유지 |
| `/Game/01_Character/Asset/StellarGirlCeleste/Textures/T_CELESTE_BODY_SSS` | `/Game/01_Character/Asset/StellarGirlCeleste/Textures/T_CELESTE_BODY_SSS` | Texture2D | 유지 |
| `/Game/01_Character/Asset/StellarGirlCeleste/Textures/T_CELESTE_BODY_Specular` | `/Game/01_Character/Asset/StellarGirlCeleste/Textures/T_CELESTE_BODY_Specular` | Texture2D | 유지 |
| `/Game/01_Character/Asset/StellarGirlCeleste/Textures/T_CELESTE_CLOTH_BaseColor_01` | `/Game/01_Character/Asset/StellarGirlCeleste/Textures/T_CELESTE_CLOTH_BaseColor_01` | Texture2D | 유지 |
| `/Game/01_Character/Asset/StellarGirlCeleste/Textures/T_CELESTE_CLOTH_BaseColor_02` | `/Game/01_Character/Asset/StellarGirlCeleste/Textures/T_CELESTE_CLOTH_BaseColor_02` | Texture2D | 유지 |
| `/Game/01_Character/Asset/StellarGirlCeleste/Textures/T_CELESTE_CLOTH_BaseColor_03` | `/Game/01_Character/Asset/StellarGirlCeleste/Textures/T_CELESTE_CLOTH_BaseColor_03` | Texture2D | 유지 |
| `/Game/01_Character/Asset/StellarGirlCeleste/Textures/T_CELESTE_CLOTH_BaseColor_04` | `/Game/01_Character/Asset/StellarGirlCeleste/Textures/T_CELESTE_CLOTH_BaseColor_04` | Texture2D | 유지 |
| `/Game/01_Character/Asset/StellarGirlCeleste/Textures/T_CELESTE_CLOTH_BaseColor_05` | `/Game/01_Character/Asset/StellarGirlCeleste/Textures/T_CELESTE_CLOTH_BaseColor_05` | Texture2D | 유지 |
| `/Game/01_Character/Asset/StellarGirlCeleste/Textures/T_CELESTE_CLOTH_BaseColor_06` | `/Game/01_Character/Asset/StellarGirlCeleste/Textures/T_CELESTE_CLOTH_BaseColor_06` | Texture2D | 유지 |
| `/Game/01_Character/Asset/StellarGirlCeleste/Textures/T_CELESTE_CLOTH_BaseColor_07` | `/Game/01_Character/Asset/StellarGirlCeleste/Textures/T_CELESTE_CLOTH_BaseColor_07` | Texture2D | 유지 |
| `/Game/01_Character/Asset/StellarGirlCeleste/Textures/T_CELESTE_CLOTH_Emissive` | `/Game/01_Character/Asset/StellarGirlCeleste/Textures/T_CELESTE_CLOTH_Emissive` | Texture2D | 유지 |
| `/Game/01_Character/Asset/StellarGirlCeleste/Textures/T_CELESTE_CLOTH_Height` | `/Game/01_Character/Asset/StellarGirlCeleste/Textures/T_CELESTE_CLOTH_Height` | Texture2D | 유지 |
| `/Game/01_Character/Asset/StellarGirlCeleste/Textures/T_CELESTE_CLOTH_MatID` | `/Game/01_Character/Asset/StellarGirlCeleste/Textures/T_CELESTE_CLOTH_MatID` | Texture2D | 유지 |
| `/Game/01_Character/Asset/StellarGirlCeleste/Textures/T_CELESTE_CLOTH_Metallic` | `/Game/01_Character/Asset/StellarGirlCeleste/Textures/T_CELESTE_CLOTH_Metallic` | Texture2D | 유지 |
| `/Game/01_Character/Asset/StellarGirlCeleste/Textures/T_CELESTE_CLOTH_Normal` | `/Game/01_Character/Asset/StellarGirlCeleste/Textures/T_CELESTE_CLOTH_Normal` | Texture2D | 유지 |
| `/Game/01_Character/Asset/StellarGirlCeleste/Textures/T_CELESTE_CLOTH_OcclusionRoughnessMetallic` | `/Game/01_Character/Asset/StellarGirlCeleste/Textures/T_CELESTE_CLOTH_OcclusionRoughnessMetallic` | Texture2D | 유지 |
| `/Game/01_Character/Asset/StellarGirlCeleste/Textures/T_CELESTE_CLOTH_Roughness` | `/Game/01_Character/Asset/StellarGirlCeleste/Textures/T_CELESTE_CLOTH_Roughness` | Texture2D | 유지 |
| `/Game/01_Character/Asset/StellarGirlCeleste/Textures/T_CELESTE_FlatNormal` | `/Game/01_Character/Asset/StellarGirlCeleste/Textures/T_CELESTE_FlatNormal` | Texture2D | 유지 |
| `/Game/01_Character/Asset/StellarGirlCeleste/Textures/T_CELESTE_HEAD_BaseColor` | `/Game/01_Character/Asset/StellarGirlCeleste/Textures/T_CELESTE_HEAD_BaseColor` | Texture2D | 유지 |
| `/Game/01_Character/Asset/StellarGirlCeleste/Textures/T_CELESTE_HEAD_MatID` | `/Game/01_Character/Asset/StellarGirlCeleste/Textures/T_CELESTE_HEAD_MatID` | Texture2D | 유지 |
| `/Game/01_Character/Asset/StellarGirlCeleste/Textures/T_CELESTE_HEAD_Normal` | `/Game/01_Character/Asset/StellarGirlCeleste/Textures/T_CELESTE_HEAD_Normal` | Texture2D | 유지 |
| `/Game/01_Character/Asset/StellarGirlCeleste/Textures/T_CELESTE_HEAD_Normal_Microdetail` | `/Game/01_Character/Asset/StellarGirlCeleste/Textures/T_CELESTE_HEAD_Normal_Microdetail` | Texture2D | 유지 |
| `/Game/01_Character/Asset/StellarGirlCeleste/Textures/T_CELESTE_HEAD_Roughness` | `/Game/01_Character/Asset/StellarGirlCeleste/Textures/T_CELESTE_HEAD_Roughness` | Texture2D | 유지 |
| `/Game/01_Character/Asset/StellarGirlCeleste/Textures/T_CELESTE_HEAD_SSS` | `/Game/01_Character/Asset/StellarGirlCeleste/Textures/T_CELESTE_HEAD_SSS` | Texture2D | 유지 |
| `/Game/01_Character/Asset/StellarGirlCeleste/Textures/T_CELESTE_HEAD_Specular` | `/Game/01_Character/Asset/StellarGirlCeleste/Textures/T_CELESTE_HEAD_Specular` | Texture2D | 유지 |
| `/Game/01_Character/Asset/StellarGirlCeleste/Textures/T_CELESTE_HEAD_detail_weight` | `/Game/01_Character/Asset/StellarGirlCeleste/Textures/T_CELESTE_HEAD_detail_weight` | Texture2D | 유지 |
| `/Game/01_Character/Asset/StellarGirlCeleste/Textures/T_CELESTE_HEAD_gloss` | `/Game/01_Character/Asset/StellarGirlCeleste/Textures/T_CELESTE_HEAD_gloss` | Texture2D | 유지 |
| `/Game/01_Character/Asset/StellarGirlCeleste/Textures/T_CELESTE_HEAD_sss_V2` | `/Game/01_Character/Asset/StellarGirlCeleste/Textures/T_CELESTE_HEAD_sss_V2` | Texture2D | 유지 |
| `/Game/01_Character/Asset/StellarGirlCeleste/Textures/T_CELESTE_LASHES_BASECOLOR` | `/Game/01_Character/Asset/StellarGirlCeleste/Textures/T_CELESTE_LASHES_BASECOLOR` | Texture2D | 유지 |
| `/Game/01_Character/Asset/StellarGirlCeleste/Textures/T_CELESTE_SUIT_BaseColor_01` | `/Game/01_Character/Asset/StellarGirlCeleste/Textures/T_CELESTE_SUIT_BaseColor_01` | Texture2D | 유지 |
| `/Game/01_Character/Asset/StellarGirlCeleste/Textures/T_CELESTE_SUIT_BaseColor_02` | `/Game/01_Character/Asset/StellarGirlCeleste/Textures/T_CELESTE_SUIT_BaseColor_02` | Texture2D | 유지 |
| `/Game/01_Character/Asset/StellarGirlCeleste/Textures/T_CELESTE_SUIT_BaseColor_03` | `/Game/01_Character/Asset/StellarGirlCeleste/Textures/T_CELESTE_SUIT_BaseColor_03` | Texture2D | 유지 |
| `/Game/01_Character/Asset/StellarGirlCeleste/Textures/T_CELESTE_SUIT_BaseColor_04` | `/Game/01_Character/Asset/StellarGirlCeleste/Textures/T_CELESTE_SUIT_BaseColor_04` | Texture2D | 유지 |
| `/Game/01_Character/Asset/StellarGirlCeleste/Textures/T_CELESTE_SUIT_BaseColor_05` | `/Game/01_Character/Asset/StellarGirlCeleste/Textures/T_CELESTE_SUIT_BaseColor_05` | Texture2D | 유지 |
| `/Game/01_Character/Asset/StellarGirlCeleste/Textures/T_CELESTE_SUIT_BaseColor_06` | `/Game/01_Character/Asset/StellarGirlCeleste/Textures/T_CELESTE_SUIT_BaseColor_06` | Texture2D | 유지 |
| `/Game/01_Character/Asset/StellarGirlCeleste/Textures/T_CELESTE_SUIT_BaseColor_07` | `/Game/01_Character/Asset/StellarGirlCeleste/Textures/T_CELESTE_SUIT_BaseColor_07` | Texture2D | 유지 |
| `/Game/01_Character/Asset/StellarGirlCeleste/Textures/T_CELESTE_SUIT_Height` | `/Game/01_Character/Asset/StellarGirlCeleste/Textures/T_CELESTE_SUIT_Height` | Texture2D | 유지 |
| `/Game/01_Character/Asset/StellarGirlCeleste/Textures/T_CELESTE_SUIT_MatID` | `/Game/01_Character/Asset/StellarGirlCeleste/Textures/T_CELESTE_SUIT_MatID` | Texture2D | 유지 |
| `/Game/01_Character/Asset/StellarGirlCeleste/Textures/T_CELESTE_SUIT_Metallic` | `/Game/01_Character/Asset/StellarGirlCeleste/Textures/T_CELESTE_SUIT_Metallic` | Texture2D | 유지 |
| `/Game/01_Character/Asset/StellarGirlCeleste/Textures/T_CELESTE_SUIT_Normal` | `/Game/01_Character/Asset/StellarGirlCeleste/Textures/T_CELESTE_SUIT_Normal` | Texture2D | 유지 |
| `/Game/01_Character/Asset/StellarGirlCeleste/Textures/T_CELESTE_SUIT_OcclusionRoughnessMetallic` | `/Game/01_Character/Asset/StellarGirlCeleste/Textures/T_CELESTE_SUIT_OcclusionRoughnessMetallic` | Texture2D | 유지 |
| `/Game/01_Character/Asset/StellarGirlCeleste/Textures/T_CELESTE_SUIT_Roughness` | `/Game/01_Character/Asset/StellarGirlCeleste/Textures/T_CELESTE_SUIT_Roughness` | Texture2D | 유지 |
| `/Game/01_Character/Asset/StellarGirlCeleste/Textures/T_CELESTE_TEETH_NORMAL` | `/Game/01_Character/Asset/StellarGirlCeleste/Textures/T_CELESTE_TEETH_NORMAL` | Texture2D | 유지 |
| `/Game/01_Character/Asset/StellarGirlCeleste/Textures/T_CELESTE_Teeth_AO` | `/Game/01_Character/Asset/StellarGirlCeleste/Textures/T_CELESTE_Teeth_AO` | Texture2D | 유지 |
| `/Game/01_Character/Asset/StellarGirlCeleste/Textures/T_CELESTE_Teeth_BASECOLOR` | `/Game/01_Character/Asset/StellarGirlCeleste/Textures/T_CELESTE_Teeth_BASECOLOR` | Texture2D | 유지 |
| `/Game/01_Character/Asset/StellarGirlCeleste/Textures/T_CELESTE_Teeth_ROUGHNESS` | `/Game/01_Character/Asset/StellarGirlCeleste/Textures/T_CELESTE_Teeth_ROUGHNESS` | Texture2D | 유지 |
| `/Game/01_Character/Asset/StellarGirlCeleste/Textures/T_IDA_Logotype` | `/Game/01_Character/Asset/StellarGirlCeleste/Textures/T_IDA_Logotype` | Texture2D | 유지 |
| `/Game/01_Character/Asset/StellarGirlCeleste/Textures/T_MatID_Sample` | `/Game/01_Character/Asset/StellarGirlCeleste/Textures/T_MatID_Sample` | Texture2D | 유지 |
| `/Game/01_Character/Regacy/Mesh/SK_Mannequin` | `/Game/01_Character/Asset/Mannequin/Legacy/SKM_Mannequin` | SkeletalMesh | 이동 |
| `/Game/01_Character/Regacy/Mesh/SK_Mannequin_PhysicsAsset` | `/Game/01_Character/Asset/Mannequin/Legacy/PA_Mannequin` | PhysicsAsset | 이동 |
| `/Game/01_Character/Regacy/Mesh/SK_Mannequin_Skeleton` | `/Game/01_Character/Asset/Mannequin/Legacy/SKEL_Mannequin` | Skeleton | 이동 |
| `/Game/01_Character/Retager/IK_AutoGeneratedSource` | `/Game/01_Character/Retargeting/IK_AutoGeneratedSource` | IKRigDefinition | 이동 |
| `/Game/01_Character/Retager/IK_AutoGeneratedTarget` | `/Game/01_Character/Retargeting/IK_AutoGeneratedTarget` | IKRigDefinition | 이동 |
| `/Game/01_Character/Retager/RTG_AutoGenerated` | D: 백업 | IKRetargeter | D: 보관 후 프로젝트 제거 |

## 02_Controller · 21개

| 이전 패키지 | 현재 패키지 | 종류 | 결과 |
| --- | --- | --- | --- |
| `/Game/02_Controller/01_Player/BP_CPlayerController` | `/Game/02_Controller/01_Player/Shared/BP_PlayerController` | Blueprint | 이동 |
| `/Game/02_Controller/02_Enemy/AI/BehaviorTree/BT_Default` | `/Game/02_Controller/02_Enemy/AI/BehaviorTree/BT_Default` | BehaviorTree | 유지 |
| `/Game/02_Controller/02_Enemy/AI/BehaviorTree/State/BT_Alert` | `/Game/02_Controller/02_Enemy/AI/BehaviorTree/State/BT_Alert` | BehaviorTree | 유지 |
| `/Game/02_Controller/02_Enemy/AI/BehaviorTree/State/BT_Chase` | `/Game/02_Controller/02_Enemy/AI/BehaviorTree/State/BT_Chase` | BehaviorTree | 유지 |
| `/Game/02_Controller/02_Enemy/AI/BehaviorTree/State/BT_Dead` | `/Game/02_Controller/02_Enemy/AI/BehaviorTree/State/BT_Dead` | BehaviorTree | 유지 |
| `/Game/02_Controller/02_Enemy/AI/BehaviorTree/State/BT_Engage` | `/Game/02_Controller/02_Enemy/AI/BehaviorTree/State/BT_Engage` | BehaviorTree | 유지 |
| `/Game/02_Controller/02_Enemy/AI/BehaviorTree/State/BT_HitReact` | `/Game/02_Controller/02_Enemy/AI/BehaviorTree/State/BT_HitReact` | BehaviorTree | 유지 |
| `/Game/02_Controller/02_Enemy/AI/BehaviorTree/State/BT_Idle` | `/Game/02_Controller/02_Enemy/AI/BehaviorTree/State/BT_Idle` | BehaviorTree | 유지 |
| `/Game/02_Controller/02_Enemy/AI/BehaviorTree/State/BT_Investigate` | `/Game/02_Controller/02_Enemy/AI/BehaviorTree/State/BT_Investigate` | BehaviorTree | 유지 |
| `/Game/02_Controller/02_Enemy/AI/BehaviorTree/State/BT_Observe` | `/Game/02_Controller/02_Enemy/AI/BehaviorTree/State/BT_Observe` | BehaviorTree | 유지 |
| `/Game/02_Controller/02_Enemy/AI/BehaviorTree/State/Sub/SBT_Attack` | `/Game/02_Controller/02_Enemy/AI/BehaviorTree/State/Sub/SBT_Attack` | BehaviorTree | 유지 |
| `/Game/02_Controller/02_Enemy/AI/BehaviorTree/State/Sub/SBT_Engage_Positioning` | `/Game/02_Controller/02_Enemy/AI/BehaviorTree/State/Sub/SBT_Engage_Positioning` | BehaviorTree | 유지 |
| `/Game/02_Controller/02_Enemy/AI/Blackboard/BB_Default` | `/Game/02_Controller/02_Enemy/AI/Blackboard/BB_Default` | BlackboardData | 유지 |
| `/Game/02_Controller/02_Enemy/AI/EQS/EQS_Investigate` | `/Game/02_Controller/02_Enemy/AI/EQS/EQS_Investigate` | EnvQuery | 유지 |
| `/Game/02_Controller/02_Enemy/AI/EQS/EnvQueryContext_LastKnownLocation` | `/Game/02_Controller/02_Enemy/AI/EQS/EnvQueryContext_LastKnownLocation` | Blueprint | 유지 |
| `/Game/02_Controller/02_Enemy/AI/PatrolPath/Default/BP_PatrolPath_Default` | `/Game/02_Controller/02_Enemy/AI/PatrolPath/Default/BP_PatrolPath_Default` | Blueprint | 유지 |
| `/Game/02_Controller/02_Enemy/AI/PatrolPath/Default/BP_PatrolPoint_Default` | `/Game/02_Controller/02_Enemy/AI/PatrolPath/Default/BP_PatrolPoint_Default` | Blueprint | 유지 |
| `/Game/02_Controller/02_Enemy/BP_CAIController` | `/Game/02_Controller/02_Enemy/Shared/BP_AIController_Base` | Blueprint | 이동 |
| `/Game/02_Controller/02_Enemy/BP_CAIController_Annihilator` | `/Game/02_Controller/02_Enemy/Annihilator/BP_AIController_Annihilator` | Blueprint | 이동 |
| `/Game/02_Controller/02_Enemy/Droids/BP_Military_RifleAI` | `/Game/02_Controller/02_Enemy/Droids/Ranger/BP_AIController_Ranger` | Blueprint | 이동 |
| `/Game/02_Controller/02_Enemy/Droids/BP_White_MeleeAI` | `/Game/02_Controller/02_Enemy/Droids/Striker/BP_AIController_Striker` | Blueprint | 이동 |

## 03_Animation · 241개

| 이전 패키지 | 현재 패키지 | 종류 | 결과 |
| --- | --- | --- | --- |
| `/Game/03_Animation/00_Idle/00_Unarmed/00_Idle/Stellar/Lucy_Idle_Stellar_N` | `/Game/03_Animation/Stellar/Locomotion/Idle/AS_Stellar_Unarmed_Idle` | AnimSequence | 이동 |
| `/Game/03_Animation/00_Idle/00_Unarmed/00_Idle/Unarmed/Lucy_Idle` | `/Game/03_Animation/Quinn/Locomotion/Idle/AS_Quinn_Unarmed_Idle_RM` | AnimSequence | 이동 |
| `/Game/03_Animation/00_Idle/00_Unarmed/01_Walk/Stellar/Lucy_Walk_BL_Root_Stellar_N` | `/Game/03_Animation/Stellar/Locomotion/Walk/AS_Stellar_Unarmed_Walk_BL` | AnimSequence | 이동 |
| `/Game/03_Animation/00_Idle/00_Unarmed/01_Walk/Stellar/Lucy_Walk_BR_Root_Stellar_N` | `/Game/03_Animation/Stellar/Locomotion/Walk/AS_Stellar_Unarmed_Walk_BR` | AnimSequence | 이동 |
| `/Game/03_Animation/00_Idle/00_Unarmed/01_Walk/Stellar/Lucy_Walk_B_Root_Stellar_N` | `/Game/03_Animation/Stellar/Locomotion/Walk/AS_Stellar_Unarmed_Walk_B` | AnimSequence | 이동 |
| `/Game/03_Animation/00_Idle/00_Unarmed/01_Walk/Stellar/Lucy_Walk_FL_Root_Stellar_N` | `/Game/03_Animation/Stellar/Locomotion/Walk/AS_Stellar_Unarmed_Walk_FL` | AnimSequence | 이동 |
| `/Game/03_Animation/00_Idle/00_Unarmed/01_Walk/Stellar/Lucy_Walk_FR_Root_Stellar_N` | `/Game/03_Animation/Stellar/Locomotion/Walk/AS_Stellar_Unarmed_Walk_FR` | AnimSequence | 이동 |
| `/Game/03_Animation/00_Idle/00_Unarmed/01_Walk/Stellar/Lucy_Walk_F_Root_Stellar_N` | `/Game/03_Animation/Stellar/Locomotion/Walk/AS_Stellar_Unarmed_Walk_F` | AnimSequence | 이동 |
| `/Game/03_Animation/00_Idle/00_Unarmed/01_Walk/Stellar/Lucy_Walk_L_Root_Stellar_N` | `/Game/03_Animation/Stellar/Locomotion/Walk/AS_Stellar_Unarmed_Walk_L` | AnimSequence | 이동 |
| `/Game/03_Animation/00_Idle/00_Unarmed/01_Walk/Stellar/Lucy_Walk_R_Root_Stellar_N` | `/Game/03_Animation/Stellar/Locomotion/Walk/AS_Stellar_Unarmed_Walk_R` | AnimSequence | 이동 |
| `/Game/03_Animation/00_Idle/00_Unarmed/01_Walk/Unarmed/Lucy_Walk_BL_Root` | `/Game/03_Animation/Quinn/Locomotion/Walk/AS_Quinn_Unarmed_Walk_BL_RM` | AnimSequence | 이동 |
| `/Game/03_Animation/00_Idle/00_Unarmed/01_Walk/Unarmed/Lucy_Walk_BR_Root` | `/Game/03_Animation/Quinn/Locomotion/Walk/AS_Quinn_Unarmed_Walk_BR_RM` | AnimSequence | 이동 |
| `/Game/03_Animation/00_Idle/00_Unarmed/01_Walk/Unarmed/Lucy_Walk_B_Root` | `/Game/03_Animation/Quinn/Locomotion/Walk/AS_Quinn_Unarmed_Walk_B_RM` | AnimSequence | 이동 |
| `/Game/03_Animation/00_Idle/00_Unarmed/01_Walk/Unarmed/Lucy_Walk_FL_Root` | `/Game/03_Animation/Quinn/Locomotion/Walk/AS_Quinn_Unarmed_Walk_FL_RM` | AnimSequence | 이동 |
| `/Game/03_Animation/00_Idle/00_Unarmed/01_Walk/Unarmed/Lucy_Walk_FR_Root` | `/Game/03_Animation/Quinn/Locomotion/Walk/AS_Quinn_Unarmed_Walk_FR_RM` | AnimSequence | 이동 |
| `/Game/03_Animation/00_Idle/00_Unarmed/01_Walk/Unarmed/Lucy_Walk_F_Root` | `/Game/03_Animation/Quinn/Locomotion/Walk/AS_Quinn_Unarmed_Walk_F` | AnimSequence | 이동 |
| `/Game/03_Animation/00_Idle/00_Unarmed/01_Walk/Unarmed/Lucy_Walk_L_1_Root` | D: 백업 | AnimSequence | D: 보관 후 프로젝트 제거 |
| `/Game/03_Animation/00_Idle/00_Unarmed/01_Walk/Unarmed/Lucy_Walk_L_Root` | `/Game/03_Animation/Quinn/Locomotion/Walk/AS_Quinn_Unarmed_Walk_L_RM` | AnimSequence | 이동 |
| `/Game/03_Animation/00_Idle/00_Unarmed/01_Walk/Unarmed/Lucy_Walk_R_1_Root` | D: 백업 | AnimSequence | D: 보관 후 프로젝트 제거 |
| `/Game/03_Animation/00_Idle/00_Unarmed/01_Walk/Unarmed/Lucy_Walk_R_Root` | `/Game/03_Animation/Quinn/Locomotion/Walk/AS_Quinn_Unarmed_Walk_R_RM` | AnimSequence | 이동 |
| `/Game/03_Animation/00_Idle/00_Unarmed/02_Run/Stellar/Lucy_Run_BL_Root_Stellar_N` | `/Game/03_Animation/Stellar/Locomotion/Run/AS_Stellar_Unarmed_Run_BL` | AnimSequence | 이동 |
| `/Game/03_Animation/00_Idle/00_Unarmed/02_Run/Stellar/Lucy_Run_BR_Root_Stellar_N` | `/Game/03_Animation/Stellar/Locomotion/Run/AS_Stellar_Unarmed_Run_BR` | AnimSequence | 이동 |
| `/Game/03_Animation/00_Idle/00_Unarmed/02_Run/Stellar/Lucy_Run_B_Root_Stellar_N` | `/Game/03_Animation/Stellar/Locomotion/Run/AS_Stellar_Unarmed_Run_B` | AnimSequence | 이동 |
| `/Game/03_Animation/00_Idle/00_Unarmed/02_Run/Stellar/Lucy_Run_FL_Root_Stellar_N` | `/Game/03_Animation/Stellar/Locomotion/Run/AS_Stellar_Unarmed_Run_FL` | AnimSequence | 이동 |
| `/Game/03_Animation/00_Idle/00_Unarmed/02_Run/Stellar/Lucy_Run_FR_Root_Stellar_N` | `/Game/03_Animation/Stellar/Locomotion/Run/AS_Stellar_Unarmed_Run_FR` | AnimSequence | 이동 |
| `/Game/03_Animation/00_Idle/00_Unarmed/02_Run/Stellar/Lucy_Run_F_Root_Stellar_N` | `/Game/03_Animation/Stellar/Locomotion/Run/AS_Stellar_Unarmed_Run_F` | AnimSequence | 이동 |
| `/Game/03_Animation/00_Idle/00_Unarmed/02_Run/Stellar/Lucy_Run_L_Root_Stellar_N` | `/Game/03_Animation/Stellar/Locomotion/Run/AS_Stellar_Unarmed_Run_L` | AnimSequence | 이동 |
| `/Game/03_Animation/00_Idle/00_Unarmed/02_Run/Stellar/Lucy_Run_R_Root_Stellar_N` | `/Game/03_Animation/Stellar/Locomotion/Run/AS_Stellar_Unarmed_Run_R` | AnimSequence | 이동 |
| `/Game/03_Animation/00_Idle/00_Unarmed/02_Run/Unarmed/Lucy_Run_BL_Root` | `/Game/03_Animation/Quinn/Locomotion/Run/AS_Quinn_Unarmed_Run_BL` | AnimSequence | 이동 |
| `/Game/03_Animation/00_Idle/00_Unarmed/02_Run/Unarmed/Lucy_Run_BR_Root` | `/Game/03_Animation/Quinn/Locomotion/Run/AS_Quinn_Unarmed_Run_BR` | AnimSequence | 이동 |
| `/Game/03_Animation/00_Idle/00_Unarmed/02_Run/Unarmed/Lucy_Run_B_Root` | `/Game/03_Animation/Quinn/Locomotion/Run/AS_Quinn_Unarmed_Run_B` | AnimSequence | 이동 |
| `/Game/03_Animation/00_Idle/00_Unarmed/02_Run/Unarmed/Lucy_Run_FL_Root` | `/Game/03_Animation/Quinn/Locomotion/Run/AS_Quinn_Unarmed_Run_FL` | AnimSequence | 이동 |
| `/Game/03_Animation/00_Idle/00_Unarmed/02_Run/Unarmed/Lucy_Run_FR_Root` | `/Game/03_Animation/Quinn/Locomotion/Run/AS_Quinn_Unarmed_Run_FR` | AnimSequence | 이동 |
| `/Game/03_Animation/00_Idle/00_Unarmed/02_Run/Unarmed/Lucy_Run_F_1_Root` | D: 백업 | AnimSequence | D: 보관 후 프로젝트 제거 |
| `/Game/03_Animation/00_Idle/00_Unarmed/02_Run/Unarmed/Lucy_Run_F_Root` | `/Game/03_Animation/Quinn/Locomotion/Run/AS_Quinn_Unarmed_Run_F` | AnimSequence | 이동 |
| `/Game/03_Animation/00_Idle/00_Unarmed/02_Run/Unarmed/Lucy_Run_L_1_Root` | D: 백업 | AnimSequence | D: 보관 후 프로젝트 제거 |
| `/Game/03_Animation/00_Idle/00_Unarmed/02_Run/Unarmed/Lucy_Run_L_Root` | `/Game/03_Animation/Quinn/Locomotion/Run/AS_Quinn_Unarmed_Run_L` | AnimSequence | 이동 |
| `/Game/03_Animation/00_Idle/00_Unarmed/02_Run/Unarmed/Lucy_Run_R_1_Root` | D: 백업 | AnimSequence | D: 보관 후 프로젝트 제거 |
| `/Game/03_Animation/00_Idle/00_Unarmed/02_Run/Unarmed/Lucy_Run_R_Root` | `/Game/03_Animation/Quinn/Locomotion/Run/AS_Quinn_Unarmed_Run_R` | AnimSequence | 이동 |
| `/Game/03_Animation/00_Idle/00_Unarmed/02_Run/Unarmed/Lucy_Sprint_1_Root` | D: 백업 | AnimSequence | D: 보관 후 프로젝트 제거 |
| `/Game/03_Animation/00_Idle/00_Unarmed/03_Sprint/Stellar/Lucy_Sprint_Root_Stellar_N` | `/Game/03_Animation/Stellar/Locomotion/Sprint/AS_Stellar_Unarmed_Sprint` | AnimSequence | 이동 |
| `/Game/03_Animation/00_Idle/00_Unarmed/03_Sprint/Unarmed/Lucy_Sprint_1_Root` | `/Game/03_Animation/Quinn/Locomotion/Sprint/AS_Quinn_Unarmed_Sprint_01_RM` | AnimSequence | 이동 |
| `/Game/03_Animation/00_Idle/00_Unarmed/04_Jump/Stellar/MM_Fall_Loop` | `/Game/03_Animation/Stellar/Locomotion/Air/AS_Stellar_Unarmed_Fall_Loop` | AnimSequence | 이동 |
| `/Game/03_Animation/00_Idle/00_Unarmed/04_Jump/Stellar/MM_Jump` | `/Game/03_Animation/Stellar/Locomotion/Air/AS_Stellar_Unarmed_Jump` | AnimSequence | 이동 |
| `/Game/03_Animation/00_Idle/00_Unarmed/04_Jump/Stellar/MM_Land` | `/Game/03_Animation/Stellar/Locomotion/Air/AS_Stellar_Unarmed_Land` | AnimSequence | 이동 |
| `/Game/03_Animation/00_Idle/00_Unarmed/04_Jump/Unarmed/Lucy_Jump_End_Heavy_Root` | D: 백업 | AnimSequence | D: 보관 후 프로젝트 제거 |
| `/Game/03_Animation/00_Idle/00_Unarmed/04_Jump/Unarmed/Lucy_Jump_End_Root` | D: 백업 | AnimSequence | D: 보관 후 프로젝트 제거 |
| `/Game/03_Animation/00_Idle/00_Unarmed/04_Jump/Unarmed/Lucy_Jump_Loop_Root` | D: 백업 | AnimSequence | D: 보관 후 프로젝트 제거 |
| `/Game/03_Animation/00_Idle/00_Unarmed/04_Jump/Unarmed/Lucy_Jump_Start_Root` | D: 백업 | AnimSequence | D: 보관 후 프로젝트 제거 |
| `/Game/03_Animation/01_Combat/00_Idle/Annihilator/AS_Idle_Annihilator` | `/Game/03_Animation/Annihilator/Locomotion/Idle/AS_Annihilator_Idle` | AnimSequence | 이동 |
| `/Game/03_Animation/01_Combat/00_Idle/Stellar/AS_Combat_Idle_Loop_Stellar_N` | D: 백업 | ObjectRedirector | D: 보관 후 프로젝트 제거 |
| `/Game/03_Animation/01_Combat/00_Idle/Stellar/Idle_Anim_Stellar` | `/Game/03_Animation/Stellar/Locomotion/Idle/AS_Stellar_Sword_Idle` | AnimSequence | 이동 |
| `/Game/03_Animation/01_Combat/00_Idle/Stellar/MF_Idle_Stellar` | D: 백업 | AnimSequence | D: 보관 후 프로젝트 제거 |
| `/Game/03_Animation/01_Combat/00_Idle/Sword/PS_Idle_Sword` | `/Game/03_Animation/Quinn/Locomotion/Idle/AS_Quinn_Sword_Idle` | AnimSequence | 이동 |
| `/Game/03_Animation/01_Combat/01_Walk/Annihilator/AS_Walk_Annihilator` | `/Game/03_Animation/Annihilator/Locomotion/Walk/AS_Annihilator_Walk` | AnimSequence | 이동 |
| `/Game/03_Animation/01_Combat/01_Walk/Stellar/AS_Combat_Walk_Back_Center_Left_Loop_Stellar_N` | D: 백업 | ObjectRedirector | D: 보관 후 프로젝트 제거 |
| `/Game/03_Animation/01_Combat/01_Walk/Stellar/Walk_B_Anim_Stellar` | `/Game/03_Animation/Stellar/Locomotion/Walk/AS_Stellar_Sword_Walk_B` | AnimSequence | 이동 |
| `/Game/03_Animation/01_Combat/01_Walk/Stellar/Walk_B_L_Anim_Stellar` | `/Game/03_Animation/Stellar/Locomotion/Walk/AS_Stellar_Sword_Walk_BL` | AnimSequence | 이동 |
| `/Game/03_Animation/01_Combat/01_Walk/Stellar/Walk_B_R_Anim_Stellar` | `/Game/03_Animation/Stellar/Locomotion/Walk/AS_Stellar_Sword_Walk_BR` | AnimSequence | 이동 |
| `/Game/03_Animation/01_Combat/01_Walk/Stellar/Walk_F_Anim_Stellar` | `/Game/03_Animation/Stellar/Locomotion/Walk/AS_Stellar_Sword_Walk_F` | AnimSequence | 이동 |
| `/Game/03_Animation/01_Combat/01_Walk/Stellar/Walk_F_L_Anim_Stellar` | `/Game/03_Animation/Stellar/Locomotion/Walk/AS_Stellar_Sword_Walk_FL` | AnimSequence | 이동 |
| `/Game/03_Animation/01_Combat/01_Walk/Stellar/Walk_F_R_Anim_Stellar` | `/Game/03_Animation/Stellar/Locomotion/Walk/AS_Stellar_Sword_Walk_FR` | AnimSequence | 이동 |
| `/Game/03_Animation/01_Combat/01_Walk/Stellar/Walk_L_Anim_Stellar` | `/Game/03_Animation/Stellar/Locomotion/Walk/AS_Stellar_Sword_Walk_L` | AnimSequence | 이동 |
| `/Game/03_Animation/01_Combat/01_Walk/Stellar/Walk_R_Anim_Stellar` | `/Game/03_Animation/Stellar/Locomotion/Walk/AS_Stellar_Sword_Walk_R` | AnimSequence | 이동 |
| `/Game/03_Animation/01_Combat/01_Walk/Sword/PS_Walk_B_L_Sword` | `/Game/03_Animation/Quinn/Locomotion/Walk/AS_Quinn_Sword_Walk_BL` | AnimSequence | 이동 |
| `/Game/03_Animation/01_Combat/01_Walk/Sword/PS_Walk_B_R_Sword` | `/Game/03_Animation/Quinn/Locomotion/Walk/AS_Quinn_Sword_Walk_BR` | AnimSequence | 이동 |
| `/Game/03_Animation/01_Combat/01_Walk/Sword/PS_Walk_B_Sword` | `/Game/03_Animation/Quinn/Locomotion/Walk/AS_Quinn_Sword_Walk_B` | AnimSequence | 이동 |
| `/Game/03_Animation/01_Combat/01_Walk/Sword/PS_Walk_F_L_Sword` | `/Game/03_Animation/Quinn/Locomotion/Walk/AS_Quinn_Sword_Walk_FL` | AnimSequence | 이동 |
| `/Game/03_Animation/01_Combat/01_Walk/Sword/PS_Walk_F_R_Sword` | `/Game/03_Animation/Quinn/Locomotion/Walk/AS_Quinn_Sword_Walk_FR` | AnimSequence | 이동 |
| `/Game/03_Animation/01_Combat/01_Walk/Sword/PS_Walk_F_Sword` | `/Game/03_Animation/Quinn/Locomotion/Walk/AS_Quinn_Sword_Walk_F` | AnimSequence | 이동 |
| `/Game/03_Animation/01_Combat/01_Walk/Sword/PS_Walk_L_Sword` | `/Game/03_Animation/Quinn/Locomotion/Walk/AS_Quinn_Sword_Walk_L` | AnimSequence | 이동 |
| `/Game/03_Animation/01_Combat/01_Walk/Sword/PS_Walk_R_Sword` | `/Game/03_Animation/Quinn/Locomotion/Walk/AS_Quinn_Sword_Walk_R` | AnimSequence | 이동 |
| `/Game/03_Animation/01_Combat/02_Run/Stellar/Run_B_Anim_Stellar` | `/Game/03_Animation/Stellar/Locomotion/Run/AS_Stellar_Sword_Run_B` | AnimSequence | 이동 |
| `/Game/03_Animation/01_Combat/02_Run/Stellar/Run_B_L_Anim_Stellar` | `/Game/03_Animation/Stellar/Locomotion/Run/AS_Stellar_Sword_Run_BL` | AnimSequence | 이동 |
| `/Game/03_Animation/01_Combat/02_Run/Stellar/Run_B_R_Anim_Stellar` | `/Game/03_Animation/Stellar/Locomotion/Run/AS_Stellar_Sword_Run_BR` | AnimSequence | 이동 |
| `/Game/03_Animation/01_Combat/02_Run/Stellar/Run_F_Anim_Stellar` | `/Game/03_Animation/Stellar/Locomotion/Run/AS_Stellar_Sword_Run_F` | AnimSequence | 이동 |
| `/Game/03_Animation/01_Combat/02_Run/Stellar/Run_F_L_Anim_Stellar` | `/Game/03_Animation/Stellar/Locomotion/Run/AS_Stellar_Sword_Run_FL` | AnimSequence | 이동 |
| `/Game/03_Animation/01_Combat/02_Run/Stellar/Run_F_R_Anim_Stellar` | `/Game/03_Animation/Stellar/Locomotion/Run/AS_Stellar_Sword_Run_FR` | AnimSequence | 이동 |
| `/Game/03_Animation/01_Combat/02_Run/Stellar/Run_L_Anim_Stellar` | `/Game/03_Animation/Stellar/Locomotion/Run/AS_Stellar_Sword_Run_L` | AnimSequence | 이동 |
| `/Game/03_Animation/01_Combat/02_Run/Stellar/Run_R_Anim_Stellar` | `/Game/03_Animation/Stellar/Locomotion/Run/AS_Stellar_Sword_Run_R` | AnimSequence | 이동 |
| `/Game/03_Animation/01_Combat/02_Run/Sword/PF_Run_Sword_B` | `/Game/03_Animation/Quinn/Locomotion/Run/AS_Quinn_Sword_Run_B` | AnimSequence | 이동 |
| `/Game/03_Animation/01_Combat/02_Run/Sword/PF_Run_Sword_BL` | `/Game/03_Animation/Quinn/Locomotion/Run/AS_Quinn_Sword_Run_BL` | AnimSequence | 이동 |
| `/Game/03_Animation/01_Combat/02_Run/Sword/PF_Run_Sword_BR` | `/Game/03_Animation/Quinn/Locomotion/Run/AS_Quinn_Sword_Run_BR` | AnimSequence | 이동 |
| `/Game/03_Animation/01_Combat/02_Run/Sword/PF_Run_Sword_F` | `/Game/03_Animation/Quinn/Locomotion/Run/AS_Quinn_Sword_Run_F` | AnimSequence | 이동 |
| `/Game/03_Animation/01_Combat/02_Run/Sword/PF_Run_Sword_FL` | `/Game/03_Animation/Quinn/Locomotion/Run/AS_Quinn_Sword_Run_FL` | AnimSequence | 이동 |
| `/Game/03_Animation/01_Combat/02_Run/Sword/PF_Run_Sword_FR` | `/Game/03_Animation/Quinn/Locomotion/Run/AS_Quinn_Sword_Run_FR` | AnimSequence | 이동 |
| `/Game/03_Animation/01_Combat/02_Run/Sword/PF_Run_Sword_L` | `/Game/03_Animation/Quinn/Locomotion/Run/AS_Quinn_Sword_Run_L` | AnimSequence | 이동 |
| `/Game/03_Animation/01_Combat/02_Run/Sword/PF_Run_Sword_R` | `/Game/03_Animation/Quinn/Locomotion/Run/AS_Quinn_Sword_Run_R` | AnimSequence | 이동 |
| `/Game/03_Animation/01_Combat/03_Sprint/Stellar/Sprint_Anim_Stellar` | `/Game/03_Animation/Stellar/Locomotion/Sprint/AS_Stellar_Sword_Sprint` | AnimSequence | 이동 |
| `/Game/03_Animation/01_Combat/03_Sprint/Sword/Sprint_Anim` | `/Game/03_Animation/Quinn/Locomotion/Sprint/AS_Quinn_Sword_Sprint` | AnimSequence | 이동 |
| `/Game/03_Animation/02_Defense/00_Guard/00_Idle/Stellar/PF_GuardIdle_Sword_BlockHit_Stellar` | `/Game/03_Animation/Stellar/Defense/Guard/AS_Stellar_GuardIdle_Sword_BlockHit` | AnimSequence | 이동 |
| `/Game/03_Animation/02_Defense/00_Guard/00_Idle/Stellar/PF_GuardIdle_Sword_End_Stellar` | `/Game/03_Animation/Stellar/Defense/Guard/AS_Stellar_GuardIdle_Sword_End` | AnimSequence | 이동 |
| `/Game/03_Animation/02_Defense/00_Guard/00_Idle/Stellar/PF_GuardIdle_Sword_Loop_Stellar` | `/Game/03_Animation/Stellar/Defense/Guard/AS_Stellar_GuardIdle_Sword_Loop` | AnimSequence | 이동 |
| `/Game/03_Animation/02_Defense/00_Guard/00_Idle/Stellar/PF_GuardIdle_Sword_Start_Stellar` | `/Game/03_Animation/Stellar/Defense/Guard/AS_Stellar_GuardIdle_Sword_Start` | AnimSequence | 이동 |
| `/Game/03_Animation/02_Defense/00_Guard/00_Idle/Sword/PF_GuardIdle_Sword_BlockBreak` | D: 백업 | AnimSequence | D: 보관 후 프로젝트 제거 |
| `/Game/03_Animation/02_Defense/00_Guard/00_Idle/Sword/PF_GuardIdle_Sword_BlockHit` | `/Game/03_Animation/Quinn/Defense/Guard/AS_Quinn_GuardIdle_Sword_BlockHit` | AnimSequence | 이동 |
| `/Game/03_Animation/02_Defense/00_Guard/00_Idle/Sword/PF_GuardIdle_Sword_End` | `/Game/03_Animation/Quinn/Defense/Guard/AS_Quinn_GuardIdle_Sword_End` | AnimSequence | 이동 |
| `/Game/03_Animation/02_Defense/00_Guard/00_Idle/Sword/PF_GuardIdle_Sword_Loop` | `/Game/03_Animation/Quinn/Defense/Guard/AS_Quinn_GuardIdle_Sword_Loop` | AnimSequence | 이동 |
| `/Game/03_Animation/02_Defense/00_Guard/00_Idle/Sword/PF_GuardIdle_Sword_Start` | `/Game/03_Animation/Quinn/Defense/Guard/AS_Quinn_GuardIdle_Sword_Start` | AnimSequence | 이동 |
| `/Game/03_Animation/02_Defense/00_Guard/01_Walk/Stellar/PF_GuardWalk_Sword_BL_Loop_Stellar` | `/Game/03_Animation/Stellar/Defense/Guard/Locomotion/AS_Stellar_GuardWalk_Sword_BL_Loop` | AnimSequence | 이동 |
| `/Game/03_Animation/02_Defense/00_Guard/01_Walk/Stellar/PF_GuardWalk_Sword_BR_Loop_Stellar` | `/Game/03_Animation/Stellar/Defense/Guard/Locomotion/AS_Stellar_GuardWalk_Sword_BR_Loop` | AnimSequence | 이동 |
| `/Game/03_Animation/02_Defense/00_Guard/01_Walk/Stellar/PF_GuardWalk_Sword_B_Loop_Stellar` | `/Game/03_Animation/Stellar/Defense/Guard/Locomotion/AS_Stellar_GuardWalk_Sword_B_Loop` | AnimSequence | 이동 |
| `/Game/03_Animation/02_Defense/00_Guard/01_Walk/Stellar/PF_GuardWalk_Sword_FL_Loop_Stellar` | `/Game/03_Animation/Stellar/Defense/Guard/Locomotion/AS_Stellar_GuardWalk_Sword_FL_Loop` | AnimSequence | 이동 |
| `/Game/03_Animation/02_Defense/00_Guard/01_Walk/Stellar/PF_GuardWalk_Sword_FR_Loop_Stellar` | `/Game/03_Animation/Stellar/Defense/Guard/Locomotion/AS_Stellar_GuardWalk_Sword_FR_Loop` | AnimSequence | 이동 |
| `/Game/03_Animation/02_Defense/00_Guard/01_Walk/Stellar/PF_GuardWalk_Sword_F_Loop_Stellar` | `/Game/03_Animation/Stellar/Defense/Guard/Locomotion/AS_Stellar_GuardWalk_Sword_F_Loop` | AnimSequence | 이동 |
| `/Game/03_Animation/02_Defense/00_Guard/01_Walk/Stellar/PF_GuardWalk_Sword_L_F_Loop_Stellar` | `/Game/03_Animation/Stellar/Defense/Guard/Locomotion/AS_Stellar_GuardWalk_Sword_LF_Loop` | AnimSequence | 이동 |
| `/Game/03_Animation/02_Defense/00_Guard/01_Walk/Stellar/PF_GuardWalk_Sword_R_F_Loop_Stellar` | `/Game/03_Animation/Stellar/Defense/Guard/Locomotion/AS_Stellar_GuardWalk_Sword_RF_Loop` | AnimSequence | 이동 |
| `/Game/03_Animation/02_Defense/00_Guard/01_Walk/Sword/PF_GuardWalk_Sword_BL_Loop` | `/Game/03_Animation/Quinn/Defense/Guard/AS_Quinn_GuardWalk_Sword_BL_Loop` | AnimSequence | 이동 |
| `/Game/03_Animation/02_Defense/00_Guard/01_Walk/Sword/PF_GuardWalk_Sword_BR_Loop` | `/Game/03_Animation/Quinn/Defense/Guard/AS_Quinn_GuardWalk_Sword_BR_Loop` | AnimSequence | 이동 |
| `/Game/03_Animation/02_Defense/00_Guard/01_Walk/Sword/PF_GuardWalk_Sword_B_Loop` | `/Game/03_Animation/Quinn/Defense/Guard/AS_Quinn_GuardWalk_Sword_B_Loop` | AnimSequence | 이동 |
| `/Game/03_Animation/02_Defense/00_Guard/01_Walk/Sword/PF_GuardWalk_Sword_FL_Loop` | `/Game/03_Animation/Quinn/Defense/Guard/AS_Quinn_GuardWalk_Sword_FL_Loop` | AnimSequence | 이동 |
| `/Game/03_Animation/02_Defense/00_Guard/01_Walk/Sword/PF_GuardWalk_Sword_FR_Loop` | `/Game/03_Animation/Quinn/Defense/Guard/AS_Quinn_GuardWalk_Sword_FR_Loop` | AnimSequence | 이동 |
| `/Game/03_Animation/02_Defense/00_Guard/01_Walk/Sword/PF_GuardWalk_Sword_F_Loop` | `/Game/03_Animation/Quinn/Defense/Guard/AS_Quinn_GuardWalk_Sword_F_Loop` | AnimSequence | 이동 |
| `/Game/03_Animation/02_Defense/00_Guard/01_Walk/Sword/PF_GuardWalk_Sword_L_B_Loop` | D: 백업 | AnimSequence | D: 보관 후 프로젝트 제거 |
| `/Game/03_Animation/02_Defense/00_Guard/01_Walk/Sword/PF_GuardWalk_Sword_L_F_Loop` | `/Game/03_Animation/Quinn/Defense/Guard/AS_Quinn_GuardWalk_Sword_LF_Loop` | AnimSequence | 이동 |
| `/Game/03_Animation/02_Defense/00_Guard/01_Walk/Sword/PF_GuardWalk_Sword_R_B_Loop` | D: 백업 | AnimSequence | D: 보관 후 프로젝트 제거 |
| `/Game/03_Animation/02_Defense/00_Guard/01_Walk/Sword/PF_GuardWalk_Sword_R_F_Loop` | `/Game/03_Animation/Quinn/Defense/Guard/AS_Quinn_GuardWalk_Sword_RF_Loop` | AnimSequence | 이동 |
| `/Game/03_Animation/02_Defense/01_Parry/Stellar/AS_Parry_Lower_Left_Recovery_Stellar` | `/Game/03_Animation/Stellar/Defense/Parry/AS_Stellar_Parry_LowL_Recovery` | AnimSequence | 이동 |
| `/Game/03_Animation/02_Defense/01_Parry/Stellar/AS_Parry_Lower_Left_Settle_Stellar` | `/Game/03_Animation/Stellar/Defense/Parry/AS_Stellar_Parry_LowL_Impact` | AnimSequence | 이동 |
| `/Game/03_Animation/02_Defense/01_Parry/Stellar/AS_Parry_Lower_Right_Recovery_Stellar` | `/Game/03_Animation/Stellar/Defense/Parry/AS_Stellar_Parry_LowR_Recovery` | AnimSequence | 이동 |
| `/Game/03_Animation/02_Defense/01_Parry/Stellar/AS_Parry_Lower_Right_Settle_Stellar` | `/Game/03_Animation/Stellar/Defense/Parry/AS_Stellar_Parry_LowR_Impact` | AnimSequence | 이동 |
| `/Game/03_Animation/02_Defense/01_Parry/Stellar/AS_Parry_Upper_Left_Impact_Stellar` | `/Game/03_Animation/Stellar/Defense/Parry/AS_Stellar_Parry_UpL_Impact` | AnimSequence | 이동 |
| `/Game/03_Animation/02_Defense/01_Parry/Stellar/AS_Parry_Upper_Left_Recovery_Stellar` | `/Game/03_Animation/Stellar/Defense/Parry/AS_Stellar_Parry_UpL_Recovery` | AnimSequence | 이동 |
| `/Game/03_Animation/02_Defense/01_Parry/Stellar/AS_Parry_Upper_Right_Recovery_Stellar` | `/Game/03_Animation/Stellar/Defense/Parry/AS_Stellar_Parry_UpR_Recovery` | AnimSequence | 이동 |
| `/Game/03_Animation/02_Defense/01_Parry/Stellar/AS_Parry_Upper_Right_Settle_Stellar` | `/Game/03_Animation/Stellar/Defense/Parry/AS_Stellar_Parry_UpR_Impact` | AnimSequence | 이동 |
| `/Game/03_Animation/02_Defense/01_Parry/Stellar/PF_Parry_Sword_Up_L_Short_Stellar` | `/Game/03_Animation/Stellar/Defense/Parry/AS_Stellar_Parry_Sword_UpL_Short` | AnimSequence | 이동 · 구형 패링 보관 후보 |
| `/Game/03_Animation/02_Defense/01_Parry/Sword/Custom/PF_Parry_Sword_Up_L_Short` | `/Game/03_Animation/Quinn/Defense/Parry/AS_Quinn_Parry_Sword_UpL_Short` | AnimSequence | 이동 |
| `/Game/03_Animation/02_Defense/01_Parry/Sword/PF_Parry_Sword_Break` | D: 백업 | AnimSequence | D: 보관 후 프로젝트 제거 |
| `/Game/03_Animation/02_Defense/01_Parry/Sword/PF_Parry_Sword_Low_L` | D: 백업 | AnimSequence | D: 보관 후 프로젝트 제거 |
| `/Game/03_Animation/02_Defense/01_Parry/Sword/PF_Parry_Sword_Low_R` | D: 백업 | AnimSequence | D: 보관 후 프로젝트 제거 |
| `/Game/03_Animation/02_Defense/01_Parry/Sword/PF_Parry_Sword_Up_L` | D: 백업 | AnimSequence | D: 보관 후 프로젝트 제거 |
| `/Game/03_Animation/02_Defense/01_Parry/Sword/PF_Parry_Sword_Up_R` | D: 백업 | AnimSequence | D: 보관 후 프로젝트 제거 |
| `/Game/03_Animation/02_Defense/02_Counter/Sword/AS_Combat_Parry_Lower_Left_Counter_UE5` | D: 백업 | AnimSequence | D: 보관 후 프로젝트 제거 |
| `/Game/03_Animation/02_Defense/02_Counter/Sword/AS_Combat_Parry_Lower_Right_Counter_UE5` | D: 백업 | AnimSequence | D: 보관 후 프로젝트 제거 |
| `/Game/03_Animation/02_Defense/02_Counter/Sword/AS_Combat_Parry_Upper_Left_Counter_UE5` | D: 백업 | AnimSequence | D: 보관 후 프로젝트 제거 |
| `/Game/03_Animation/02_Defense/02_Counter/Sword/AS_Combat_Parry_Upper_Right_Counter_UE5` | D: 백업 | AnimSequence | D: 보관 후 프로젝트 제거 |
| `/Game/03_Animation/ABP_Character` | D: 백업 | AnimBlueprint | D: 보관 후 프로젝트 제거 |
| `/Game/03_Animation/ABP_Character_Stellar` | D: 백업 | AnimBlueprint | D: 보관 후 프로젝트 제거 |
| `/Game/03_Animation/Counter/AS_Attack_Combo_03_01_Stellar_N_RootMotion` | `/Game/03_Animation/Stellar/Counter/Combo/AS_Stellar_Combo_03_01_RM` | AnimSequence | 이동 |
| `/Game/03_Animation/Counter/AS_Attack_Combo_03_02_Stellar_N_RootMotion` | `/Game/03_Animation/Stellar/Counter/Combo/AS_Stellar_Combo_03_02_RM` | AnimSequence | 이동 |
| `/Game/03_Animation/Counter/AS_Attack_Combo_03_03_Stellar_N_RootMotion` | `/Game/03_Animation/Stellar/Counter/Combo/AS_Stellar_Combo_03_03_RM` | AnimSequence | 이동 |
| `/Game/03_Animation/Counter/AS_Attack_Combo_03_04_Stellar_N_RootMotion` | `/Game/03_Animation/Stellar/Counter/Combo/AS_Stellar_Combo_03_04_RM` | AnimSequence | 이동 |
| `/Game/03_Animation/Counter/CounterRush_Locked` | `/Game/03_Animation/Stellar/Counter/Rush/AS_Stellar_CounterRush_Locked` | AnimSequence | 이동 · Q 대시 전용 복제본은 위 분리표 참조 |
| `/Game/03_Animation/Damaged/Annihilator/AS_Dead_Annihilator` | `/Game/03_Animation/Annihilator/Damage/Death/AS_Annihilator_Dead` | AnimSequence | 이동 |
| `/Game/03_Animation/Damaged/Annihilator/Collapse/AS_Collapse_End_Annihilator` | `/Game/03_Animation/Annihilator/Collapse/AS_Annihilator_Collapse_End` | AnimSequence | 이동 |
| `/Game/03_Animation/Damaged/Annihilator/Collapse/AS_Collapse_Loop_Annihilator` | `/Game/03_Animation/Annihilator/Collapse/AS_Annihilator_Collapse_Loop` | AnimSequence | 이동 |
| `/Game/03_Animation/Damaged/Annihilator/Collapse/AS_Collapse_Start_Annihilator` | `/Game/03_Animation/Annihilator/Collapse/AS_Annihilator_Collapse_Start` | AnimSequence | 이동 |
| `/Game/03_Animation/Damaged/Annihilator/Lifecycle/AS_HitReact_Annihilator` | `/Game/03_Animation/Annihilator/Damage/Hit/AS_Annihilator_HitReact` | AnimSequence | 이동 |
| `/Game/03_Animation/Damaged/Default/Collapse/Collapse_End` | `/Game/03_Animation/Quinn/Collapse/AS_Quinn_Collapse_End` | AnimSequence | 이동 |
| `/Game/03_Animation/Damaged/Default/Collapse/Collapse_Hit01` | `/Game/03_Animation/Quinn/Collapse/AS_Quinn_Collapse_Hit01` | AnimSequence | 이동 |
| `/Game/03_Animation/Damaged/Default/Collapse/Collapse_Hit02` | D: 백업 | AnimSequence | D: 보관 후 프로젝트 제거 |
| `/Game/03_Animation/Damaged/Default/Collapse/Collapse_Hit03` | D: 백업 | AnimSequence | D: 보관 후 프로젝트 제거 |
| `/Game/03_Animation/Damaged/Default/Collapse/Collapse_Hit04` | D: 백업 | AnimSequence | D: 보관 후 프로젝트 제거 |
| `/Game/03_Animation/Damaged/Default/Collapse/Collapse_Loop` | `/Game/03_Animation/Quinn/Collapse/AS_Quinn_Collapse_Loop` | AnimSequence | 이동 |
| `/Game/03_Animation/Damaged/Default/Collapse/Collapse_Start` | `/Game/03_Animation/Quinn/Collapse/AS_Quinn_Collapse_Start` | AnimSequence | 이동 |
| `/Game/03_Animation/Damaged/Default/Lifecycle/Dead` | `/Game/03_Animation/Quinn/Damage/Death/AS_Quinn_Dead` | AnimSequence | 이동 |
| `/Game/03_Animation/Damaged/Default/Lifecycle/Dead_In` | `/Game/03_Animation/Quinn/Damage/Death/AS_Quinn_Dead_In` | AnimSequence | 이동 |
| `/Game/03_Animation/Damaged/Default/Lifecycle/HitReact` | `/Game/03_Animation/Quinn/Damage/Hit/AS_Quinn_HitReact` | AnimSequence | 이동 |
| `/Game/03_Animation/Damaged/Default/Stagger` | `/Game/03_Animation/Quinn/Damage/Stagger/AS_Quinn_Stagger` | AnimSequence | 이동 |
| `/Game/03_Animation/Damaged/Droids/AS_Collapse_End_Droid` | `/Game/03_Animation/Droid/Collapse/AS_Droid_Collapse_End` | AnimSequence | 이동 |
| `/Game/03_Animation/Damaged/Droids/AS_Collapse_Hit01_Droid` | `/Game/03_Animation/Droid/Collapse/AS_Droid_Collapse_Hit01` | AnimSequence | 이동 |
| `/Game/03_Animation/Damaged/Droids/AS_Collapse_Loop_Droid` | `/Game/03_Animation/Droid/Collapse/AS_Droid_Collapse_Loop` | AnimSequence | 이동 |
| `/Game/03_Animation/Damaged/Droids/AS_Collapse_Start_Droid` | `/Game/03_Animation/Droid/Collapse/AS_Droid_Collapse_Start` | AnimSequence | 이동 |
| `/Game/03_Animation/Damaged/Stellar/AS_Hit_Back_Stellar` | `/Game/03_Animation/Stellar/Damage/Hit/AS_Stellar_Hit_B` | AnimSequence | 이동 |
| `/Game/03_Animation/Damaged/Stellar/AS_Hit_Front_Stellar` | `/Game/03_Animation/Stellar/Damage/Hit/AS_Stellar_Hit_F` | AnimSequence | 이동 |
| `/Game/03_Animation/Damaged/Stellar/AS_Hit_Left_Stellar` | `/Game/03_Animation/Stellar/Damage/Hit/AS_Stellar_Hit_L` | AnimSequence | 이동 |
| `/Game/03_Animation/Damaged/Stellar/AS_Hit_Right_Stellar` | `/Game/03_Animation/Stellar/Damage/Hit/AS_Stellar_Hit_R` | AnimSequence | 이동 |
| `/Game/03_Animation/Damaged/Stellar/Collapse/Collapse_End_Stellar` | `/Game/03_Animation/Stellar/Collapse/AS_Stellar_Collapse_End` | AnimSequence | 이동 |
| `/Game/03_Animation/Damaged/Stellar/Collapse/Collapse_Hit01_Stellar` | `/Game/03_Animation/Stellar/Collapse/AS_Stellar_Collapse_Hit01` | AnimSequence | 이동 |
| `/Game/03_Animation/Damaged/Stellar/Collapse/Collapse_Loop_Stellar` | `/Game/03_Animation/Stellar/Collapse/AS_Stellar_Collapse_Loop` | AnimSequence | 이동 |
| `/Game/03_Animation/Damaged/Stellar/Collapse/Collapse_Start_Stellar` | `/Game/03_Animation/Stellar/Collapse/AS_Stellar_Collapse_Start` | AnimSequence | 이동 |
| `/Game/03_Animation/Damaged/Stellar/Lifecycle/AS_Dead_SwordAnimset_Stellar` | `/Game/03_Animation/Stellar/Damage/Death/AS_Stellar_Dead_SwordSet` | AnimSequence | 이동 |
| `/Game/03_Animation/Damaged/Stellar/Lifecycle/Dead_In_Stellar` | D: 백업 | AnimSequence | D: 보관 후 프로젝트 제거 |
| `/Game/03_Animation/Damaged/Stellar/Lifecycle/HitReact_Stellar` | `/Game/03_Animation/Stellar/Damage/Hit/AS_Stellar_Hit_Shared` | AnimSequence | 이동 |
| `/Game/03_Animation/Damaged/Stellar/Stagger_Stellar` | `/Game/03_Animation/Stellar/Damage/Stagger/AS_Stellar_Stagger` | AnimSequence | 이동 |
| `/Game/03_Animation/Dodge/Default/M_Dodge_B` | `/Game/03_Animation/Quinn/Dodge/Normal/AS_Quinn_Dodge_B_RM` | AnimSequence | 이동 |
| `/Game/03_Animation/Dodge/Stellar/Dodge_B_Root_Stellar` | `/Game/03_Animation/Stellar/Dodge/Normal/AS_Stellar_Dodge_B_RM` | AnimSequence | 이동 |
| `/Game/03_Animation/Dodge/Stellar/PerfectDodge_B_Root_Stellar` | `/Game/03_Animation/Stellar/Dodge/Perfect/AS_Stellar_PerfectDodge_B_RM` | AnimSequence | 이동 |
| `/Game/03_Animation/Droids/Military/AS_Droid_Military_Aim` | `/Game/03_Animation/Ranger/Locomotion/Idle/AS_Ranger_Aim` | AnimSequence | 이동 |
| `/Game/03_Animation/Droids/Military/AS_Military_Death_Ironsights_2` | `/Game/03_Animation/Ranger/Damage/Death/AS_Ranger_Death_Ironsights_02` | AnimSequence | 이동 |
| `/Game/03_Animation/Droids/Military/AS_Military_SingleShot_Stance` | `/Game/03_Animation/Ranger/Attack/AS_Ranger_SingleShot_Stance` | AnimSequence | 이동 |
| `/Game/03_Animation/Droids/Military/AS_Military_Walk_Bwd` | `/Game/03_Animation/Ranger/Locomotion/Walk/AS_Ranger_Walk_B` | AnimSequence | 이동 |
| `/Game/03_Animation/Droids/Military/AS_Military_Walk_Fwd` | `/Game/03_Animation/Ranger/Locomotion/Walk/AS_Ranger_Walk_F` | AnimSequence | 이동 |
| `/Game/03_Animation/Droids/Military/AS_Military_Walk_Lt` | `/Game/03_Animation/Ranger/Locomotion/Walk/AS_Ranger_Walk_L` | AnimSequence | 이동 |
| `/Game/03_Animation/Droids/Military/AS_Military_Walk_Rt` | `/Game/03_Animation/Ranger/Locomotion/Walk/AS_Ranger_Walk_R` | AnimSequence | 이동 |
| `/Game/03_Animation/Droids/White/AS_Droid_White_Idle` | `/Game/03_Animation/Striker/Locomotion/Idle/AS_Striker_Idle` | AnimSequence | 이동 |
| `/Game/03_Animation/Droids/White/AS_White_Death_3` | `/Game/03_Animation/Striker/Damage/Death/AS_Striker_Death_03` | AnimSequence | 이동 |
| `/Game/03_Animation/Droids/White/AS_White_FirstCut_Root` | `/Game/03_Animation/Striker/Attack/AS_Striker_FirstCut_RM` | AnimSequence | 이동 |
| `/Game/03_Animation/Droids/White/AS_White_Jog_Backward` | `/Game/03_Animation/Striker/Locomotion/Run/AS_Striker_Jog_B` | AnimSequence | 이동 |
| `/Game/03_Animation/Droids/White/AS_White_Jog_Forward` | `/Game/03_Animation/Striker/Locomotion/Run/AS_Striker_Jog_F` | AnimSequence | 이동 |
| `/Game/03_Animation/Droids/White/AS_White_Jog_Left` | `/Game/03_Animation/Striker/Locomotion/Run/AS_Striker_Jog_L` | AnimSequence | 이동 |
| `/Game/03_Animation/Droids/White/AS_White_Jog_Right` | `/Game/03_Animation/Striker/Locomotion/Run/AS_Striker_Jog_R` | AnimSequence | 이동 |
| `/Game/03_Animation/Execution/Lethal/Annihilator/AS_Execution_Lethal_Target_Annihilator` | `/Game/03_Animation/Annihilator/Execution/Lethal/AS_Annihilator_Execution_Lethal_Target_RM` | AnimSequence | 이동 |
| `/Game/03_Animation/Execution/Lethal/Default/Execution_Lethal_Dead` | `/Game/03_Animation/Quinn/Execution/Lethal/AS_Quinn_Execution_Lethal_Dead_RM` | AnimSequence | 이동 |
| `/Game/03_Animation/Execution/Lethal/Default/Execution_Lethal_Source_RM` | `/Game/03_Animation/Quinn/Execution/Lethal/AS_Quinn_Execution_Lethal_Source_RM` | AnimSequence | 이동 |
| `/Game/03_Animation/Execution/Lethal/Default/Execution_Lethal_Target` | `/Game/03_Animation/Quinn/Execution/Lethal/AS_Quinn_Execution_Lethal_Target_RM` | AnimSequence | 이동 |
| `/Game/03_Animation/Execution/Lethal/Droids/AS_Execution_Lethal_Target_Droid` | `/Game/03_Animation/Droid/Execution/Lethal/AS_Droid_Execution_Lethal_Target_RM` | AnimSequence | 이동 |
| `/Game/03_Animation/Execution/Lethal/Stellar/Execution_Lethal_Source_RM_Stellar` | `/Game/03_Animation/Stellar/Execution/Lethal/AS_Stellar_Execution_Lethal_Source_RM` | AnimSequence | 이동 |
| `/Game/03_Animation/Execution/Lethal/Stellar/Execution_Lethal_Target_Stellar` | `/Game/03_Animation/Stellar/Execution/Lethal/AS_Stellar_Execution_Lethal_Target_RM` | AnimSequence | 이동 |
| `/Game/03_Animation/Execution/Lethal/X/Execution_Lethal_Source` | D: 백업 | AnimSequence | D: 보관 후 프로젝트 제거 |
| `/Game/03_Animation/Execution/Lethal/X/Execution_Lethal_Source_Stellar` | D: 백업 | AnimSequence | D: 보관 후 프로젝트 제거 |
| `/Game/03_Animation/Execution/Standard/Annihilator/AS_Execution_Standard_Target_Down_Annihilator` | `/Game/03_Animation/Annihilator/Execution/Standard/AS_Annihilator_Execution_Standard_Target_Down` | AnimSequence | 이동 |
| `/Game/03_Animation/Execution/Standard/Annihilator/AS_Execution_Standard_Target_KnockDown_Annihilator` | `/Game/03_Animation/Annihilator/Execution/Standard/AS_Annihilator_Execution_Standard_Target_KnockDown_RM` | AnimSequence | 이동 |
| `/Game/03_Animation/Execution/Standard/Annihilator/AS_Execution_Standard_Target_Recovery_Annihilator` | `/Game/03_Animation/Annihilator/Execution/Standard/AS_Annihilator_Execution_Standard_Target_Recovery_RM` | AnimSequence | 이동 |
| `/Game/03_Animation/Execution/Standard/Default/Execution_Standard_Source` | `/Game/03_Animation/Quinn/Execution/Standard/AS_Quinn_Execution_Standard_Source` | AnimSequence | 이동 |
| `/Game/03_Animation/Execution/Standard/Default/Lucy_Execution_Target_Down` | `/Game/03_Animation/Quinn/Execution/Standard/AS_Quinn_Execution_Standard_Target_Down` | AnimSequence | 이동 |
| `/Game/03_Animation/Execution/Standard/Default/Lucy_Execution_Target_KnockDown` | `/Game/03_Animation/Quinn/Execution/Standard/AS_Quinn_Execution_Standard_Target_KnockDown_RM` | AnimSequence | 이동 |
| `/Game/03_Animation/Execution/Standard/Default/Lucy_Execution_Target_Recovery` | `/Game/03_Animation/Quinn/Execution/Standard/AS_Quinn_Execution_Standard_Target_Recovery_RM` | AnimSequence | 이동 |
| `/Game/03_Animation/Execution/Standard/Droids/AS_Execution_Target_Down_Droid` | `/Game/03_Animation/Droid/Execution/Standard/AS_Droid_Execution_Standard_Target_Down` | AnimSequence | 이동 |
| `/Game/03_Animation/Execution/Standard/Droids/AS_Execution_Target_KnockDown_Droid` | `/Game/03_Animation/Droid/Execution/Standard/AS_Droid_Execution_Standard_Target_KnockDown_RM` | AnimSequence | 이동 |
| `/Game/03_Animation/Execution/Standard/Droids/AS_Execution_Target_Recovery_Droid` | `/Game/03_Animation/Droid/Execution/Standard/AS_Droid_Execution_Standard_Target_Recovery_RM` | AnimSequence | 이동 |
| `/Game/03_Animation/Execution/Standard/Stellar/Execution_Standard_Source_Stellar` | `/Game/03_Animation/Stellar/Execution/Standard/AS_Stellar_Execution_Standard_Source` | AnimSequence | 이동 |
| `/Game/03_Animation/Execution/Standard/Stellar/Lucy_Execution_Target_Down_Stellar` | D: 백업 | AnimSequence | D: 보관 후 프로젝트 제거 |
| `/Game/03_Animation/Execution/Standard/Stellar/Lucy_Execution_Target_KnockDown_Stellar` | `/Game/03_Animation/Stellar/Execution/Standard/AS_Stellar_Execution_Standard_Target_KnockDown_RM` | AnimSequence | 이동 |
| `/Game/03_Animation/Execution/Standard/Stellar/Lucy_Execution_Target_Recovery_Stellar` | `/Game/03_Animation/Stellar/Execution/Standard/AS_Stellar_Execution_Standard_Target_Recovery_RM` | AnimSequence | 이동 |
| `/Game/03_Animation/Sword/Annihilator/Combat/AS_Attack_ChargedComboAttack_RM_Annihilator` | `/Game/03_Animation/Annihilator/Attack/AS_Annihilator_Attack_ChargedCombo_RM` | AnimSequence | 이동 |
| `/Game/03_Animation/Sword/Annihilator/Combat/AS_Attack_ChargedComboAttack_RM_Annihilator_P101` | `/Game/03_Animation/Annihilator/Attack/AS_Annihilator_Attack_ChargedCombo_P101_RM` | AnimSequence | 이동 |
| `/Game/03_Animation/Sword/Annihilator/Combat/AS_Attack_HandAndSwordSwing_RM_Annihilator` | `/Game/03_Animation/Annihilator/Attack/AS_Annihilator_Attack_HandAndSwordSwing_RM` | AnimSequence | 이동 |
| `/Game/03_Animation/Sword/Annihilator/Combat/AS_Attack_Running_Simple_RM_Annihilator` | `/Game/03_Animation/Annihilator/Attack/AS_Annihilator_Attack_Running_Simple_RM` | AnimSequence | 이동 |
| `/Game/03_Animation/Sword/Annihilator/Combat/AS_Attack_Swing_RM_Annihilator` | `/Game/03_Animation/Annihilator/Attack/AS_Annihilator_Attack_Swing_RM` | AnimSequence | 이동 |
| `/Game/03_Animation/Sword/Annihilator/Combat/AS_Attack_Uppercut_RM_Annihilator` | `/Game/03_Animation/Annihilator/Attack/AS_Annihilator_Attack_Uppercut_RM` | AnimSequence | 이동 |
| `/Game/03_Animation/Sword/Default/Attack_Sword_1` | `/Game/03_Animation/Quinn/Attack/AS_Quinn_Attack_Sword_01` | AnimSequence | 이동 |
| `/Game/03_Animation/Sword/Default/Attack_Sword_2` | `/Game/03_Animation/Quinn/Attack/AS_Quinn_Attack_Sword_02` | AnimSequence | 이동 |
| `/Game/03_Animation/Sword/Default/Attack_Sword_3` | `/Game/03_Animation/Quinn/Attack/AS_Quinn_Attack_Sword_03` | AnimSequence | 이동 |
| `/Game/03_Animation/Sword/Default/Draw_Sword_1` | `/Game/03_Animation/Quinn/Equip/AS_Quinn_Draw_Sword_01` | AnimSequence | 이동 |
| `/Game/03_Animation/Sword/Default/Draw_Sword_2` | `/Game/03_Animation/Quinn/Equip/AS_Quinn_Draw_Sword_02` | AnimSequence | 이동 |
| `/Game/03_Animation/Sword/Default/Sheath_Sword_1` | `/Game/03_Animation/Quinn/Equip/AS_Quinn_Sheath_Sword_01` | AnimSequence | 이동 |
| `/Game/03_Animation/Sword/Default/Sheath_Sword_2` | `/Game/03_Animation/Quinn/Equip/AS_Quinn_Sheath_Sword_02` | AnimSequence | 이동 |
| `/Game/03_Animation/Sword/Stellar/Combo/AS_Combat_Combo-5_1_Stellar_N` | `/Game/03_Animation/Stellar/Attack/AS_Stellar_Combo_05_01_RM` | AnimSequence | 이동 |
| `/Game/03_Animation/Sword/Stellar/Combo/AS_Combat_Combo-5_2_Stellar_N` | `/Game/03_Animation/Stellar/Attack/AS_Stellar_Combo_05_02_RM` | AnimSequence | 이동 |
| `/Game/03_Animation/Sword/Stellar/Combo/AS_Combat_Combo-5_3_Stellar_N` | `/Game/03_Animation/Stellar/Attack/AS_Stellar_Combo_05_03_RM` | AnimSequence | 이동 |
| `/Game/03_Animation/Sword/Stellar/Combo/AS_Combat_Combo-5_4_Stellar_N` | `/Game/03_Animation/Stellar/Attack/AS_Stellar_Combo_05_04_RM` | AnimSequence | 이동 |
| `/Game/03_Animation/Sword/Stellar/Combo/Attack_Combo_01_01_Anim_Stellar` | `/Game/03_Animation/Stellar/Attack/Combo01/AS_Stellar_Combo_01_01_RM` | AnimSequence | 이동 |
| `/Game/03_Animation/Sword/Stellar/Combo/Attack_Combo_01_02_Anim_Stellar` | `/Game/03_Animation/Stellar/Attack/Combo01/AS_Stellar_Combo_01_02_RM` | AnimSequence | 이동 |
| `/Game/03_Animation/Sword/Stellar/Combo/Attack_Combo_01_03_Anim_Stellar` | `/Game/03_Animation/Stellar/Attack/Combo01/AS_Stellar_Combo_01_03_RM` | AnimSequence | 이동 |
| `/Game/03_Animation/Sword/Stellar/Combo/Attack_Combo_01_04_Anim_Stellar` | `/Game/03_Animation/Stellar/Attack/Combo01/AS_Stellar_Combo_01_04_RM` | AnimSequence | 이동 |
| `/Game/03_Animation/Sword/Stellar/Equip/AS_Combat_Idle_End_Stellar_N` | `/Game/03_Animation/Stellar/Equip/AS_Stellar_Sword_Combat_Idle_End_RM` | AnimSequence | 이동 |
| `/Game/03_Animation/Sword/Stellar/Equip/AS_Combat_Idle_Start_Stellar_N` | `/Game/03_Animation/Stellar/Equip/AS_Stellar_Sword_Combat_Idle_Start_RM` | AnimSequence | 이동 |
| `/Game/03_Animation/Sword/Stellar/Skills/AS_ShieldBreaker_Spring100_Celeste` | `/Game/03_Animation/Stellar/Skills/ShieldBreaker/AS_Stellar_ShieldBreaker_Spring100` | AnimSequence | 이동 |
| `/Game/03_Animation/Sword/Stellar/Skills/AS_Shockwave_Combo02_Celeste04` | `/Game/03_Animation/Stellar/Skills/Shockwave/AS_Stellar_Shockwave_Combo02_RM` | AnimSequence | 이동 |
| `/Game/03_Animation/Sword/Stellar/Skills/AS_Triplet_Thrust_Source_Celeste04` | `/Game/03_Animation/Stellar/Skills/Triplet/AS_Stellar_Triplet_Thrust_Source` | AnimSequence | 이동 |

## 04_Montage · 93개

| 이전 패키지 | 현재 패키지 | 종류 | 결과 |
| --- | --- | --- | --- |
| `/Game/04_Montage/Collapse/Annihilator/M_Collapse_End_Annihilator` | `/Game/04_Montage/Annihilator/Collapse/AM_Annihilator_Collapse_End` | AnimMontage | 이동 |
| `/Game/04_Montage/Collapse/Annihilator/M_Collapse_Start_Annihilator` | `/Game/04_Montage/Annihilator/Collapse/AM_Annihilator_Collapse_Start` | AnimMontage | 이동 |
| `/Game/04_Montage/Collapse/Default/M_Collapse_End` | `/Game/04_Montage/Quinn/Collapse/AM_Quinn_Collapse_End` | AnimMontage | 이동 |
| `/Game/04_Montage/Collapse/Default/M_Collapse_Hit01` | `/Game/04_Montage/Quinn/Collapse/AM_Quinn_Collapse_Hit01` | AnimMontage | 이동 |
| `/Game/04_Montage/Collapse/Default/M_Collapse_Start` | `/Game/04_Montage/Quinn/Collapse/AM_Quinn_Collapse_Start` | AnimMontage | 이동 |
| `/Game/04_Montage/Collapse/Stellar/M_Collapse_End_Stellar` | D: 백업 | AnimMontage | D: 보관 후 프로젝트 제거 |
| `/Game/04_Montage/Collapse/Stellar/M_Collapse_Hit01_Stellar` | D: 백업 | AnimMontage | D: 보관 후 프로젝트 제거 |
| `/Game/04_Montage/Collapse/Stellar/M_Collapse_Start_Stellar` | D: 백업 | AnimMontage | D: 보관 후 프로젝트 제거 |
| `/Game/04_Montage/Combat/Sword/Annihilator/Combat/M_Attack_ChargedComboAttack_Annihilator` | `/Game/04_Montage/Annihilator/Attack/AM_Annihilator_Attack_ChargedCombo` | AnimMontage | 이동 |
| `/Game/04_Montage/Combat/Sword/Annihilator/Combat/M_Attack_HandAndSwordSwing_Annihilator` | `/Game/04_Montage/Annihilator/Attack/AM_Annihilator_Attack_HandAndSwordSwing` | AnimMontage | 이동 |
| `/Game/04_Montage/Combat/Sword/Annihilator/Combat/M_Attack_Running_Simple_Annihilator` | `/Game/04_Montage/Annihilator/Attack/AM_Annihilator_Attack_Running_Simple` | AnimMontage | 이동 |
| `/Game/04_Montage/Combat/Sword/Annihilator/Combat/M_Attack_Swing_Annihilator` | `/Game/04_Montage/Annihilator/Attack/AM_Annihilator_Attack_Swing` | AnimMontage | 이동 |
| `/Game/04_Montage/Combat/Sword/Annihilator/Combat/M_Attack_Uppercut_Annihilator` | `/Game/04_Montage/Annihilator/Attack/AM_Annihilator_Attack_Uppercut` | AnimMontage | 이동 |
| `/Game/04_Montage/Combat/Sword/Annihilator/Combat/NoTrail/M_Attack_ChargedComboAttack_Annihilator_NoTrail` | `/Game/04_Montage/Annihilator/Attack/AM_Annihilator_Attack_ChargedCombo_NoTrail` | AnimMontage | 이동 |
| `/Game/04_Montage/Combat/Sword/Annihilator/Combat/NoTrail/M_Attack_HandAndSwordSwing_Annihilator_NoTrail` | `/Game/04_Montage/Annihilator/Attack/AM_Annihilator_Attack_HandAndSwordSwing_NoTrail` | AnimMontage | 이동 |
| `/Game/04_Montage/Combat/Sword/Annihilator/Combat/NoTrail/M_Attack_Swing_Annihilator_NoTrail` | `/Game/04_Montage/Annihilator/Attack/AM_Annihilator_Attack_Swing_NoTrail` | AnimMontage | 이동 |
| `/Game/04_Montage/Combat/Sword/Annihilator/Equip/M_Draw_Sword_Annihilator` | `/Game/04_Montage/Annihilator/Equip/AM_Annihilator_Draw_Sword` | AnimMontage | 이동 |
| `/Game/04_Montage/Combat/Sword/Default/Combat/M_Attack_Sword_0` | `/Game/04_Montage/Quinn/Attack/AM_Quinn_Attack_Sword_00` | AnimMontage | 이동 |
| `/Game/04_Montage/Combat/Sword/Default/Combat/M_Attack_Sword_1` | `/Game/04_Montage/Quinn/Attack/AM_Quinn_Attack_Sword_01` | AnimMontage | 이동 |
| `/Game/04_Montage/Combat/Sword/Default/Combat/M_Attack_Sword_2` | `/Game/04_Montage/Quinn/Attack/AM_Quinn_Attack_Sword_02` | AnimMontage | 이동 |
| `/Game/04_Montage/Combat/Sword/Default/Equip/M_Draw_Sword` | `/Game/04_Montage/Quinn/Equip/AM_Quinn_Draw_Sword` | AnimMontage | 이동 |
| `/Game/04_Montage/Combat/Sword/Default/Equip/M_Sheath_Sword` | `/Game/04_Montage/Quinn/Equip/AM_Quinn_Sheath_Sword` | AnimMontage | 이동 |
| `/Game/04_Montage/Combat/Sword/Stellar/Combo/AS_Combat_Combo-5_1_Stellar_N_Montage` | D: 백업 | AnimMontage | D: 보관 후 프로젝트 제거 |
| `/Game/04_Montage/Combat/Sword/Stellar/Combo/AS_Combat_Combo-5_2_Stellar_N_Montage` | D: 백업 | AnimMontage | D: 보관 후 프로젝트 제거 |
| `/Game/04_Montage/Combat/Sword/Stellar/Combo/AS_Combat_Combo-5_3_Stellar_N_Montage` | D: 백업 | AnimMontage | D: 보관 후 프로젝트 제거 |
| `/Game/04_Montage/Combat/Sword/Stellar/Combo/AS_Combat_Combo-5_4_Stellar_N_Montage` | D: 백업 | AnimMontage | D: 보관 후 프로젝트 제거 |
| `/Game/04_Montage/Combat/Sword/Stellar/Combo/Attack_Combo_01_01_Anim_Stellar_Montage` | `/Game/04_Montage/Stellar/Attack/Combo01/AM_Stellar_Combo_01_01` | AnimMontage | 이동 |
| `/Game/04_Montage/Combat/Sword/Stellar/Combo/Attack_Combo_01_02_Anim_Stellar_Montage` | `/Game/04_Montage/Stellar/Attack/Combo01/AM_Stellar_Combo_01_02` | AnimMontage | 이동 |
| `/Game/04_Montage/Combat/Sword/Stellar/Combo/Attack_Combo_01_03_Anim_Stellar_Montage` | `/Game/04_Montage/Stellar/Attack/Combo01/AM_Stellar_Combo_01_03` | AnimMontage | 이동 |
| `/Game/04_Montage/Combat/Sword/Stellar/Combo/Attack_Combo_01_04_Anim_Stellar_Montage` | `/Game/04_Montage/Stellar/Attack/Combo01/AM_Stellar_Combo_01_04` | AnimMontage | 이동 |
| `/Game/04_Montage/Combat/Sword/Stellar/Equip/AS_Combat_Idle_End_Stellar_N_Montage` | `/Game/04_Montage/Stellar/Equip/AM_Stellar_Sword_Combat_Idle_End` | AnimMontage | 이동 |
| `/Game/04_Montage/Combat/Sword/Stellar/Equip/AS_Combat_Idle_Start_Stellar_N_Montage` | `/Game/04_Montage/Stellar/Equip/AM_Stellar_Sword_Combat_Idle_Start` | AnimMontage | 이동 |
| `/Game/04_Montage/Combat/Sword/Stellar/Skills/M_BetaSlash_Stellar` | `/Game/04_Montage/Stellar/Skills/Slash/AM_Stellar_BetaSlash` | AnimMontage | 이동 |
| `/Game/04_Montage/Combat/Sword/Stellar/Skills/M_GroundDash_Stellar` | `/Game/04_Montage/Stellar/Rush/GroundDash/AM_Stellar_GroundDash` | AnimMontage | 이동 |
| `/Game/04_Montage/Combat/Sword/Stellar/Skills/M_ShieldBreaker_DirectLaunch_Celeste` | `/Game/04_Montage/Stellar/Skills/ShieldBreaker/AM_Stellar_ShieldBreaker_DirectLaunch` | AnimMontage | 이동 |
| `/Game/04_Montage/Combat/Sword/Stellar/Skills/M_Shockwave_Stellar` | `/Game/04_Montage/Stellar/Skills/Shockwave/AM_Stellar_Shockwave` | AnimMontage | 이동 |
| `/Game/04_Montage/Combat/Sword/Stellar/Skills/M_Triplet_Thrust_StrongLightMiddle_Combat` | `/Game/04_Montage/Stellar/Skills/Triplet/AM_Stellar_Triplet_Thrust_StrongLightMiddle_Combat` | AnimMontage | 이동 |
| `/Game/04_Montage/Counter/M_CounterAttack_Combo_Stellar_Celeste04` | `/Game/04_Montage/Stellar/Counter/Combo/AM_Stellar_CounterAttack_Combo` | AnimMontage | 이동 |
| `/Game/04_Montage/Counter/M_CounterRush_Stellar` | `/Game/04_Montage/Stellar/Counter/Rush/AM_Stellar_CounterRush` | AnimMontage | 이동 |
| `/Game/04_Montage/Damaged/Annihilator/M_Dead_In_Annihilator` | `/Game/04_Montage/Annihilator/Damage/Death/AM_Annihilator_Dead_In` | AnimMontage | 이동 |
| `/Game/04_Montage/Damaged/Annihilator/M_HitReact_Annihilator` | `/Game/04_Montage/Annihilator/Damage/Hit/AM_Annihilator_HitReact` | AnimMontage | 이동 |
| `/Game/04_Montage/Damaged/Annihilator/M_ShieldStagger_Annihilator` | `/Game/04_Montage/Annihilator/Damage/Stagger/AM_Annihilator_ShieldStagger` | AnimMontage | 이동 |
| `/Game/04_Montage/Damaged/Default/M_Dead_In` | `/Game/04_Montage/Quinn/Damage/Death/AM_Quinn_Dead_In` | AnimMontage | 이동 |
| `/Game/04_Montage/Damaged/Default/M_HitReact` | `/Game/04_Montage/Quinn/Damage/Hit/AM_Quinn_HitReact` | AnimMontage | 이동 |
| `/Game/04_Montage/Damaged/Default/M_Stagger` | `/Game/04_Montage/Quinn/Damage/Stagger/AM_Quinn_Stagger` | AnimMontage | 이동 |
| `/Game/04_Montage/Damaged/Droids/M_Collapse_End_Droid` | `/Game/04_Montage/Droid/Collapse/AM_Droid_Collapse_End` | AnimMontage | 이동 |
| `/Game/04_Montage/Damaged/Droids/M_Collapse_Hit01_Droid` | `/Game/04_Montage/Droid/Collapse/AM_Droid_Collapse_Hit01` | AnimMontage | 이동 |
| `/Game/04_Montage/Damaged/Droids/M_Collapse_Start_Droid` | `/Game/04_Montage/Droid/Collapse/AM_Droid_Collapse_Start` | AnimMontage | 이동 |
| `/Game/04_Montage/Damaged/Stellar/M_Dead_In_Stellar` | `/Game/04_Montage/Stellar/Damage/Death/AM_Stellar_Dead_In` | AnimMontage | 이동 |
| `/Game/04_Montage/Damaged/Stellar/M_HitReact_Stellar` | `/Game/04_Montage/Stellar/Damage/Hit/AM_Stellar_Hit_Shared` | AnimMontage | 이동 |
| `/Game/04_Montage/Damaged/Stellar/M_Hit_Back_Stellar` | `/Game/04_Montage/Stellar/Damage/Hit/AM_Stellar_Hit_B` | AnimMontage | 이동 |
| `/Game/04_Montage/Damaged/Stellar/M_Hit_Front_Stellar` | `/Game/04_Montage/Stellar/Damage/Hit/AM_Stellar_Hit_F` | AnimMontage | 이동 |
| `/Game/04_Montage/Damaged/Stellar/M_Hit_Left_Stellar` | `/Game/04_Montage/Stellar/Damage/Hit/AM_Stellar_Hit_L` | AnimMontage | 이동 |
| `/Game/04_Montage/Damaged/Stellar/M_Hit_Right_Stellar` | `/Game/04_Montage/Stellar/Damage/Hit/AM_Stellar_Hit_R` | AnimMontage | 이동 |
| `/Game/04_Montage/Damaged/Stellar/M_Stagger_Stellar` | `/Game/04_Montage/Stellar/Damage/Stagger/AM_Stellar_Stagger` | AnimMontage | 이동 |
| `/Game/04_Montage/Defense/00_Guard/Default/M_GuardIdle_Sowrd_End` | `/Game/04_Montage/Quinn/Defense/Guard/AM_Quinn_GuardIdle_Sword_End` | AnimMontage | 이동 |
| `/Game/04_Montage/Defense/00_Guard/Default/M_GuardIdle_Sword_BlockHit` | `/Game/04_Montage/Quinn/Defense/Guard/AM_Quinn_GuardIdle_Sword_BlockHit` | AnimMontage | 이동 |
| `/Game/04_Montage/Defense/00_Guard/Default/M_GuardIdle_Sword_Start` | `/Game/04_Montage/Quinn/Defense/Guard/AM_Quinn_GuardIdle_Sword_Start` | AnimMontage | 이동 |
| `/Game/04_Montage/Defense/00_Guard/Stellar/M_GuardIdle_Sowrd_End_Stellar` | `/Game/04_Montage/Stellar/Defense/Guard/AM_Stellar_GuardIdle_Sword_End` | AnimMontage | 이동 |
| `/Game/04_Montage/Defense/00_Guard/Stellar/M_GuardIdle_Sword_BlockHit_Stellar` | `/Game/04_Montage/Stellar/Defense/Guard/AM_Stellar_GuardIdle_Sword_BlockHit` | AnimMontage | 이동 |
| `/Game/04_Montage/Defense/00_Guard/Stellar/M_GuardIdle_Sword_Start_Stellar` | `/Game/04_Montage/Stellar/Defense/Guard/AM_Stellar_GuardIdle_Sword_Start` | AnimMontage | 이동 |
| `/Game/04_Montage/Defense/01_Parry/Default/M_Parry_Sword_Up_L` | `/Game/04_Montage/Quinn/Defense/Parry/AM_Quinn_Parry_Sword_UpL` | AnimMontage | 이동 |
| `/Game/04_Montage/Defense/01_Parry/Stellar/M_Parry_Lower_Left_Stellar` | `/Game/04_Montage/Stellar/Defense/Parry/AM_Stellar_Parry_LowL` | AnimMontage | 이동 |
| `/Game/04_Montage/Defense/01_Parry/Stellar/M_Parry_Lower_Right_Stellar` | `/Game/04_Montage/Stellar/Defense/Parry/AM_Stellar_Parry_LowR` | AnimMontage | 이동 |
| `/Game/04_Montage/Defense/01_Parry/Stellar/M_Parry_Sword_Up_L_Stellar` | `/Game/04_Montage/Stellar/Defense/Parry/AM_Stellar_Parry_Sword_UpL` | AnimMontage | 이동 · 구형 패링 보관 후보 |
| `/Game/04_Montage/Defense/01_Parry/Stellar/M_Parry_Upper_Left_Stellar` | `/Game/04_Montage/Stellar/Defense/Parry/AM_Stellar_Parry_UpL` | AnimMontage | 이동 |
| `/Game/04_Montage/Defense/01_Parry/Stellar/M_Parry_Upper_Right_Stellar` | `/Game/04_Montage/Stellar/Defense/Parry/AM_Stellar_Parry_UpR` | AnimMontage | 이동 |
| `/Game/04_Montage/Dodge/Default/M_Dodge` | `/Game/04_Montage/Quinn/Dodge/Normal/AM_Quinn_Dodge` | AnimMontage | 이동 |
| `/Game/04_Montage/Dodge/Default/M_PerfectDodge` | `/Game/04_Montage/Quinn/Dodge/Perfect/AM_Quinn_PerfectDodge` | AnimMontage | 이동 |
| `/Game/04_Montage/Dodge/Stellar/M_Dodge_B_Root_Stellar` | `/Game/04_Montage/Stellar/Dodge/Normal/AM_Stellar_Dodge_B` | AnimMontage | 이동 |
| `/Game/04_Montage/Dodge/Stellar/M_PerfectDodge_B_Root_Stellar` | `/Game/04_Montage/Stellar/Dodge/Perfect/AM_Stellar_PerfectDodge_B` | AnimMontage | 이동 |
| `/Game/04_Montage/Droids/Military/M_Military_Dead_In` | `/Game/04_Montage/Ranger/Damage/Death/AM_Ranger_Dead_In` | AnimMontage | 이동 |
| `/Game/04_Montage/Droids/Military/M_Military_SingleShot` | `/Game/04_Montage/Ranger/Attack/AM_Ranger_SingleShot` | AnimMontage | 이동 |
| `/Game/04_Montage/Droids/White/M_White_Dead_In` | `/Game/04_Montage/Striker/Damage/Death/AM_Striker_Dead_In` | AnimMontage | 이동 |
| `/Game/04_Montage/Droids/White/M_White_FirstCut` | `/Game/04_Montage/Striker/Attack/AM_Striker_FirstCut` | AnimMontage | 이동 |
| `/Game/04_Montage/Execution/Lethal/Annihilator/M_Execution_Lethal_Target_Annihilator` | `/Game/04_Montage/Annihilator/Execution/Lethal/AM_Annihilator_Execution_Lethal_Target` | AnimMontage | 이동 |
| `/Game/04_Montage/Execution/Lethal/Default/M_Execution_Lethal_Source_RM` | `/Game/04_Montage/Quinn/Execution/Lethal/AM_Quinn_Execution_Lethal_Source` | AnimMontage | 이동 |
| `/Game/04_Montage/Execution/Lethal/Default/M_Execution_Lethal_Target` | `/Game/04_Montage/Quinn/Execution/Lethal/AM_Quinn_Execution_Lethal_Target` | AnimMontage | 이동 |
| `/Game/04_Montage/Execution/Lethal/Droids/M_Execution_Lethal_Target_Droid` | `/Game/04_Montage/Droid/Execution/Lethal/AM_Droid_Execution_Lethal_Target` | AnimMontage | 이동 |
| `/Game/04_Montage/Execution/Lethal/Stellar/M_Execution_Lethal_Source_RM_Stellar` | `/Game/04_Montage/Stellar/Execution/Lethal/AM_Stellar_Execution_Lethal_Source` | AnimMontage | 이동 |
| `/Game/04_Montage/Execution/Lethal/Stellar/M_Execution_Lethal_Target_Stellar` | D: 백업 | AnimMontage | D: 보관 후 프로젝트 제거 |
| `/Game/04_Montage/Execution/Lethal/X/M_Execution_Lethal_Source` | D: 백업 | AnimMontage | D: 보관 후 프로젝트 제거 |
| `/Game/04_Montage/Execution/Lethal/X/M_Execution_Lethal_Source_Stellar` | D: 백업 | AnimMontage | D: 보관 후 프로젝트 제거 |
| `/Game/04_Montage/Execution/Standard/Annihilator/M_Execution_Standard_Target_KnockDown_Annihilator` | `/Game/04_Montage/Annihilator/Execution/Standard/AM_Annihilator_Execution_Standard_Target_KnockDown` | AnimMontage | 이동 |
| `/Game/04_Montage/Execution/Standard/Annihilator/M_Execution_Standard_Target_Recovery_Annihilator` | `/Game/04_Montage/Annihilator/Execution/Standard/AM_Annihilator_Execution_Standard_Target_Recovery` | AnimMontage | 이동 |
| `/Game/04_Montage/Execution/Standard/Default/M_Execution_Standard_Source` | `/Game/04_Montage/Quinn/Execution/Standard/AM_Quinn_Execution_Standard_Source` | AnimMontage | 이동 |
| `/Game/04_Montage/Execution/Standard/Default/M_Execution_Standard_Target_KnockDown` | `/Game/04_Montage/Quinn/Execution/Standard/AM_Quinn_Execution_Standard_Target_KnockDown` | AnimMontage | 이동 |
| `/Game/04_Montage/Execution/Standard/Default/M_Execution_Standard_Target_Recovery` | `/Game/04_Montage/Quinn/Execution/Standard/AM_Quinn_Execution_Standard_Target_Recovery` | AnimMontage | 이동 |
| `/Game/04_Montage/Execution/Standard/Droids/M_Execution_Standard_Target_KnockDown_Droid` | `/Game/04_Montage/Droid/Execution/Standard/AM_Droid_Execution_Standard_Target_KnockDown` | AnimMontage | 이동 |
| `/Game/04_Montage/Execution/Standard/Droids/M_Execution_Standard_Target_Recovery_Droid` | `/Game/04_Montage/Droid/Execution/Standard/AM_Droid_Execution_Standard_Target_Recovery` | AnimMontage | 이동 |
| `/Game/04_Montage/Execution/Standard/Stellar/M_Execution_Standard_Source_Stellar` | `/Game/04_Montage/Stellar/Execution/Standard/AM_Stellar_Execution_Standard_Source` | AnimMontage | 이동 |
| `/Game/04_Montage/Execution/Standard/Stellar/M_Execution_Standard_Target_KnockDown_Stellar` | D: 백업 | AnimMontage | D: 보관 후 프로젝트 제거 |
| `/Game/04_Montage/Execution/Standard/Stellar/M_Execution_Standard_Target_Recovery_Stellar` | D: 백업 | AnimMontage | D: 보관 후 프로젝트 제거 |

## 05_BlendSpace · 14개

| 이전 패키지 | 현재 패키지 | 종류 | 결과 |
| --- | --- | --- | --- |
| `/Game/05_BlendSpace/Default/BS_Guard_1D` | `/Game/05_BlendSpace/Quinn/Defense/Guard/BS_Quinn_Guard_1D` | BlendSpace1D | 이동 |
| `/Game/05_BlendSpace/Default/BS_Guard_2D` | `/Game/05_BlendSpace/Quinn/Defense/Guard/BS_Quinn_Guard_2D` | BlendSpace | 이동 |
| `/Game/05_BlendSpace/Default/BS_Sword_1D` | `/Game/05_BlendSpace/Quinn/Locomotion/BS_Quinn_Sword_1D` | BlendSpace1D | 이동 |
| `/Game/05_BlendSpace/Default/BS_Sword_2D` | `/Game/05_BlendSpace/Quinn/Locomotion/BS_Quinn_Sword_2D` | BlendSpace | 이동 |
| `/Game/05_BlendSpace/Default/BS_Unarmed_Lucy_1D` | `/Game/05_BlendSpace/Quinn/Locomotion/BS_Quinn_Unarmed_1D` | BlendSpace1D | 이동 |
| `/Game/05_BlendSpace/Default/BS_Unarmed_Lucy_2D` | `/Game/05_BlendSpace/Quinn/Locomotion/BS_Quinn_Unarmed_2D` | BlendSpace | 이동 |
| `/Game/05_BlendSpace/Droids/Military/BS_Military_Ironsights` | `/Game/05_BlendSpace/Ranger/Locomotion/BS_Ranger_Ironsights_2D` | BlendSpace | 이동 |
| `/Game/05_BlendSpace/Droids/White/BS_White_Melee` | `/Game/05_BlendSpace/Striker/Locomotion/BS_Striker_Melee_2D` | BlendSpace | 이동 |
| `/Game/05_BlendSpace/Stellar/BS_Guard_1D_Stellar` | `/Game/05_BlendSpace/Stellar/Defense/Guard/BS_Stellar_Guard_1D` | BlendSpace1D | 이동 |
| `/Game/05_BlendSpace/Stellar/BS_Guard_2D_Stellar` | `/Game/05_BlendSpace/Stellar/Defense/Guard/BS_Stellar_Guard_2D` | BlendSpace | 이동 |
| `/Game/05_BlendSpace/Stellar/BS_Sword_1D_Stellar` | `/Game/05_BlendSpace/Stellar/Locomotion/BS_Stellar_Sword_1D` | BlendSpace1D | 이동 |
| `/Game/05_BlendSpace/Stellar/BS_Sword_2D_Stellar` | `/Game/05_BlendSpace/Stellar/Locomotion/BS_Stellar_Sword_2D` | BlendSpace | 이동 |
| `/Game/05_BlendSpace/Stellar/BS_Unarmed_Lucy_1D_Stellar` | `/Game/05_BlendSpace/Stellar/Locomotion/BS_Stellar_Unarmed_1D` | BlendSpace1D | 이동 |
| `/Game/05_BlendSpace/Stellar/BS_Unarmed_Lucy_2D_Stellar` | `/Game/05_BlendSpace/Stellar/Locomotion/BS_Stellar_Unarmed_2D` | BlendSpace | 이동 |

## 06_Weapon · 53개

| 이전 패키지 | 현재 패키지 | 종류 | 결과 |
| --- | --- | --- | --- |
| `/Game/06_Weapon/Asset/Greatsword_Annihilator/Greatsword_04_poly` | `/Game/06_Weapon/AnnihilatorGreatsword/Meshes/SM_Greatsword_04_Poly` | StaticMesh | 이동 |
| `/Game/06_Weapon/Asset/Greatsword_Annihilator/Materials/MI_Greatsword_Annihilator_Dissolve` | `/Game/06_Weapon/AnnihilatorGreatsword/Materials/Instances/MI_Greatsword_Annihilator_Dissolve` | MaterialInstanceConstant | 이동 |
| `/Game/06_Weapon/Asset/Greatsword_Annihilator/Materials/M_Greatsword_04_PBR_Silver` | `/Game/06_Weapon/AnnihilatorGreatsword/Materials/M_Greatsword_04_PBR_Silver` | Material | 이동 |
| `/Game/06_Weapon/Asset/Greatsword_Annihilator/Materials/M_Greatsword_04_PBR_Silver_Dissolve_Skeletal` | `/Game/06_Weapon/AnnihilatorGreatsword/Materials/M_Greatsword_04_PBR_Silver_Dissolve_Skeletal` | Material | 이동 |
| `/Game/06_Weapon/Asset/Greatsword_Annihilator/SKM_Greatsword_Annihilator` | `/Game/06_Weapon/AnnihilatorGreatsword/Meshes/SKM_Greatsword_Annihilator` | SkeletalMesh | 이동 |
| `/Game/06_Weapon/Asset/Greatsword_Annihilator/SKM_Greatsword_Annihilator_AreaWeighted_Trail` | `/Game/06_Weapon/AnnihilatorGreatsword/Meshes/SKM_Greatsword_Annihilator_AreaWeighted_Trail` | SkeletalMesh | 이동 |
| `/Game/06_Weapon/Asset/Greatsword_Annihilator/SK_Greatsword_Annihilator` | `/Game/06_Weapon/AnnihilatorGreatsword/Skeletons/SKEL_Greatsword_Annihilator` | Skeleton | 이동 |
| `/Game/06_Weapon/Asset/Greatsword_Annihilator/Textures/Greatsword_04/Greatsword_04_Base_color_SilverSource` | `/Game/06_Weapon/AnnihilatorGreatsword/Textures/T_Greatsword_04_Base_Color_SilverSource` | Texture2D | 이동 |
| `/Game/06_Weapon/Asset/Greatsword_Annihilator/Textures/Greatsword_04/Greatsword_04_Metallic` | `/Game/06_Weapon/AnnihilatorGreatsword/Textures/T_Greatsword_04_Metallic` | Texture2D | 이동 |
| `/Game/06_Weapon/Asset/Greatsword_Annihilator/Textures/Greatsword_04/Greatsword_04_Mixed_AO` | `/Game/06_Weapon/AnnihilatorGreatsword/Textures/T_Greatsword_04_Mixed_AO` | Texture2D | 이동 |
| `/Game/06_Weapon/Asset/Greatsword_Annihilator/Textures/Greatsword_04/Greatsword_04_Normal` | `/Game/06_Weapon/AnnihilatorGreatsword/Textures/T_Greatsword_04_Normal` | Texture2D | 이동 |
| `/Game/06_Weapon/Asset/Greatsword_Annihilator/Textures/Greatsword_04/Greatsword_04_Roughness` | `/Game/06_Weapon/AnnihilatorGreatsword/Textures/T_Greatsword_04_Roughness` | Texture2D | 이동 |
| `/Game/06_Weapon/Asset/MedievalSword/LODSettings/BasicLODSettings_MedievalWeapons` | `/Game/06_Weapon/Sword/LODSettings/LOD_BasicLODSettings_MedievalWeapons` | SkeletalMeshLODSettings | 이동 |
| `/Game/06_Weapon/Asset/MedievalSword/Materials/Instances/MI_Sword_08` | `/Game/06_Weapon/Sword/Materials/Instances/MI_Sword_08` | MaterialInstanceConstant | 이동 |
| `/Game/06_Weapon/Asset/MedievalSword/Materials/Instances/MI_Sword_08_Dissolve` | `/Game/06_Weapon/Sword/Materials/Instances/MI_Sword_08_Dissolve` | MaterialInstanceConstant | 이동 |
| `/Game/06_Weapon/Asset/MedievalSword/Materials/M_Medieval_Weapons` | `/Game/06_Weapon/Sword/Materials/M_Medieval_Weapons` | Material | 이동 |
| `/Game/06_Weapon/Asset/MedievalSword/Materials/M_Medieval_Weapons_Dissolve` | `/Game/06_Weapon/Sword/Materials/M_Medieval_Weapons_Dissolve` | Material | 이동 |
| `/Game/06_Weapon/Asset/MedievalSword/PhysicAssets/PA_Sword_08` | `/Game/06_Weapon/Sword/Physics/PA_Sword_08` | PhysicsAsset | 이동 |
| `/Game/06_Weapon/Asset/MedievalSword/PhysicsSettings/PM_MedievalPhysicsSettings` | `/Game/06_Weapon/Sword/Physics/PM_MedievalPhysicsSettings` | PhysicalMaterial | 이동 |
| `/Game/06_Weapon/Asset/MedievalSword/SkeletalMeshes/SKM_Sword_08` | `/Game/06_Weapon/Sword/Meshes/SKM_Sword_08` | SkeletalMesh | 이동 |
| `/Game/06_Weapon/Asset/MedievalSword/Skeletons/SK_Sword_08` | `/Game/06_Weapon/Sword/Skeletons/SKEL_Sword_08` | Skeleton | 이동 |
| `/Game/06_Weapon/Asset/MedievalSword/Textures/T_DetailNormal` | `/Game/06_Weapon/Sword/Textures/T_DetailNormal` | Texture2D | 이동 |
| `/Game/06_Weapon/Asset/MedievalSword/Textures/T_Sword_08_4k_D` | `/Game/06_Weapon/Sword/Textures/T_Sword_08_4k_D` | Texture2D | 이동 |
| `/Game/06_Weapon/Asset/MedievalSword/Textures/T_Sword_08_4k_M` | `/Game/06_Weapon/Sword/Textures/T_Sword_08_4k_M` | Texture2D | 이동 |
| `/Game/06_Weapon/Asset/MedievalSword/Textures/T_Sword_08_4k_N` | `/Game/06_Weapon/Sword/Textures/T_Sword_08_4k_N` | Texture2D | 이동 |
| `/Game/06_Weapon/Asset/SciFi_Sword/Materials/Gold_-_Polished` | `/Game/06_Weapon/SciFiSword/Materials/M_Gold_Polished` | Material | 이동 |
| `/Game/06_Weapon/Asset/SciFi_Sword/Materials/Opaque_130_245_255_` | `/Game/06_Weapon/SciFiSword/Materials/M_Opaque_130_245_255` | Material | 이동 |
| `/Game/06_Weapon/Asset/SciFi_Sword/Materials/Opaque_255_70_73_` | `/Game/06_Weapon/SciFiSword/Materials/M_Opaque_255_70_73` | Material | 이동 |
| `/Game/06_Weapon/Asset/SciFi_Sword/Materials/Steel_-_Satin` | `/Game/06_Weapon/SciFiSword/Materials/M_Steel_Satin` | Material | 이동 |
| `/Game/06_Weapon/Asset/SciFi_Sword/Textures/UV_Gold_-_Polished_BaseColor` | `/Game/06_Weapon/SciFiSword/Textures/T_Gold_Polished_BaseColor` | Texture2D | 이동 |
| `/Game/06_Weapon/Asset/SciFi_Sword/Textures/UV_Gold_-_Polished_Normal` | `/Game/06_Weapon/SciFiSword/Textures/T_Gold_Polished_Normal` | Texture2D | 이동 |
| `/Game/06_Weapon/Asset/SciFi_Sword/Textures/UV_Gold_-_Polished_OcclusionRoughnessMetallic` | `/Game/06_Weapon/SciFiSword/Textures/T_Gold_Polished_OcclusionRoughnessMetallic` | Texture2D | 이동 |
| `/Game/06_Weapon/Asset/SciFi_Sword/Textures/UV_Opaque_130_245_255__BaseColor` | `/Game/06_Weapon/SciFiSword/Textures/T_Opaque_130_245_255_BaseColor` | Texture2D | 이동 |
| `/Game/06_Weapon/Asset/SciFi_Sword/Textures/UV_Opaque_130_245_255__Emissive` | `/Game/06_Weapon/SciFiSword/Textures/T_Opaque_130_245_255_Emissive` | Texture2D | 이동 |
| `/Game/06_Weapon/Asset/SciFi_Sword/Textures/UV_Opaque_130_245_255__Normal` | `/Game/06_Weapon/SciFiSword/Textures/T_Opaque_130_245_255_Normal` | Texture2D | 이동 |
| `/Game/06_Weapon/Asset/SciFi_Sword/Textures/UV_Opaque_130_245_255__OcclusionRoughnessMetallic` | `/Game/06_Weapon/SciFiSword/Textures/T_Opaque_130_245_255_OcclusionRoughnessMetallic` | Texture2D | 이동 |
| `/Game/06_Weapon/Asset/SciFi_Sword/Textures/UV_Opaque_255_70_73__BaseColor` | `/Game/06_Weapon/SciFiSword/Textures/T_Opaque_255_70_73_BaseColor` | Texture2D | 이동 |
| `/Game/06_Weapon/Asset/SciFi_Sword/Textures/UV_Opaque_255_70_73__Normal` | `/Game/06_Weapon/SciFiSword/Textures/T_Opaque_255_70_73_Normal` | Texture2D | 이동 |
| `/Game/06_Weapon/Asset/SciFi_Sword/Textures/UV_Opaque_255_70_73__OcclusionRoughnessMetallic` | `/Game/06_Weapon/SciFiSword/Textures/T_Opaque_255_70_73_OcclusionRoughnessMetallic` | Texture2D | 이동 |
| `/Game/06_Weapon/Asset/SciFi_Sword/Textures/UV_Steel_-_Satin_BaseColor` | `/Game/06_Weapon/SciFiSword/Textures/T_Steel_Satin_BaseColor` | Texture2D | 이동 |
| `/Game/06_Weapon/Asset/SciFi_Sword/Textures/UV_Steel_-_Satin_Normal` | `/Game/06_Weapon/SciFiSword/Textures/T_Steel_Satin_Normal` | Texture2D | 이동 |
| `/Game/06_Weapon/Asset/SciFi_Sword/Textures/UV_Steel_-_Satin_OcclusionRoughnessMetallic` | `/Game/06_Weapon/SciFiSword/Textures/T_Steel_Satin_OcclusionRoughnessMetallic` | Texture2D | 이동 |
| `/Game/06_Weapon/Asset/SciFi_Sword/scifi_sword` | `/Game/06_Weapon/SciFiSword/Meshes/SKM_Scifi_Sword` | SkeletalMesh | 이동 |
| `/Game/06_Weapon/Asset/SciFi_Sword/scifi_sword_Anim` | D: 백업 | AnimSequence | D: 보관 후 프로젝트 제거 |
| `/Game/06_Weapon/Asset/SciFi_Sword/scifi_sword_PhysicsAsset` | `/Game/06_Weapon/SciFiSword/Physics/PA_Scifi_Sword` | PhysicsAsset | 이동 |
| `/Game/06_Weapon/Asset/SciFi_Sword/scifi_sword_Skeleton` | `/Game/06_Weapon/SciFiSword/Skeletons/SKEL_Scifi_Sword` | Skeleton | 이동 |
| `/Game/06_Weapon/BP_CWeaponActor_Greatsword_Annihilator` | `/Game/06_Weapon/AnnihilatorGreatsword/BP_Weapon_AnnihilatorGreatsword` | Blueprint | 이동 |
| `/Game/06_Weapon/BP_CWeaponActor_SciFi_Sword` | `/Game/06_Weapon/SciFiSword/BP_Weapon_SciFiSword` | Blueprint | 이동 |
| `/Game/06_Weapon/BP_CWeaponActor_Sword` | `/Game/06_Weapon/Sword/BP_Weapon_Sword` | Blueprint | 이동 |
| `/Game/06_Weapon/Droids/Military/BP_Military_Rifle` | `/Game/06_Weapon/Rifle/BP_Ranger_Rifle` | Blueprint | 이동 |
| `/Game/06_Weapon/Droids/Military/BP_Military_Round` | `/Game/06_Weapon/Rifle/Projectiles/BP_Ranger_Round` | Blueprint | 이동 |
| `/Game/06_Weapon/Droids/Military/Meshes/SM_Military_Rifle_Muzzle` | `/Game/06_Weapon/Rifle/Meshes/SM_Ranger_Rifle_Muzzle` | StaticMesh | 이동 |
| `/Game/06_Weapon/Droids/White/BP_White_GivatSword` | `/Game/06_Weapon/GivatSword/BP_Striker_GivatSword` | Blueprint | 이동 |

## 07_FX · 273개

| 이전 패키지 | 현재 패키지 | 종류 | 결과 |
| --- | --- | --- | --- |
| `/Game/07_FX/CameraShake/CS_Hit` | `/Game/07_FX/Shared/Damage/Hit/Camera/CS_Hit` | Blueprint | 이동 |
| `/Game/07_FX/Combat/Attack/Stellar/SFX/SC_Distortion_Slash` | `/Game/07_FX/Stellar/Attack/Audio/SC_Distortion_Slash` | SoundCue | 이동 |
| `/Game/07_FX/Combat/Attack/Stellar/SFX/SW_Basic_Slash_02` | `/Game/07_FX/Stellar/Attack/Audio/SW_Basic_Slash_02` | SoundWave | 이동 |
| `/Game/07_FX/Combat/Attack/Stellar/VFX/Materials/M_slash_impact_Distortion` | `/Game/07_FX/Stellar/Attack/Materials/M_Slash_Impact_Distortion` | Material | 이동 |
| `/Game/07_FX/Combat/Attack/Stellar/VFX/MixedMagic4/Curves/Curve_Atlas` | `/Game/07_FX/Stellar/Attack/Curves/CA_Curve_Atlas` | CurveLinearColorAtlas | 이동 |
| `/Game/07_FX/Combat/Attack/Stellar/VFX/MixedMagic4/Curves/Curve_Color_1` | `/Game/07_FX/Stellar/Attack/Curves/CC_Curve_Color_1` | CurveLinearColor | 이동 |
| `/Game/07_FX/Combat/Attack/Stellar/VFX/MixedMagic4/Curves/Curve_Color_2` | `/Game/07_FX/Stellar/Attack/Curves/CC_Curve_Color_2` | CurveLinearColor | 이동 |
| `/Game/07_FX/Combat/Attack/Stellar/VFX/MixedMagic4/Curves/Curve_Mask_1` | `/Game/07_FX/Stellar/Attack/Curves/CC_Curve_Mask_1` | CurveLinearColor | 이동 |
| `/Game/07_FX/Combat/Attack/Stellar/VFX/MixedMagic4/Curves/Curve_Mask_2` | `/Game/07_FX/Stellar/Attack/Curves/CC_Curve_Mask_2` | CurveLinearColor | 이동 |
| `/Game/07_FX/Combat/Attack/Stellar/VFX/MixedMagic4/Curves/Curve_Mask_3` | `/Game/07_FX/Stellar/Attack/Curves/CC_Curve_Mask_3` | CurveLinearColor | 이동 |
| `/Game/07_FX/Combat/Attack/Stellar/VFX/MixedMagic4/Curves/Curve_Offset_1` | `/Game/07_FX/Stellar/Attack/Curves/CC_Curve_Offset_1` | CurveLinearColor | 이동 |
| `/Game/07_FX/Combat/Attack/Stellar/VFX/MixedMagic4/Curves/Curve_Offset_2` | `/Game/07_FX/Stellar/Attack/Curves/CC_Curve_Offset_2` | CurveLinearColor | 이동 |
| `/Game/07_FX/Combat/Attack/Stellar/VFX/MixedMagic4/Curves/Curve_Offset_3` | `/Game/07_FX/Stellar/Attack/Curves/CC_Curve_Offset_3` | CurveLinearColor | 이동 |
| `/Game/07_FX/Combat/Attack/Stellar/VFX/MixedMagic4/Materials/MI_Flare_Inst_1` | `/Game/07_FX/Stellar/Attack/Materials/MI_Flare_Inst_1` | MaterialInstanceConstant | 이동 |
| `/Game/07_FX/Combat/Attack/Stellar/VFX/MixedMagic4/Materials/MI_Lightning_Inst_1` | `/Game/07_FX/Stellar/Attack/Materials/MI_Lightning_Inst_1` | MaterialInstanceConstant | 이동 |
| `/Game/07_FX/Combat/Attack/Stellar/VFX/MixedMagic4/Materials/MI_Lightning_Inst_4` | `/Game/07_FX/Stellar/Attack/Materials/MI_Lightning_Inst_4` | MaterialInstanceConstant | 이동 |
| `/Game/07_FX/Combat/Attack/Stellar/VFX/MixedMagic4/Materials/MI_Lightning_Inst_5` | `/Game/07_FX/Stellar/Attack/Materials/MI_Lightning_Inst_5` | MaterialInstanceConstant | 이동 |
| `/Game/07_FX/Combat/Attack/Stellar/VFX/MixedMagic4/Materials/M_Flare` | `/Game/07_FX/Stellar/Attack/Materials/M_Flare` | Material | 이동 |
| `/Game/07_FX/Combat/Attack/Stellar/VFX/MixedMagic4/Materials/M_Lightning` | `/Game/07_FX/Stellar/Attack/Materials/M_Lightning` | Material | 이동 |
| `/Game/07_FX/Combat/Attack/Stellar/VFX/MixedMagic4/Materials/M_Triplet_BladeWhite` | `/Game/07_FX/Stellar/Skills/Triplet/Materials/M_Triplet_BladeWhite` | Material | 이동 |
| `/Game/07_FX/Combat/Attack/Stellar/VFX/MixedMagic4/NS_Slash_ReleaseSparks` | `/Game/07_FX/Stellar/Attack/Niagara/NS_Slash_ReleaseSparks` | NiagaraSystem | 이동 |
| `/Game/07_FX/Combat/Attack/Stellar/VFX/MixedMagic4/NS_Triplet_BladeLightning_Recovery` | `/Game/07_FX/Stellar/Skills/Shared/Niagara/NS_Stellar_Skill_BladeLightning_Recovery` | NiagaraSystem | 이동 |
| `/Game/07_FX/Combat/Attack/Stellar/VFX/NS_Slash_Distort_` | `/Game/07_FX/Stellar/Attack/Niagara/NS_Slash_Distort` | NiagaraSystem | 이동 |
| `/Game/07_FX/Combat/Attack/Stellar/VFX/NS_Slash_Ribbon_White` | `/Game/07_FX/Stellar/Attack/Niagara/NS_Slash_Ribbon_White` | NiagaraSystem | 이동 |
| `/Game/07_FX/Combat/Attack/Stellar/VFX/NS_Triplet_Hit_White` | `/Game/07_FX/Shared/SlashHit/Niagara/NS_Stellar_Sword_Hit_White` | NiagaraSystem | 이동 |
| `/Game/07_FX/Combat/Attack/Stellar/VFX/Rush/M_QRush_Focus` | `/Game/07_FX/Stellar/Rush/GroundDash/Materials/M_Stellar_GroundDash_Focus` | Material | 이동 |
| `/Game/07_FX/Combat/Attack/Stellar/VFX/Rush/M_QRush_ImpactWrap` | `/Game/07_FX/Stellar/Rush/GroundDash/Materials/M_Stellar_GroundDash_ImpactWrap` | Material | 이동 |
| `/Game/07_FX/Combat/Attack/Stellar/VFX/Rush/M_QRush_LimbTail` | `/Game/07_FX/Stellar/Rush/GroundDash/Materials/M_Stellar_GroundDash_LimbTail` | Material | 이동 |
| `/Game/07_FX/Combat/Attack/Stellar/VFX/Textures/T_slash_0523` | `/Game/07_FX/Stellar/Attack/Textures/T_Slash_0523` | Texture2D | 이동 |
| `/Game/07_FX/Combat/Droids/Dissolve/Materials/MI_GivatBlade` | `/Game/07_FX/Striker/Dissolve/Materials/MI_Striker_GivatBlade` | MaterialInstanceConstant | 이동 |
| `/Game/07_FX/Combat/Droids/Dissolve/Materials/MI_GivatGrip` | `/Game/07_FX/Striker/Dissolve/Materials/MI_Striker_GivatGrip` | MaterialInstanceConstant | 이동 |
| `/Game/07_FX/Combat/Droids/Dissolve/Materials/MI_GivatGuard` | `/Game/07_FX/Striker/Dissolve/Materials/MI_Striker_GivatGuard` | MaterialInstanceConstant | 이동 |
| `/Game/07_FX/Combat/Droids/Dissolve/Materials/MI_WhiteBody_0` | `/Game/07_FX/Striker/Dissolve/Materials/MI_Striker_Body_0` | MaterialInstanceConstant | 이동 |
| `/Game/07_FX/Combat/Droids/Dissolve/Materials/MI_WhiteBody_1` | `/Game/07_FX/Striker/Dissolve/Materials/MI_Striker_Body_1` | MaterialInstanceConstant | 이동 |
| `/Game/07_FX/Combat/Droids/Dissolve/Materials/MI_WhiteBody_2` | `/Game/07_FX/Striker/Dissolve/Materials/MI_Striker_Body_2` | MaterialInstanceConstant | 이동 |
| `/Game/07_FX/Combat/Droids/Dissolve/Materials/M_GivatBlade` | `/Game/07_FX/Striker/Dissolve/Materials/M_Striker_GivatBlade` | Material | 이동 |
| `/Game/07_FX/Combat/Droids/Dissolve/Materials/M_GivatGrip` | `/Game/07_FX/Striker/Dissolve/Materials/M_Striker_GivatGrip` | Material | 이동 |
| `/Game/07_FX/Combat/Droids/Dissolve/Materials/M_GivatGuard` | `/Game/07_FX/Striker/Dissolve/Materials/M_Striker_GivatGuard` | Material | 이동 |
| `/Game/07_FX/Combat/Droids/Dissolve/Materials/M_Military_Rifle_Dissolve` | `/Game/07_FX/Ranger/Dissolve/Materials/M_Ranger_Rifle_Dissolve` | Material | 이동 |
| `/Game/07_FX/Combat/Droids/Dissolve/Materials/M_WhiteBody_0` | `/Game/07_FX/Striker/Dissolve/Materials/M_Striker_Body_0` | Material | 이동 |
| `/Game/07_FX/Combat/Droids/Dissolve/Materials/M_WhiteBody_1` | `/Game/07_FX/Striker/Dissolve/Materials/M_Striker_Body_1` | Material | 이동 |
| `/Game/07_FX/Combat/Droids/Dissolve/Materials/M_WhiteBody_2` | `/Game/07_FX/Striker/Dissolve/Materials/M_Striker_Body_2` | Material | 이동 |
| `/Game/07_FX/Combat/Droids/Dissolve/NS_Military_Body_Dissolve` | `/Game/07_FX/Droid/Dissolve/Niagara/NS_Droid_Body_Dissolve` | NiagaraSystem | 이동 |
| `/Game/07_FX/Combat/Droids/Dissolve/NS_Military_Rifle_Dissolve` | `/Game/07_FX/Droid/Dissolve/Niagara/NS_Droid_Weapon_Dissolve` | NiagaraSystem | 이동 |
| `/Game/07_FX/Combat/Droids/Rifle/Materials/M_Military_Lock` | `/Game/07_FX/Ranger/Rifle/Materials/M_Ranger_Lock` | Material | 이동 |
| `/Game/07_FX/Combat/Droids/Rifle/Materials/M_Military_Track` | `/Game/07_FX/Ranger/Rifle/Materials/M_Ranger_Track` | Material | 이동 |
| `/Game/07_FX/Combat/Droids/Rifle/Materials/M_RoundAmber` | `/Game/07_FX/Ranger/Rifle/Materials/M_Ranger_RoundAmber` | Material | 이동 |
| `/Game/07_FX/Combat/Droids/Rifle/Materials/M_RoundCore` | `/Game/07_FX/Ranger/Rifle/Materials/M_Ranger_RoundCore` | Material | 이동 |
| `/Game/07_FX/Combat/Droids/Rifle/Materials/M_RoundReflectedCore` | `/Game/07_FX/Ranger/Rifle/Materials/M_Ranger_RoundReflectedCore` | Material | 이동 |
| `/Game/07_FX/Combat/Droids/Rifle/Materials/M_RoundReflectedTail` | `/Game/07_FX/Ranger/Rifle/Materials/M_Ranger_RoundReflectedTail` | Material | 이동 |
| `/Game/07_FX/Combat/Telegraph/Annihilator/VFX/NS_Annihilator_UppercutEyeFlash_Red` | `/Game/07_FX/Annihilator/Telegraph/Niagara/NS_Annihilator_UppercutEyeFlash_Red` | NiagaraSystem | 이동 |
| `/Game/07_FX/SFX/AnnihilatorSFX/SFX_Annihilator_DashFootPlant` | `/Game/07_FX/Annihilator/Combat/Audio/SW_Annihilator_DashFootPlant` | SoundWave | 이동 |
| `/Game/07_FX/SFX/AnnihilatorSFX/SFX_Annihilator_GuardBreakCue` | `/Game/07_FX/Annihilator/Combat/Audio/SW_Annihilator_GuardBreakCue` | SoundWave | 이동 |
| `/Game/07_FX/SFX/AnnihilatorSFX/SFX_Annihilator_UppercutCue` | `/Game/07_FX/Annihilator/Combat/Audio/SW_Annihilator_UppercutCue` | SoundWave | 이동 |
| `/Game/07_FX/SFX/Droids/Military/SW_Military_Lock` | `/Game/07_FX/Ranger/Rifle/Audio/SW_Ranger_Lock` | SoundWave | 이동 |
| `/Game/07_FX/SFX/ExecutionSFX/cue/Execution_Lethal_Hit_Cue` | `/Game/07_FX/Shared/Execution/Audio/SC_Execution_Lethal_Hit` | SoundCue | 이동 |
| `/Game/07_FX/SFX/ExecutionSFX/cue/Execution_Lethal_Kick_Hit_Cue` | `/Game/07_FX/Shared/Execution/Audio/SC_Execution_Lethal_Kick_Hit` | SoundCue | 이동 |
| `/Game/07_FX/SFX/ExecutionSFX/cue/Execution_Standard_Kick_Hit_Cue` | D: 백업 | SoundCue | D: 보관 후 프로젝트 제거 |
| `/Game/07_FX/SFX/ExecutionSFX/cue/Execution_Standard_Kick_Whoosh_Cue` | `/Game/07_FX/Shared/Execution/Audio/SC_Execution_Standard_Kick_Whoosh` | SoundCue | 이동 |
| `/Game/07_FX/SFX/ExecutionSFX/wav/Execution_Lethal_Hit` | `/Game/07_FX/Shared/Execution/Audio/SW_Execution_Lethal_Hit` | SoundWave | 이동 |
| `/Game/07_FX/SFX/ExecutionSFX/wav/Execution_Lethal_Kick_Hit` | `/Game/07_FX/Shared/Execution/Audio/SW_Execution_Lethal_Kick_Hit` | SoundWave | 이동 |
| `/Game/07_FX/SFX/ExecutionSFX/wav/Execution_Standard_Kick_Hit` | `/Game/07_FX/Shared/Execution/Audio/SW_Execution_Standard_Kick_Hit` | SoundWave | 이동 |
| `/Game/07_FX/SFX/ExecutionSFX/wav/Execution_Standard_Whoosh` | `/Game/07_FX/Shared/Execution/Audio/SW_Execution_Standard_Whoosh` | SoundWave | 이동 |
| `/Game/07_FX/SFX/HealPositiveSFX/sfx_DefUP` | `/Game/07_FX/Shared/Buff/Audio/SW_DefUP` | SoundWave | 이동 |
| `/Game/07_FX/SFX/HealPositiveSFX/sfx_DefUP_Cue` | `/Game/07_FX/Shared/Buff/Audio/SC_DefUP` | SoundCue | 이동 |
| `/Game/07_FX/SFX/HealPositiveSFX/sfx_antidote` | `/Game/07_FX/Shared/Buff/Audio/SW_Antidote` | SoundWave | 이동 |
| `/Game/07_FX/SFX/HealPositiveSFX/sfx_antidote_Cue` | `/Game/07_FX/Shared/Buff/Audio/SC_Antidote` | SoundCue | 이동 |
| `/Game/07_FX/SFX/HealPositiveSFX/sfx_speedUp` | `/Game/07_FX/Shared/Buff/Audio/SW_SpeedUp` | SoundWave | 이동 |
| `/Game/07_FX/SFX/HealPositiveSFX/sfx_speedUp_Cue` | `/Game/07_FX/Shared/Buff/Audio/SC_SpeedUp` | SoundCue | 이동 |
| `/Game/07_FX/VFX/CombatVFX/Annihilator/Materials/MI_Annihilator_ChargedCombo_WineRed` | `/Game/07_FX/Annihilator/Combat/Materials/MI_Annihilator_ChargedCombo_WineRed` | MaterialInstanceConstant | 이동 |
| `/Game/07_FX/VFX/CombatVFX/Annihilator/Materials/M_Annihilator_SilverCharge` | `/Game/07_FX/Annihilator/Combat/Materials/M_Annihilator_SilverCharge` | Material | 이동 |
| `/Game/07_FX/VFX/CombatVFX/Annihilator/Niagara/NS_Annihilator_GuardBreakEyeFlash` | `/Game/07_FX/Annihilator/Telegraph/Niagara/NS_Annihilator_GuardBreakEyeFlash` | NiagaraSystem | 이동 |
| `/Game/07_FX/VFX/CombatVFX/HealPositive/NS/Vfx_Antidote` | D: 백업 | NiagaraSystem | D: 보관 후 프로젝트 제거 |
| `/Game/07_FX/VFX/CombatVFX/HealPositive/NS/Vfx_DefUp` | `/Game/07_FX/Shared/Buff/Niagara/NS_Vfx_DefUp` | NiagaraSystem | 이동 |
| `/Game/07_FX/VFX/CombatVFX/HealPositive/NS/Vfx_SpeedUp` | `/Game/07_FX/Shared/Buff/Niagara/NS_Vfx_SpeedUp` | NiagaraSystem | 이동 |
| `/Game/07_FX/VFX/CombatVFX/HealPositive/__GenericSource/FBX/SM_Shape_Cube` | `/Game/07_FX/Shared/Buff/Meshes/SM_Shape_Cube` | StaticMesh | 이동 |
| `/Game/07_FX/VFX/CombatVFX/HealPositive/__GenericSource/FBX/SM_WindSphere` | `/Game/07_FX/Shared/Buff/Meshes/SM_WindSphere` | StaticMesh | 이동 |
| `/Game/07_FX/VFX/CombatVFX/HealPositive/__GenericSource/Material/MI/MI_BasicAddBG_CircleCenter` | `/Game/07_FX/Shared/Buff/Materials/MI_BasicAddBG_CircleCenter` | MaterialInstanceConstant | 이동 |
| `/Game/07_FX/VFX/CombatVFX/HealPositive/__GenericSource/Material/MI/MI_BasicAddBG_center03` | `/Game/07_FX/Shared/Buff/Materials/MI_BasicAddBG_Center03` | MaterialInstanceConstant | 이동 |
| `/Game/07_FX/VFX/CombatVFX/HealPositive/__GenericSource/Material/MI/MI_BasicAddBG_center04` | `/Game/07_FX/Shared/Buff/Materials/MI_BasicAddBG_Center04` | MaterialInstanceConstant | 이동 |
| `/Game/07_FX/VFX/CombatVFX/HealPositive/__GenericSource/Material/MI/MI_BasicSwapUVBG_Energy_trail_04` | `/Game/07_FX/Shared/Buff/Materials/MI_BasicSwapUVBG_Energy_Trail_04` | MaterialInstanceConstant | 이동 |
| `/Game/07_FX/VFX/CombatVFX/HealPositive/__GenericSource/Material/MI/MI_Basic_CircleDot` | `/Game/07_FX/Shared/Buff/Materials/MI_Basic_CircleDot` | MaterialInstanceConstant | 이동 |
| `/Game/07_FX/VFX/CombatVFX/HealPositive/__GenericSource/Material/MI/MI_Basic_Stuff_bubble02` | `/Game/07_FX/Shared/Buff/Materials/MI_Basic_Stuff_Bubble02` | MaterialInstanceConstant | 이동 |
| `/Game/07_FX/VFX/CombatVFX/HealPositive/__GenericSource/Material/MI/MI_Basic_dots_smallsparks` | `/Game/07_FX/Shared/Buff/Materials/MI_Basic_Dots_Smallsparks` | MaterialInstanceConstant | 이동 |
| `/Game/07_FX/VFX/CombatVFX/HealPositive/__GenericSource/Material/MI/MI_Basic_trail05` | `/Game/07_FX/Shared/Buff/Materials/MI_Basic_Trail05` | MaterialInstanceConstant | 이동 |
| `/Game/07_FX/VFX/CombatVFX/HealPositive/__GenericSource/Material/MI/MI_DecalSpell_CircleRing` | `/Game/07_FX/Shared/Buff/Materials/MI_DecalSpell_CircleRing` | MaterialInstanceConstant | 이동 |
| `/Game/07_FX/VFX/CombatVFX/HealPositive/__GenericSource/Material/MI/MI_DecalSpell_Circle_07` | `/Game/07_FX/Shared/Buff/Materials/MI_DecalSpell_Circle_07` | MaterialInstanceConstant | 이동 |
| `/Game/07_FX/VFX/CombatVFX/HealPositive/__GenericSource/Material/MI/MI_DecalSpell_Circle_blur` | `/Game/07_FX/Shared/Buff/Materials/MI_DecalSpell_Circle_Blur` | MaterialInstanceConstant | 이동 |
| `/Game/07_FX/VFX/CombatVFX/HealPositive/__GenericSource/Material/MI/MI_DecalSpell_Twist_wind02` | `/Game/07_FX/Shared/Buff/Materials/MI_DecalSpell_Twist_Wind02` | MaterialInstanceConstant | 이동 |
| `/Game/07_FX/VFX/CombatVFX/HealPositive/__GenericSource/Material/MI/MI_Gradient_UVS_gale` | `/Game/07_FX/Shared/Buff/Materials/MI_Gradient_UVS_Gale` | MaterialInstanceConstant | 이동 |
| `/Game/07_FX/VFX/CombatVFX/HealPositive/__GenericSource/Material/MI/MI_ParticleSubUVAddBG_light01_84` | `/Game/07_FX/Shared/Buff/Materials/MI_ParticleSubUVAddBG_Light01_84` | MaterialInstanceConstant | 이동 |
| `/Game/07_FX/VFX/CombatVFX/HealPositive/__GenericSource/Material/MI/MI_ParticleSubUVAdd_light01_84` | `/Game/07_FX/Shared/Buff/Materials/MI_ParticleSubUVAdd_Light01_84` | MaterialInstanceConstant | 이동 |
| `/Game/07_FX/VFX/CombatVFX/HealPositive/__GenericSource/Material/MI/MI_ParticleSubUVAdd_stamp_lightbeam_81` | `/Game/07_FX/Shared/Buff/Materials/MI_ParticleSubUVAdd_Stamp_Lightbeam_81` | MaterialInstanceConstant | 이동 |
| `/Game/07_FX/VFX/CombatVFX/HealPositive/__GenericSource/Material/MI/MI_ParticleSubUVBG_light01_84` | `/Game/07_FX/Shared/Buff/Materials/MI_ParticleSubUVBG_Light01_84` | MaterialInstanceConstant | 이동 |
| `/Game/07_FX/VFX/CombatVFX/HealPositive/__GenericSource/Material/MI/MI_ParticleSubUV_fog03_88` | `/Game/07_FX/Shared/Buff/Materials/MI_ParticleSubUV_Fog03_88` | MaterialInstanceConstant | 이동 |
| `/Game/07_FX/VFX/CombatVFX/HealPositive/__GenericSource/Material/MI/MI_ParticleSubUV_stamp_lightbeam_81` | `/Game/07_FX/Shared/Buff/Materials/MI_ParticleSubUV_Stamp_Lightbeam_81` | MaterialInstanceConstant | 이동 |
| `/Game/07_FX/VFX/CombatVFX/HealPositive/__GenericSource/Material/MI/MI_WhirlWind_Moon_01BG` | `/Game/07_FX/Shared/Buff/Materials/MI_WhirlWind_Moon_01BG` | MaterialInstanceConstant | 이동 |
| `/Game/07_FX/VFX/CombatVFX/HealPositive/__GenericSource/Material/MI/MI_WhirlWind_Moon_attack` | `/Game/07_FX/Shared/Buff/Materials/MI_WhirlWind_Moon_Attack` | MaterialInstanceConstant | 이동 |
| `/Game/07_FX/VFX/CombatVFX/HealPositive/__GenericSource/Material/MI/MI_WhirlWind_Twist_twosoul` | `/Game/07_FX/Shared/Buff/Materials/MI_WhirlWind_Twist_Twosoul` | MaterialInstanceConstant | 이동 |
| `/Game/07_FX/VFX/CombatVFX/HealPositive/__GenericSource/Material/M_Basic` | `/Game/07_FX/Shared/Buff/Materials/M_Basic` | Material | 이동 |
| `/Game/07_FX/VFX/CombatVFX/HealPositive/__GenericSource/Material/M_BasicAdd` | `/Game/07_FX/Shared/Buff/Materials/M_BasicAdd` | Material | 이동 |
| `/Game/07_FX/VFX/CombatVFX/HealPositive/__GenericSource/Material/M_Basic_Wall` | `/Game/07_FX/Shared/Buff/Materials/M_Basic_Wall` | Material | 이동 |
| `/Game/07_FX/VFX/CombatVFX/HealPositive/__GenericSource/Material/M_DecalSpell` | `/Game/07_FX/Shared/Buff/Materials/M_DecalSpell` | Material | 이동 |
| `/Game/07_FX/VFX/CombatVFX/HealPositive/__GenericSource/Material/M_DecalSpellAdd` | `/Game/07_FX/Shared/Buff/Materials/M_DecalSpellAdd` | Material | 이동 |
| `/Game/07_FX/VFX/CombatVFX/HealPositive/__GenericSource/Material/M_Gradient` | `/Game/07_FX/Shared/Buff/Materials/M_Gradient` | Material | 이동 |
| `/Game/07_FX/VFX/CombatVFX/HealPositive/__GenericSource/Material/M_ParticleSubUV` | `/Game/07_FX/Shared/Buff/Materials/M_ParticleSubUV` | Material | 이동 |
| `/Game/07_FX/VFX/CombatVFX/HealPositive/__GenericSource/Material/M_ParticleSubUVAdd` | `/Game/07_FX/Shared/Buff/Materials/M_ParticleSubUVAdd` | Material | 이동 |
| `/Game/07_FX/VFX/CombatVFX/HealPositive/__GenericSource/Material/M_WhirlWind` | `/Game/07_FX/Shared/Buff/Materials/M_WhirlWind` | Material | 이동 |
| `/Game/07_FX/VFX/CombatVFX/HealPositive/__GenericSource/NE/NE_Cycclone` | `/Game/07_FX/Shared/Buff/Niagara/NE_Cycclone` | NiagaraEmitter | 이동 |
| `/Game/07_FX/VFX/CombatVFX/HealPositive/__GenericSource/NE/NE_PointLocatio` | `/Game/07_FX/Shared/Buff/Niagara/NE_PointLocatio` | NiagaraEmitter | 이동 |
| `/Game/07_FX/VFX/CombatVFX/HealPositive/__GenericSource/NE/NE_RingBrust` | `/Game/07_FX/Shared/Buff/Niagara/NE_RingBrust` | NiagaraEmitter | 이동 |
| `/Game/07_FX/VFX/CombatVFX/HealPositive/__GenericSource/NE/NE_Vortex` | `/Game/07_FX/Shared/Buff/Niagara/NE_Vortex` | NiagaraEmitter | 이동 |
| `/Game/07_FX/VFX/CombatVFX/HealPositive/__GenericSource/NE/NE_decal_bottom` | `/Game/07_FX/Shared/Buff/Niagara/NE_Decal_Bottom` | NiagaraEmitter | 이동 |
| `/Game/07_FX/VFX/CombatVFX/HealPositive/__GenericSource/NE/NE_flash_point_light` | `/Game/07_FX/Shared/Buff/Niagara/NE_Flash_Point_Light` | NiagaraEmitter | 이동 |
| `/Game/07_FX/VFX/CombatVFX/HealPositive/__GenericSource/NE/NE_follow_ribbon` | `/Game/07_FX/Shared/Buff/Niagara/NE_Follow_Ribbon` | NiagaraEmitter | 이동 |
| `/Game/07_FX/VFX/CombatVFX/HealPositive/__GenericSource/NE/NE_noise_burst` | `/Game/07_FX/Shared/Buff/Niagara/NE_Noise_Burst` | NiagaraEmitter | 이동 |
| `/Game/07_FX/VFX/CombatVFX/HealPositive/__GenericSource/NE/NE_spell_particle_up` | `/Game/07_FX/Shared/Buff/Niagara/NE_Spell_Particle_Up` | NiagaraEmitter | 이동 |
| `/Game/07_FX/VFX/CombatVFX/HealPositive/__GenericSource/NE/NE_spell_particle_wall` | `/Game/07_FX/Shared/Buff/Niagara/NE_Spell_Particle_Wall` | NiagaraEmitter | 이동 |
| `/Game/07_FX/VFX/CombatVFX/HealPositive/__GenericSource/Texture/T_BasicDot` | `/Game/07_FX/Shared/Buff/Textures/T_BasicDot` | Texture2D | 이동 |
| `/Game/07_FX/VFX/CombatVFX/HealPositive/__GenericSource/Texture/T_CircleCenter_bg` | `/Game/07_FX/Shared/Buff/Textures/T_CircleCenter_Bg` | Texture2D | 이동 |
| `/Game/07_FX/VFX/CombatVFX/HealPositive/__GenericSource/Texture/T_CircleDot` | `/Game/07_FX/Shared/Buff/Textures/T_CircleDot` | Texture2D | 이동 |
| `/Game/07_FX/VFX/CombatVFX/HealPositive/__GenericSource/Texture/T_Circle_03` | `/Game/07_FX/Shared/Buff/Textures/T_Circle_03` | Texture2D | 이동 |
| `/Game/07_FX/VFX/CombatVFX/HealPositive/__GenericSource/Texture/T_Circle_07` | `/Game/07_FX/Shared/Buff/Textures/T_Circle_07` | Texture2D | 이동 |
| `/Game/07_FX/VFX/CombatVFX/HealPositive/__GenericSource/Texture/T_Circle_blur` | `/Game/07_FX/Shared/Buff/Textures/T_Circle_Blur` | Texture2D | 이동 |
| `/Game/07_FX/VFX/CombatVFX/HealPositive/__GenericSource/Texture/T_Dots_smallsparks` | `/Game/07_FX/Shared/Buff/Textures/T_Dots_Smallsparks` | Texture2D | 이동 |
| `/Game/07_FX/VFX/CombatVFX/HealPositive/__GenericSource/Texture/T_Energy_trail_04` | `/Game/07_FX/Shared/Buff/Textures/T_Energy_Trail_04` | Texture2D | 이동 |
| `/Game/07_FX/VFX/CombatVFX/HealPositive/__GenericSource/Texture/T_Ground_Cave` | `/Game/07_FX/Shared/Buff/Textures/T_Ground_Cave` | Texture2D | 이동 |
| `/Game/07_FX/VFX/CombatVFX/HealPositive/__GenericSource/Texture/T_Moon_01BG` | `/Game/07_FX/Shared/Buff/Textures/T_Moon_01BG` | Texture2D | 이동 |
| `/Game/07_FX/VFX/CombatVFX/HealPositive/__GenericSource/Texture/T_Moon_attack` | `/Game/07_FX/Shared/Buff/Textures/T_Moon_Attack` | Texture2D | 이동 |
| `/Game/07_FX/VFX/CombatVFX/HealPositive/__GenericSource/Texture/T_Stamp_Lightbeam_81` | `/Game/07_FX/Shared/Buff/Textures/T_Stamp_Lightbeam_81` | Texture2D | 이동 |
| `/Game/07_FX/VFX/CombatVFX/HealPositive/__GenericSource/Texture/T_Stuff_bubble02` | `/Game/07_FX/Shared/Buff/Textures/T_Stuff_Bubble02` | Texture2D | 이동 |
| `/Game/07_FX/VFX/CombatVFX/HealPositive/__GenericSource/Texture/T_Twist_twosoul` | `/Game/07_FX/Shared/Buff/Textures/T_Twist_Twosoul` | Texture2D | 이동 |
| `/Game/07_FX/VFX/CombatVFX/HealPositive/__GenericSource/Texture/T_Twist_wind02` | `/Game/07_FX/Shared/Buff/Textures/T_Twist_Wind02` | Texture2D | 이동 |
| `/Game/07_FX/VFX/CombatVFX/HealPositive/__GenericSource/Texture/T_UVS_gale` | `/Game/07_FX/Shared/Buff/Textures/T_UVS_Gale` | Texture2D | 이동 |
| `/Game/07_FX/VFX/CombatVFX/HealPositive/__GenericSource/Texture/T_White` | `/Game/07_FX/Shared/Buff/Textures/T_White` | Texture2D | 이동 |
| `/Game/07_FX/VFX/CombatVFX/HealPositive/__GenericSource/Texture/T_center04` | `/Game/07_FX/Shared/Buff/Textures/T_Center04` | Texture2D | 이동 |
| `/Game/07_FX/VFX/CombatVFX/HealPositive/__GenericSource/Texture/T_center_02` | `/Game/07_FX/Shared/Buff/Textures/T_Center_02` | Texture2D | 이동 |
| `/Game/07_FX/VFX/CombatVFX/HealPositive/__GenericSource/Texture/T_stamp_fog3_88` | `/Game/07_FX/Shared/Buff/Textures/T_Stamp_Fog3_88` | Texture2D | 이동 |
| `/Game/07_FX/VFX/CombatVFX/HealPositive/__GenericSource/Texture/T_stamp_fog4_88` | `/Game/07_FX/Shared/Buff/Textures/T_Stamp_Fog4_88` | Texture2D | 이동 |
| `/Game/07_FX/VFX/CombatVFX/HealPositive/__GenericSource/Texture/T_stamp_light01_84` | `/Game/07_FX/Shared/Buff/Textures/T_Stamp_Light01_84` | Texture2D | 이동 |
| `/Game/07_FX/VFX/CombatVFX/HealPositive/__GenericSource/Texture/T_trail_05` | `/Game/07_FX/Shared/Buff/Textures/T_Trail_05` | Texture2D | 이동 |
| `/Game/07_FX/VFX/CombatVFX/ParticlesVFX/Materials/M_Flare` | `/Game/07_FX/Shared/Particles/Materials/M_Flare` | Material | 이동 |
| `/Game/07_FX/VFX/CombatVFX/ParticlesVFX/Materials/M_Lightning` | `/Game/07_FX/Shared/Particles/Materials/M_Lightning` | Material | 이동 |
| `/Game/07_FX/VFX/CombatVFX/ParticlesVFX/Materials/M_Sprite` | `/Game/07_FX/Shared/Particles/Materials/M_Sprite` | Material | 이동 |
| `/Game/07_FX/VFX/CombatVFX/ParticlesVFX/Materials/M_Trail_01` | `/Game/07_FX/Shared/Particles/Materials/M_Trail_01` | Material | 이동 |
| `/Game/07_FX/VFX/CombatVFX/ParticlesVFX/Materials/M_Trail_02` | `/Game/07_FX/Shared/Particles/Materials/M_Trail_02` | Material | 이동 |
| `/Game/07_FX/VFX/CombatVFX/ParticlesVFX/P_HitPoint` | D: 백업 | ParticleSystem | D: 보관 후 프로젝트 제거 |
| `/Game/07_FX/VFX/CombatVFX/ParticlesVFX/P_Trail` | D: 백업 | ParticleSystem | D: 보관 후 프로젝트 제거 |
| `/Game/07_FX/VFX/CombatVFX/ParticlesVFX/Textures/T_Lightning` | `/Game/07_FX/Shared/Particles/Textures/T_Lightning` | Texture2D | 이동 |
| `/Game/07_FX/VFX/CombatVFX/ParticlesVFX/Textures/T_Smoke_Tiled_D` | `/Game/07_FX/Shared/Particles/Textures/T_Smoke_Tiled_D` | Texture2D | 이동 |
| `/Game/07_FX/VFX/CombatVFX/ParticlesVFX/Textures/T_Spark` | `/Game/07_FX/Shared/Particles/Textures/T_Spark` | Texture2D | 이동 |
| `/Game/07_FX/VFX/CombatVFX/ParticlesVFX/Textures/T_Tile_Noise_Tendril_01` | `/Game/07_FX/Shared/Particles/Textures/T_Tile_Noise_Tendril_01` | Texture2D | 이동 |
| `/Game/07_FX/VFX/CombatVFX/ParticlesVFX/Textures/T_Turbulence_Seamless` | `/Game/07_FX/Shared/Particles/Textures/T_Turbulence_Seamless` | Texture2D | 이동 |
| `/Game/07_FX/VFX/CombatVFX/ParticlesVFX/Textures/T_starFlare_01` | `/Game/07_FX/Shared/Particles/Textures/T_StarFlare_01` | Texture2D | 이동 |
| `/Game/07_FX/VFX/CombatVFX/SlashHitVFX/NS/NS_Hit_ClawBloodRadial` | `/Game/07_FX/Shared/SlashHit/Niagara/NS_Hit_ClawBloodRadial` | NiagaraSystem | 이동 |
| `/Game/07_FX/VFX/CombatVFX/SlashHitVFX/NS/NS_Hit_Sword_Blue` | `/Game/07_FX/Shared/SlashHit/Niagara/NS_Hit_Sword_Blue` | NiagaraSystem | 이동 |
| `/Game/07_FX/VFX/CombatVFX/SlashHitVFX/NS/NS_Hit_Sword_Red` | `/Game/07_FX/Shared/SlashHit/Niagara/NS_Hit_Sword_Red` | NiagaraSystem | 이동 |
| `/Game/07_FX/VFX/CombatVFX/SlashHitVFX/NS/NS_Trail_Sword` | D: 백업 | NiagaraSystem | D: 보관 후 프로젝트 제거 |
| `/Game/07_FX/VFX/CombatVFX/SlashHitVFX/__GenericSource/FBX/Material/M_Chacrater_Sword` | `/Game/07_FX/Shared/SlashHit/Materials/M_Chacrater_Sword` | Material | 이동 |
| `/Game/07_FX/VFX/CombatVFX/SlashHitVFX/__GenericSource/FBX/SM_Sword` | `/Game/07_FX/Shared/SlashHit/Meshes/SM_Sword` | StaticMesh | 이동 |
| `/Game/07_FX/VFX/CombatVFX/SlashHitVFX/__GenericSource/Material/MI/MI_Vfx_Basic_Circle_Block` | `/Game/07_FX/Shared/SlashHit/Materials/MI_Vfx_Basic_Circle_Block` | MaterialInstanceConstant | 이동 |
| `/Game/07_FX/VFX/CombatVFX/SlashHitVFX/__GenericSource/Material/MI/MI_Vfx_Basic_Circle_Fist` | `/Game/07_FX/Shared/SlashHit/Materials/MI_Vfx_Basic_Circle_Fist` | MaterialInstanceConstant | 이동 |
| `/Game/07_FX/VFX/CombatVFX/SlashHitVFX/__GenericSource/Material/MI/MI_Vfx_Basic_Circle_Stick` | `/Game/07_FX/Shared/SlashHit/Materials/MI_Vfx_Basic_Circle_Stick` | MaterialInstanceConstant | 이동 |
| `/Game/07_FX/VFX/CombatVFX/SlashHitVFX/__GenericSource/Material/MI/MI_Vfx_Basic_center04` | `/Game/07_FX/Shared/SlashHit/Materials/MI_Vfx_Basic_Center04` | MaterialInstanceConstant | 이동 |
| `/Game/07_FX/VFX/CombatVFX/SlashHitVFX/__GenericSource/Material/MI/MI_Vfx_Basic_center_Flash01` | `/Game/07_FX/Shared/SlashHit/Materials/MI_Vfx_Basic_Center_Flash01` | MaterialInstanceConstant | 이동 |
| `/Game/07_FX/VFX/CombatVFX/SlashHitVFX/__GenericSource/Material/MI/MI_Vfx_Basic_dots_smallsparks` | `/Game/07_FX/Shared/SlashHit/Materials/MI_Vfx_Basic_Dots_Smallsparks` | MaterialInstanceConstant | 이동 |
| `/Game/07_FX/VFX/CombatVFX/SlashHitVFX/__GenericSource/Material/MI/MI_Vfx_Basic_stuff_blood_02` | `/Game/07_FX/Shared/SlashHit/Materials/MI_Vfx_Basic_Stuff_Blood_02` | MaterialInstanceConstant | 이동 |
| `/Game/07_FX/VFX/CombatVFX/SlashHitVFX/__GenericSource/Material/MI/MI_Vfx_Basic_stuff_smoke_02` | `/Game/07_FX/Shared/SlashHit/Materials/MI_Vfx_Basic_Stuff_Smoke_02` | MaterialInstanceConstant | 이동 |
| `/Game/07_FX/VFX/CombatVFX/SlashHitVFX/__GenericSource/Material/MI/MI_Vfx_Basic_stuff_splash_03` | `/Game/07_FX/Shared/SlashHit/Materials/MI_Vfx_Basic_Stuff_Splash_03` | MaterialInstanceConstant | 이동 |
| `/Game/07_FX/VFX/CombatVFX/SlashHitVFX/__GenericSource/Material/MI/MI_Vfx_Basic_stuff_splash_Sand` | `/Game/07_FX/Shared/SlashHit/Materials/MI_Vfx_Basic_Stuff_Splash_Sand` | MaterialInstanceConstant | 이동 |
| `/Game/07_FX/VFX/CombatVFX/SlashHitVFX/__GenericSource/Material/MI/MI_Vfx_Basic_stuff_watersplash` | `/Game/07_FX/Shared/SlashHit/Materials/MI_Vfx_Basic_Stuff_Watersplash` | MaterialInstanceConstant | 이동 |
| `/Game/07_FX/VFX/CombatVFX/SlashHitVFX/__GenericSource/Material/MI/MI_Vfx_ParticleSubUV_Stamp_Ember_44` | `/Game/07_FX/Shared/SlashHit/Materials/MI_Vfx_ParticleSubUV_Stamp_Ember_44` | MaterialInstanceConstant | 이동 |
| `/Game/07_FX/VFX/CombatVFX/SlashHitVFX/__GenericSource/Material/MI/MI_Vfx_ParticleSubUV_Stamp_Ember_44_add` | `/Game/07_FX/Shared/SlashHit/Materials/MI_Vfx_ParticleSubUV_Stamp_Ember_44_Add` | MaterialInstanceConstant | 이동 |
| `/Game/07_FX/VFX/CombatVFX/SlashHitVFX/__GenericSource/Material/MI/MI_Vfx_ParticleSubUV_Stamp_HitSword_22` | `/Game/07_FX/Shared/SlashHit/Materials/MI_Vfx_ParticleSubUV_Stamp_HitSword_22` | MaterialInstanceConstant | 이동 |
| `/Game/07_FX/VFX/CombatVFX/SlashHitVFX/__GenericSource/Material/MI/MI_Vfx_Trail_Sword_Inst` | `/Game/07_FX/Shared/SlashHit/Materials/MI_Vfx_Trail_Sword_Inst` | MaterialInstanceConstant | 이동 |
| `/Game/07_FX/VFX/CombatVFX/SlashHitVFX/__GenericSource/Material/MI/MI_Vfx_Trail_fire` | `/Game/07_FX/Shared/SlashHit/Materials/MI_Vfx_Trail_Fire` | MaterialInstanceConstant | 이동 |
| `/Game/07_FX/VFX/CombatVFX/SlashHitVFX/__GenericSource/Material/M_Vfx_Basic` | `/Game/07_FX/Shared/SlashHit/Materials/M_Vfx_Basic` | Material | 이동 |
| `/Game/07_FX/VFX/CombatVFX/SlashHitVFX/__GenericSource/Material/M_Vfx_ParticleSubUV` | `/Game/07_FX/Shared/SlashHit/Materials/M_Vfx_ParticleSubUV` | Material | 이동 |
| `/Game/07_FX/VFX/CombatVFX/SlashHitVFX/__GenericSource/Material/M_Vfx_Trail_Basic` | `/Game/07_FX/Shared/SlashHit/Materials/M_Vfx_Trail_Basic` | Material | 이동 |
| `/Game/07_FX/VFX/CombatVFX/SlashHitVFX/__GenericSource/Material/M_Vfx_Trail_Sword` | `/Game/07_FX/Shared/SlashHit/Materials/M_Vfx_Trail_Sword` | Material | 이동 |
| `/Game/07_FX/VFX/CombatVFX/SlashHitVFX/__GenericSource/NE/NE_Trail` | `/Game/07_FX/Shared/SlashHit/Niagara/NE_Trail` | NiagaraEmitter | 이동 |
| `/Game/07_FX/VFX/CombatVFX/SlashHitVFX/__GenericSource/NE/NE_noise_burst` | `/Game/07_FX/Shared/SlashHit/Niagara/NE_Noise_Burst` | NiagaraEmitter | 이동 |
| `/Game/07_FX/VFX/CombatVFX/SlashHitVFX/__GenericSource/NE/NE_omni_brust_velocity_align` | `/Game/07_FX/Shared/SlashHit/Niagara/NE_Omni_Brust_Velocity_Align` | NiagaraEmitter | 이동 |
| `/Game/07_FX/VFX/CombatVFX/SlashHitVFX/__GenericSource/NE/NMS_MyColorScale` | `/Game/07_FX/Shared/SlashHit/Niagara/NMS_MyColorScale` | NiagaraScript | 이동 |
| `/Game/07_FX/VFX/CombatVFX/SlashHitVFX/__GenericSource/NE/NMS_infiniteDeactivate` | `/Game/07_FX/Shared/SlashHit/Niagara/NMS_InfiniteDeactivate` | NiagaraScript | 이동 |
| `/Game/07_FX/VFX/CombatVFX/SlashHitVFX/__GenericSource/SFX/Sfx_Hit_BloodClaw` | `/Game/07_FX/Shared/SlashHit/Audio/SW_Hit_BloodClaw` | SoundWave | 이동 |
| `/Game/07_FX/VFX/CombatVFX/SlashHitVFX/__GenericSource/SFX/Sfx_Hit_BloodClaw_Cue` | `/Game/07_FX/Shared/SlashHit/Audio/SC_Hit_BloodClaw` | SoundCue | 이동 |
| `/Game/07_FX/VFX/CombatVFX/SlashHitVFX/__GenericSource/SFX/Sfx_Hit_SwordDagger` | `/Game/07_FX/Shared/SlashHit/Audio/SW_Hit_SwordDagger` | SoundWave | 이동 |
| `/Game/07_FX/VFX/CombatVFX/SlashHitVFX/__GenericSource/SFX/Sfx_Hit_Sword_Cue` | `/Game/07_FX/Shared/SlashHit/Audio/SC_Hit_Sword` | SoundCue | 이동 |
| `/Game/07_FX/VFX/CombatVFX/SlashHitVFX/__GenericSource/SFX/Sfx_Weapon_CurvedSword` | `/Game/07_FX/Shared/SlashHit/Audio/SW_Weapon_CurvedSword` | SoundWave | 이동 |
| `/Game/07_FX/VFX/CombatVFX/SlashHitVFX/__GenericSource/SFX/Sfx_Weapon_CurvedSword_Cue` | `/Game/07_FX/Shared/SlashHit/Audio/SC_Weapon_CurvedSword` | SoundCue | 이동 |
| `/Game/07_FX/VFX/CombatVFX/SlashHitVFX/__GenericSource/Texture/T_Vfx_BasicDot` | `/Game/07_FX/Shared/SlashHit/Textures/T_Vfx_BasicDot` | Texture2D | 이동 |
| `/Game/07_FX/VFX/CombatVFX/SlashHitVFX/__GenericSource/Texture/T_Vfx_Center_Flash01` | `/Game/07_FX/Shared/SlashHit/Textures/T_Vfx_Center_Flash01` | Texture2D | 이동 |
| `/Game/07_FX/VFX/CombatVFX/SlashHitVFX/__GenericSource/Texture/T_Vfx_Center_flash02` | `/Game/07_FX/Shared/SlashHit/Textures/T_Vfx_Center_Flash02` | Texture2D | 이동 |
| `/Game/07_FX/VFX/CombatVFX/SlashHitVFX/__GenericSource/Texture/T_Vfx_Circle_Block` | `/Game/07_FX/Shared/SlashHit/Textures/T_Vfx_Circle_Block` | Texture2D | 이동 |
| `/Game/07_FX/VFX/CombatVFX/SlashHitVFX/__GenericSource/Texture/T_Vfx_Circle_Fist` | `/Game/07_FX/Shared/SlashHit/Textures/T_Vfx_Circle_Fist` | Texture2D | 이동 |
| `/Game/07_FX/VFX/CombatVFX/SlashHitVFX/__GenericSource/Texture/T_Vfx_Circle_Stick` | `/Game/07_FX/Shared/SlashHit/Textures/T_Vfx_Circle_Stick` | Texture2D | 이동 |
| `/Game/07_FX/VFX/CombatVFX/SlashHitVFX/__GenericSource/Texture/T_Vfx_Dots_smallsparks` | `/Game/07_FX/Shared/SlashHit/Textures/T_Vfx_Dots_Smallsparks` | Texture2D | 이동 |
| `/Game/07_FX/VFX/CombatVFX/SlashHitVFX/__GenericSource/Texture/T_Vfx_Noise_01` | `/Game/07_FX/Shared/SlashHit/Textures/T_Vfx_Noise_01` | Texture2D | 이동 |
| `/Game/07_FX/VFX/CombatVFX/SlashHitVFX/__GenericSource/Texture/T_Vfx_Noise_3Distort` | `/Game/07_FX/Shared/SlashHit/Textures/T_Vfx_Noise_3Distort` | Texture2D | 이동 |
| `/Game/07_FX/VFX/CombatVFX/SlashHitVFX/__GenericSource/Texture/T_Vfx_Stamp_Ember_44` | `/Game/07_FX/Shared/SlashHit/Textures/T_Vfx_Stamp_Ember_44` | Texture2D | 이동 |
| `/Game/07_FX/VFX/CombatVFX/SlashHitVFX/__GenericSource/Texture/T_Vfx_Stamp_HitSword_22` | `/Game/07_FX/Shared/SlashHit/Textures/T_Vfx_Stamp_HitSword_22` | Texture2D | 이동 |
| `/Game/07_FX/VFX/CombatVFX/SlashHitVFX/__GenericSource/Texture/T_Vfx_Stuff_blood_02` | `/Game/07_FX/Shared/SlashHit/Textures/T_Vfx_Stuff_Blood_02` | Texture2D | 이동 |
| `/Game/07_FX/VFX/CombatVFX/SlashHitVFX/__GenericSource/Texture/T_Vfx_Stuff_smoke_02` | `/Game/07_FX/Shared/SlashHit/Textures/T_Vfx_Stuff_Smoke_02` | Texture2D | 이동 |
| `/Game/07_FX/VFX/CombatVFX/SlashHitVFX/__GenericSource/Texture/T_Vfx_Stuff_splash_01` | `/Game/07_FX/Shared/SlashHit/Textures/T_Vfx_Stuff_Splash_01` | Texture2D | 이동 |
| `/Game/07_FX/VFX/CombatVFX/SlashHitVFX/__GenericSource/Texture/T_Vfx_Stuff_splash_03` | `/Game/07_FX/Shared/SlashHit/Textures/T_Vfx_Stuff_Splash_03` | Texture2D | 이동 |
| `/Game/07_FX/VFX/CombatVFX/SlashHitVFX/__GenericSource/Texture/T_Vfx_Stuff_watersplash` | `/Game/07_FX/Shared/SlashHit/Textures/T_Vfx_Stuff_Watersplash` | Texture2D | 이동 |
| `/Game/07_FX/VFX/CombatVFX/SlashHitVFX/__GenericSource/Texture/T_Vfx_center04` | `/Game/07_FX/Shared/SlashHit/Textures/T_Vfx_Center04` | Texture2D | 이동 |
| `/Game/07_FX/VFX/CombatVFX/SlashHitVFX/__GenericSource/Texture/T_Vfx_stamp_fog4_88` | `/Game/07_FX/Shared/SlashHit/Textures/T_Vfx_Stamp_Fog4_88` | Texture2D | 이동 |
| `/Game/07_FX/VFX/CounterRush/NS_CounterRush_Movement` | `/Game/07_FX/Stellar/Counter/Rush/Niagara/NS_CounterRush_Movement` | NiagaraSystem | 이동 |
| `/Game/07_FX/VFX/DissolveEdgeVFX/Materials/MaterialFunction/MF_DissolveEdge` | `/Game/07_FX/Shared/Dissolve/Materials/MF_DissolveEdge` | MaterialFunction | 이동 |
| `/Game/07_FX/VFX/DissolveEdgeVFX/Niagara/NS_Annihilator_Greatsword_DissolveSoft` | `/Game/07_FX/Annihilator/Dissolve/Niagara/NS_Annihilator_Greatsword_DissolveSoft` | NiagaraSystem | 이동 |
| `/Game/07_FX/VFX/DissolveEdgeVFX/Niagara/P_DissolveEdge_SK_1` | `/Game/07_FX/Shared/Dissolve/Niagara/NS_P_DissolveEdge_SK_1` | NiagaraSystem | 이동 |
| `/Game/07_FX/VFX/ImpactVFX/Materials/M_Glow_Back` | `/Game/07_FX/Shared/Defense/Shared/Materials/M_Glow_Back` | Material | 이동 |
| `/Game/07_FX/VFX/ImpactVFX/Materials/M_Glow_Flicker` | `/Game/07_FX/Shared/Defense/Shared/Materials/M_Glow_Flicker` | Material | 이동 |
| `/Game/07_FX/VFX/ImpactVFX/Materials/M_Impact_Ref_1` | `/Game/07_FX/Shared/Defense/Shared/Materials/M_Impact_Ref_1` | Material | 이동 |
| `/Game/07_FX/VFX/ImpactVFX/Materials/M_Lensflare_Flicker` | `/Game/07_FX/Shared/Defense/Shared/Materials/M_Lensflare_Flicker` | Material | 이동 |
| `/Game/07_FX/VFX/ImpactVFX/Materials/M_Lightning` | `/Game/07_FX/Shared/Defense/Shared/Materials/M_Lightning` | Material | 이동 |
| `/Game/07_FX/VFX/ImpactVFX/Materials/M_Smoke_2` | `/Game/07_FX/Shared/Defense/Shared/Materials/M_Smoke_2` | Material | 이동 |
| `/Game/07_FX/VFX/ImpactVFX/Niagara/NS_Impact_Lightning_BlockHit` | `/Game/07_FX/Shared/Defense/Guard/Niagara/NS_Impact_Lightning_BlockHit` | NiagaraSystem | 이동 |
| `/Game/07_FX/VFX/ImpactVFX/Niagara/NS_Impact_Lightning_Parry` | `/Game/07_FX/Shared/Defense/Parry/Niagara/NS_Impact_Lightning_Parry` | NiagaraSystem | 이동 |
| `/Game/07_FX/VFX/ImpactVFX/Textures/T_Lensflare_2` | `/Game/07_FX/Shared/Defense/Shared/Textures/T_Lensflare_2` | Texture2D | 이동 |
| `/Game/07_FX/VFX/ImpactVFX/Textures/T_Lightning` | `/Game/07_FX/Shared/Defense/Shared/Textures/T_Lightning` | Texture2D | 이동 |
| `/Game/07_FX/VFX/ImpactVFX/Textures/T_Noise_1` | `/Game/07_FX/Shared/Defense/Shared/Textures/T_Noise_1` | Texture2D | 이동 |
| `/Game/07_FX/VFX/InteractVFX/Common/Material/Curve/CV_Fx_FireA` | `/Game/07_FX/Shared/Interaction/Curves/CC_CV_Fx_FireA` | CurveLinearColor | 이동 |
| `/Game/07_FX/VFX/InteractVFX/Common/Material/Curve/CV_Fx_FireB` | `/Game/07_FX/Shared/Interaction/Curves/CC_CV_Fx_FireB` | CurveLinearColor | 이동 |
| `/Game/07_FX/VFX/InteractVFX/Common/Material/Curve/CV_Fx_GradientA` | `/Game/07_FX/Shared/Interaction/Curves/CC_CV_Fx_GradientA` | CurveLinearColor | 이동 |
| `/Game/07_FX/VFX/InteractVFX/Common/Material/Curve/CV_Fx_Lightning` | `/Game/07_FX/Shared/Interaction/Curves/CC_CV_Fx_Lightning` | CurveLinearColor | 이동 |
| `/Game/07_FX/VFX/InteractVFX/Common/Material/Curve/CV_Fx_Water` | `/Game/07_FX/Shared/Interaction/Curves/CC_CV_Fx_Water` | CurveLinearColor | 이동 |
| `/Game/07_FX/VFX/InteractVFX/Common/Material/Curve/CurveLinearColorAtlas` | `/Game/07_FX/Shared/Interaction/Curves/CA_CurveLinearColorAtlas` | CurveLinearColorAtlas | 이동 |
| `/Game/07_FX/VFX/InteractVFX/Common/Material/DefaultTexture/T_Fx_C` | `/Game/07_FX/Shared/Interaction/Textures/T_Fx_C` | Texture2D | 이동 |
| `/Game/07_FX/VFX/InteractVFX/Common/Material/DefaultTexture/T_Fx_LC` | `/Game/07_FX/Shared/Interaction/Textures/T_Fx_LC` | Texture2D | 이동 |
| `/Game/07_FX/VFX/InteractVFX/Common/Material/DefaultTexture/T_Fx_N` | `/Game/07_FX/Shared/Interaction/Textures/T_Fx_N` | Texture2D | 이동 |
| `/Game/07_FX/VFX/InteractVFX/Common/Material/MaterialFunction/MF_Fx_Dissolution` | `/Game/07_FX/Shared/Interaction/Materials/MF_Fx_Dissolution` | MaterialFunction | 이동 |
| `/Game/07_FX/VFX/InteractVFX/Common/Material/MaterialFunction/MF_Fx_FinalControl` | `/Game/07_FX/Shared/Interaction/Materials/MF_Fx_FinalControl` | MaterialFunction | 이동 |
| `/Game/07_FX/VFX/InteractVFX/Common/Material/MaterialFunction/MF_Fx_UVAnimation` | `/Game/07_FX/Shared/Interaction/Materials/MF_Fx_UVAnimation` | MaterialFunction | 이동 |
| `/Game/07_FX/VFX/InteractVFX/Common/Material/MaterialFunction/MF_Fx_UVEdgeFade` | `/Game/07_FX/Shared/Interaction/Materials/MF_Fx_UVEdgeFade` | MaterialFunction | 이동 |
| `/Game/07_FX/VFX/InteractVFX/Common/Material/ParentMaterial/M_Fx_Common_Usual` | `/Game/07_FX/Shared/Interaction/Materials/M_Fx_Common_Usual` | Material | 이동 |
| `/Game/07_FX/VFX/InteractVFX/Common/Material/ParentMaterial/M_Fx_Spark` | `/Game/07_FX/Shared/Interaction/Materials/M_Fx_Spark` | Material | 이동 |
| `/Game/07_FX/VFX/InteractVFX/Material/MI_Fx_Flare09` | `/Game/07_FX/Shared/Interaction/Materials/MI_Fx_Flare09` | MaterialInstanceConstant | 이동 |
| `/Game/07_FX/VFX/InteractVFX/Material/MI_Fx_FlareHalo` | `/Game/07_FX/Shared/Interaction/Materials/MI_Fx_FlareHalo` | MaterialInstanceConstant | 이동 |
| `/Game/07_FX/VFX/InteractVFX/Material/MI_Fx_Shape01` | `/Game/07_FX/Shared/Interaction/Materials/MI_Fx_Shape01` | MaterialInstanceConstant | 이동 |
| `/Game/07_FX/VFX/InteractVFX/Material/MI_Fx_Spark` | `/Game/07_FX/Shared/Interaction/Materials/MI_Fx_Spark` | MaterialInstanceConstant | 이동 |
| `/Game/07_FX/VFX/InteractVFX/Niagara/NS_Fx_Interact_Blink` | `/Game/07_FX/Shared/Interaction/Niagara/NS_Fx_Interact_Blink` | NiagaraSystem | 이동 |
| `/Game/07_FX/VFX/InteractVFX/Niagara/NS_Fx_Interact_Repulse` | D: 백업 | NiagaraSystem | D: 보관 후 프로젝트 제거 |
| `/Game/07_FX/VFX/InteractVFX/Texture/T_Fx_Flare09` | `/Game/07_FX/Shared/Interaction/Textures/T_Fx_Flare09` | Texture2D | 이동 |
| `/Game/07_FX/VFX/InteractVFX/Texture/T_Fx_Noise01` | `/Game/07_FX/Shared/Interaction/Textures/T_Fx_Noise01` | Texture2D | 이동 |
| `/Game/07_FX/VFX/InteractVFX/Texture/T_Fx_Noise03` | `/Game/07_FX/Shared/Interaction/Textures/T_Fx_Noise03` | Texture2D | 이동 |
| `/Game/07_FX/VFX/InteractVFX/Texture/T_Fx_Noise04` | `/Game/07_FX/Shared/Interaction/Textures/T_Fx_Noise04` | Texture2D | 이동 |
| `/Game/07_FX/VFX/InteractVFX/Texture/T_Fx_Shape01` | `/Game/07_FX/Shared/Interaction/Textures/T_Fx_Shape01` | Texture2D | 이동 |
| `/Game/07_FX/VFX/InteractVFX/Texture/T_Fx_WarpSphere` | `/Game/07_FX/Shared/Interaction/Textures/T_Fx_WarpSphere` | Texture2D | 이동 |
| `/Game/07_FX/VFX/SwordTrailVFX/ColorCurves/CA_C_SlashTrail` | `/Game/07_FX/Shared/WeaponTrail/Curves/CA_C_SlashTrail` | CurveLinearColorAtlas | 이동 |
| `/Game/07_FX/VFX/SwordTrailVFX/ColorCurves/CC_DarkSlash` | `/Game/07_FX/Shared/WeaponTrail/Curves/CC_DarkSlash` | CurveLinearColor | 이동 |
| `/Game/07_FX/VFX/SwordTrailVFX/ColorCurves/CC_Laser_2` | `/Game/07_FX/Shared/WeaponTrail/Curves/CC_Laser_2` | CurveLinearColor | 이동 |
| `/Game/07_FX/VFX/SwordTrailVFX/Materials/MF/MF_InclinedMask` | `/Game/07_FX/Shared/WeaponTrail/Materials/MF_InclinedMask` | MaterialFunction | 이동 |
| `/Game/07_FX/VFX/SwordTrailVFX/Materials/M_Drop` | `/Game/07_FX/Shared/WeaponTrail/Materials/M_Drop` | Material | 이동 |
| `/Game/07_FX/VFX/SwordTrailVFX/Materials/M_Shape` | `/Game/07_FX/Shared/WeaponTrail/Materials/M_Shape` | Material | 이동 |
| `/Game/07_FX/VFX/SwordTrailVFX/Materials/M_Trail_Tech` | `/Game/07_FX/Shared/WeaponTrail/Materials/M_Trail_Tech` | Material | 이동 |
| `/Game/07_FX/VFX/SwordTrailVFX/Materials/M_Trail_Water` | `/Game/07_FX/Shared/WeaponTrail/Materials/M_Trail_Water` | Material | 이동 |
| `/Game/07_FX/VFX/SwordTrailVFX/Materials/SlashTrail/Instances/MI_SlashTrail_LightSaber` | `/Game/07_FX/Shared/WeaponTrail/Materials/MI_SlashTrail_LightSaber` | MaterialInstanceConstant | 이동 |
| `/Game/07_FX/VFX/SwordTrailVFX/Materials/SlashTrail/M_SlashTrail_Master` | `/Game/07_FX/Shared/WeaponTrail/Materials/M_SlashTrail_Master` | Material | 이동 |
| `/Game/07_FX/VFX/SwordTrailVFX/Niagara/LightSaber/NS_SlashTrail_LightSaber_Loop` | `/Game/07_FX/Shared/WeaponTrail/Niagara/NS_SlashTrail_LightSaber_Loop` | NiagaraSystem | 이동 |
| `/Game/07_FX/VFX/SwordTrailVFX/Niagara/NET_UEFN_Default_SoftTofu` | `/Game/07_FX/Shared/WeaponTrail/Niagara/NET_UEFN_Default_SoftTofu` | NiagaraEffectType | 이동 |
| `/Game/07_FX/VFX/SwordTrailVFX/Niagara/NS_Trail_Tech` | `/Game/07_FX/Shared/WeaponTrail/Niagara/NS_Trail_Tech` | NiagaraSystem | 이동 |
| `/Game/07_FX/VFX/SwordTrailVFX/Niagara/NS_Trail_Water` | `/Game/07_FX/Shared/WeaponTrail/Niagara/NS_Trail_Water` | NiagaraSystem | 이동 |
| `/Game/07_FX/VFX/SwordTrailVFX/Textures/T_CloudTiled_03_M` | `/Game/07_FX/Shared/WeaponTrail/Textures/T_CloudTiled_03_M` | Texture2D | 이동 |
| `/Game/07_FX/VFX/SwordTrailVFX/Textures/T_Ice_01` | `/Game/07_FX/Shared/WeaponTrail/Textures/T_Ice_01` | Texture2D | 이동 |
| `/Game/07_FX/VFX/SwordTrailVFX/Textures/T_Shape` | `/Game/07_FX/Shared/WeaponTrail/Textures/T_Shape` | Texture2D | 이동 |
| `/Game/07_FX/VFX/SwordTrailVFX/Textures/T_Tech_1` | `/Game/07_FX/Shared/WeaponTrail/Textures/T_Tech_1` | Texture2D | 이동 |
| `/Game/07_FX/VFX/SwordTrailVFX/Textures/T_Tech_2` | `/Game/07_FX/Shared/WeaponTrail/Textures/T_Tech_2` | Texture2D | 이동 |
| `/Game/07_FX/VFX/SwordTrailVFX/Textures/T_Test` | `/Game/07_FX/Shared/WeaponTrail/Textures/T_Test` | Texture2D | 이동 |
| `/Game/07_FX/VFX/SwordTrailVFX/Textures/T_slash_Ribbon` | `/Game/07_FX/Shared/WeaponTrail/Textures/T_Slash_Ribbon` | Texture2D | 이동 |
| `/Game/07_FX/VFX/SwordTrailVFX/Textures/T_slash_Ribbon_01` | `/Game/07_FX/Shared/WeaponTrail/Textures/T_Slash_Ribbon_01` | Texture2D | 이동 |

## 08_UI · 20개

| 이전 패키지 | 현재 패키지 | 종류 | 결과 |
| --- | --- | --- | --- |
| `/Game/08_UI/CombatHUD/FF_NotoSansKR` | `/Game/08_UI/CombatHUD/FF_NotoSansKR` | FontFace | 유지 |
| `/Game/08_UI/CombatHUD/FF_OxaniumMedium` | `/Game/08_UI/CombatHUD/FF_OxaniumMedium` | FontFace | 유지 |
| `/Game/08_UI/CombatHUD/FF_OxaniumRegular` | `/Game/08_UI/CombatHUD/FF_OxaniumRegular` | FontFace | 유지 |
| `/Game/08_UI/CombatHUD/F_HUDLabel` | `/Game/08_UI/CombatHUD/F_HUDLabel` | Font | 유지 |
| `/Game/08_UI/CombatHUD/F_HUDName` | `/Game/08_UI/CombatHUD/F_HUDName` | Font | 유지 |
| `/Game/08_UI/CombatHUD/T_HUDActionCounter` | `/Game/08_UI/CombatHUD/T_HUDActionCounter` | Texture2D | 유지 |
| `/Game/08_UI/CombatHUD/T_HUDActionCounterAttack` | `/Game/08_UI/CombatHUD/T_HUDActionCounterAttack` | Texture2D | 유지 |
| `/Game/08_UI/CombatHUD/T_HUDActionDodge` | `/Game/08_UI/CombatHUD/T_HUDActionDodge` | Texture2D | 유지 |
| `/Game/08_UI/CombatHUD/T_HUDActionExecution` | `/Game/08_UI/CombatHUD/T_HUDActionExecution` | Texture2D | 유지 |
| `/Game/08_UI/CombatHUD/T_HUDActionExecutionLethal` | `/Game/08_UI/CombatHUD/T_HUDActionExecutionLethal` | Texture2D | 유지 |
| `/Game/08_UI/CombatHUD/T_HUDActionGuard` | `/Game/08_UI/CombatHUD/T_HUDActionGuard` | Texture2D | 유지 |
| `/Game/08_UI/CombatHUD/T_HUDActionGuardBreak` | `/Game/08_UI/CombatHUD/T_HUDActionGuardBreak` | Texture2D | 유지 |
| `/Game/08_UI/CombatHUD/T_HUDActionRush` | `/Game/08_UI/CombatHUD/T_HUDActionRush` | Texture2D | 유지 |
| `/Game/08_UI/CombatHUD/T_HUDActionShieldBreaker` | `/Game/08_UI/CombatHUD/T_HUDActionShieldBreaker` | Texture2D | 유지 |
| `/Game/08_UI/CombatHUD/T_HUDActionShockwave` | `/Game/08_UI/CombatHUD/T_HUDActionShockwave` | Texture2D | 유지 |
| `/Game/08_UI/CombatHUD/T_HUDActionSlash` | `/Game/08_UI/CombatHUD/T_HUDActionSlash` | Texture2D | 유지 |
| `/Game/08_UI/CombatHUD/T_HUDActionTriplet` | `/Game/08_UI/CombatHUD/T_HUDActionTriplet` | Texture2D | 유지 |
| `/Game/08_UI/CombatHUD/T_HUDVial` | `/Game/08_UI/CombatHUD/T_HUDVial` | Texture2D | 유지 |
| `/Game/08_UI/TargetHUD/T_TargetMarkerDot` | `/Game/08_UI/TargetHUD/T_TargetMarkerDot` | Texture2D | 유지 |
| `/Game/08_UI/WBP_TargetHUD` | `/Game/08_UI/TargetHUD/WBP_TargetHUD` | WidgetBlueprint | 이동 |

## 09_DataAsset · 3개

| 이전 패키지 | 현재 패키지 | 종류 | 결과 |
| --- | --- | --- | --- |
| `/Game/09_DataAsset/DA_WeaponTrail_Annihilator` | `/Game/09_DataAsset/Annihilator/WeaponTrail/DA_WeaponTrail_Annihilator` | WeaponTrailDataAsset | 이동 |
| `/Game/09_DataAsset/DA_WeaponTrail_SciFiSword` | `/Game/09_DataAsset/Stellar/WeaponTrail/DA_WeaponTrail_SciFiSword` | WeaponTrailDataAsset | 이동 |
| `/Game/09_DataAsset/DA_WeaponTrail_Sword_Default` | `/Game/09_DataAsset/Shared/WeaponTrail/DA_WeaponTrail_Sword_Default` | WeaponTrailDataAsset | 이동 |

## 99_Environment · 327개

| 이전 패키지 | 현재 패키지 | 종류 | 결과 |
| --- | --- | --- | --- |
| `/Game/99_Environment/Droids/Maps/GM_Droid_Skirmish` | `/Game/99_Environment/Droids/Maps/GM_Droid_Skirmish` | Blueprint | 유지 |
| `/Game/99_Environment/Droids/Maps/L_Droid_Skirmish` | `/Game/99_Environment/Droids/Maps/L_Droid_Skirmish` | World | 유지 |
| `/Game/99_Environment/Materials/M_Object` | `/Game/99_Environment/Materials/M_Object` | Material | 유지 |
| `/Game/99_Environment/Materials/M_Object_Pillar` | `/Game/99_Environment/Materials/MI_Object_Pillar` | MaterialInstanceConstant | 이동 |
| `/Game/99_Environment/Materials/M_Object_Structure` | `/Game/99_Environment/Materials/MI_Object_Structure` | MaterialInstanceConstant | 이동 |
| `/Game/99_Environment/Materials/M_Tiles` | `/Game/99_Environment/Materials/M_Tiles` | Material | 유지 |
| `/Game/99_Environment/Materials/M_Tiles_Black` | `/Game/99_Environment/Materials/MI_Tiles_Black` | MaterialInstanceConstant | 이동 |
| `/Game/99_Environment/Materials/Textures/T_Tiles_M` | `/Game/99_Environment/Materials/Textures/T_Tiles_M` | Texture2D | 유지 |
| `/Game/99_Environment/Materials/Textures/T_Tiles_N` | `/Game/99_Environment/Materials/Textures/T_Tiles_N` | Texture2D | 유지 |
| `/Game/99_Environment/Meshes/Bump_StaticMesh` | `/Game/99_Environment/Meshes/SM_Bump_StaticMesh` | StaticMesh | 이동 |
| `/Game/99_Environment/Meshes/LeftArm_StaticMesh` | `/Game/99_Environment/Meshes/SM_LeftArm_StaticMesh` | StaticMesh | 이동 |
| `/Game/99_Environment/Meshes/Linear_Stair_StaticMesh` | `/Game/99_Environment/Meshes/SM_Linear_Stair_StaticMesh` | StaticMesh | 이동 |
| `/Game/99_Environment/Meshes/Ramp_StaticMesh` | D: 백업 | StaticMesh | D: 보관 후 프로젝트 제거 |
| `/Game/99_Environment/Meshes/RightArm_StaticMesh` | `/Game/99_Environment/Meshes/SM_RightArm_StaticMesh` | StaticMesh | 이동 |
| `/Game/99_Environment/Meshes/Simple_Block_2x2` | D: 백업 | StaticMesh | D: 보관 후 프로젝트 제거 |
| `/Game/99_Environment/Meshes/Simple_Floor_20x20` | `/Game/99_Environment/Meshes/SM_Simple_Floor_20x20` | StaticMesh | 이동 |
| `/Game/99_Environment/Meshes/Simple_Pillar` | `/Game/99_Environment/Meshes/SM_Simple_Pillar` | StaticMesh | 이동 |
| `/Game/99_Environment/Meshes/Simple_Wall` | `/Game/99_Environment/Meshes/SM_Simple_Wall` | StaticMesh | 이동 |
| `/Game/99_Environment/SciFi/Maps/Annihilator/GM_SciFi_Annihilator` | `/Game/99_Environment/SciFi/Maps/Annihilator/GM_SciFi_Annihilator` | Blueprint | 유지 |
| `/Game/99_Environment/SciFi/Maps/Annihilator/L_SciFi_Annihilator` | `/Game/99_Environment/SciFi/Maps/Annihilator/L_SciFi_Annihilator` | World | 유지 |
| `/Game/99_Environment/SciFi/Materials/244__0` | `/Game/99_Environment/SciFi/SourceArt/Materials/244__0` | MaterialInstanceConstant | 이동 |
| `/Game/99_Environment/SciFi/Materials/Black_Material` | `/Game/99_Environment/SciFi/SourceArt/Materials/Black_Material` | MaterialInstanceConstant | 이동 |
| `/Game/99_Environment/SciFi/Materials/Floor_Textur` | `/Game/99_Environment/SciFi/SourceArt/Materials/Floor_Textur` | MaterialInstanceConstant | 이동 |
| `/Game/99_Environment/SciFi/Materials/Floor_Tiling` | `/Game/99_Environment/SciFi/SourceArt/Materials/Floor_Tiling` | MaterialInstanceConstant | 이동 |
| `/Game/99_Environment/SciFi/Materials/Glass` | `/Game/99_Environment/SciFi/SourceArt/Materials/Glass` | MaterialInstanceConstant | 이동 |
| `/Game/99_Environment/SciFi/Materials/Hud_Dekal` | `/Game/99_Environment/SciFi/SourceArt/Materials/Hud_Dekal` | MaterialInstanceConstant | 이동 |
| `/Game/99_Environment/SciFi/Materials/Ligh` | `/Game/99_Environment/SciFi/SourceArt/Materials/Ligh` | MaterialInstanceConstant | 이동 |
| `/Game/99_Environment/SciFi/Materials/Metall` | `/Game/99_Environment/SciFi/SourceArt/Materials/Metall` | MaterialInstanceConstant | 이동 |
| `/Game/99_Environment/SciFi/Materials/Red_Material` | `/Game/99_Environment/SciFi/SourceArt/Materials/Red_Material` | MaterialInstanceConstant | 이동 |
| `/Game/99_Environment/SciFi/Materials/Ruber` | `/Game/99_Environment/SciFi/SourceArt/Materials/Ruber` | MaterialInstanceConstant | 이동 |
| `/Game/99_Environment/SciFi/Materials/Textures/sci_fi_scene_for_renders_quantum_texture_0` | `/Game/99_Environment/SciFi/SourceArt/Materials/Textures/sci_fi_scene_for_renders_quantum_texture_0` | Texture2D | 이동 |
| `/Game/99_Environment/SciFi/Materials/Textures/sci_fi_scene_for_renders_quantum_texture_1` | `/Game/99_Environment/SciFi/SourceArt/Materials/Textures/sci_fi_scene_for_renders_quantum_texture_1` | Texture2D | 이동 |
| `/Game/99_Environment/SciFi/Materials/White_Material` | `/Game/99_Environment/SciFi/SourceArt/Materials/White_Material` | MaterialInstanceConstant | 이동 |
| `/Game/99_Environment/SciFi/Meshes/100_White_Material_0` | `/Game/99_Environment/SciFi/SourceArt/Meshes/100_White_Material_0` | StaticMesh | 이동 |
| `/Game/99_Environment/SciFi/Meshes/101_Black_Material_0` | `/Game/99_Environment/SciFi/SourceArt/Meshes/101_Black_Material_0` | StaticMesh | 이동 |
| `/Game/99_Environment/SciFi/Meshes/102_Metall_0` | `/Game/99_Environment/SciFi/SourceArt/Meshes/102_Metall_0` | StaticMesh | 이동 |
| `/Game/99_Environment/SciFi/Meshes/103_White_Material_0` | `/Game/99_Environment/SciFi/SourceArt/Meshes/103_White_Material_0` | StaticMesh | 이동 |
| `/Game/99_Environment/SciFi/Meshes/104_Black_Material_0` | `/Game/99_Environment/SciFi/SourceArt/Meshes/104_Black_Material_0` | StaticMesh | 이동 |
| `/Game/99_Environment/SciFi/Meshes/105_Black_Material_0` | `/Game/99_Environment/SciFi/SourceArt/Meshes/105_Black_Material_0` | StaticMesh | 이동 |
| `/Game/99_Environment/SciFi/Meshes/106_White_Material_0` | `/Game/99_Environment/SciFi/SourceArt/Meshes/106_White_Material_0` | StaticMesh | 이동 |
| `/Game/99_Environment/SciFi/Meshes/10_Floor_Tiling_0` | `/Game/99_Environment/SciFi/SourceArt/Meshes/10_Floor_Tiling_0` | StaticMesh | 이동 |
| `/Game/99_Environment/SciFi/Meshes/112_Black_Material_0` | `/Game/99_Environment/SciFi/SourceArt/Meshes/112_Black_Material_0` | StaticMesh | 이동 |
| `/Game/99_Environment/SciFi/Meshes/113_White_Material_0` | `/Game/99_Environment/SciFi/SourceArt/Meshes/113_White_Material_0` | StaticMesh | 이동 |
| `/Game/99_Environment/SciFi/Meshes/114_Black_Material_0` | `/Game/99_Environment/SciFi/SourceArt/Meshes/114_Black_Material_0` | StaticMesh | 이동 |
| `/Game/99_Environment/SciFi/Meshes/115_White_Material_0` | `/Game/99_Environment/SciFi/SourceArt/Meshes/115_White_Material_0` | StaticMesh | 이동 |
| `/Game/99_Environment/SciFi/Meshes/116_Metall_0` | `/Game/99_Environment/SciFi/SourceArt/Meshes/116_Metall_0` | StaticMesh | 이동 |
| `/Game/99_Environment/SciFi/Meshes/117_Ruber_0` | `/Game/99_Environment/SciFi/SourceArt/Meshes/117_Ruber_0` | StaticMesh | 이동 |
| `/Game/99_Environment/SciFi/Meshes/118_Black_Material_0` | `/Game/99_Environment/SciFi/SourceArt/Meshes/118_Black_Material_0` | StaticMesh | 이동 |
| `/Game/99_Environment/SciFi/Meshes/119_Black_Material_0` | `/Game/99_Environment/SciFi/SourceArt/Meshes/119_Black_Material_0` | StaticMesh | 이동 |
| `/Game/99_Environment/SciFi/Meshes/11_White_Material_0` | `/Game/99_Environment/SciFi/SourceArt/Meshes/11_White_Material_0` | StaticMesh | 이동 |
| `/Game/99_Environment/SciFi/Meshes/120_Ligh_0` | `/Game/99_Environment/SciFi/SourceArt/Meshes/120_Ligh_0` | StaticMesh | 이동 |
| `/Game/99_Environment/SciFi/Meshes/121_Black_Material_0` | `/Game/99_Environment/SciFi/SourceArt/Meshes/121_Black_Material_0` | StaticMesh | 이동 |
| `/Game/99_Environment/SciFi/Meshes/122_Black_Material_0` | `/Game/99_Environment/SciFi/SourceArt/Meshes/122_Black_Material_0` | StaticMesh | 이동 |
| `/Game/99_Environment/SciFi/Meshes/123_Ruber_0` | `/Game/99_Environment/SciFi/SourceArt/Meshes/123_Ruber_0` | StaticMesh | 이동 |
| `/Game/99_Environment/SciFi/Meshes/124_White_Material_0` | `/Game/99_Environment/SciFi/SourceArt/Meshes/124_White_Material_0` | StaticMesh | 이동 |
| `/Game/99_Environment/SciFi/Meshes/124_White_Material_01` | `/Game/99_Environment/SciFi/SourceArt/Meshes/124_White_Material_01` | StaticMesh | 이동 |
| `/Game/99_Environment/SciFi/Meshes/125_Black_Material_0` | `/Game/99_Environment/SciFi/SourceArt/Meshes/125_Black_Material_0` | StaticMesh | 이동 |
| `/Game/99_Environment/SciFi/Meshes/126_Ligh_0` | `/Game/99_Environment/SciFi/SourceArt/Meshes/126_Ligh_0` | StaticMesh | 이동 |
| `/Game/99_Environment/SciFi/Meshes/127_Metall_0` | `/Game/99_Environment/SciFi/SourceArt/Meshes/127_Metall_0` | StaticMesh | 이동 |
| `/Game/99_Environment/SciFi/Meshes/128_Black_Material_0` | `/Game/99_Environment/SciFi/SourceArt/Meshes/128_Black_Material_0` | StaticMesh | 이동 |
| `/Game/99_Environment/SciFi/Meshes/129_White_Material_0` | `/Game/99_Environment/SciFi/SourceArt/Meshes/129_White_Material_0` | StaticMesh | 이동 |
| `/Game/99_Environment/SciFi/Meshes/12_Black_Material_0` | `/Game/99_Environment/SciFi/SourceArt/Meshes/12_Black_Material_0` | StaticMesh | 이동 |
| `/Game/99_Environment/SciFi/Meshes/130_Ruber_0` | `/Game/99_Environment/SciFi/SourceArt/Meshes/130_Ruber_0` | StaticMesh | 이동 |
| `/Game/99_Environment/SciFi/Meshes/131_Metall_0` | `/Game/99_Environment/SciFi/SourceArt/Meshes/131_Metall_0` | StaticMesh | 이동 |
| `/Game/99_Environment/SciFi/Meshes/132_Black_Material_0` | `/Game/99_Environment/SciFi/SourceArt/Meshes/132_Black_Material_0` | StaticMesh | 이동 |
| `/Game/99_Environment/SciFi/Meshes/133_Metall_0` | `/Game/99_Environment/SciFi/SourceArt/Meshes/133_Metall_0` | StaticMesh | 이동 |
| `/Game/99_Environment/SciFi/Meshes/136_Black_Material_0` | `/Game/99_Environment/SciFi/SourceArt/Meshes/136_Black_Material_0` | StaticMesh | 이동 |
| `/Game/99_Environment/SciFi/Meshes/137_Black_Material_0` | `/Game/99_Environment/SciFi/SourceArt/Meshes/137_Black_Material_0` | StaticMesh | 이동 |
| `/Game/99_Environment/SciFi/Meshes/138_White_Material_0` | `/Game/99_Environment/SciFi/SourceArt/Meshes/138_White_Material_0` | StaticMesh | 이동 |
| `/Game/99_Environment/SciFi/Meshes/139_Black_Material_0` | `/Game/99_Environment/SciFi/SourceArt/Meshes/139_Black_Material_0` | StaticMesh | 이동 |
| `/Game/99_Environment/SciFi/Meshes/140_Black_Material_0` | `/Game/99_Environment/SciFi/SourceArt/Meshes/140_Black_Material_0` | StaticMesh | 이동 |
| `/Game/99_Environment/SciFi/Meshes/141_White_Material_0` | `/Game/99_Environment/SciFi/SourceArt/Meshes/141_White_Material_0` | StaticMesh | 이동 |
| `/Game/99_Environment/SciFi/Meshes/142_Black_Material_0` | `/Game/99_Environment/SciFi/SourceArt/Meshes/142_Black_Material_0` | StaticMesh | 이동 |
| `/Game/99_Environment/SciFi/Meshes/143_White_Material_0` | `/Game/99_Environment/SciFi/SourceArt/Meshes/143_White_Material_0` | StaticMesh | 이동 |
| `/Game/99_Environment/SciFi/Meshes/144_Black_Material_0` | `/Game/99_Environment/SciFi/SourceArt/Meshes/144_Black_Material_0` | StaticMesh | 이동 |
| `/Game/99_Environment/SciFi/Meshes/146_Metall_0` | `/Game/99_Environment/SciFi/SourceArt/Meshes/146_Metall_0` | StaticMesh | 이동 |
| `/Game/99_Environment/SciFi/Meshes/147_Black_Material_0` | `/Game/99_Environment/SciFi/SourceArt/Meshes/147_Black_Material_0` | StaticMesh | 이동 |
| `/Game/99_Environment/SciFi/Meshes/148_White_Material_0` | `/Game/99_Environment/SciFi/SourceArt/Meshes/148_White_Material_0` | StaticMesh | 이동 |
| `/Game/99_Environment/SciFi/Meshes/149_Black_Material_0` | `/Game/99_Environment/SciFi/SourceArt/Meshes/149_Black_Material_0` | StaticMesh | 이동 |
| `/Game/99_Environment/SciFi/Meshes/14_White_Material_0` | `/Game/99_Environment/SciFi/SourceArt/Meshes/14_White_Material_0` | StaticMesh | 이동 |
| `/Game/99_Environment/SciFi/Meshes/151_White_Material_0` | `/Game/99_Environment/SciFi/SourceArt/Meshes/151_White_Material_0` | StaticMesh | 이동 |
| `/Game/99_Environment/SciFi/Meshes/152_White_Material_0` | `/Game/99_Environment/SciFi/SourceArt/Meshes/152_White_Material_0` | StaticMesh | 이동 |
| `/Game/99_Environment/SciFi/Meshes/153_Ligh_0` | `/Game/99_Environment/SciFi/SourceArt/Meshes/153_Ligh_0` | StaticMesh | 이동 |
| `/Game/99_Environment/SciFi/Meshes/154_Ligh_0` | `/Game/99_Environment/SciFi/SourceArt/Meshes/154_Ligh_0` | StaticMesh | 이동 |
| `/Game/99_Environment/SciFi/Meshes/155_White_Material_0` | `/Game/99_Environment/SciFi/SourceArt/Meshes/155_White_Material_0` | StaticMesh | 이동 |
| `/Game/99_Environment/SciFi/Meshes/156_Floor_Textur_0` | `/Game/99_Environment/SciFi/SourceArt/Meshes/156_Floor_Textur_0` | StaticMesh | 이동 |
| `/Game/99_Environment/SciFi/Meshes/157_Floor_Textur_0` | `/Game/99_Environment/SciFi/SourceArt/Meshes/157_Floor_Textur_0` | StaticMesh | 이동 |
| `/Game/99_Environment/SciFi/Meshes/158_Ruber_0` | `/Game/99_Environment/SciFi/SourceArt/Meshes/158_Ruber_0` | StaticMesh | 이동 |
| `/Game/99_Environment/SciFi/Meshes/159_Black_Material_0` | `/Game/99_Environment/SciFi/SourceArt/Meshes/159_Black_Material_0` | StaticMesh | 이동 |
| `/Game/99_Environment/SciFi/Meshes/15_Black_Material_0` | `/Game/99_Environment/SciFi/SourceArt/Meshes/15_Black_Material_0` | StaticMesh | 이동 |
| `/Game/99_Environment/SciFi/Meshes/160_Black_Material_0` | `/Game/99_Environment/SciFi/SourceArt/Meshes/160_Black_Material_0` | StaticMesh | 이동 |
| `/Game/99_Environment/SciFi/Meshes/161_Metall_0` | `/Game/99_Environment/SciFi/SourceArt/Meshes/161_Metall_0` | StaticMesh | 이동 |
| `/Game/99_Environment/SciFi/Meshes/162_White_Material_0` | `/Game/99_Environment/SciFi/SourceArt/Meshes/162_White_Material_0` | StaticMesh | 이동 |
| `/Game/99_Environment/SciFi/Meshes/163_Black_Material_0` | `/Game/99_Environment/SciFi/SourceArt/Meshes/163_Black_Material_0` | StaticMesh | 이동 |
| `/Game/99_Environment/SciFi/Meshes/164_White_Material_0` | `/Game/99_Environment/SciFi/SourceArt/Meshes/164_White_Material_0` | StaticMesh | 이동 |
| `/Game/99_Environment/SciFi/Meshes/165_Black_Material_0` | `/Game/99_Environment/SciFi/SourceArt/Meshes/165_Black_Material_0` | StaticMesh | 이동 |
| `/Game/99_Environment/SciFi/Meshes/166_Ligh_0` | `/Game/99_Environment/SciFi/SourceArt/Meshes/166_Ligh_0` | StaticMesh | 이동 |
| `/Game/99_Environment/SciFi/Meshes/167_Black_Material_0` | `/Game/99_Environment/SciFi/SourceArt/Meshes/167_Black_Material_0` | StaticMesh | 이동 |
| `/Game/99_Environment/SciFi/Meshes/168_Metall_0` | `/Game/99_Environment/SciFi/SourceArt/Meshes/168_Metall_0` | StaticMesh | 이동 |
| `/Game/99_Environment/SciFi/Meshes/169_Ruber_0` | `/Game/99_Environment/SciFi/SourceArt/Meshes/169_Ruber_0` | StaticMesh | 이동 |
| `/Game/99_Environment/SciFi/Meshes/169_Ruber_01` | `/Game/99_Environment/SciFi/SourceArt/Meshes/169_Ruber_01` | StaticMesh | 이동 |
| `/Game/99_Environment/SciFi/Meshes/16_Black_Material_0` | `/Game/99_Environment/SciFi/SourceArt/Meshes/16_Black_Material_0` | StaticMesh | 이동 |
| `/Game/99_Environment/SciFi/Meshes/170_White_Material_0` | `/Game/99_Environment/SciFi/SourceArt/Meshes/170_White_Material_0` | StaticMesh | 이동 |
| `/Game/99_Environment/SciFi/Meshes/171_Black_Material_0` | `/Game/99_Environment/SciFi/SourceArt/Meshes/171_Black_Material_0` | StaticMesh | 이동 |
| `/Game/99_Environment/SciFi/Meshes/172_White_Material_0` | `/Game/99_Environment/SciFi/SourceArt/Meshes/172_White_Material_0` | StaticMesh | 이동 |
| `/Game/99_Environment/SciFi/Meshes/173_Black_Material_0` | `/Game/99_Environment/SciFi/SourceArt/Meshes/173_Black_Material_0` | StaticMesh | 이동 |
| `/Game/99_Environment/SciFi/Meshes/174_White_Material_0` | `/Game/99_Environment/SciFi/SourceArt/Meshes/174_White_Material_0` | StaticMesh | 이동 |
| `/Game/99_Environment/SciFi/Meshes/175_Ruber_0` | `/Game/99_Environment/SciFi/SourceArt/Meshes/175_Ruber_0` | StaticMesh | 이동 |
| `/Game/99_Environment/SciFi/Meshes/176_Metall_0` | `/Game/99_Environment/SciFi/SourceArt/Meshes/176_Metall_0` | StaticMesh | 이동 |
| `/Game/99_Environment/SciFi/Meshes/177_Black_Material_0` | `/Game/99_Environment/SciFi/SourceArt/Meshes/177_Black_Material_0` | StaticMesh | 이동 |
| `/Game/99_Environment/SciFi/Meshes/178_Metall_0` | `/Game/99_Environment/SciFi/SourceArt/Meshes/178_Metall_0` | StaticMesh | 이동 |
| `/Game/99_Environment/SciFi/Meshes/179_Black_Material_0` | `/Game/99_Environment/SciFi/SourceArt/Meshes/179_Black_Material_0` | StaticMesh | 이동 |
| `/Game/99_Environment/SciFi/Meshes/17_Metall_0` | `/Game/99_Environment/SciFi/SourceArt/Meshes/17_Metall_0` | StaticMesh | 이동 |
| `/Game/99_Environment/SciFi/Meshes/180_Black_Material_0` | `/Game/99_Environment/SciFi/SourceArt/Meshes/180_Black_Material_0` | StaticMesh | 이동 |
| `/Game/99_Environment/SciFi/Meshes/181_Black_Material_0` | `/Game/99_Environment/SciFi/SourceArt/Meshes/181_Black_Material_0` | StaticMesh | 이동 |
| `/Game/99_Environment/SciFi/Meshes/182_White_Material_0` | `/Game/99_Environment/SciFi/SourceArt/Meshes/182_White_Material_0` | StaticMesh | 이동 |
| `/Game/99_Environment/SciFi/Meshes/183_Black_Material_0` | `/Game/99_Environment/SciFi/SourceArt/Meshes/183_Black_Material_0` | StaticMesh | 이동 |
| `/Game/99_Environment/SciFi/Meshes/184_White_Material_0` | `/Game/99_Environment/SciFi/SourceArt/Meshes/184_White_Material_0` | StaticMesh | 이동 |
| `/Game/99_Environment/SciFi/Meshes/185_Black_Material_0` | `/Game/99_Environment/SciFi/SourceArt/Meshes/185_Black_Material_0` | StaticMesh | 이동 |
| `/Game/99_Environment/SciFi/Meshes/186_White_Material_0` | `/Game/99_Environment/SciFi/SourceArt/Meshes/186_White_Material_0` | StaticMesh | 이동 |
| `/Game/99_Environment/SciFi/Meshes/187_Black_Material_0` | `/Game/99_Environment/SciFi/SourceArt/Meshes/187_Black_Material_0` | StaticMesh | 이동 |
| `/Game/99_Environment/SciFi/Meshes/189_Black_Material_0` | `/Game/99_Environment/SciFi/SourceArt/Meshes/189_Black_Material_0` | StaticMesh | 이동 |
| `/Game/99_Environment/SciFi/Meshes/18_White_Material_0` | `/Game/99_Environment/SciFi/SourceArt/Meshes/18_White_Material_0` | StaticMesh | 이동 |
| `/Game/99_Environment/SciFi/Meshes/190_White_Material_0` | `/Game/99_Environment/SciFi/SourceArt/Meshes/190_White_Material_0` | StaticMesh | 이동 |
| `/Game/99_Environment/SciFi/Meshes/191_White_Material_0` | `/Game/99_Environment/SciFi/SourceArt/Meshes/191_White_Material_0` | StaticMesh | 이동 |
| `/Game/99_Environment/SciFi/Meshes/192_Black_Material_0` | `/Game/99_Environment/SciFi/SourceArt/Meshes/192_Black_Material_0` | StaticMesh | 이동 |
| `/Game/99_Environment/SciFi/Meshes/194_Ruber_0` | `/Game/99_Environment/SciFi/SourceArt/Meshes/194_Ruber_0` | StaticMesh | 이동 |
| `/Game/99_Environment/SciFi/Meshes/195_White_Material_0` | `/Game/99_Environment/SciFi/SourceArt/Meshes/195_White_Material_0` | StaticMesh | 이동 |
| `/Game/99_Environment/SciFi/Meshes/196_White_Material_0` | `/Game/99_Environment/SciFi/SourceArt/Meshes/196_White_Material_0` | StaticMesh | 이동 |
| `/Game/99_Environment/SciFi/Meshes/197_White_Material_0` | `/Game/99_Environment/SciFi/SourceArt/Meshes/197_White_Material_0` | StaticMesh | 이동 |
| `/Game/99_Environment/SciFi/Meshes/198_Black_Material_0` | `/Game/99_Environment/SciFi/SourceArt/Meshes/198_Black_Material_0` | StaticMesh | 이동 |
| `/Game/99_Environment/SciFi/Meshes/199_Black_Material_0` | `/Game/99_Environment/SciFi/SourceArt/Meshes/199_Black_Material_0` | StaticMesh | 이동 |
| `/Game/99_Environment/SciFi/Meshes/19_Red_Material_0` | `/Game/99_Environment/SciFi/SourceArt/Meshes/19_Red_Material_0` | StaticMesh | 이동 |
| `/Game/99_Environment/SciFi/Meshes/1_Metall_0` | `/Game/99_Environment/SciFi/SourceArt/Meshes/1_Metall_0` | StaticMesh | 이동 |
| `/Game/99_Environment/SciFi/Meshes/200_Black_Material_0` | `/Game/99_Environment/SciFi/SourceArt/Meshes/200_Black_Material_0` | StaticMesh | 이동 |
| `/Game/99_Environment/SciFi/Meshes/201_White_Material_0` | `/Game/99_Environment/SciFi/SourceArt/Meshes/201_White_Material_0` | StaticMesh | 이동 |
| `/Game/99_Environment/SciFi/Meshes/202_Black_Material_0` | `/Game/99_Environment/SciFi/SourceArt/Meshes/202_Black_Material_0` | StaticMesh | 이동 |
| `/Game/99_Environment/SciFi/Meshes/203_White_Material_0` | `/Game/99_Environment/SciFi/SourceArt/Meshes/203_White_Material_0` | StaticMesh | 이동 |
| `/Game/99_Environment/SciFi/Meshes/204_Ruber_0` | `/Game/99_Environment/SciFi/SourceArt/Meshes/204_Ruber_0` | StaticMesh | 이동 |
| `/Game/99_Environment/SciFi/Meshes/205_Metall_0` | `/Game/99_Environment/SciFi/SourceArt/Meshes/205_Metall_0` | StaticMesh | 이동 |
| `/Game/99_Environment/SciFi/Meshes/206_Black_Material_0` | `/Game/99_Environment/SciFi/SourceArt/Meshes/206_Black_Material_0` | StaticMesh | 이동 |
| `/Game/99_Environment/SciFi/Meshes/208_Black_Material_0` | `/Game/99_Environment/SciFi/SourceArt/Meshes/208_Black_Material_0` | StaticMesh | 이동 |
| `/Game/99_Environment/SciFi/Meshes/209_Black_Material_0` | `/Game/99_Environment/SciFi/SourceArt/Meshes/209_Black_Material_0` | StaticMesh | 이동 |
| `/Game/99_Environment/SciFi/Meshes/20_Ruber_0` | `/Game/99_Environment/SciFi/SourceArt/Meshes/20_Ruber_0` | StaticMesh | 이동 |
| `/Game/99_Environment/SciFi/Meshes/210_White_Material_0` | `/Game/99_Environment/SciFi/SourceArt/Meshes/210_White_Material_0` | StaticMesh | 이동 |
| `/Game/99_Environment/SciFi/Meshes/211_Black_Material_0` | `/Game/99_Environment/SciFi/SourceArt/Meshes/211_Black_Material_0` | StaticMesh | 이동 |
| `/Game/99_Environment/SciFi/Meshes/212_White_Material_0` | `/Game/99_Environment/SciFi/SourceArt/Meshes/212_White_Material_0` | StaticMesh | 이동 |
| `/Game/99_Environment/SciFi/Meshes/213_Black_Material_0` | `/Game/99_Environment/SciFi/SourceArt/Meshes/213_Black_Material_0` | StaticMesh | 이동 |
| `/Game/99_Environment/SciFi/Meshes/214_White_Material_0` | `/Game/99_Environment/SciFi/SourceArt/Meshes/214_White_Material_0` | StaticMesh | 이동 |
| `/Game/99_Environment/SciFi/Meshes/215_White_Material_0` | `/Game/99_Environment/SciFi/SourceArt/Meshes/215_White_Material_0` | StaticMesh | 이동 |
| `/Game/99_Environment/SciFi/Meshes/216_Metall_0` | `/Game/99_Environment/SciFi/SourceArt/Meshes/216_Metall_0` | StaticMesh | 이동 |
| `/Game/99_Environment/SciFi/Meshes/217_Black_Material_0` | `/Game/99_Environment/SciFi/SourceArt/Meshes/217_Black_Material_0` | StaticMesh | 이동 |
| `/Game/99_Environment/SciFi/Meshes/218_Black_Material_0` | `/Game/99_Environment/SciFi/SourceArt/Meshes/218_Black_Material_0` | StaticMesh | 이동 |
| `/Game/99_Environment/SciFi/Meshes/219_Black_Material_0` | `/Game/99_Environment/SciFi/SourceArt/Meshes/219_Black_Material_0` | StaticMesh | 이동 |
| `/Game/99_Environment/SciFi/Meshes/21_Black_Material_0` | `/Game/99_Environment/SciFi/SourceArt/Meshes/21_Black_Material_0` | StaticMesh | 이동 |
| `/Game/99_Environment/SciFi/Meshes/220_Black_Material_0` | `/Game/99_Environment/SciFi/SourceArt/Meshes/220_Black_Material_0` | StaticMesh | 이동 |
| `/Game/99_Environment/SciFi/Meshes/221_Ruber_0` | `/Game/99_Environment/SciFi/SourceArt/Meshes/221_Ruber_0` | StaticMesh | 이동 |
| `/Game/99_Environment/SciFi/Meshes/222_Black_Material_0` | `/Game/99_Environment/SciFi/SourceArt/Meshes/222_Black_Material_0` | StaticMesh | 이동 |
| `/Game/99_Environment/SciFi/Meshes/223_Black_Material_0` | `/Game/99_Environment/SciFi/SourceArt/Meshes/223_Black_Material_0` | StaticMesh | 이동 |
| `/Game/99_Environment/SciFi/Meshes/224_White_Material_0` | `/Game/99_Environment/SciFi/SourceArt/Meshes/224_White_Material_0` | StaticMesh | 이동 |
| `/Game/99_Environment/SciFi/Meshes/225_Black_Material_0` | `/Game/99_Environment/SciFi/SourceArt/Meshes/225_Black_Material_0` | StaticMesh | 이동 |
| `/Game/99_Environment/SciFi/Meshes/226_Black_Material_0` | `/Game/99_Environment/SciFi/SourceArt/Meshes/226_Black_Material_0` | StaticMesh | 이동 |
| `/Game/99_Environment/SciFi/Meshes/227_Black_Material_0` | `/Game/99_Environment/SciFi/SourceArt/Meshes/227_Black_Material_0` | StaticMesh | 이동 |
| `/Game/99_Environment/SciFi/Meshes/228_Black_Material_0` | `/Game/99_Environment/SciFi/SourceArt/Meshes/228_Black_Material_0` | StaticMesh | 이동 |
| `/Game/99_Environment/SciFi/Meshes/229_White_Material_0` | `/Game/99_Environment/SciFi/SourceArt/Meshes/229_White_Material_0` | StaticMesh | 이동 |
| `/Game/99_Environment/SciFi/Meshes/22_White_Material_0` | `/Game/99_Environment/SciFi/SourceArt/Meshes/22_White_Material_0` | StaticMesh | 이동 |
| `/Game/99_Environment/SciFi/Meshes/230_White_Material_0` | `/Game/99_Environment/SciFi/SourceArt/Meshes/230_White_Material_0` | StaticMesh | 이동 |
| `/Game/99_Environment/SciFi/Meshes/231_White_Material_0` | `/Game/99_Environment/SciFi/SourceArt/Meshes/231_White_Material_0` | StaticMesh | 이동 |
| `/Game/99_Environment/SciFi/Meshes/232_Black_Material_0` | `/Game/99_Environment/SciFi/SourceArt/Meshes/232_Black_Material_0` | StaticMesh | 이동 |
| `/Game/99_Environment/SciFi/Meshes/233_Metall_0` | `/Game/99_Environment/SciFi/SourceArt/Meshes/233_Metall_0` | StaticMesh | 이동 |
| `/Game/99_Environment/SciFi/Meshes/234_White_Material_0` | `/Game/99_Environment/SciFi/SourceArt/Meshes/234_White_Material_0` | StaticMesh | 이동 |
| `/Game/99_Environment/SciFi/Meshes/235_Black_Material_0` | `/Game/99_Environment/SciFi/SourceArt/Meshes/235_Black_Material_0` | StaticMesh | 이동 |
| `/Game/99_Environment/SciFi/Meshes/236__0` | `/Game/99_Environment/SciFi/SourceArt/Meshes/236__0` | StaticMesh | 이동 |
| `/Game/99_Environment/SciFi/Meshes/237_Black_Material_0` | `/Game/99_Environment/SciFi/SourceArt/Meshes/237_Black_Material_0` | StaticMesh | 이동 |
| `/Game/99_Environment/SciFi/Meshes/238_Black_Material_0` | `/Game/99_Environment/SciFi/SourceArt/Meshes/238_Black_Material_0` | StaticMesh | 이동 |
| `/Game/99_Environment/SciFi/Meshes/239_White_Material_0` | `/Game/99_Environment/SciFi/SourceArt/Meshes/239_White_Material_0` | StaticMesh | 이동 |
| `/Game/99_Environment/SciFi/Meshes/23_White_Material_0` | `/Game/99_Environment/SciFi/SourceArt/Meshes/23_White_Material_0` | StaticMesh | 이동 |
| `/Game/99_Environment/SciFi/Meshes/241_White_Material_0` | `/Game/99_Environment/SciFi/SourceArt/Meshes/241_White_Material_0` | StaticMesh | 이동 |
| `/Game/99_Environment/SciFi/Meshes/242_Black_Material_0` | `/Game/99_Environment/SciFi/SourceArt/Meshes/242_Black_Material_0` | StaticMesh | 이동 |
| `/Game/99_Environment/SciFi/Meshes/243_Black_Material_0` | `/Game/99_Environment/SciFi/SourceArt/Meshes/243_Black_Material_0` | StaticMesh | 이동 |
| `/Game/99_Environment/SciFi/Meshes/244__01` | `/Game/99_Environment/SciFi/SourceArt/Meshes/244__01` | StaticMesh | 이동 |
| `/Game/99_Environment/SciFi/Meshes/245_White_Material_0` | `/Game/99_Environment/SciFi/SourceArt/Meshes/245_White_Material_0` | StaticMesh | 이동 |
| `/Game/99_Environment/SciFi/Meshes/246_Black_Material_0` | `/Game/99_Environment/SciFi/SourceArt/Meshes/246_Black_Material_0` | StaticMesh | 이동 |
| `/Game/99_Environment/SciFi/Meshes/247_Black_Material_0` | `/Game/99_Environment/SciFi/SourceArt/Meshes/247_Black_Material_0` | StaticMesh | 이동 |
| `/Game/99_Environment/SciFi/Meshes/248_Metall_0` | `/Game/99_Environment/SciFi/SourceArt/Meshes/248_Metall_0` | StaticMesh | 이동 |
| `/Game/99_Environment/SciFi/Meshes/249_Ligh_0` | `/Game/99_Environment/SciFi/SourceArt/Meshes/249_Ligh_0` | StaticMesh | 이동 |
| `/Game/99_Environment/SciFi/Meshes/24_Metall_0` | `/Game/99_Environment/SciFi/SourceArt/Meshes/24_Metall_0` | StaticMesh | 이동 |
| `/Game/99_Environment/SciFi/Meshes/250_White_Material_0` | `/Game/99_Environment/SciFi/SourceArt/Meshes/250_White_Material_0` | StaticMesh | 이동 |
| `/Game/99_Environment/SciFi/Meshes/251_White_Material_0` | `/Game/99_Environment/SciFi/SourceArt/Meshes/251_White_Material_0` | StaticMesh | 이동 |
| `/Game/99_Environment/SciFi/Meshes/253_White_Material_0` | `/Game/99_Environment/SciFi/SourceArt/Meshes/253_White_Material_0` | StaticMesh | 이동 |
| `/Game/99_Environment/SciFi/Meshes/254_Black_Material_0` | `/Game/99_Environment/SciFi/SourceArt/Meshes/254_Black_Material_0` | StaticMesh | 이동 |
| `/Game/99_Environment/SciFi/Meshes/255_White_Material_0` | `/Game/99_Environment/SciFi/SourceArt/Meshes/255_White_Material_0` | StaticMesh | 이동 |
| `/Game/99_Environment/SciFi/Meshes/256_Black_Material_0` | `/Game/99_Environment/SciFi/SourceArt/Meshes/256_Black_Material_0` | StaticMesh | 이동 |
| `/Game/99_Environment/SciFi/Meshes/257_White_Material_0` | `/Game/99_Environment/SciFi/SourceArt/Meshes/257_White_Material_0` | StaticMesh | 이동 |
| `/Game/99_Environment/SciFi/Meshes/258_Metall_0` | `/Game/99_Environment/SciFi/SourceArt/Meshes/258_Metall_0` | StaticMesh | 이동 |
| `/Game/99_Environment/SciFi/Meshes/259_Metall_0` | `/Game/99_Environment/SciFi/SourceArt/Meshes/259_Metall_0` | StaticMesh | 이동 |
| `/Game/99_Environment/SciFi/Meshes/25_Black_Material_0` | `/Game/99_Environment/SciFi/SourceArt/Meshes/25_Black_Material_0` | StaticMesh | 이동 |
| `/Game/99_Environment/SciFi/Meshes/260_Black_Material_0` | `/Game/99_Environment/SciFi/SourceArt/Meshes/260_Black_Material_0` | StaticMesh | 이동 |
| `/Game/99_Environment/SciFi/Meshes/261_White_Material_0` | `/Game/99_Environment/SciFi/SourceArt/Meshes/261_White_Material_0` | StaticMesh | 이동 |
| `/Game/99_Environment/SciFi/Meshes/262_Black_Material_0` | `/Game/99_Environment/SciFi/SourceArt/Meshes/262_Black_Material_0` | StaticMesh | 이동 |
| `/Game/99_Environment/SciFi/Meshes/263_White_Material_0` | `/Game/99_Environment/SciFi/SourceArt/Meshes/263_White_Material_0` | StaticMesh | 이동 |
| `/Game/99_Environment/SciFi/Meshes/264_Black_Material_0` | `/Game/99_Environment/SciFi/SourceArt/Meshes/264_Black_Material_0` | StaticMesh | 이동 |
| `/Game/99_Environment/SciFi/Meshes/265_Black_Material_0` | `/Game/99_Environment/SciFi/SourceArt/Meshes/265_Black_Material_0` | StaticMesh | 이동 |
| `/Game/99_Environment/SciFi/Meshes/266_Ligh_0` | `/Game/99_Environment/SciFi/SourceArt/Meshes/266_Ligh_0` | StaticMesh | 이동 |
| `/Game/99_Environment/SciFi/Meshes/267_Metall_0` | `/Game/99_Environment/SciFi/SourceArt/Meshes/267_Metall_0` | StaticMesh | 이동 |
| `/Game/99_Environment/SciFi/Meshes/268_Black_Material_0` | `/Game/99_Environment/SciFi/SourceArt/Meshes/268_Black_Material_0` | StaticMesh | 이동 |
| `/Game/99_Environment/SciFi/Meshes/269_Black_Material_0` | `/Game/99_Environment/SciFi/SourceArt/Meshes/269_Black_Material_0` | StaticMesh | 이동 |
| `/Game/99_Environment/SciFi/Meshes/26_Black_Material_0` | `/Game/99_Environment/SciFi/SourceArt/Meshes/26_Black_Material_0` | StaticMesh | 이동 |
| `/Game/99_Environment/SciFi/Meshes/270_Black_Material_0` | `/Game/99_Environment/SciFi/SourceArt/Meshes/270_Black_Material_0` | StaticMesh | 이동 |
| `/Game/99_Environment/SciFi/Meshes/271_Floor_Textur_0` | `/Game/99_Environment/SciFi/SourceArt/Meshes/271_Floor_Textur_0` | StaticMesh | 이동 |
| `/Game/99_Environment/SciFi/Meshes/272_Floor_Textur_0` | `/Game/99_Environment/SciFi/SourceArt/Meshes/272_Floor_Textur_0` | StaticMesh | 이동 |
| `/Game/99_Environment/SciFi/Meshes/273_Black_Material_0` | `/Game/99_Environment/SciFi/SourceArt/Meshes/273_Black_Material_0` | StaticMesh | 이동 |
| `/Game/99_Environment/SciFi/Meshes/274_White_Material_0` | `/Game/99_Environment/SciFi/SourceArt/Meshes/274_White_Material_0` | StaticMesh | 이동 |
| `/Game/99_Environment/SciFi/Meshes/275_Black_Material_0` | `/Game/99_Environment/SciFi/SourceArt/Meshes/275_Black_Material_0` | StaticMesh | 이동 |
| `/Game/99_Environment/SciFi/Meshes/276_Black_Material_0` | `/Game/99_Environment/SciFi/SourceArt/Meshes/276_Black_Material_0` | StaticMesh | 이동 |
| `/Game/99_Environment/SciFi/Meshes/277_Black_Material_0` | `/Game/99_Environment/SciFi/SourceArt/Meshes/277_Black_Material_0` | StaticMesh | 이동 |
| `/Game/99_Environment/SciFi/Meshes/277_White_Material_0` | `/Game/99_Environment/SciFi/SourceArt/Meshes/277_White_Material_0` | StaticMesh | 이동 |
| `/Game/99_Environment/SciFi/Meshes/27_Ligh_0` | `/Game/99_Environment/SciFi/SourceArt/Meshes/27_Ligh_0` | StaticMesh | 이동 |
| `/Game/99_Environment/SciFi/Meshes/288_Black_Material_0` | `/Game/99_Environment/SciFi/SourceArt/Meshes/288_Black_Material_0` | StaticMesh | 이동 |
| `/Game/99_Environment/SciFi/Meshes/288_White_Material_0` | `/Game/99_Environment/SciFi/SourceArt/Meshes/288_White_Material_0` | StaticMesh | 이동 |
| `/Game/99_Environment/SciFi/Meshes/289_Black_Material_0` | `/Game/99_Environment/SciFi/SourceArt/Meshes/289_Black_Material_0` | StaticMesh | 이동 |
| `/Game/99_Environment/SciFi/Meshes/289_White_Material_0` | `/Game/99_Environment/SciFi/SourceArt/Meshes/289_White_Material_0` | StaticMesh | 이동 |
| `/Game/99_Environment/SciFi/Meshes/28_White_Material_0` | `/Game/99_Environment/SciFi/SourceArt/Meshes/28_White_Material_0` | StaticMesh | 이동 |
| `/Game/99_Environment/SciFi/Meshes/290_White_Material_0` | `/Game/99_Environment/SciFi/SourceArt/Meshes/290_White_Material_0` | StaticMesh | 이동 |
| `/Game/99_Environment/SciFi/Meshes/29_Ruber_0` | `/Game/99_Environment/SciFi/SourceArt/Meshes/29_Ruber_0` | StaticMesh | 이동 |
| `/Game/99_Environment/SciFi/Meshes/2_Floor_Textur_0` | `/Game/99_Environment/SciFi/SourceArt/Meshes/2_Floor_Textur_0` | StaticMesh | 이동 |
| `/Game/99_Environment/SciFi/Meshes/30_White_Material_0` | `/Game/99_Environment/SciFi/SourceArt/Meshes/30_White_Material_0` | StaticMesh | 이동 |
| `/Game/99_Environment/SciFi/Meshes/31_Black_Material_0` | `/Game/99_Environment/SciFi/SourceArt/Meshes/31_Black_Material_0` | StaticMesh | 이동 |
| `/Game/99_Environment/SciFi/Meshes/32_Black_Material_0` | `/Game/99_Environment/SciFi/SourceArt/Meshes/32_Black_Material_0` | StaticMesh | 이동 |
| `/Game/99_Environment/SciFi/Meshes/33_Ruber_0` | `/Game/99_Environment/SciFi/SourceArt/Meshes/33_Ruber_0` | StaticMesh | 이동 |
| `/Game/99_Environment/SciFi/Meshes/34_White_Material_0` | `/Game/99_Environment/SciFi/SourceArt/Meshes/34_White_Material_0` | StaticMesh | 이동 |
| `/Game/99_Environment/SciFi/Meshes/35_Floor_Textur_0` | `/Game/99_Environment/SciFi/SourceArt/Meshes/35_Floor_Textur_0` | StaticMesh | 이동 |
| `/Game/99_Environment/SciFi/Meshes/36_White_Material_0` | `/Game/99_Environment/SciFi/SourceArt/Meshes/36_White_Material_0` | StaticMesh | 이동 |
| `/Game/99_Environment/SciFi/Meshes/37_Black_Material_0` | `/Game/99_Environment/SciFi/SourceArt/Meshes/37_Black_Material_0` | StaticMesh | 이동 |
| `/Game/99_Environment/SciFi/Meshes/38__0` | `/Game/99_Environment/SciFi/SourceArt/Meshes/38__0` | StaticMesh | 이동 |
| `/Game/99_Environment/SciFi/Meshes/39_Metall_0` | `/Game/99_Environment/SciFi/SourceArt/Meshes/39_Metall_0` | StaticMesh | 이동 |
| `/Game/99_Environment/SciFi/Meshes/3_Metall_0` | `/Game/99_Environment/SciFi/SourceArt/Meshes/3_Metall_0` | StaticMesh | 이동 |
| `/Game/99_Environment/SciFi/Meshes/40_White_Material_0` | `/Game/99_Environment/SciFi/SourceArt/Meshes/40_White_Material_0` | StaticMesh | 이동 |
| `/Game/99_Environment/SciFi/Meshes/41_Floor_Textur_0` | `/Game/99_Environment/SciFi/SourceArt/Meshes/41_Floor_Textur_0` | StaticMesh | 이동 |
| `/Game/99_Environment/SciFi/Meshes/42_Black_Material_0` | `/Game/99_Environment/SciFi/SourceArt/Meshes/42_Black_Material_0` | StaticMesh | 이동 |
| `/Game/99_Environment/SciFi/Meshes/43_White_Material_0` | `/Game/99_Environment/SciFi/SourceArt/Meshes/43_White_Material_0` | StaticMesh | 이동 |
| `/Game/99_Environment/SciFi/Meshes/44_Metall_0` | `/Game/99_Environment/SciFi/SourceArt/Meshes/44_Metall_0` | StaticMesh | 이동 |
| `/Game/99_Environment/SciFi/Meshes/45_Black_Material_0` | `/Game/99_Environment/SciFi/SourceArt/Meshes/45_Black_Material_0` | StaticMesh | 이동 |
| `/Game/99_Environment/SciFi/Meshes/46_Ruber_0` | `/Game/99_Environment/SciFi/SourceArt/Meshes/46_Ruber_0` | StaticMesh | 이동 |
| `/Game/99_Environment/SciFi/Meshes/47_White_Material_0` | `/Game/99_Environment/SciFi/SourceArt/Meshes/47_White_Material_0` | StaticMesh | 이동 |
| `/Game/99_Environment/SciFi/Meshes/48_Black_Material_0` | `/Game/99_Environment/SciFi/SourceArt/Meshes/48_Black_Material_0` | StaticMesh | 이동 |
| `/Game/99_Environment/SciFi/Meshes/49_Black_Material_0` | `/Game/99_Environment/SciFi/SourceArt/Meshes/49_Black_Material_0` | StaticMesh | 이동 |
| `/Game/99_Environment/SciFi/Meshes/4_White_Material_0` | `/Game/99_Environment/SciFi/SourceArt/Meshes/4_White_Material_0` | StaticMesh | 이동 |
| `/Game/99_Environment/SciFi/Meshes/50_Black_Material_0` | `/Game/99_Environment/SciFi/SourceArt/Meshes/50_Black_Material_0` | StaticMesh | 이동 |
| `/Game/99_Environment/SciFi/Meshes/51_White_Material_0` | `/Game/99_Environment/SciFi/SourceArt/Meshes/51_White_Material_0` | StaticMesh | 이동 |
| `/Game/99_Environment/SciFi/Meshes/52_Black_Material_0` | `/Game/99_Environment/SciFi/SourceArt/Meshes/52_Black_Material_0` | StaticMesh | 이동 |
| `/Game/99_Environment/SciFi/Meshes/53_Metall_0` | `/Game/99_Environment/SciFi/SourceArt/Meshes/53_Metall_0` | StaticMesh | 이동 |
| `/Game/99_Environment/SciFi/Meshes/55_White_Material_0` | `/Game/99_Environment/SciFi/SourceArt/Meshes/55_White_Material_0` | StaticMesh | 이동 |
| `/Game/99_Environment/SciFi/Meshes/56_Ligh_0` | `/Game/99_Environment/SciFi/SourceArt/Meshes/56_Ligh_0` | StaticMesh | 이동 |
| `/Game/99_Environment/SciFi/Meshes/57_White_Material_0` | `/Game/99_Environment/SciFi/SourceArt/Meshes/57_White_Material_0` | StaticMesh | 이동 |
| `/Game/99_Environment/SciFi/Meshes/58_White_Material_0` | `/Game/99_Environment/SciFi/SourceArt/Meshes/58_White_Material_0` | StaticMesh | 이동 |
| `/Game/99_Environment/SciFi/Meshes/59_White_Material_0` | `/Game/99_Environment/SciFi/SourceArt/Meshes/59_White_Material_0` | StaticMesh | 이동 |
| `/Game/99_Environment/SciFi/Meshes/5_Metall_0` | `/Game/99_Environment/SciFi/SourceArt/Meshes/5_Metall_0` | StaticMesh | 이동 |
| `/Game/99_Environment/SciFi/Meshes/60_White_Material_0` | `/Game/99_Environment/SciFi/SourceArt/Meshes/60_White_Material_0` | StaticMesh | 이동 |
| `/Game/99_Environment/SciFi/Meshes/61_Black_Material_0` | `/Game/99_Environment/SciFi/SourceArt/Meshes/61_Black_Material_0` | StaticMesh | 이동 |
| `/Game/99_Environment/SciFi/Meshes/62_White_Material_0` | `/Game/99_Environment/SciFi/SourceArt/Meshes/62_White_Material_0` | StaticMesh | 이동 |
| `/Game/99_Environment/SciFi/Meshes/63_Metall_0` | `/Game/99_Environment/SciFi/SourceArt/Meshes/63_Metall_0` | StaticMesh | 이동 |
| `/Game/99_Environment/SciFi/Meshes/64_White_Material_0` | `/Game/99_Environment/SciFi/SourceArt/Meshes/64_White_Material_0` | StaticMesh | 이동 |
| `/Game/99_Environment/SciFi/Meshes/65_Ruber_0` | `/Game/99_Environment/SciFi/SourceArt/Meshes/65_Ruber_0` | StaticMesh | 이동 |
| `/Game/99_Environment/SciFi/Meshes/66_Ruber_0` | `/Game/99_Environment/SciFi/SourceArt/Meshes/66_Ruber_0` | StaticMesh | 이동 |
| `/Game/99_Environment/SciFi/Meshes/67_White_Material_0` | `/Game/99_Environment/SciFi/SourceArt/Meshes/67_White_Material_0` | StaticMesh | 이동 |
| `/Game/99_Environment/SciFi/Meshes/68_White_Material_0` | `/Game/99_Environment/SciFi/SourceArt/Meshes/68_White_Material_0` | StaticMesh | 이동 |
| `/Game/99_Environment/SciFi/Meshes/69_White_Material_0` | `/Game/99_Environment/SciFi/SourceArt/Meshes/69_White_Material_0` | StaticMesh | 이동 |
| `/Game/99_Environment/SciFi/Meshes/6_White_Material_0` | `/Game/99_Environment/SciFi/SourceArt/Meshes/6_White_Material_0` | StaticMesh | 이동 |
| `/Game/99_Environment/SciFi/Meshes/70_Metall_0` | `/Game/99_Environment/SciFi/SourceArt/Meshes/70_Metall_0` | StaticMesh | 이동 |
| `/Game/99_Environment/SciFi/Meshes/71_Black_Material_0` | `/Game/99_Environment/SciFi/SourceArt/Meshes/71_Black_Material_0` | StaticMesh | 이동 |
| `/Game/99_Environment/SciFi/Meshes/72_White_Material_0` | `/Game/99_Environment/SciFi/SourceArt/Meshes/72_White_Material_0` | StaticMesh | 이동 |
| `/Game/99_Environment/SciFi/Meshes/73_Black_Material_0` | `/Game/99_Environment/SciFi/SourceArt/Meshes/73_Black_Material_0` | StaticMesh | 이동 |
| `/Game/99_Environment/SciFi/Meshes/74_White_Material_0` | `/Game/99_Environment/SciFi/SourceArt/Meshes/74_White_Material_0` | StaticMesh | 이동 |
| `/Game/99_Environment/SciFi/Meshes/75_Black_Material_0` | `/Game/99_Environment/SciFi/SourceArt/Meshes/75_Black_Material_0` | StaticMesh | 이동 |
| `/Game/99_Environment/SciFi/Meshes/77_White_Material_0` | `/Game/99_Environment/SciFi/SourceArt/Meshes/77_White_Material_0` | StaticMesh | 이동 |
| `/Game/99_Environment/SciFi/Meshes/77_White_Material_01` | `/Game/99_Environment/SciFi/SourceArt/Meshes/77_White_Material_01` | StaticMesh | 이동 |
| `/Game/99_Environment/SciFi/Meshes/79_Metall_0` | `/Game/99_Environment/SciFi/SourceArt/Meshes/79_Metall_0` | StaticMesh | 이동 |
| `/Game/99_Environment/SciFi/Meshes/7_Black_Material_0` | `/Game/99_Environment/SciFi/SourceArt/Meshes/7_Black_Material_0` | StaticMesh | 이동 |
| `/Game/99_Environment/SciFi/Meshes/80_Metall_0` | `/Game/99_Environment/SciFi/SourceArt/Meshes/80_Metall_0` | StaticMesh | 이동 |
| `/Game/99_Environment/SciFi/Meshes/81_Metall_0` | `/Game/99_Environment/SciFi/SourceArt/Meshes/81_Metall_0` | StaticMesh | 이동 |
| `/Game/99_Environment/SciFi/Meshes/82_Black_Material_0` | `/Game/99_Environment/SciFi/SourceArt/Meshes/82_Black_Material_0` | StaticMesh | 이동 |
| `/Game/99_Environment/SciFi/Meshes/83_Ruber_0` | `/Game/99_Environment/SciFi/SourceArt/Meshes/83_Ruber_0` | StaticMesh | 이동 |
| `/Game/99_Environment/SciFi/Meshes/84_Black_Material_0` | `/Game/99_Environment/SciFi/SourceArt/Meshes/84_Black_Material_0` | StaticMesh | 이동 |
| `/Game/99_Environment/SciFi/Meshes/85_Black_Material_0` | `/Game/99_Environment/SciFi/SourceArt/Meshes/85_Black_Material_0` | StaticMesh | 이동 |
| `/Game/99_Environment/SciFi/Meshes/86_Metall_0` | `/Game/99_Environment/SciFi/SourceArt/Meshes/86_Metall_0` | StaticMesh | 이동 |
| `/Game/99_Environment/SciFi/Meshes/87_Metall_0` | `/Game/99_Environment/SciFi/SourceArt/Meshes/87_Metall_0` | StaticMesh | 이동 |
| `/Game/99_Environment/SciFi/Meshes/88_Floor_Textur_0` | `/Game/99_Environment/SciFi/SourceArt/Meshes/88_Floor_Textur_0` | StaticMesh | 이동 |
| `/Game/99_Environment/SciFi/Meshes/89_Black_Material_0` | `/Game/99_Environment/SciFi/SourceArt/Meshes/89_Black_Material_0` | StaticMesh | 이동 |
| `/Game/99_Environment/SciFi/Meshes/8_Red_Material_0` | `/Game/99_Environment/SciFi/SourceArt/Meshes/8_Red_Material_0` | StaticMesh | 이동 |
| `/Game/99_Environment/SciFi/Meshes/90_Metall_0` | `/Game/99_Environment/SciFi/SourceArt/Meshes/90_Metall_0` | StaticMesh | 이동 |
| `/Game/99_Environment/SciFi/Meshes/91_Floor_Textur_0` | `/Game/99_Environment/SciFi/SourceArt/Meshes/91_Floor_Textur_0` | StaticMesh | 이동 |
| `/Game/99_Environment/SciFi/Meshes/92_White_Material_0` | `/Game/99_Environment/SciFi/SourceArt/Meshes/92_White_Material_0` | StaticMesh | 이동 |
| `/Game/99_Environment/SciFi/Meshes/93_Glass_0` | `/Game/99_Environment/SciFi/SourceArt/Meshes/93_Glass_0` | StaticMesh | 이동 |
| `/Game/99_Environment/SciFi/Meshes/94_White_Material_0` | `/Game/99_Environment/SciFi/SourceArt/Meshes/94_White_Material_0` | StaticMesh | 이동 |
| `/Game/99_Environment/SciFi/Meshes/95_Black_Material_0` | `/Game/99_Environment/SciFi/SourceArt/Meshes/95_Black_Material_0` | StaticMesh | 이동 |
| `/Game/99_Environment/SciFi/Meshes/96_Metall_0` | `/Game/99_Environment/SciFi/SourceArt/Meshes/96_Metall_0` | StaticMesh | 이동 |
| `/Game/99_Environment/SciFi/Meshes/97_White_Material_0` | `/Game/99_Environment/SciFi/SourceArt/Meshes/97_White_Material_0` | StaticMesh | 이동 |
| `/Game/99_Environment/SciFi/Meshes/98_Metall_0` | `/Game/99_Environment/SciFi/SourceArt/Meshes/98_Metall_0` | StaticMesh | 이동 |
| `/Game/99_Environment/SciFi/Meshes/99_Black_Material_0` | `/Game/99_Environment/SciFi/SourceArt/Meshes/99_Black_Material_0` | StaticMesh | 이동 |
| `/Game/99_Environment/SciFi/Meshes/9_White_Material_0` | `/Game/99_Environment/SciFi/SourceArt/Meshes/9_White_Material_0` | StaticMesh | 이동 |
| `/Game/99_Environment/SciFi/Meshes/Hud_Monitor_Hud_Dekal_0` | `/Game/99_Environment/SciFi/SourceArt/Meshes/Hud_Monitor_Hud_Dekal_0` | StaticMesh | 이동 |
| `/Game/99_Environment/SciFi/Meshes/Lamp_Ligh_0` | `/Game/99_Environment/SciFi/SourceArt/Meshes/Lamp_Ligh_0` | StaticMesh | 이동 |
| `/Game/99_Environment/WeaponMaster/cue/2_WM_Stereo/Sword_Damage_01_Cue` | `/Game/07_FX/Shared/WeaponImpact/Audio/SC_Sword_Damage_01` | SoundCue | 이동 |
| `/Game/99_Environment/WeaponMaster/cue/2_WM_Stereo/Sword_Damage_02_Cue` | D: 백업 | SoundCue | D: 보관 후 프로젝트 제거 |
| `/Game/99_Environment/WeaponMaster/cue/2_WM_Stereo/Sword_Damage_03_Cue` | D: 백업 | SoundCue | D: 보관 후 프로젝트 제거 |
| `/Game/99_Environment/WeaponMaster/cue/2_WM_Stereo/Sword_Defense_Impact_01_Cue` | `/Game/07_FX/Shared/Defense/Shared/Audio/SC_Sword_Defense_Impact_01` | SoundCue | 이동 |
| `/Game/99_Environment/WeaponMaster/cue/2_WM_Stereo/Sword_Defense_Impact_02_Cue` | `/Game/07_FX/Shared/Defense/Shared/Audio/SC_Sword_Defense_Impact_02` | SoundCue | 이동 |
| `/Game/99_Environment/WeaponMaster/cue/2_WM_Stereo/Sword_Defense_Impact_03_Cue` | D: 백업 | SoundCue | D: 보관 후 프로젝트 제거 |
| `/Game/99_Environment/WeaponMaster/cue/2_WM_Stereo/Sword_Whoosh_01_Cue` | D: 백업 | SoundCue | D: 보관 후 프로젝트 제거 |
| `/Game/99_Environment/WeaponMaster/cue/2_WM_Stereo/Sword_Whoosh_02_Cue` | D: 백업 | SoundCue | D: 보관 후 프로젝트 제거 |
| `/Game/99_Environment/WeaponMaster/cue/2_WM_Stereo/Sword_Whoosh_03_Cue` | D: 백업 | SoundCue | D: 보관 후 프로젝트 제거 |
| `/Game/99_Environment/WeaponMaster/cue/2_WM_Stereo/Sword_Whoosh_04_Cue` | D: 백업 | SoundCue | D: 보관 후 프로젝트 제거 |
| `/Game/99_Environment/WeaponMaster/cue/2_WM_Stereo/Sword_Whoosh_05_Cue` | D: 백업 | SoundCue | D: 보관 후 프로젝트 제거 |
| `/Game/99_Environment/WeaponMaster/cue/2_WM_Stereo/Sword_Whoosh_06_Cue` | D: 백업 | SoundCue | D: 보관 후 프로젝트 제거 |
| `/Game/99_Environment/WeaponMaster/wav/2_WM_Stereo/Sword_Damage_01` | `/Game/07_FX/Shared/WeaponImpact/Audio/SW_Sword_Damage_01` | SoundWave | 이동 |
| `/Game/99_Environment/WeaponMaster/wav/2_WM_Stereo/Sword_Damage_02` | `/Game/07_FX/Shared/WeaponImpact/Audio/SW_Sword_Damage_02` | SoundWave | 이동 |
| `/Game/99_Environment/WeaponMaster/wav/2_WM_Stereo/Sword_Damage_03` | `/Game/07_FX/Shared/WeaponImpact/Audio/SW_Sword_Damage_03` | SoundWave | 이동 |
| `/Game/99_Environment/WeaponMaster/wav/2_WM_Stereo/Sword_Defense_Impact_01` | `/Game/07_FX/Shared/Defense/Shared/Audio/SW_Sword_Defense_Impact_01` | SoundWave | 이동 |
| `/Game/99_Environment/WeaponMaster/wav/2_WM_Stereo/Sword_Defense_Impact_02` | `/Game/07_FX/Shared/Defense/Shared/Audio/SW_Sword_Defense_Impact_02` | SoundWave | 이동 |
| `/Game/99_Environment/WeaponMaster/wav/2_WM_Stereo/Sword_Defense_Impact_03` | `/Game/07_FX/Shared/Defense/Shared/Audio/SW_Sword_Defense_Impact_03` | SoundWave | 이동 |
| `/Game/99_Environment/WeaponMaster/wav/2_WM_Stereo/Sword_Whoosh_01` | `/Game/07_FX/Shared/WeaponSwing/Audio/SW_Sword_Whoosh_01` | SoundWave | 이동 |
| `/Game/99_Environment/WeaponMaster/wav/2_WM_Stereo/Sword_Whoosh_02` | `/Game/07_FX/Shared/WeaponSwing/Audio/SW_Sword_Whoosh_02` | SoundWave | 이동 |
| `/Game/99_Environment/WeaponMaster/wav/2_WM_Stereo/Sword_Whoosh_03` | `/Game/07_FX/Shared/WeaponSwing/Audio/SW_Sword_Whoosh_03` | SoundWave | 이동 |
| `/Game/99_Environment/WeaponMaster/wav/2_WM_Stereo/Sword_Whoosh_04` | `/Game/07_FX/Shared/WeaponSwing/Audio/SW_Sword_Whoosh_04` | SoundWave | 이동 |
| `/Game/99_Environment/WeaponMaster/wav/2_WM_Stereo/Sword_Whoosh_05` | `/Game/07_FX/Shared/WeaponSwing/Audio/SW_Sword_Whoosh_05` | SoundWave | 이동 |
| `/Game/99_Environment/WeaponMaster/wav/2_WM_Stereo/Sword_Whoosh_06` | `/Game/07_FX/Shared/WeaponSwing/Audio/SW_Sword_Whoosh_06` | SoundWave | 이동 |

## CharacterOverlay · 3개

| 이전 패키지 | 현재 패키지 | 종류 | 결과 |
| --- | --- | --- | --- |
| `/Game/CharacterOverlay/Materials/M_Fresnel_D` | `/Game/07_FX/Shared/Overlay/Materials/M_Fresnel_D` | Material | 이동 |
| `/Game/CharacterOverlay/Materials/Material_Instance/MI_Fresnel` | `/Game/07_FX/Shared/Overlay/Materials/MI_Fresnel` | MaterialInstanceConstant | 이동 |
| `/Game/CharacterOverlay/Materials/Material_Instance/MI_Fresnel_Sample` | `/Game/07_FX/Shared/Overlay/Materials/MI_Fresnel_Sample` | MaterialInstanceConstant | 이동 |

## Droid · 51개

| 이전 패키지 | 현재 패키지 | 종류 | 결과 |
| --- | --- | --- | --- |
| `/Game/Droid/Materials/Military/M_Droid_Arm_Military` | `/Game/01_Character/Asset/Droids/Ranger/Materials/M_Ranger_Arm` | Material | 이동 |
| `/Game/Droid/Materials/Military/M_Droid_Backpack_Hood_Military` | `/Game/01_Character/Asset/Droids/Ranger/Materials/M_Ranger_Backpack_Hood` | Material | 이동 |
| `/Game/Droid/Materials/Military/M_Droid_Body_Military` | `/Game/01_Character/Asset/Droids/Ranger/Materials/M_Ranger_Body` | Material | 이동 |
| `/Game/Droid/Materials/Military/M_Droid_Drops_Military` | `/Game/01_Character/Asset/Droids/Ranger/Materials/M_Ranger_Drops` | Material | 이동 |
| `/Game/Droid/Materials/Military/M_Droid_Head_Military` | `/Game/01_Character/Asset/Droids/Ranger/Materials/M_Ranger_Head` | Material | 이동 |
| `/Game/Droid/Materials/Military/M_Grenade_Military` | `/Game/01_Character/Asset/Droids/Ranger/Materials/M_Ranger_Grenade` | Material | 이동 |
| `/Game/Droid/Materials/Military/M_Pistol_Military` | `/Game/01_Character/Asset/Droids/Ranger/Materials/M_Ranger_Pistol` | Material | 이동 |
| `/Game/Droid/Materials/Weapon/Rifle/M_Rifle` | `/Game/01_Character/Asset/Droids/Ranger/Materials/M_Ranger_Rifle` | Material | 이동 |
| `/Game/Droid/Materials/White/M_Droid_Arm_White` | `/Game/01_Character/Asset/Droids/Striker/Materials/M_Striker_Arm` | Material | 이동 |
| `/Game/Droid/Materials/White/M_Droid_Body_White` | `/Game/01_Character/Asset/Droids/Striker/Materials/M_Striker_Body` | Material | 이동 |
| `/Game/Droid/Materials/White/M_Droid_Head_White` | `/Game/01_Character/Asset/Droids/Striker/Materials/M_Striker_Head` | Material | 이동 |
| `/Game/Droid/Mesh/Droid_UE5/Military/PA_Droid_Military_UE5_PhysicsAsset` | `/Game/01_Character/Asset/Droids/Ranger/Physics/PA_Ranger` | PhysicsAsset | 이동 |
| `/Game/Droid/Mesh/Droid_UE5/Military/SKM_Droid_Military_UE5` | `/Game/01_Character/Asset/Droids/Ranger/Meshes/SKM_Ranger` | SkeletalMesh | 이동 |
| `/Game/Droid/Mesh/Droid_UE5/SK_Droid_UE5_Skeleton` | `/Game/01_Character/Asset/Droids/Shared/Skeleton/SKEL_Droid` | Skeleton | 이동 |
| `/Game/Droid/Mesh/Droid_UE5/White/PA_Droid_White_UE5_PhysicsAsset` | `/Game/01_Character/Asset/Droids/Striker/Physics/PA_Striker` | PhysicsAsset | 이동 |
| `/Game/Droid/Mesh/Droid_UE5/White/SKM_Droid_White_UE5` | `/Game/01_Character/Asset/Droids/Striker/Meshes/SKM_Striker` | SkeletalMesh | 이동 |
| `/Game/Droid/Textures/Military/T_Droid_Military_Arm_BaseColor` | `/Game/01_Character/Asset/Droids/Ranger/Textures/T_Ranger_Arm_BaseColor` | Texture2D | 이동 |
| `/Game/Droid/Textures/Military/T_Droid_Military_Arm_Normal` | `/Game/01_Character/Asset/Droids/Ranger/Textures/T_Ranger_Arm_Normal` | Texture2D | 이동 |
| `/Game/Droid/Textures/Military/T_Droid_Military_Arm_OcclusionRoughnessMetallic` | `/Game/01_Character/Asset/Droids/Ranger/Textures/T_Ranger_Arm_OcclusionRoughnessMetallic` | Texture2D | 이동 |
| `/Game/Droid/Textures/Military/T_Droid_Military_Backpack_Hood_BaseColor` | `/Game/01_Character/Asset/Droids/Ranger/Textures/T_Ranger_Backpack_Hood_BaseColor` | Texture2D | 이동 |
| `/Game/Droid/Textures/Military/T_Droid_Military_Backpack_Hood_Normal` | `/Game/01_Character/Asset/Droids/Ranger/Textures/T_Ranger_Backpack_Hood_Normal` | Texture2D | 이동 |
| `/Game/Droid/Textures/Military/T_Droid_Military_Backpack_Hood_OcclusionRoughnessMetallic` | `/Game/01_Character/Asset/Droids/Ranger/Textures/T_Ranger_Backpack_Hood_OcclusionRoughnessMetallic` | Texture2D | 이동 |
| `/Game/Droid/Textures/Military/T_Droid_Military_Body_BaseColor` | `/Game/01_Character/Asset/Droids/Ranger/Textures/T_Ranger_Body_BaseColor` | Texture2D | 이동 |
| `/Game/Droid/Textures/Military/T_Droid_Military_Body_Normal` | `/Game/01_Character/Asset/Droids/Ranger/Textures/T_Ranger_Body_Normal` | Texture2D | 이동 |
| `/Game/Droid/Textures/Military/T_Droid_Military_Body_OcclusionRoughnessMetallic` | `/Game/01_Character/Asset/Droids/Ranger/Textures/T_Ranger_Body_OcclusionRoughnessMetallic` | Texture2D | 이동 |
| `/Game/Droid/Textures/Military/T_Droid_Military_Drops_BaseColor` | `/Game/01_Character/Asset/Droids/Ranger/Textures/T_Ranger_Drops_BaseColor` | Texture2D | 이동 |
| `/Game/Droid/Textures/Military/T_Droid_Military_Drops_Normal` | `/Game/01_Character/Asset/Droids/Ranger/Textures/T_Ranger_Drops_Normal` | Texture2D | 이동 |
| `/Game/Droid/Textures/Military/T_Droid_Military_Drops_OcclusionRoughnessMetallic` | `/Game/01_Character/Asset/Droids/Ranger/Textures/T_Ranger_Drops_OcclusionRoughnessMetallic` | Texture2D | 이동 |
| `/Game/Droid/Textures/Military/T_Droid_Military_Head_BaseColor` | `/Game/01_Character/Asset/Droids/Ranger/Textures/T_Ranger_Head_BaseColor` | Texture2D | 이동 |
| `/Game/Droid/Textures/Military/T_Droid_Military_Head_Emissive` | `/Game/01_Character/Asset/Droids/Ranger/Textures/T_Ranger_Head_Emissive` | Texture2D | 이동 |
| `/Game/Droid/Textures/Military/T_Droid_Military_Head_Normal` | `/Game/01_Character/Asset/Droids/Ranger/Textures/T_Ranger_Head_Normal` | Texture2D | 이동 |
| `/Game/Droid/Textures/Military/T_Droid_Military_Head_OcclusionRoughnessMetallic` | `/Game/01_Character/Asset/Droids/Ranger/Textures/T_Ranger_Head_OcclusionRoughnessMetallic` | Texture2D | 이동 |
| `/Game/Droid/Textures/Military/T_Grenade_BaseColor` | `/Game/01_Character/Asset/Droids/Ranger/Textures/T_Ranger_Grenade_BaseColor` | Texture2D | 이동 |
| `/Game/Droid/Textures/Military/T_Grenade_Normal` | `/Game/01_Character/Asset/Droids/Ranger/Textures/T_Ranger_Grenade_Normal` | Texture2D | 이동 |
| `/Game/Droid/Textures/Military/T_Grenade_OcclusionRoughnessMetallic` | `/Game/01_Character/Asset/Droids/Ranger/Textures/T_Ranger_Grenade_OcclusionRoughnessMetallic` | Texture2D | 이동 |
| `/Game/Droid/Textures/PMC/T_Pistol_BaseColor` | `/Game/01_Character/Asset/Droids/Ranger/Textures/T_Ranger_Pistol_BaseColor` | Texture2D | 이동 |
| `/Game/Droid/Textures/PMC/T_Pistol_Normal` | `/Game/01_Character/Asset/Droids/Ranger/Textures/T_Ranger_Pistol_Normal` | Texture2D | 이동 |
| `/Game/Droid/Textures/PMC/T_Pistol_OcclusionRoughnessMetallic` | `/Game/01_Character/Asset/Droids/Ranger/Textures/T_Ranger_Pistol_OcclusionRoughnessMetallic` | Texture2D | 이동 |
| `/Game/Droid/Textures/Weapon/Rifle/T_Rifle_BaseColor` | `/Game/01_Character/Asset/Droids/Ranger/Textures/T_Ranger_Rifle_BaseColor` | Texture2D | 이동 |
| `/Game/Droid/Textures/Weapon/Rifle/T_Rifle_Normal` | `/Game/01_Character/Asset/Droids/Ranger/Textures/T_Ranger_Rifle_Normal` | Texture2D | 이동 |
| `/Game/Droid/Textures/Weapon/Rifle/T_Rifle_OcclusionRoughnessMetallic` | `/Game/01_Character/Asset/Droids/Ranger/Textures/T_Ranger_Rifle_OcclusionRoughnessMetallic` | Texture2D | 이동 |
| `/Game/Droid/Textures/White/T_Droid_Arm_White_BaseColor` | `/Game/01_Character/Asset/Droids/Striker/Textures/T_Striker_Arm_BaseColor` | Texture2D | 이동 |
| `/Game/Droid/Textures/White/T_Droid_Arm_White_Normal` | `/Game/01_Character/Asset/Droids/Striker/Textures/T_Striker_Arm_Normal` | Texture2D | 이동 |
| `/Game/Droid/Textures/White/T_Droid_Arm_White_OcclusionRoughnessMetallic` | `/Game/01_Character/Asset/Droids/Striker/Textures/T_Striker_Arm_OcclusionRoughnessMetallic` | Texture2D | 이동 |
| `/Game/Droid/Textures/White/T_Droid_Body_White_BaseColor` | `/Game/01_Character/Asset/Droids/Striker/Textures/T_Striker_Body_BaseColor` | Texture2D | 이동 |
| `/Game/Droid/Textures/White/T_Droid_Body_White_Normal` | `/Game/01_Character/Asset/Droids/Striker/Textures/T_Striker_Body_Normal` | Texture2D | 이동 |
| `/Game/Droid/Textures/White/T_Droid_Body_White_OcclusionRoughnessMetallic` | `/Game/01_Character/Asset/Droids/Striker/Textures/T_Striker_Body_OcclusionRoughnessMetallic` | Texture2D | 이동 |
| `/Game/Droid/Textures/White/T_Droid_Head_White_BaseColor` | `/Game/01_Character/Asset/Droids/Striker/Textures/T_Striker_Head_BaseColor` | Texture2D | 이동 |
| `/Game/Droid/Textures/White/T_Droid_Head_White_Emissive` | `/Game/01_Character/Asset/Droids/Striker/Textures/T_Striker_Head_Emissive` | Texture2D | 이동 |
| `/Game/Droid/Textures/White/T_Droid_Head_White_Normal` | `/Game/01_Character/Asset/Droids/Striker/Textures/T_Striker_Head_Normal` | Texture2D | 이동 |
| `/Game/Droid/Textures/White/T_Droid_Head_White_OcclusionRoughnessMetallic` | `/Game/01_Character/Asset/Droids/Striker/Textures/T_Striker_Head_OcclusionRoughnessMetallic` | Texture2D | 이동 |

## Fab · 12개

| 이전 패키지 | 현재 패키지 | 종류 | 결과 |
| --- | --- | --- | --- |
| `/Game/Fab/GIVAT_sword_/BLADE` | `/Game/06_Weapon/GivatSword/Meshes/SM_GivatSword_Blade` | StaticMesh | 이동 |
| `/Game/Fab/GIVAT_sword_/BLADE_01` | `/Game/06_Weapon/GivatSword/Materials/Instances/MI_GivatSword_Blade` | MaterialInstanceConstant | 이동 |
| `/Game/Fab/GIVAT_sword_/BLADE_fbx_BLADE_01_BaseColor` | `/Game/06_Weapon/GivatSword/Textures/T_GivatSword_Blade_BaseColor` | Texture2D | 이동 |
| `/Game/Fab/GIVAT_sword_/BLADE_fbx_BLADE_01_Roughness` | `/Game/06_Weapon/GivatSword/Textures/T_GivatSword_Blade_Roughness` | Texture2D | 이동 |
| `/Game/Fab/GIVAT_sword_/BLADE_fbx_GARDA_01_BaseColor` | `/Game/06_Weapon/GivatSword/Textures/T_GivatSword_Guard_BaseColor` | Texture2D | 이동 |
| `/Game/Fab/GIVAT_sword_/BLADE_fbx_GARDA_01_Roughness` | `/Game/06_Weapon/GivatSword/Textures/T_GivatSword_Guard_Roughness` | Texture2D | 이동 |
| `/Game/Fab/GIVAT_sword_/BLADE_fbx_HANDLE_01_BaseColor` | `/Game/06_Weapon/GivatSword/Textures/T_GivatSword_Handle_BaseColor` | Texture2D | 이동 |
| `/Game/Fab/GIVAT_sword_/BLADE_fbx_HANDLE_01_Roughness` | `/Game/06_Weapon/GivatSword/Textures/T_GivatSword_Handle_Roughness` | Texture2D | 이동 |
| `/Game/Fab/GIVAT_sword_/GARDA_01` | `/Game/06_Weapon/GivatSword/Materials/Instances/MI_GivatSword_Guard` | MaterialInstanceConstant | 이동 |
| `/Game/Fab/GIVAT_sword_/HANDLE` | `/Game/06_Weapon/GivatSword/Meshes/SM_GivatSword_Handle` | StaticMesh | 이동 |
| `/Game/Fab/GIVAT_sword_/HANDLE_01` | `/Game/06_Weapon/GivatSword/Materials/Instances/MI_GivatSword_Handle` | MaterialInstanceConstant | 이동 |
| `/Game/Fab/GIVAT_sword_/garda_011` | `/Game/06_Weapon/GivatSword/Meshes/SM_GivatSword_Guard` | StaticMesh | 이동 |

## InfinityBladeEffects · 8개

| 이전 패키지 | 현재 패키지 | 종류 | 결과 |
| --- | --- | --- | --- |
| `/Game/InfinityBladeEffects/Effects/FX_Combat_Base/Impact/P_ImpactSpark` | `/Game/07_FX/SourcePacks/InfinityBladeEffects/Effects/FX_Combat_Base/Impact/P_ImpactSpark` | ParticleSystem | 이동 |
| `/Game/InfinityBladeEffects/Effects/FX_Materials/Liquid/M_Liquid_Spray_01_4X6_INST` | `/Game/07_FX/SourcePacks/InfinityBladeEffects/Effects/FX_Materials/Liquid/M_Liquid_Spray_01_4X6_INST` | MaterialInstanceConstant | 이동 |
| `/Game/InfinityBladeEffects/Effects/FX_Materials/Spark/M_Spark_Core_01_INST` | `/Game/07_FX/SourcePacks/InfinityBladeEffects/Effects/FX_Materials/Spark/M_Spark_Core_01_INST` | MaterialInstanceConstant | 이동 |
| `/Game/InfinityBladeEffects/Effects/FX_Textures/Liquid/T_bloodTest_4X6` | `/Game/07_FX/SourcePacks/InfinityBladeEffects/Effects/FX_Textures/Liquid/T_bloodTest_4X6` | Texture2D | 이동 |
| `/Game/InfinityBladeEffects/Effects/FX_Textures/Spark/T_Spark_Core` | `/Game/07_FX/SourcePacks/InfinityBladeEffects/Effects/FX_Textures/Spark/T_Spark_Core` | Texture2D | 이동 |
| `/Game/InfinityBladeEffects/Effects/FX_Textures/Tile/T_Black_32` | `/Game/07_FX/SourcePacks/InfinityBladeEffects/Effects/FX_Textures/Tile/T_Black_32` | Texture2D | 이동 |
| `/Game/InfinityBladeEffects/Effects/Masters/M_Add_Sprite_Master` | `/Game/07_FX/SourcePacks/InfinityBladeEffects/Effects/Masters/M_Add_Sprite_Master` | Material | 이동 |
| `/Game/InfinityBladeEffects/Effects/Masters/M_Trans_Sprite_Master_DepthFade` | `/Game/07_FX/SourcePacks/InfinityBladeEffects/Effects/Masters/M_Trans_Sprite_Master_DepthFade` | Material | 이동 |

## Interaction · 15개

| 이전 패키지 | 현재 패키지 | 종류 | 결과 |
| --- | --- | --- | --- |
| `/Game/Interaction/Effects/Materials/MI_MetalImpact_Flare` | `/Game/07_FX/SourcePacks/Interaction/Effects/Materials/MI_MetalImpact_Flare` | MaterialInstanceConstant | 이동 |
| `/Game/Interaction/Effects/Materials/M_Flare_Master` | `/Game/07_FX/SourcePacks/Interaction/Effects/Materials/M_Flare_Master` | Material | 이동 |
| `/Game/Interaction/Effects/Materials/M_MF_Kinetic_Fire` | `/Game/07_FX/SourcePacks/Interaction/Effects/Materials/M_MF_Kinetic_Fire` | Material | 이동 |
| `/Game/Interaction/Effects/Materials/M_Muzzle` | `/Game/07_FX/SourcePacks/Interaction/Effects/Materials/M_Muzzle` | Material | 이동 |
| `/Game/Interaction/Effects/Materials/M_smoke_subUV` | `/Game/07_FX/SourcePacks/Interaction/Effects/Materials/M_smoke_subUV` | Material | 이동 |
| `/Game/Interaction/Effects/MuzzleFlash/P_MF_Handgun` | `/Game/07_FX/SourcePacks/Interaction/Effects/MuzzleFlash/P_MF_Handgun` | ParticleSystem | 이동 |
| `/Game/Interaction/Effects/Textures/T_Fire_subUV_01` | `/Game/07_FX/SourcePacks/Interaction/Effects/Textures/T_Fire_subUV_01` | Texture2D | 이동 |
| `/Game/Interaction/Effects/Textures/T_Fire_tile` | `/Game/07_FX/SourcePacks/Interaction/Effects/Textures/T_Fire_tile` | Texture2D | 이동 |
| `/Game/Interaction/Effects/Textures/T_Flare_02` | `/Game/07_FX/SourcePacks/Interaction/Effects/Textures/T_Flare_02` | Texture2D | 이동 |
| `/Game/Interaction/Effects/Textures/T_Flare_03` | `/Game/07_FX/SourcePacks/Interaction/Effects/Textures/T_Flare_03` | Texture2D | 이동 |
| `/Game/Interaction/Effects/Textures/T_Flare_04` | `/Game/07_FX/SourcePacks/Interaction/Effects/Textures/T_Flare_04` | Texture2D | 이동 |
| `/Game/Interaction/Effects/Textures/T_Muzzle` | `/Game/07_FX/SourcePacks/Interaction/Effects/Textures/T_Muzzle` | Texture2D | 이동 |
| `/Game/Interaction/Effects/Textures/T_Smoke_SubUV` | `/Game/07_FX/SourcePacks/Interaction/Effects/Textures/T_Smoke_SubUV` | Texture2D | 이동 |
| `/Game/Interaction/Effects/Textures/T_Smoke_Tile_01` | `/Game/07_FX/SourcePacks/Interaction/Effects/Textures/T_Smoke_Tile_01` | Texture2D | 이동 |
| `/Game/Interaction/Effects/Textures/T_Smoke_Tiled_D` | `/Game/07_FX/SourcePacks/Interaction/Effects/Textures/T_Smoke_Tiled_D` | Texture2D | 이동 |

## MSPresets · 9개

| 이전 패키지 | 현재 패키지 | 종류 | 결과 |
| --- | --- | --- | --- |
| `/Game/MSPresets/MS_DefaultMaterial/Functions/MF_DetailNormalTiling` | `/Game/01_Character/Asset/Shared/SourcePacks/MSPresets/MS_DefaultMaterial/Functions/MF_DetailNormalTiling` | MaterialFunction | 이동 |
| `/Game/MSPresets/MS_DefaultMaterial/Functions/MF_Emissive` | `/Game/01_Character/Asset/Shared/SourcePacks/MSPresets/MS_DefaultMaterial/Functions/MF_Emissive` | MaterialFunction | 이동 |
| `/Game/MSPresets/MS_DefaultMaterial/Functions/MF_MapAdjustments` | `/Game/01_Character/Asset/Shared/SourcePacks/MSPresets/MS_DefaultMaterial/Functions/MF_MapAdjustments` | MaterialFunction | 이동 |
| `/Game/MSPresets/MS_DefaultMaterial/Functions/MF_Tiling` | `/Game/01_Character/Asset/Shared/SourcePacks/MSPresets/MS_DefaultMaterial/Functions/MF_Tiling` | MaterialFunction | 이동 |
| `/Game/MSPresets/MS_DefaultMaterial/MS_DefaultMaterial` | `/Game/01_Character/Asset/Shared/SourcePacks/MSPresets/MS_DefaultMaterial/MS_DefaultMaterial` | Material | 이동 |
| `/Game/MSPresets/MS_DefaultTextures/T_Alpha_Black` | `/Game/01_Character/Asset/Shared/SourcePacks/MSPresets/MS_DefaultTextures/T_Alpha_Black` | Texture2D | 이동 |
| `/Game/MSPresets/MS_DefaultTextures/T_Alpha_Grey` | `/Game/01_Character/Asset/Shared/SourcePacks/MSPresets/MS_DefaultTextures/T_Alpha_Grey` | Texture2D | 이동 |
| `/Game/MSPresets/MS_DefaultTextures/T_Normal` | `/Game/01_Character/Asset/Shared/SourcePacks/MSPresets/MS_DefaultTextures/T_Normal` | Texture2D | 이동 |
| `/Game/MSPresets/MS_DefaultTextures/T_srgb_Black` | `/Game/01_Character/Asset/Shared/SourcePacks/MSPresets/MS_DefaultTextures/T_srgb_Black` | Texture2D | 이동 |

## Mixed_Magic_4_VFX_Pack · 67개

| 이전 패키지 | 현재 패키지 | 종류 | 결과 |
| --- | --- | --- | --- |
| `/Game/Mixed_Magic_4_VFX_Pack/Color_Curve/Curve_Atlas` | `/Game/07_FX/SourcePacks/Mixed_Magic_4_VFX_Pack/Color_Curve/Curve_Atlas` | CurveLinearColorAtlas | 이동 |
| `/Game/Mixed_Magic_4_VFX_Pack/Color_Curve/Curve_Color_1` | `/Game/07_FX/SourcePacks/Mixed_Magic_4_VFX_Pack/Color_Curve/Curve_Color_1` | CurveLinearColor | 이동 |
| `/Game/Mixed_Magic_4_VFX_Pack/Color_Curve/Curve_Color_2` | `/Game/07_FX/SourcePacks/Mixed_Magic_4_VFX_Pack/Color_Curve/Curve_Color_2` | CurveLinearColor | 이동 |
| `/Game/Mixed_Magic_4_VFX_Pack/Color_Curve/Curve_Mask_1` | `/Game/07_FX/SourcePacks/Mixed_Magic_4_VFX_Pack/Color_Curve/Curve_Mask_1` | CurveLinearColor | 이동 |
| `/Game/Mixed_Magic_4_VFX_Pack/Color_Curve/Curve_Mask_2` | `/Game/07_FX/SourcePacks/Mixed_Magic_4_VFX_Pack/Color_Curve/Curve_Mask_2` | CurveLinearColor | 이동 |
| `/Game/Mixed_Magic_4_VFX_Pack/Color_Curve/Curve_Mask_3` | `/Game/07_FX/SourcePacks/Mixed_Magic_4_VFX_Pack/Color_Curve/Curve_Mask_3` | CurveLinearColor | 이동 |
| `/Game/Mixed_Magic_4_VFX_Pack/Color_Curve/Curve_Offset_1` | `/Game/07_FX/SourcePacks/Mixed_Magic_4_VFX_Pack/Color_Curve/Curve_Offset_1` | CurveLinearColor | 이동 |
| `/Game/Mixed_Magic_4_VFX_Pack/Color_Curve/Curve_Offset_2` | `/Game/07_FX/SourcePacks/Mixed_Magic_4_VFX_Pack/Color_Curve/Curve_Offset_2` | CurveLinearColor | 이동 |
| `/Game/Mixed_Magic_4_VFX_Pack/Color_Curve/Curve_Offset_3` | `/Game/07_FX/SourcePacks/Mixed_Magic_4_VFX_Pack/Color_Curve/Curve_Offset_3` | CurveLinearColor | 이동 |
| `/Game/Mixed_Magic_4_VFX_Pack/Function/MF_Texcord` | `/Game/07_FX/SourcePacks/Mixed_Magic_4_VFX_Pack/Function/MF_Texcord` | MaterialFunction | 이동 |
| `/Game/Mixed_Magic_4_VFX_Pack/Materials/Instance_Materials/MI_Basic_Tile_Inst_2` | `/Game/07_FX/SourcePacks/Mixed_Magic_4_VFX_Pack/Materials/Instance_Materials/MI_Basic_Tile_Inst_2` | MaterialInstanceConstant | 이동 |
| `/Game/Mixed_Magic_4_VFX_Pack/Materials/Instance_Materials/MI_Colorful_Inst_10` | `/Game/07_FX/SourcePacks/Mixed_Magic_4_VFX_Pack/Materials/Instance_Materials/MI_Colorful_Inst_10` | MaterialInstanceConstant | 이동 |
| `/Game/Mixed_Magic_4_VFX_Pack/Materials/Instance_Materials/MI_Colorful_Inst_13` | `/Game/07_FX/SourcePacks/Mixed_Magic_4_VFX_Pack/Materials/Instance_Materials/MI_Colorful_Inst_13` | MaterialInstanceConstant | 이동 |
| `/Game/Mixed_Magic_4_VFX_Pack/Materials/Instance_Materials/MI_Colorful_Inst_6` | `/Game/07_FX/SourcePacks/Mixed_Magic_4_VFX_Pack/Materials/Instance_Materials/MI_Colorful_Inst_6` | MaterialInstanceConstant | 이동 |
| `/Game/Mixed_Magic_4_VFX_Pack/Materials/Instance_Materials/MI_Colorful_Inst_8` | `/Game/07_FX/SourcePacks/Mixed_Magic_4_VFX_Pack/Materials/Instance_Materials/MI_Colorful_Inst_8` | MaterialInstanceConstant | 이동 |
| `/Game/Mixed_Magic_4_VFX_Pack/Materials/Instance_Materials/MI_Core_Inst_11` | `/Game/07_FX/SourcePacks/Mixed_Magic_4_VFX_Pack/Materials/Instance_Materials/MI_Core_Inst_11` | MaterialInstanceConstant | 이동 |
| `/Game/Mixed_Magic_4_VFX_Pack/Materials/Instance_Materials/MI_Core_Inst_4` | `/Game/07_FX/SourcePacks/Mixed_Magic_4_VFX_Pack/Materials/Instance_Materials/MI_Core_Inst_4` | MaterialInstanceConstant | 이동 |
| `/Game/Mixed_Magic_4_VFX_Pack/Materials/Instance_Materials/MI_Curve_Inst_3` | `/Game/07_FX/SourcePacks/Mixed_Magic_4_VFX_Pack/Materials/Instance_Materials/MI_Curve_Inst_3` | MaterialInstanceConstant | 이동 |
| `/Game/Mixed_Magic_4_VFX_Pack/Materials/Instance_Materials/MI_Curve_Inst_4` | `/Game/07_FX/SourcePacks/Mixed_Magic_4_VFX_Pack/Materials/Instance_Materials/MI_Curve_Inst_4` | MaterialInstanceConstant | 이동 |
| `/Game/Mixed_Magic_4_VFX_Pack/Materials/Instance_Materials/MI_Electric_Trail_Inst_1` | `/Game/07_FX/SourcePacks/Mixed_Magic_4_VFX_Pack/Materials/Instance_Materials/MI_Electric_Trail_Inst_1` | MaterialInstanceConstant | 이동 |
| `/Game/Mixed_Magic_4_VFX_Pack/Materials/Instance_Materials/MI_Electric_Trail_Inst_2` | `/Game/07_FX/SourcePacks/Mixed_Magic_4_VFX_Pack/Materials/Instance_Materials/MI_Electric_Trail_Inst_2` | MaterialInstanceConstant | 이동 |
| `/Game/Mixed_Magic_4_VFX_Pack/Materials/Instance_Materials/MI_Flare_Inst_1` | `/Game/07_FX/SourcePacks/Mixed_Magic_4_VFX_Pack/Materials/Instance_Materials/MI_Flare_Inst_1` | MaterialInstanceConstant | 이동 |
| `/Game/Mixed_Magic_4_VFX_Pack/Materials/Instance_Materials/MI_Flare_Inst_2` | `/Game/07_FX/SourcePacks/Mixed_Magic_4_VFX_Pack/Materials/Instance_Materials/MI_Flare_Inst_2` | MaterialInstanceConstant | 이동 |
| `/Game/Mixed_Magic_4_VFX_Pack/Materials/Instance_Materials/MI_Flare_Inst_4` | `/Game/07_FX/SourcePacks/Mixed_Magic_4_VFX_Pack/Materials/Instance_Materials/MI_Flare_Inst_4` | MaterialInstanceConstant | 이동 |
| `/Game/Mixed_Magic_4_VFX_Pack/Materials/Instance_Materials/MI_Lightning_Inst_1` | `/Game/07_FX/SourcePacks/Mixed_Magic_4_VFX_Pack/Materials/Instance_Materials/MI_Lightning_Inst_1` | MaterialInstanceConstant | 이동 |
| `/Game/Mixed_Magic_4_VFX_Pack/Materials/Instance_Materials/MI_Lightning_Inst_2` | `/Game/07_FX/SourcePacks/Mixed_Magic_4_VFX_Pack/Materials/Instance_Materials/MI_Lightning_Inst_2` | MaterialInstanceConstant | 이동 |
| `/Game/Mixed_Magic_4_VFX_Pack/Materials/Instance_Materials/MI_Ring_Inst_1` | `/Game/07_FX/SourcePacks/Mixed_Magic_4_VFX_Pack/Materials/Instance_Materials/MI_Ring_Inst_1` | MaterialInstanceConstant | 이동 |
| `/Game/Mixed_Magic_4_VFX_Pack/Materials/Instance_Materials/MI_Star_Inst_1` | `/Game/07_FX/SourcePacks/Mixed_Magic_4_VFX_Pack/Materials/Instance_Materials/MI_Star_Inst_1` | MaterialInstanceConstant | 이동 |
| `/Game/Mixed_Magic_4_VFX_Pack/Materials/Instance_Materials/MI_Sword_Slash_Inst_1` | `/Game/07_FX/SourcePacks/Mixed_Magic_4_VFX_Pack/Materials/Instance_Materials/MI_Sword_Slash_Inst_1` | MaterialInstanceConstant | 이동 |
| `/Game/Mixed_Magic_4_VFX_Pack/Materials/Instance_Materials/MI_Sword_Slash_Inst_2` | `/Game/07_FX/SourcePacks/Mixed_Magic_4_VFX_Pack/Materials/Instance_Materials/MI_Sword_Slash_Inst_2` | MaterialInstanceConstant | 이동 |
| `/Game/Mixed_Magic_4_VFX_Pack/Materials/Instance_Materials/MI_Sword_Slash_Inst_3` | `/Game/07_FX/SourcePacks/Mixed_Magic_4_VFX_Pack/Materials/Instance_Materials/MI_Sword_Slash_Inst_3` | MaterialInstanceConstant | 이동 |
| `/Game/Mixed_Magic_4_VFX_Pack/Materials/Instance_Materials/MI_Sword_Slash_Inst_4` | `/Game/07_FX/SourcePacks/Mixed_Magic_4_VFX_Pack/Materials/Instance_Materials/MI_Sword_Slash_Inst_4` | MaterialInstanceConstant | 이동 |
| `/Game/Mixed_Magic_4_VFX_Pack/Materials/Instance_Materials/MI_Sword_Slash_Inst_5` | `/Game/07_FX/SourcePacks/Mixed_Magic_4_VFX_Pack/Materials/Instance_Materials/MI_Sword_Slash_Inst_5` | MaterialInstanceConstant | 이동 |
| `/Game/Mixed_Magic_4_VFX_Pack/Materials/Instance_Materials/MI_Sword_Slash_Inst_6` | `/Game/07_FX/SourcePacks/Mixed_Magic_4_VFX_Pack/Materials/Instance_Materials/MI_Sword_Slash_Inst_6` | MaterialInstanceConstant | 이동 |
| `/Game/Mixed_Magic_4_VFX_Pack/Materials/Main_Materials/M_Basic_Tile` | `/Game/07_FX/SourcePacks/Mixed_Magic_4_VFX_Pack/Materials/Main_Materials/M_Basic_Tile` | Material | 이동 |
| `/Game/Mixed_Magic_4_VFX_Pack/Materials/Main_Materials/M_Colorful` | `/Game/07_FX/SourcePacks/Mixed_Magic_4_VFX_Pack/Materials/Main_Materials/M_Colorful` | Material | 이동 |
| `/Game/Mixed_Magic_4_VFX_Pack/Materials/Main_Materials/M_Core` | `/Game/07_FX/SourcePacks/Mixed_Magic_4_VFX_Pack/Materials/Main_Materials/M_Core` | Material | 이동 |
| `/Game/Mixed_Magic_4_VFX_Pack/Materials/Main_Materials/M_Curve` | `/Game/07_FX/SourcePacks/Mixed_Magic_4_VFX_Pack/Materials/Main_Materials/M_Curve` | Material | 이동 |
| `/Game/Mixed_Magic_4_VFX_Pack/Materials/Main_Materials/M_Electric_Trail` | `/Game/07_FX/SourcePacks/Mixed_Magic_4_VFX_Pack/Materials/Main_Materials/M_Electric_Trail` | Material | 이동 |
| `/Game/Mixed_Magic_4_VFX_Pack/Materials/Main_Materials/M_Flare` | `/Game/07_FX/SourcePacks/Mixed_Magic_4_VFX_Pack/Materials/Main_Materials/M_Flare` | Material | 이동 |
| `/Game/Mixed_Magic_4_VFX_Pack/Materials/Main_Materials/M_Lightning` | `/Game/07_FX/SourcePacks/Mixed_Magic_4_VFX_Pack/Materials/Main_Materials/M_Lightning` | Material | 이동 |
| `/Game/Mixed_Magic_4_VFX_Pack/Materials/Main_Materials/M_Ring` | `/Game/07_FX/SourcePacks/Mixed_Magic_4_VFX_Pack/Materials/Main_Materials/M_Ring` | Material | 이동 |
| `/Game/Mixed_Magic_4_VFX_Pack/Materials/Main_Materials/M_Star` | `/Game/07_FX/SourcePacks/Mixed_Magic_4_VFX_Pack/Materials/Main_Materials/M_Star` | Material | 이동 |
| `/Game/Mixed_Magic_4_VFX_Pack/Materials/Main_Materials/M_Sword_Slash` | `/Game/07_FX/SourcePacks/Mixed_Magic_4_VFX_Pack/Materials/Main_Materials/M_Sword_Slash` | Material | 이동 |
| `/Game/Mixed_Magic_4_VFX_Pack/Meshes/SM_18` | `/Game/07_FX/SourcePacks/Mixed_Magic_4_VFX_Pack/Meshes/SM_18` | StaticMesh | 이동 |
| `/Game/Mixed_Magic_4_VFX_Pack/Meshes/SM_20` | `/Game/07_FX/SourcePacks/Mixed_Magic_4_VFX_Pack/Meshes/SM_20` | StaticMesh | 이동 |
| `/Game/Mixed_Magic_4_VFX_Pack/Meshes/SM_6` | `/Game/07_FX/SourcePacks/Mixed_Magic_4_VFX_Pack/Meshes/SM_6` | StaticMesh | 이동 |
| `/Game/Mixed_Magic_4_VFX_Pack/Meshes/SM_9` | `/Game/07_FX/SourcePacks/Mixed_Magic_4_VFX_Pack/Meshes/SM_9` | StaticMesh | 이동 |
| `/Game/Mixed_Magic_4_VFX_Pack/Textures/T_Basic_Tile` | `/Game/07_FX/SourcePacks/Mixed_Magic_4_VFX_Pack/Textures/T_Basic_Tile` | Texture2D | 이동 |
| `/Game/Mixed_Magic_4_VFX_Pack/Textures/T_Noise_1` | `/Game/07_FX/SourcePacks/Mixed_Magic_4_VFX_Pack/Textures/T_Noise_1` | Texture2D | 이동 |
| `/Game/Mixed_Magic_4_VFX_Pack/Textures/T_Noise_3` | `/Game/07_FX/SourcePacks/Mixed_Magic_4_VFX_Pack/Textures/T_Noise_3` | Texture2D | 이동 |
| `/Game/Mixed_Magic_4_VFX_Pack/Textures/T_Noise_4` | `/Game/07_FX/SourcePacks/Mixed_Magic_4_VFX_Pack/Textures/T_Noise_4` | Texture2D | 이동 |
| `/Game/Mixed_Magic_4_VFX_Pack/Textures/T_Noise_5` | `/Game/07_FX/SourcePacks/Mixed_Magic_4_VFX_Pack/Textures/T_Noise_5` | Texture2D | 이동 |
| `/Game/Mixed_Magic_4_VFX_Pack/Textures/T_Noise_6` | `/Game/07_FX/SourcePacks/Mixed_Magic_4_VFX_Pack/Textures/T_Noise_6` | Texture2D | 이동 |
| `/Game/Mixed_Magic_4_VFX_Pack/Textures/T_Noise_7` | `/Game/07_FX/SourcePacks/Mixed_Magic_4_VFX_Pack/Textures/T_Noise_7` | Texture2D | 이동 |
| `/Game/Mixed_Magic_4_VFX_Pack/Textures/T_Noise_9` | `/Game/07_FX/SourcePacks/Mixed_Magic_4_VFX_Pack/Textures/T_Noise_9` | Texture2D | 이동 |
| `/Game/Mixed_Magic_4_VFX_Pack/Textures/T_Shape_1` | `/Game/07_FX/SourcePacks/Mixed_Magic_4_VFX_Pack/Textures/T_Shape_1` | Texture2D | 이동 |
| `/Game/Mixed_Magic_4_VFX_Pack/Textures/T_Shape_15` | `/Game/07_FX/SourcePacks/Mixed_Magic_4_VFX_Pack/Textures/T_Shape_15` | Texture2D | 이동 |
| `/Game/Mixed_Magic_4_VFX_Pack/Textures/T_Shape_16` | `/Game/07_FX/SourcePacks/Mixed_Magic_4_VFX_Pack/Textures/T_Shape_16` | Texture2D | 이동 |
| `/Game/Mixed_Magic_4_VFX_Pack/Textures/T_Shape_4` | `/Game/07_FX/SourcePacks/Mixed_Magic_4_VFX_Pack/Textures/T_Shape_4` | Texture2D | 이동 |
| `/Game/Mixed_Magic_4_VFX_Pack/Textures/T_Shape_5` | `/Game/07_FX/SourcePacks/Mixed_Magic_4_VFX_Pack/Textures/T_Shape_5` | Texture2D | 이동 |
| `/Game/Mixed_Magic_4_VFX_Pack/Textures/T_Shape_6` | `/Game/07_FX/SourcePacks/Mixed_Magic_4_VFX_Pack/Textures/T_Shape_6` | Texture2D | 이동 |
| `/Game/Mixed_Magic_4_VFX_Pack/Textures/T_Shape_8` | `/Game/07_FX/SourcePacks/Mixed_Magic_4_VFX_Pack/Textures/T_Shape_8` | Texture2D | 이동 |
| `/Game/Mixed_Magic_4_VFX_Pack/Textures/T_Shape_9` | `/Game/07_FX/SourcePacks/Mixed_Magic_4_VFX_Pack/Textures/T_Shape_9` | Texture2D | 이동 |
| `/Game/Mixed_Magic_4_VFX_Pack/VFX/Electric_Slash/NS_Electric_Trail` | `/Game/07_FX/SourcePacks/Mixed_Magic_4_VFX_Pack/VFX/Electric_Slash/NS_Electric_Trail` | NiagaraSystem | 이동 |
| `/Game/Mixed_Magic_4_VFX_Pack/VFX/Sword_Slash_Projectile/NS_Sword_Slash_Hit` | `/Game/07_FX/SourcePacks/Mixed_Magic_4_VFX_Pack/VFX/Sword_Slash_Projectile/NS_Sword_Slash_Hit` | NiagaraSystem | 이동 |
| `/Game/Mixed_Magic_4_VFX_Pack/VFX/Sword_Slash_Projectile/NS_Sword_Slash_Projectile_Static` | `/Game/07_FX/SourcePacks/Mixed_Magic_4_VFX_Pack/VFX/Sword_Slash_Projectile/NS_Sword_Slash_Projectile_Static` | NiagaraSystem | 이동 |

## Movement_VFX · 17개

| 이전 패키지 | 현재 패키지 | 종류 | 결과 |
| --- | --- | --- | --- |
| `/Game/Movement_VFX/Materials/MI_Cloudtrail` | `/Game/07_FX/SourcePacks/Movement_VFX/Materials/MI_Cloudtrail` | MaterialInstanceConstant | 이동 |
| `/Game/Movement_VFX/Materials/MI_Shockwave` | `/Game/07_FX/SourcePacks/Movement_VFX/Materials/MI_Shockwave` | MaterialInstanceConstant | 이동 |
| `/Game/Movement_VFX/Materials/MI_Shockwave02` | `/Game/07_FX/SourcePacks/Movement_VFX/Materials/MI_Shockwave02` | MaterialInstanceConstant | 이동 |
| `/Game/Movement_VFX/Materials/M_MasterVFX` | `/Game/07_FX/SourcePacks/Movement_VFX/Materials/M_MasterVFX` | Material | 이동 |
| `/Game/Movement_VFX/Materials/Mesh-Based_Materials/M_DashWake` | `/Game/07_FX/SourcePacks/Movement_VFX/Materials/Mesh-Based_Materials/M_DashWake` | Material | 이동 |
| `/Game/Movement_VFX/Materials/Textures/SeamlessTextures/T_StripeNoise` | `/Game/07_FX/SourcePacks/Movement_VFX/Materials/Textures/SeamlessTextures/T_StripeNoise` | Texture2D | 이동 |
| `/Game/Movement_VFX/Materials/Textures/SeamlessTextures/T_VFXChunknoise` | `/Game/07_FX/SourcePacks/Movement_VFX/Materials/Textures/SeamlessTextures/T_VFXChunknoise` | Texture2D | 이동 |
| `/Game/Movement_VFX/Materials/Textures/T_Circle` | `/Game/07_FX/SourcePacks/Movement_VFX/Materials/Textures/T_Circle` | Texture2D | 이동 |
| `/Game/Movement_VFX/Materials/Textures/T_Shockwave_01` | `/Game/07_FX/SourcePacks/Movement_VFX/Materials/Textures/T_Shockwave_01` | Texture2D | 이동 |
| `/Game/Movement_VFX/Materials/Textures/T_SmokeRibbon` | `/Game/07_FX/SourcePacks/Movement_VFX/Materials/Textures/T_SmokeRibbon` | Texture2D | 이동 |
| `/Game/Movement_VFX/Materials/Textures/T_SoftShockwave` | `/Game/07_FX/SourcePacks/Movement_VFX/Materials/Textures/T_SoftShockwave` | Texture2D | 이동 |
| `/Game/Movement_VFX/Materials/Textures/T_Wake_Ribbon` | `/Game/07_FX/SourcePacks/Movement_VFX/Materials/Textures/T_Wake_Ribbon` | Texture2D | 이동 |
| `/Game/Movement_VFX/Models/SM_VFXBullet` | `/Game/07_FX/SourcePacks/Movement_VFX/Models/SM_VFXBullet` | StaticMesh | 이동 |
| `/Game/Movement_VFX/Models/SM_VFXRing` | `/Game/07_FX/SourcePacks/Movement_VFX/Models/SM_VFXRing` | StaticMesh | 이동 |
| `/Game/Movement_VFX/Models/SM_VFXWarpBowl` | `/Game/07_FX/SourcePacks/Movement_VFX/Models/SM_VFXWarpBowl` | StaticMesh | 이동 |
| `/Game/Movement_VFX/VFX/Dashes/NS_DashRing` | `/Game/07_FX/SourcePacks/Movement_VFX/VFX/Dashes/NS_DashRing` | NiagaraSystem | 이동 · 옛 리디렉터 D: 보관 후 제거 |
| `/Game/Movement_VFX/VFX/Dashes/NS_Speedwaves` | `/Game/07_FX/SourcePacks/Movement_VFX/VFX/Dashes/NS_Speedwaves` | NiagaraSystem | 이동 · 옛 리디렉터 D: 보관 후 제거 |

## SciFi · 1개

| 이전 패키지 | 현재 패키지 | 종류 | 결과 |
| --- | --- | --- | --- |
| `/Game/SciFi/Combat/Player/CounterRush/Montages/M_CounterRush_Stellar` | D: 백업 | AnimMontage | D: 보관 후 프로젝트 제거 |

## SlashFX_SoftTofu · 56개

| 이전 패키지 | 현재 패키지 | 종류 | 결과 |
| --- | --- | --- | --- |
| `/Game/SlashFX_SoftTofu/Material/MF_Gradation_Cheap` | `/Game/07_FX/SourcePacks/SlashFX_SoftTofu/Material/MF_Gradation_Cheap` | MaterialFunction | 이동 |
| `/Game/SlashFX_SoftTofu/Material/M_Crack` | `/Game/07_FX/SourcePacks/SlashFX_SoftTofu/Material/M_Crack` | Material | 이동 |
| `/Game/SlashFX_SoftTofu/Material/M_Helix_00` | `/Game/07_FX/SourcePacks/SlashFX_SoftTofu/Material/M_Helix_00` | Material | 이동 |
| `/Game/SlashFX_SoftTofu/Material/M_SW_distort_Sprite` | `/Game/07_FX/SourcePacks/SlashFX_SoftTofu/Material/M_SW_distort_Sprite` | Material | 이동 |
| `/Game/SlashFX_SoftTofu/Material/M_Slash_M_STV` | `/Game/07_FX/SourcePacks/SlashFX_SoftTofu/Material/M_Slash_M_STV` | Material | 이동 |
| `/Game/SlashFX_SoftTofu/Material/M_Spark` | `/Game/07_FX/SourcePacks/SlashFX_SoftTofu/Material/M_Spark` | Material | 이동 |
| `/Game/SlashFX_SoftTofu/Material/M_shokW_basic` | `/Game/07_FX/SourcePacks/SlashFX_SoftTofu/Material/M_shokW_basic` | Material | 이동 |
| `/Game/SlashFX_SoftTofu/Material/M_slash_impact_Distortion` | `/Game/07_FX/SourcePacks/SlashFX_SoftTofu/Material/M_slash_impact_Distortion` | Material | 이동 |
| `/Game/SlashFX_SoftTofu/Material/instance/MI_Crack_Inst_2` | `/Game/07_FX/SourcePacks/SlashFX_SoftTofu/Material/instance/MI_Crack_Inst_2` | MaterialInstanceConstant | 이동 |
| `/Game/SlashFX_SoftTofu/Material/instance/MI_Helix_00_Inst_5` | `/Game/07_FX/SourcePacks/SlashFX_SoftTofu/Material/instance/MI_Helix_00_Inst_5` | MaterialInstanceConstant | 이동 |
| `/Game/SlashFX_SoftTofu/Material/instance/MI_Helix_00_Inst_6` | `/Game/07_FX/SourcePacks/SlashFX_SoftTofu/Material/instance/MI_Helix_00_Inst_6` | MaterialInstanceConstant | 이동 |
| `/Game/SlashFX_SoftTofu/Material/instance/MI_SW_distort_Sprite_Inst` | `/Game/07_FX/SourcePacks/SlashFX_SoftTofu/Material/instance/MI_SW_distort_Sprite_Inst` | MaterialInstanceConstant | 이동 |
| `/Game/SlashFX_SoftTofu/Material/instance/MI_Slash_M_4` | `/Game/07_FX/SourcePacks/SlashFX_SoftTofu/Material/instance/MI_Slash_M_4` | MaterialInstanceConstant | 이동 |
| `/Game/SlashFX_SoftTofu/Material/instance/MI_Spark_Inst` | `/Game/07_FX/SourcePacks/SlashFX_SoftTofu/Material/instance/MI_Spark_Inst` | MaterialInstanceConstant | 이동 |
| `/Game/SlashFX_SoftTofu/Material/instance/MI_Spark_Inst2_3` | `/Game/07_FX/SourcePacks/SlashFX_SoftTofu/Material/instance/MI_Spark_Inst2_3` | MaterialInstanceConstant | 이동 |
| `/Game/SlashFX_SoftTofu/Material/instance/MI_Spark_Inst5` | `/Game/07_FX/SourcePacks/SlashFX_SoftTofu/Material/instance/MI_Spark_Inst5` | MaterialInstanceConstant | 이동 |
| `/Game/SlashFX_SoftTofu/Material/instance/MI_Spark_Inst5_2` | `/Game/07_FX/SourcePacks/SlashFX_SoftTofu/Material/instance/MI_Spark_Inst5_2` | MaterialInstanceConstant | 이동 |
| `/Game/SlashFX_SoftTofu/Material/instance/MI_Spark_Inst6_2` | `/Game/07_FX/SourcePacks/SlashFX_SoftTofu/Material/instance/MI_Spark_Inst6_2` | MaterialInstanceConstant | 이동 |
| `/Game/SlashFX_SoftTofu/Material/instance/MI_shokW_basic_Inst1` | `/Game/07_FX/SourcePacks/SlashFX_SoftTofu/Material/instance/MI_shokW_basic_Inst1` | MaterialInstanceConstant | 이동 |
| `/Game/SlashFX_SoftTofu/Material/instance/MI_shokW_basic_Inst1_2` | `/Game/07_FX/SourcePacks/SlashFX_SoftTofu/Material/instance/MI_shokW_basic_Inst1_2` | MaterialInstanceConstant | 이동 |
| `/Game/SlashFX_SoftTofu/Niagara/Basic/NS_Hit_Parrying` | `/Game/07_FX/SourcePacks/SlashFX_SoftTofu/Niagara/Basic/NS_Hit_Parrying` | NiagaraSystem | 이동 · 옛 리디렉터 D: 보관 후 제거 |
| `/Game/SlashFX_SoftTofu/Niagara/NET_UEFN_Default_SoftTofu` | `/Game/07_FX/SourcePacks/SlashFX_SoftTofu/Niagara/NET_UEFN_Default_SoftTofu` | NiagaraEffectType | 이동 |
| `/Game/SlashFX_SoftTofu/Niagara/NMS_Color_Core` | `/Game/07_FX/SourcePacks/SlashFX_SoftTofu/Niagara/NMS_Color_Core` | NiagaraScript | 이동 |
| `/Game/SlashFX_SoftTofu/Niagara/Wind/NS_BottomSpark_Wind` | `/Game/07_FX/SourcePacks/SlashFX_SoftTofu/Niagara/Wind/NS_BottomSpark_Wind` | NiagaraSystem | 이동 |
| `/Game/SlashFX_SoftTofu/Niagara/Wind/NS_Charge_Energy_Wind` | `/Game/07_FX/SourcePacks/SlashFX_SoftTofu/Niagara/Wind/NS_Charge_Energy_Wind` | NiagaraSystem | 이동 · 옛 리디렉터 D: 보관 후 제거 |
| `/Game/SlashFX_SoftTofu/Niagara/Wind/NS_Hit_Slash_Wind` | `/Game/07_FX/SourcePacks/SlashFX_SoftTofu/Niagara/Wind/NS_Hit_Slash_Wind` | NiagaraSystem | 이동 · 옛 리디렉터 D: 보관 후 제거 |
| `/Game/SlashFX_SoftTofu/Niagara/Wind/NS_Slash_Wind` | `/Game/07_FX/SourcePacks/SlashFX_SoftTofu/Niagara/Wind/NS_Slash_Wind` | NiagaraSystem | 이동 |
| `/Game/SlashFX_SoftTofu/Niagara/Wind/NS_Sword_Pierce_Wind` | `/Game/07_FX/SourcePacks/SlashFX_SoftTofu/Niagara/Wind/NS_Sword_Pierce_Wind` | NiagaraSystem | 이동 |
| `/Game/SlashFX_SoftTofu/Resource/Audio/Hit/SC_Hit_Cue` | `/Game/07_FX/SourcePacks/SlashFX_SoftTofu/Resource/Audio/Hit/SC_Hit_Cue` | SoundCue | 이동 · 옛 리디렉터 D: 보관 후 제거 |
| `/Game/SlashFX_SoftTofu/Resource/Audio/Hit/SW_Hit_02` | `/Game/07_FX/SourcePacks/SlashFX_SoftTofu/Resource/Audio/Hit/SW_Hit_02` | SoundWave | 이동 |
| `/Game/SlashFX_SoftTofu/Resource/Audio/SA_Attenuation_Short` | `/Game/07_FX/SourcePacks/SlashFX_SoftTofu/Resource/Audio/SA_Attenuation_Short` | SoundAttenuation | 이동 |
| `/Game/SlashFX_SoftTofu/Resource/Audio/SharpSlash/SC_Basic_Slash_Cue` | `/Game/07_FX/SourcePacks/SlashFX_SoftTofu/Resource/Audio/SharpSlash/SC_Basic_Slash_Cue` | SoundCue | 이동 · 옛 리디렉터 D: 보관 후 제거 |
| `/Game/SlashFX_SoftTofu/Resource/Audio/SharpSlash/SW_Basic_Slash_03` | `/Game/07_FX/SourcePacks/SlashFX_SoftTofu/Resource/Audio/SharpSlash/SW_Basic_Slash_03` | SoundWave | 이동 |
| `/Game/SlashFX_SoftTofu/Resource/Audio/SharpSlash/SW_Parrying_01` | `/Game/07_FX/SourcePacks/SlashFX_SoftTofu/Resource/Audio/SharpSlash/SW_Parrying_01` | SoundWave | 이동 |
| `/Game/SlashFX_SoftTofu/Resource/Audio/SharpSlash/SW_Parrying_01_Cue` | `/Game/07_FX/SourcePacks/SlashFX_SoftTofu/Resource/Audio/SharpSlash/SW_Parrying_01_Cue` | SoundCue | 이동 · 옛 리디렉터 D: 보관 후 제거 |
| `/Game/SlashFX_SoftTofu/Resource/Audio/charge/SC_Charging_Cue` | `/Game/07_FX/SourcePacks/SlashFX_SoftTofu/Resource/Audio/charge/SC_Charging_Cue` | SoundCue | 이동 · 옛 리디렉터 D: 보관 후 제거 |
| `/Game/SlashFX_SoftTofu/Resource/Audio/charge/SW_Charging` | `/Game/07_FX/SourcePacks/SlashFX_SoftTofu/Resource/Audio/charge/SW_Charging` | SoundWave | 이동 |
| `/Game/SlashFX_SoftTofu/Resource/Mesh/SM_HelixCenter_M` | `/Game/07_FX/SourcePacks/SlashFX_SoftTofu/Resource/Mesh/SM_HelixCenter_M` | StaticMesh | 이동 |
| `/Game/SlashFX_SoftTofu/Resource/Mesh/SM_Slash_HighPoly` | `/Game/07_FX/SourcePacks/SlashFX_SoftTofu/Resource/Mesh/SM_Slash_HighPoly` | StaticMesh | 이동 |
| `/Game/SlashFX_SoftTofu/Resource/Mesh/SM_Wind_Highpoly` | `/Game/07_FX/SourcePacks/SlashFX_SoftTofu/Resource/Mesh/SM_Wind_Highpoly` | StaticMesh | 이동 |
| `/Game/SlashFX_SoftTofu/Resource/Mesh/SM_Wind_Lowpoly` | `/Game/07_FX/SourcePacks/SlashFX_SoftTofu/Resource/Mesh/SM_Wind_Lowpoly` | StaticMesh | 이동 |
| `/Game/SlashFX_SoftTofu/Resource/Texture/T_Cloud_Blur_M` | `/Game/07_FX/SourcePacks/SlashFX_SoftTofu/Resource/Texture/T_Cloud_Blur_M` | Texture2D | 이동 |
| `/Game/SlashFX_SoftTofu/Resource/Texture/T_Crack_04` | `/Game/07_FX/SourcePacks/SlashFX_SoftTofu/Resource/Texture/T_Crack_04` | Texture2D | 이동 |
| `/Game/SlashFX_SoftTofu/Resource/Texture/T_Flare_M` | `/Game/07_FX/SourcePacks/SlashFX_SoftTofu/Resource/Texture/T_Flare_M` | Texture2D | 이동 |
| `/Game/SlashFX_SoftTofu/Resource/Texture/T_FractalNoise_M_05` | `/Game/07_FX/SourcePacks/SlashFX_SoftTofu/Resource/Texture/T_FractalNoise_M_05` | Texture2D | 이동 |
| `/Game/SlashFX_SoftTofu/Resource/Texture/T_Nebula_Tiled_39` | `/Game/07_FX/SourcePacks/SlashFX_SoftTofu/Resource/Texture/T_Nebula_Tiled_39` | Texture2D | 이동 |
| `/Game/SlashFX_SoftTofu/Resource/Texture/T_Noise_Fractal_04` | `/Game/07_FX/SourcePacks/SlashFX_SoftTofu/Resource/Texture/T_Noise_Fractal_04` | Texture2D | 이동 |
| `/Game/SlashFX_SoftTofu/Resource/Texture/T_OF_GLow_01` | `/Game/07_FX/SourcePacks/SlashFX_SoftTofu/Resource/Texture/T_OF_GLow_01` | Texture2D | 이동 |
| `/Game/SlashFX_SoftTofu/Resource/Texture/T_Rock2x2` | `/Game/07_FX/SourcePacks/SlashFX_SoftTofu/Resource/Texture/T_Rock2x2` | Texture2D | 이동 |
| `/Game/SlashFX_SoftTofu/Resource/Texture/T_Slash_Crack_01` | `/Game/07_FX/SourcePacks/SlashFX_SoftTofu/Resource/Texture/T_Slash_Crack_01` | Texture2D | 이동 |
| `/Game/SlashFX_SoftTofu/Resource/Texture/T_Spark_M` | `/Game/07_FX/SourcePacks/SlashFX_SoftTofu/Resource/Texture/T_Spark_M` | Texture2D | 이동 |
| `/Game/SlashFX_SoftTofu/Resource/Texture/T_shockW_w7_07` | `/Game/07_FX/SourcePacks/SlashFX_SoftTofu/Resource/Texture/T_shockW_w7_07` | Texture2D | 이동 |
| `/Game/SlashFX_SoftTofu/Resource/Texture/T_shockWave_02` | `/Game/07_FX/SourcePacks/SlashFX_SoftTofu/Resource/Texture/T_shockWave_02` | Texture2D | 이동 |
| `/Game/SlashFX_SoftTofu/Resource/Texture/T_shockWave_03` | `/Game/07_FX/SourcePacks/SlashFX_SoftTofu/Resource/Texture/T_shockWave_03` | Texture2D | 이동 |
| `/Game/SlashFX_SoftTofu/Resource/Texture/T_slash_02` | `/Game/07_FX/SourcePacks/SlashFX_SoftTofu/Resource/Texture/T_slash_02` | Texture2D | 이동 |
| `/Game/SlashFX_SoftTofu/Resource/Texture/T_slash_0523` | `/Game/07_FX/SourcePacks/SlashFX_SoftTofu/Resource/Texture/T_slash_0523` | Texture2D | 이동 |

## SlashTrail_SoftTofu · 23개

| 이전 패키지 | 현재 패키지 | 종류 | 결과 |
| --- | --- | --- | --- |
| `/Game/SlashTrail_SoftTofu/DemoRoom/M_Character_` | `/Game/07_FX/SourcePacks/SlashTrail_SoftTofu/DemoRoom/M_Character_` | Material | 이동 |
| `/Game/SlashTrail_SoftTofu/Material/Instances/MF_Gradation_Cheap` | `/Game/07_FX/SourcePacks/SlashTrail_SoftTofu/Material/Instances/MF_Gradation_Cheap` | MaterialFunction | 이동 |
| `/Game/SlashTrail_SoftTofu/Material/M_Helix_Slash` | `/Game/07_FX/SourcePacks/SlashTrail_SoftTofu/Material/M_Helix_Slash` | Material | 이동 |
| `/Game/SlashTrail_SoftTofu/Material/SlashTrail/Instances/MI_SlashTrail_LightSaber` | `/Game/07_FX/SourcePacks/SlashTrail_SoftTofu/Material/SlashTrail/Instances/MI_SlashTrail_LightSaber` | MaterialInstanceConstant | 이동 |
| `/Game/SlashTrail_SoftTofu/Material/SlashTrail/Instances/MI_SlashTrail_Wind_` | `/Game/07_FX/SourcePacks/SlashTrail_SoftTofu/Material/SlashTrail/Instances/MI_SlashTrail_Wind_` | MaterialInstanceConstant | 이동 |
| `/Game/SlashTrail_SoftTofu/Material/SlashTrail/M_SlashTrail_Master` | `/Game/07_FX/SourcePacks/SlashTrail_SoftTofu/Material/SlashTrail/M_SlashTrail_Master` | Material | 이동 |
| `/Game/SlashTrail_SoftTofu/Niagara/LightSaber/NS_SlashTrail_LightSaber_Loop` | D: 변경 전 복원본 | NiagaraSystem | 비교본 D: 보관 후 제거 |
| `/Game/SlashTrail_SoftTofu/Niagara/NET_UEFN_Default_SoftTofu` | `/Game/07_FX/SourcePacks/SlashTrail_SoftTofu/Niagara/NET_UEFN_Default_SoftTofu` | NiagaraEffectType | 이동 |
| `/Game/SlashTrail_SoftTofu/Niagara/NMS_Color_Core` | `/Game/07_FX/SourcePacks/SlashTrail_SoftTofu/Niagara/NMS_Color_Core` | NiagaraScript | 이동 |
| `/Game/SlashTrail_SoftTofu/Niagara/Wind/NS_SlashTrail_Wind_Loop` | `/Game/07_FX/SourcePacks/SlashTrail_SoftTofu/Niagara/Wind/NS_SlashTrail_Wind_Loop` | NiagaraSystem | 이동 |
| `/Game/SlashTrail_SoftTofu/Resource/ColorCurve/CA_C_SlashTrail` | `/Game/07_FX/SourcePacks/SlashTrail_SoftTofu/Resource/ColorCurve/CA_C_SlashTrail` | CurveLinearColorAtlas | 이동 |
| `/Game/SlashTrail_SoftTofu/Resource/ColorCurve/CC_DarkSlash` | `/Game/07_FX/SourcePacks/SlashTrail_SoftTofu/Resource/ColorCurve/CC_DarkSlash` | CurveLinearColor | 이동 |
| `/Game/SlashTrail_SoftTofu/Resource/ColorCurve/CC_Laser_2` | `/Game/07_FX/SourcePacks/SlashTrail_SoftTofu/Resource/ColorCurve/CC_Laser_2` | CurveLinearColor | 이동 |
| `/Game/SlashTrail_SoftTofu/Resource/Texture/T_CloudTiled_03_M` | `/Game/07_FX/SourcePacks/SlashTrail_SoftTofu/Resource/Texture/T_CloudTiled_03_M` | Texture2D | 이동 |
| `/Game/SlashTrail_SoftTofu/Resource/Texture/T_Clouds` | `/Game/07_FX/SourcePacks/SlashTrail_SoftTofu/Resource/Texture/T_Clouds` | Texture2D | 이동 |
| `/Game/SlashTrail_SoftTofu/Resource/Texture/T_Fire_M_BW` | `/Game/07_FX/SourcePacks/SlashTrail_SoftTofu/Resource/Texture/T_Fire_M_BW` | Texture2D | 이동 |
| `/Game/SlashTrail_SoftTofu/Resource/Texture/T_FractalNoise_M_05` | `/Game/07_FX/SourcePacks/SlashTrail_SoftTofu/Resource/Texture/T_FractalNoise_M_05` | Texture2D | 이동 |
| `/Game/SlashTrail_SoftTofu/Resource/Texture/T_Ice_01` | `/Game/07_FX/SourcePacks/SlashTrail_SoftTofu/Resource/Texture/T_Ice_01` | Texture2D | 이동 |
| `/Game/SlashTrail_SoftTofu/Resource/Texture/T_Test` | `/Game/07_FX/SourcePacks/SlashTrail_SoftTofu/Resource/Texture/T_Test` | Texture2D | 이동 |
| `/Game/SlashTrail_SoftTofu/Resource/Texture/T_ice_4` | `/Game/07_FX/SourcePacks/SlashTrail_SoftTofu/Resource/Texture/T_ice_4` | Texture2D | 이동 |
| `/Game/SlashTrail_SoftTofu/Resource/Texture/T_slash_Ribbon` | `/Game/07_FX/SourcePacks/SlashTrail_SoftTofu/Resource/Texture/T_slash_Ribbon` | Texture2D | 이동 |
| `/Game/SlashTrail_SoftTofu/Resource/Texture/T_slash_Ribbon_01` | `/Game/07_FX/SourcePacks/SlashTrail_SoftTofu/Resource/Texture/T_slash_Ribbon_01` | Texture2D | 이동 |
| `/Game/SlashTrail_SoftTofu/Resource/mesh/SM_HelixCenter_M` | `/Game/07_FX/SourcePacks/SlashTrail_SoftTofu/Resource/mesh/SM_HelixCenter_M` | StaticMesh | 이동 |
