# W09 전투 마감 · 실행 및 검증

UE 5.4와 Win64 Development Editor로 Annihilator 보스전과 드로이드 일반전을 한 체크아웃에서 검증했다. 에디터·게임의 기본 맵은 보스전이다.

| 전투 | 에디터 패키지 경로 | 확인한 플레이 |
| --- | --- | --- |
| Annihilator | `/Game/99_Environment/SciFi/Maps/Annihilator/L_SciFi_Annihilator` | 패턴 101의 다섯 타격을 연속 패링. BE는 100씩 500까지 올랐고 플레이어 HP 3,000·실드 200이 유지됐다. |
| 드로이드 일반전 | `/Game/99_Environment/Droids/Maps/L_Droid_Skirmish` | 단발·반사 PIE 통과. 패링할 때 BE를 1회 지급하고 반사탄이 실제 적중할 때 대상의 피해·Balance를 처리했다. |

## 원본 프로젝트 이관 · 2026-12-08

원본 Portfolio의 공용 플레이어는 두 맵에서 같은 BP를 사용하며 락온 기본값은 −10°다. 일반 피격 회복 제한은 배치 보스 1.6초, Striker·Ranger 각 0초다.

| 확인 항목 | 원본에서 확인한 내용 |
| --- | --- |
| 1배속 PIE | 두 맵에서 가드 이동, 평타 4타, 슬래시 전용 시퀀스 3구간을 확인했다. 보스 101은 5연속 패링 후 첫 평타로 복귀했다. |
| Windows Cook | 1,719개 패키지를 쿠킹했고 두 레벨 산출물을 확인했다. 오류 0건, 경고 0건이다. |
| 에셋 복원 | 로컬 배포 번들의 패키지 1,573개를 빈 검증 폴더에 설치한 뒤 원본과 SHA-256이 모두 일치했다. |
| 프로파일링 | 콘텐츠 레지스트리에서 28개 레벨의 의존성을 재조회했다. 정리본에 있던 패키지의 참조가 모두 일치했다. |

### 원본 main 재검증

촬영과 후속 편집은 원본 `C:/UE5_Portfolio/Portfolio_UE5.4_verGit/Portfolio/Portfolio.uproject`에서 진행한다. 두 맵의 실행 경로는 이 문서 첫 표에 있다. `w09-encounters-fresh`는 경로와 승인된 에셋을 비교한 기준이다.

| 항목 | 측정 결과 |
| --- | --- |
| 보스 피격 | 일반 피격은 게임 시각 4.883초에 시작해 6.483초에 끝났다. 6.933초와 8.150초의 후속 일반 피격 리액션은 억제됐다. 초기 상태를 복원해 대조한 두 맵의 공격 키와 피해·넉백 설정 29개가 모두 같았다. |
| 1배속 전투 | 145cm 거리의 보스 101 다섯 타격을 모두 패링하고 회수 후 첫 평타를 재생했다. 일반전 단발과 탄 반사 테스트도 통과했다. |
| 회귀 | 피격 기한, 처형 체력 경계, 처치 후 결과 화면 전환, 러시 거리 계획, 러시 FOV 5개 테스트가 통과했다. 공용 플레이어의 가드 진입과 패링 데이터 5행을 읽기 전용으로 확인했다. |
| 프로파일링·Cook | 프로파일링 맵 26개의 GameMode·배치 액터 수·라벨이 기준 기록과 일치했다. 원본 main에서 Windows Cook을 다시 실행해 두 맵 산출물과 오류·경고 0건을 확인했다. |
| 외부 참조 | 원본 전체에서 확인한 미해결 소프트 경로는 9개다. 재질의 텍스처 7개, IK Rig의 옛 Quinn 메시 1개, 뒤회피 시퀀스의 옛 Celeste 메시 1개이며 이관 전에도 같은 경로를 해석할 수 없었다. 소유자는 공급사 재질, IK Rig, 애니메이션이다. 해당 경로에 대한 하드 참조는 0개다. 외부 에셋의 공개 재배포 권한은 미확인이므로 라이선스 보유자용 로컬 번들에 보관했다. |

**기능별 병합 기록**

| PR | 병합 SHA | 검토 결과 |
| --- | --- | --- |
| [#178 일반 피격 회복 기한](https://github.com/Razria93/Portfolio_UE5.4_verGit/pull/178) | `d778700ce639b61018f3e3172fd6cdcc27a43a09` | 독립 빌드에서 베타 공격의 누락 헤더를 찾아 수정했다. 해당 PR 소스로 Win64 에디터 빌드와 피격 회귀를 통과했다. |
| [#179 정식 에셋 이관](https://github.com/Razria93/Portfolio_UE5.4_verGit/pull/179) | `5003421e85ab2387b549e03cde1fb936dff8a443` | 이전 원격 패키지 554개의 실제 내용을 보관했다. 복원된 1,573개 패키지로 보스 1.6초와 일반전 단발·반사 PIE를 독립 확인했다. |
| [#180 촬영본 검증 및 실행 경로](https://github.com/Razria93/Portfolio_UE5.4_verGit/pull/180) | `20fc9a6cc24fd61cab48212d9abf923b01c36cb0` | 공용 플레이어 편집 경로와 두 정식 맵의 실행 안내를 검증했다. |

최종 원본의 커밋과 근거 파일 해시는 로컬 `output/w09-original-final/filming-release.json`과 D: 백업의 `after/verification/filming-release.json`에 기록한다.

로컬 복원 루트는 `D:/UE5_Archive/ProjectStellar/2026-12-08-W09-Original-Capture`다. 초기 파일은 `checkpoints/initial`, 에셋 복원 번들은 `after/EncounterContent`, 기존 소스·설정 편집의 증분 사본은 `after/FilmingOriginalOverlay`에 있다. 원본의 기존 미커밋 작업은 작업 폴더에 보존했다. 두 기능 PR의 실제 diff와 재검증 로그는 각각 `output/code-review/w09-original-integration`와 `output/w09-original-final`에서 확인할 수 있다.

## 정리본 검증 이력 · 2026-12-08

작업 위치는 `w09-encounters-fresh/Portfolio`, Git 기준점은 `acd6ad24387f1021531c653f034c334b2f53a55c`이다. 아래 결과는 경로 변경과 재시작을 마친 로컬 체크아웃에서 확인했다. 이전 릴리스 PR과 병합 SHA는 아래에 이력으로 보존했다.

### 2번 슬래시 전용 시퀀스

`AM_Stellar_BetaSlash`의 세 구간을 `Skills/Slash/AS_Stellar_BetaSlash`로 연결했다. 평타 4타 몽타주와 원본 시퀀스는 변경 전 백업과 바이트 단위로 일치한다. 저장 후 새 에디터에서 원본·복제본 147개 본 트랙의 F0~F114 자세, 루트 모션 설정, 몽타주 구간·노티파이와 재생 길이 2.267초를 대조했다.

보스전과 드로이드 일반전 모두 1배속 PIE에서 평타 1~4타와 2번 슬래시를 입력했다. 평타 4타는 기존 시퀀스, 슬래시 세 구간은 모두 새 시퀀스로 재생됐다. [저장 참조·재생 데이터](</D:/UE5_Archive/ProjectStellar/2026-12-08-W09-Slash-Sequence/evidence/split15-reloaded.json>) · [보스전](</D:/UE5_Archive/ProjectStellar/2026-12-08-W09-Slash-Sequence/evidence/split15-pie-boss.json>) · [일반전](</D:/UE5_Archive/ProjectStellar/2026-12-08-W09-Slash-Sequence/evidence/split15-pie-droid.json>)

최신 런타임 복원은 [Restore-SlashSnapshot.ps1](</D:/UE5_Archive/ProjectStellar/2026-12-08-W09-Slash-Sequence/after/Restore-SlashSnapshot.ps1>)에 `-ProjectRoot`로 대상 프로젝트를 지정한다. 기존 D: 번들의 파일 1,354개를 재사용하고 변경된 두 패키지를 별도로 보관했다. 전체 1,356개를 현재 체크아웃과 해시 대조했고 별도 폴더에서 이전 몽타주를 새 버전으로 교체하고 전용 시퀀스를 복원했다. [복원 결과](</D:/UE5_Archive/ProjectStellar/2026-12-08-W09-Slash-Sequence/after/verification.json>) · [변경 전 해시](</D:/UE5_Archive/ProjectStellar/2026-12-08-W09-Slash-Sequence/before/sha256.json>)

### 무기·FX·몽타주 정리 후 검증

현재 편집·실행 위치는 `w09-encounters-fresh/Portfolio`다. 기존 사용자 편집을 포함한 전후 해시·소스 코드·UE 저장 참조를 대조했다. [슬래시 분리 전 복원 매니페스트](</D:/UE5_Archive/ProjectStellar/2026-12-08-W09-Weapon-FX-Final/after/restore-manifest.json>) · [독립 복원 프로젝트](</D:/UE5_Archive/ProjectStellar/2026-12-08-W09-Weapon-FX-Final/after/restore-check/Portfolio/Portfolio.uproject>)

| 검증 | 관찰 결과 |
| --- | --- |
| 저장·재로드 | 최종 1,574개 패키지의 클래스·의존성, 두 맵의 플레이어 액션 연결, 검사 대상 108개의 목록을 비교했다. 몽타주의 재생 구간·노티파이와 가드 블렌드스페이스 샘플도 일치했다. |
| 보스전 1배속 PIE | 가드 자세로 약 191cm 이동했다. 일반 공격 1~4타와 2번 슬래시를 실제 입력으로 재생했다. 슬래시 실행 시 BE 800→400을 관측했다. 패턴 101 다섯 타격 연속 패링과 회수 후 입력 다음 프레임에 시작한 첫 평타를 확인했다. |
| Q와 카운터 | 적중 시 접촉 FX·피해·충격파 각각 1회, 헛침 시 모두 0회였다. Q는 백색 전용 시스템, 카운터는 색상 설정 0.55와 정식 라이트세이버 리본의 활성 프레임을 확인했다. |
| 드로이드 일반전 1배속 PIE | Striker 장착 무기는 `GivatSword/BP_Striker_GivatSword`였다. 사망 뒤 몸과 무기 양쪽의 디졸브 시스템이 활성화되고 대상이 제거됐다. Ranger 단발·반사와 소총 디졸브가 포함된 검사를 통과했다. |
| 빌드·Windows Cook | Win64 에디터 빌드 완료. 두 맵 Cook 오류·경고 0건. 전투 회귀 11건과 일반전 2건 통과. 추가 경로 검사 4건 중 3건 통과. |
| 별도 복원 | 정식 스크립트로 런타임 패키지 1,355개 설치. 편집용 파일을 포함한 2,229개 SHA-256 대조. D: 복원본의 두 맵·패키지 참조·액션·검사 대상 시그니처가 작업본과 일치했다. |

**남은 기존 검사 1건.** `Portfolio.Weapon.Trail.FeedbackLifecycle`은 창이 닫힌 즉시 모든 궤적이 숨겨진다고 검사한다. 이동 전 D: 복원본과 이동 후 작업본 모두 같은 단언 두 곳에서 실패했다. `ACWeaponActor::SetTrailComponentActive`는 잔여 파티클 완료를 허용한 정의에서 Niagara를 비활성화한 뒤 가시성을 유지한다. 해당 계약과 테스트 기대값은 별도 후속 검토 항목이다. [이동 전 동일 검사](</D:/UE5_Archive/ProjectStellar/2026-12-08-W09-Weapon-FX-Final/evidence/f14-before-trail-lifecycle.log>) · [이동 후 동일 검사](</D:/UE5_Archive/ProjectStellar/2026-12-08-W09-Weapon-FX-Final/evidence/f14-path-tests.log>)

[PIE·자동검사 상세 결과](</D:/UE5_Archive/ProjectStellar/2026-12-08-W09-Weapon-FX-Final/evidence/f14-results.json>) · [Windows Cook](</D:/UE5_Archive/ProjectStellar/2026-12-08-W09-Weapon-FX-Final/evidence/f14-windows-cook.log>) · [에디터 코드 6개 경로 비교](../../../output/code-review/W09-weapon-fx-folders/Code_Review.html)

### 기능별 폴더 정리 이후의 최종 검증

이전 단계의 복원 번들은 `D:/UE5_Archive/ProjectStellar/2026-12-08-W09-Feature-Folders/after/EncounterContent`이다. 아래 결과는 189개 에셋을 이동하고 저장한 뒤 새 에디터에서 얻었다. 프로젝트와 번들에는 같은 전투 설정을 담았다. [기능별 편집 위치와 보존 목록](W09_Content_Asset_Ledger_KR.md#기능별-최종-폴더와-검증--2026-12-08)

| 확인 항목 | 이번 체크아웃에서 관찰한 결과 |
| --- | --- |
| 이동 전 백업 | `before/restore-check/Portfolio`에 2,245개 파일을 복원하고 SHA-256을 대조했다. 기존 객체 931개를 재사용했고 1,314개를 증분 보관했다. |
| 에셋·재생·연결 | 네 기능군을 순차 이동하고 각각 새 에디터에서 전체 패키지 참조와 두 맵의 플레이어 액션을 대조했다. 최종 패키지 1,584개의 타입·참조가 경로 변환 후 일치했다. 시퀀스의 시작·중간·끝을 포함한 최대 다섯 시점의 본 자세, 루트 설정, 몽타주의 슬롯·구간·노티파이, 블렌드스페이스 샘플, 무기 궤적 데이터의 소켓·FX 정의를 비교했다. |
| 보스전 1배속 PIE | 101 다섯 타격을 연속 패링했다. HP 3,000·실드 200을 유지했고 회수 후 첫 평타는 입력 다음 프레임에 시작했다. Q와 카운터 러시는 각각 적중 시 피해·접촉 FX·충격파 1회, 헛침 시 모두 0회였다. Q는 백색 전용 시스템, 카운터는 기존 접촉 시스템과 리본 계열의 색상 설정 0.55를 확인했다. FX는 재생 인스턴스와 설정을 기준으로 확인했다. |
| 드로이드 일반전 1배속 PIE | 공용 플레이어와 락온 기본값 −10°를 확인했다. `SingleShotPIE`와 `ReflectionPIE`가 모두 통과했다. |
| 빌드·Cook | Win64 Development Editor 빌드 및 전투 자동 검사 11건을 통과했다. Windows Cook은 오류·경고 0건으로 끝났고 두 맵의 `.umap` 산출물을 확인했다. |
| 별도 복원·재로드 | 정식 복원 스크립트로 런타임 패키지 1,355개를 설치한 다음 편집용 파일까지 포함해 2,239개의 SHA-256을 대조했다. `after/restore-check/Portfolio`에서 UE를 새로 열어 두 맵을 로드했다. 작업본과 복원본의 타입·참조·플레이어 액션·확인 대상 재생 설정이 일치했다. |

[1배속 PIE·자동 검사 집계](</D:/UE5_Archive/ProjectStellar/2026-12-08-W09-Feature-Folders/evidence/f13-results.json>) · [Windows Cook](</D:/UE5_Archive/ProjectStellar/2026-12-08-W09-Feature-Folders/evidence/f13-windows-cook.log>) · [복원 체크아웃 열기](</D:/UE5_Archive/ProjectStellar/2026-12-08-W09-Feature-Folders/after/restore-check/Portfolio/Portfolio.uproject>) · [복원 매니페스트](</D:/UE5_Archive/ProjectStellar/2026-12-08-W09-Feature-Folders/after/restore-manifest.json>) · [에디터 검사 경로 코드 변경](../../../output/code-review/W09-feature-folders/Code_Review.html)

### 편집할 대표 에셋

| 대상 | 정식 패키지 또는 폴더 | 실제 연결 |
| --- | --- | --- |
| 두 맵의 플레이어 | `/Game/01_Character/01_Player/Stellar/BP_Player_Stellar` · 같은 폴더의 `ABP_Stellar` | 두 GameMode가 같은 BP를 스폰한다. 부모는 CPlayer이고 `CameraSetup.TargetLockOrbitYaw` 기본값은 −10°다. 컴포넌트 34개, 액션 18개, 리액션 14개, 피해 설정 11개를 대조했다. |
| Quinn | `/Game/01_Character/01_Player/Quinn` | `BP_Player_Quinn`과 `ABP_Quinn` 두 개를 둔다. 두 정식 전투는 Stellar를 사용한다. |
| 보스 | `/Game/01_Character/03_Boss/Annihilator` | `BP_Boss_Annihilator`에서 `ABP_Annihilator`를 쓴다. 맵 배치 개체와 새로 스폰한 개체 양쪽에서 확인했다. |
| Striker · 근거리 | `/Game/01_Character/02_Enemy/Droids/Striker` | `BP_Enemy_Striker`와 `ABP_Striker`. 기존 화이트의 공격과 검을 유지하고 배치 액터·표시 이름을 연결했다. |
| Ranger · 원거리 | `/Game/01_Character/02_Enemy/Droids/Ranger` | `BP_Enemy_Ranger`와 `ABP_Ranger`. 기존 밀리터리의 단발·반사 경로를 확인했다. 소총 디졸브 재질의 `MF_DissolveEdge` 참조를 이관 전 보관본에서 복구했다. |
| 실전 패링 | `/Game/04_Montage/Stellar/Defense/Parry` | 좌상 `AM_Stellar_Parry_UpL`은 V02, 좌하 `AM_Stellar_Parry_LowL`과 우상 `AM_Stellar_Parry_UpR`은 V09, 우하 `AM_Stellar_Parry_LowR`은 V08에서 왔다. 방향 정보가 없을 때는 우상을 쓴다. |

### 쇼크웨이브 3타의 역그립과 회수

원본 영상 0:20~0:26의 세 번째 분리 동작과 Sword Animset Pro의 `Attack_Combo_02_03_Anim`을 대조했다. 원본을 60fps로 샘플링하면 오른손에 대한 무기 본 회전이 F9 부근에 180°가 되고, 역그립을 유지한 뒤 F90 부근에 원래 그립으로 돌아온다. 쇼크웨이브의 세 번째 클립은 전체 시퀀스 F34에 시작한다. [제작사 시연 0:20](https://www.youtube.com/watch?v=Xq-Tvn6MxZE&t=20s)

`/Game/04_Montage/Stellar/Skills/AM_Stellar_Shockwave`의 `SwordGrip` 트랙에 쇼크웨이브 전용 검 회전 Notify State를 추가했다. Stellar의 손잡이 피벗 기준으로 F34부터 7프레임에 걸쳐 뒤집고, F100부터 F124까지 원래 그립으로 회수한다. 몸 동작은 기존 시퀀스를 사용한다.

| 최종 Annihilator 보스전 · 1배속 PIE | 이전 | 보정 후 |
| --- | --- | --- |
| F81.9 검날 선분과 머리 본의 거리 | 3.48cm | 32.24cm |
| F75~90 샘플 중 최소 거리 | 3.48cm | 27.03cm |
| 투사체가 처음 관측된 프레임 | 13 · 31 · 54 | 13 · 31 · 54 |
| 종료 후 손잡이 회전 · BE 잔량 | 0° · 800 | 0° · 800 |

같은 보스전과 카메라에서 3번 입력으로 촬영했다. 거리는 실제 무기의 `TrailStart`~`TrailEnd` 선분과 머리 본 사이에서 측정했다. 정식 복원 번들 `2026-12-08-W09-Fresh-Content/after/EncounterContent`에는 몽타주 한 파일을 갱신했다. 이전 복원 체크아웃에는 이전 몽타주가 있고, 증분 보관 폴더 `D:/UE5_Archive/ProjectStellar/2026-12-08-W09-Shockwave-Grip`의 `before`와 `after`에는 변경 전후 파일이 있다. [1배속 비교 영상](</D:/UE5_Archive/ProjectStellar/2026-12-08-W09-Shockwave-Grip/evidence/Shockwave-Grip-PIE-1x.mp4>) · [F82 비교](</D:/UE5_Archive/ProjectStellar/2026-12-08-W09-Shockwave-Grip/evidence/Shockwave-Grip-F82.jpg>)

### 쇼크웨이브 번개와 패링 회수 3종 · 2026-12-08

편집 위치는 `C:/Users/starb/.codex/worktrees/w09-encounters-fresh/Portfolio`의 작업 트리이며 기준 커밋은 `acd6ad24`다. 실전 검수 레벨은 `/Game/99_Environment/SciFi/Maps/Annihilator/L_SciFi_Annihilator`다. 아래 영상에서 왼쪽이 작업 직전, 오른쪽이 수정 후다. 동일 거리·카메라, 고정 60Hz의 1배속 PIE로 촬영했다.

| 확인 항목 | 변경과 결과 | 비교 영상 |
| --- | --- | --- |
| 쇼크웨이브 번개 | `AM_Stellar_Shockwave`의 기존 번개를 장착 무기 메시의 `TrailStart`에 연결했다. 역그립에서 원래 검날과 벌어졌던 방향 오차가 최대 180°에서 0.01° 미만으로 줄었다. | [정면·측면 1배속](</D:/UE5_Archive/ProjectStellar/2026-12-08-W09-BladeFX-ParryRecovery/evidence/Shockwave-1x.mp4>) |
| 우상 패링 | `AS_Stellar_Parry_UpR_Recovery`의 원본 300fps 기준 F5~45에서 F50 자세로 감속했다. F49→50의 검끝 이동은 21.20cm에서 0.001cm 미만, F0~50의 최대 인접 키 이동은 0.80cm다. | [우상 1배속](</D:/UE5_Archive/ProjectStellar/2026-12-08-W09-BladeFX-ParryRecovery/evidence/UpR-1x.mp4>) |
| 우하 패링 | `AS_Stellar_Parry_LowR_Recovery`의 60fps F0~8에서 F9 자세로 수렴시켰다. F8→9의 검끝 이동은 64.09cm에서 0.001cm 미만, F0~9의 최대 인접 키 이동은 11.88cm다. | [우하 1배속](</D:/UE5_Archive/ProjectStellar/2026-12-08-W09-BladeFX-ParryRecovery/evidence/LowR-1x.mp4>) |
| 좌상 패링 | `AS_Stellar_Parry_UpL_Recovery`의 `lowerarm_l`과 `spine_02` 보정을 본 키에 구웠다. 재로드 후 변환 커브는 0개이고, 24개 자세에서 왼손과 검끝의 최대 차이는 각각 0.001cm 미만이다. | [좌상 1배속](</D:/UE5_Archive/ProjectStellar/2026-12-08-W09-BladeFX-ParryRecovery/evidence/UpL-1x.mp4>) |

**쇼크웨이브 회수와 중단.** 두 촬영에서 번개는 F3부터 F71.9까지 같은 87개 샘플에서 한 개씩 관측됐다. 정상 종료 시점은 기존과 같고, F49 강제 몽타주 중단 뒤에도 효과가 종료됐다. 투사체 최초 관측 프레임은 F13·31·54, 사용 후 BE는 800이었다. F79~84는 정면과 측면을 프레임별로 보았다. 검이 머리를 통과하는 모습은 관찰되지 않았고, 검날 선분과 머리 본의 최소 거리는 27.73cm였다. 이는 머리 메시 표면의 거리와 구분한다. [F79~84 정면·측면](</D:/UE5_Archive/ProjectStellar/2026-12-08-W09-BladeFX-ParryRecovery/evidence/Shockwave-F79-F84.jpg>) · [F52 번개 위치](</D:/UE5_Archive/ProjectStellar/2026-12-08-W09-BladeFX-ParryRecovery/evidence/Shockwave-side-MontageF52.jpg>)

**패링 실전 연결.** 우상 F50 이후와 우하 F9 이후의 모든 본 로컬 회전은 작업 전과 0.001° 이내로 일치했다. 패링 영상은 시퀀스 단독 재생 뒤 접촉·회수 몽타주를 이어 보여준다. 별도 보스 101 PIE에서는 기존 검수 입력으로 다섯 타격을 패링했고 HP 3,000·실드 200을 유지했으며 BE는 500이었다. 회수가 끝난 뒤 첫 평타 입력 후 한 프레임에 `AM_Stellar_Combo_01_01`이 시작됐다. [보스 101 판정 기록](</D:/UE5_Archive/ProjectStellar/2026-12-08-W09-BladeFX-ParryRecovery/evidence/motion4-101-first-attack.json>)

**빌드와 복원.** Win64 Development Editor 빌드가 통과했고, D: 증분본에서 네 에셋을 격리 폴더로 실제 복원해 해시를 대조했다. 변경 전·후 보관 위치는 `D:/UE5_Archive/ProjectStellar/2026-12-08-W09-BladeFX-ParryRecovery/before`와 `D:/UE5_Archive/ProjectStellar/2026-12-08-W09-BladeFX-ParryRecovery/after`다. 현재 체크아웃의 정식 콘텐츠 번들 1,354개 항목이 모두 설치본과 일치했다. 이미 역그립을 적용한 이전 몽타주에서도 복원할 수 있게 승인된 이전 해시를 추가했고, 별도 편집본을 넣은 복원 시험에서는 덮어쓰기가 거부됐다. [코드 변경 전후](</D:/UE5_Archive/ProjectStellar/2026-12-08-W09-BladeFX-ParryRecovery/evidence/Code_Review.html>)

**사용자 검토 결과.** 쇼크웨이브 번개와 좌상 패링 회수는 채택했다. 우상·우하 회수는 두 시퀀스에서 흔들림이 더 두드러져 재작업 대상으로 돌렸다. 위의 작은 인접 키 이동량은 보정의 시각 품질을 입증하지 않는다. 기존에 정지하던 구간에 연결 자세를 향하는 움직임을 넣어, 우상 검끝은 F50까지 약 21.2cm 움직인 직후 F62까지 약 19.5cm 되돌아온다. 우하는 F9까지 약 64.1cm 움직인 직후 F12까지 약 65.5cm 되돌아온다. 우상 수치는 원본 300fps, 우하는 60fps 기준이다. 두 몽타주의 회수 재생은 각각 F50·F9에서 시작하므로 101 패링과 첫 평타 통과는 시퀀스 앞부분의 시각 검증과 별개다. 검수 의견을 기록한 시점에 체크아웃과 D: 정식 복원 번들에는 직전 보정본이 들어 있다.

동작 검토 뒤 다음 단위에서 세부 폴더 이동·개명과 두 정식 맵의 Windows Cook을 진행한다.

### 우상 패링 · 처짐과 되돌림을 삭제한 검수 시안

대상은 `w09-encounters-fresh/Portfolio`의 우상 패링이다. 시안은 `/Game/Developers/StellarReview/Parry/UpR_ReleaseCut`에 저장했다. 원본 비교에는 직전 보정 이전 D: 백업의 회수 시퀀스를 썼다. 정식 접촉·회수·몽타주의 해시는 정식 번들과 일치한다. 시안의 순서는 정지한 검을 유지하고 손·상체가 움직이는 시점에 해제를 시작하는 것이다.

| 원본 회수 프레임 · 300fps | 검날과 손의 움직임 | 시안 |
| --- | --- | --- |
| F0~49 | 검날이 수평 위 11.37°에 머문다. | F49를 정지 기준으로 삼았다. |
| F50 | 검날 각도가 3.56°로 떨어진다. 검끝은 20.67cm, 검날 시작점은 1.76cm 내려간다. | 처짐 자세를 삭제했다. |
| F51~62 | 검날이 다시 올라 F62에서 11.37°로 돌아온다. | 되돌림까지 포함한 F50~62의 13개 샘플을 제거하고 같은 수의 F49 자세로 채웠다. |
| F63 이후 | 처음에는 검날 각도를 유지하면서 손과 검이 함께 내려간다. | 원본 해제 궤적을 따라가며 F63~73에서 시작 자세와의 작은 차이만 줄였다. F74부터는 원본 전신 로컬 회전과의 차이가 0.001° 미만이다. |

**본 회전 진단.** F50 자세에서 본 하나의 회전을 F49로 돌리고, 원본 무기의 `TrailStart`와 `TrailEnd`를 손 계층에서 다시 계산했다. 아래 값은 각 본을 독립적으로 되돌린 결과다. 오른손의 복합 회전이 칼을 기울였고, 오른팔·척추 회전 일부는 그 하강을 상쇄했다.

| 본 | F49→50 회전량 | 해당 회전만 원복했을 때 검끝 높이 |
| --- | ---: | ---: |
| `hand_r` | 10.90° · 직전 본 로컬 축 (+0.590, +0.623, −0.513) | +23.97cm |
| `lowerarm_r` | 4.53° | −0.91cm |
| `upperarm_r` | 0.34° | −0.61cm |
| `spine_02` | 1.60° | −1.70cm |
| `upperarm_l`, `lowerarm_l`, `hand_l` | 3.89°, 3.60°, 9.28° | 각각 0cm. 왼팔은 오른손에 붙은 검에 직접 영향을 주지 않는다. |

**몽타주 연결.** 원본은 60fps 접촉 F15~30에서 이미 처진 자세를 유지하고, 해당 자세와 같은 회수 F50에서 이어진다. 시안용 접촉 사본은 F0~5를 보존하고 F6~15에서 높은 정지 자세에 도달한다. F15~30이 그 자세를 유지한다. 재로드한 시안에서 접촉 끝과 회수 시작의 검끝 차이는 0.001cm 미만이다. 몽타주의 슬롯·재생 범위·속도와 완료 Notify(0.725초)는 원본과 같다.

**팔과 검의 움직임.** 최종 보스전 PIE에서 원본과 시안을 같은 두 카메라로 촬영했다. 실제 검 소켓이 정지 구간에서 약 11.37°를 유지했다. 정면 사선·측면 사선 영상과 프레임 대조에서 연결 순간 팔꿈치나 손목이 뒤집히는 모습은 관찰되지 않았다. F63~74의 본 길이 축 기준 인접 키 최대 회전은 오른쪽 전완 3.37°(원본 해제 2.85°), 오른손 1.28°(원본 0.94°)였다. 시퀀스와 몽타주는 플레이 재생 배율 1.0으로 촬영했고 회수 에셋의 원래 속도 0.8을 적용했다. 각 각도를 2회 반복한다. [회수 시퀀스 1배속](</D:/UE5_Archive/ProjectStellar/2026-12-08-W09-UpR-ReleaseCut/evidence/UpR-Recovery-1x.mp4>) · [몽타주 1배속](</D:/UE5_Archive/ProjectStellar/2026-12-08-W09-UpR-ReleaseCut/evidence/UpR-Montage-1x.mp4>) · [팔과 검의 연속 자세](</D:/UE5_Archive/ProjectStellar/2026-12-08-W09-UpR-ReleaseCut/evidence/Montage-arm-review.jpg>)

**상태.** 에디터에서 `Animations/AS_Stellar_Parry_UpR_Recovery_ReleaseCut`과 `Montages/AM_Stellar_Parry_UpR_ReleaseCut`을 열어 비교할 수 있다. 이 시안은 아래 우상 정식 반영 단계에서 채택했다. 검수 패키지 3개의 보관 경로는 `D:/UE5_Archive/ProjectStellar/2026-12-08-W09-UpR-ReleaseCut/preview`다. [본별 진단](</D:/UE5_Archive/ProjectStellar/2026-12-08-W09-UpR-ReleaseCut/evidence/motion5-upr-diagnosis.json>) · [재로드·PIE 측정](</D:/UE5_Archive/ProjectStellar/2026-12-08-W09-UpR-ReleaseCut/evidence/motion5-upr-verification.json>)

### 우상 패링 정식 반영과 우하 회수 검수

**우상 · 채택 완료.** 공용 플레이어가 참조하는 `/Game/04_Montage/Stellar/Defense/AM_Stellar_Parry_UpR`의 정식 접촉·회수 시퀀스 두 개에 승인 자세를 적용했다. 저장·재로드한 전신 본의 위치·스케일은 승인 시안과 일치하고 로컬 회전 최대 차이는 0.00062° 이하다. 완료 Notify는 0.725초다. 최종 Annihilator 보스전 PIE에서 101 다섯 타격을 전부 패링했고 실제 재생 목록에 정식 우상이 있었다. HP 3,000·실드 200을 유지했고 회수 후 첫 평타 입력 다음 프레임에 `AM_Stellar_Combo_01_01`이 재생됐다. 정식 D: 번들과 해시 목록을 갱신하고 직전 버전 사본에서 두 시퀀스를 복원해 SHA-256을 대조했다. [101 연속 패링·첫 평타 기록](</D:/UE5_Archive/ProjectStellar/2026-12-08-W09-UpR-Approved-LowR-ReleaseCut/evidence/motion6-101-first-attack.json>)

**우하 · 시안 검토 대기.** 보정 전 회수 원본은 60fps다. F0~8은 검을 고정한다. F8→9에서 검끝이 64.1cm 이동하고 28.1cm 내려간다. 이때 `hand_r`이 31.53°, `lowerarm_r`이 17.21° 회전한다. F9에서 하나의 본만 F8 회전으로 되돌리면 검끝은 각각 32.64cm와 15.30cm 올라간다. 각 수치는 같은 F9 자세에서 독립적으로 측정했다. F10~12에서 검이 되돌아오고 F13부터 양손과 검이 함께 내려가며 해제를 시작한다. [우하 본별 진단](</D:/UE5_Archive/ProjectStellar/2026-12-08-W09-UpR-Approved-LowR-ReleaseCut/evidence/motion6-lowr-diagnosis.json>)

| 구간 | 편집 및 확인 결과 |
| --- | --- |
| 회수 F9~12 | 처짐·되돌림 네 프레임을 도려내고 F8 정지 자세를 네 프레임 복제했다. PIE 검날 기울기는 수평 기준 −4.56°를 유지했다. |
| 회수 F13~17 | 원본 해제 동작의 시작 속도와 정지 자세 차이를 보간했다. 첫 구간의 미세한 검 기울기 반전도 보정했다. F18부터 전신 로컬 자세가 원본과 0.001° 이내로 일치했다. |
| 접촉과 몽타주 | 원본 접촉이 이미 F15~30에서 낮은 자세로 멈춰 있어 시안용 접촉도 맞췄다. 첫 F0~3은 원본을 유지하고 F4~15에서 F8 기준 자세에 도달해 F30까지 유지한다. 접촉 끝과 회수 시작의 검끝 위치 차이는 0.001cm 미만이다. 몽타주 길이 0.85초, 회수 시작 오프셋 0.15초, 완료 Notify 0.7833초다. |
| 팔 동작 | 같은 정면·측면 사선의 1배속 PIE에서 촬영한 시퀀스·몽타주의 연결을 프레임으로 비교했다. 양팔이 순간적으로 뒤집히는 장면은 관찰되지 않았다. 해제 초입 F13~18의 한 프레임 최대 축 비틀림은 오른쪽 전완 33.84°→24.61°, 오른손 9.60°→5.90°였다. |

우하 영상은 왼쪽이 보정 전 원본이고 오른쪽이 시안이다. 각 각도를 두 번씩 재생한다. 검수 몽타주는 `/Game/Developers/StellarReview/Parry/LowR_ReleaseCut/Montages/AM_Stellar_Parry_LowR_ReleaseCut`이다. [회수 시퀀스 1배속](</D:/UE5_Archive/ProjectStellar/2026-12-08-W09-UpR-Approved-LowR-ReleaseCut/evidence/LowR-Recovery-1x.mp4>) · [몽타주 1배속](</D:/UE5_Archive/ProjectStellar/2026-12-08-W09-UpR-Approved-LowR-ReleaseCut/evidence/LowR-Montage-1x.mp4>) · [팔 연속 자세](</D:/UE5_Archive/ProjectStellar/2026-12-08-W09-UpR-Approved-LowR-ReleaseCut/evidence/Montage-arm-review.jpg>) · [정식본·시안 검증](</D:/UE5_Archive/ProjectStellar/2026-12-08-W09-UpR-Approved-LowR-ReleaseCut/evidence/motion6-verification.json>)

### 우상·우하 패링 · 원본 방어 자세에서 해제하는 검수 시안

`w09-encounters-fresh/Portfolio`에서 두 방향 모두 보정 전 접촉·회수 원본을 기준으로 시안을 만들었다. 원본 접촉의 밀림·복귀·정지를 기준으로 잡고, 회수 시퀀스의 처음을 그 정지 자세에 맞췄다. 검수 폴더는 `/Game/Developers/StellarReview/Parry/GuardReturn`이다. 우상은 원본 접촉 사본을 사용하고 우하는 보관본과 해시가 같은 접촉을 직접 사용한다. 두 방향 모두 영상 검토 후 채택을 결정한다.

| 방향 | 유지한 원본과 편집한 구간 | 정식 보스전 레벨에서 촬영한 1배속 비교 |
| --- | --- | --- |
| 우상 | 원본 접촉 F0~30. 회수는 원본 300fps의 F50 자세로 F62까지 정지한 뒤 F63부터 해제한다. F96 이후는 원본이다. | [시퀀스](</D:/UE5_Archive/ProjectStellar/2026-12-08-W09-Parry-GuardReturn-Review/evidence/UpR-Recovery-1x.mp4>) · [몽타주](</D:/UE5_Archive/ProjectStellar/2026-12-08-W09-Parry-GuardReturn-Review/evidence/UpR-Montage-1x.mp4>) |
| 우하 | 원본 접촉 F0~30. 회수는 원본 60fps의 F9 자세로 F12까지 정지한 뒤 F13부터 해제한다. F19 이후는 원본이다. | [시퀀스](</D:/UE5_Archive/ProjectStellar/2026-12-08-W09-Parry-GuardReturn-Review/evidence/LowR-Recovery-1x.mp4>) · [몽타주](</D:/UE5_Archive/ProjectStellar/2026-12-08-W09-Parry-GuardReturn-Review/evidence/LowR-Montage-1x.mp4>) |

회수 단독 재생에서도 같은 정지 자세로 시작한다. 재로드한 두 시안에서 접촉 31개 자세의 모든 본 위치·회전·스케일 차이는 0이었다. PIE 몽타주 접촉 구간의 검끝 위치 차이도 0cm였다. 원본의 회수 초입에서 검끝이 다시 솟은 높이는 우상 18.98cm·우하 31.99cm였고, 시안에서는 두 방향 모두 0.01cm 미만이었다. 정면·측면 사선에서 찍은 해제 구간에서 손목이나 팔꿈치가 한 프레임에 뒤집히는 모습은 관찰되지 않았다. 우상 회수 초입 오른쪽 전완의 프레임당 최대 축 비틀림은 원본 3.18°·시안 3.43°, 우하는 33.84°·15.43°였다. 노티파이·슬롯·세그먼트 범위·속도·길이는 원본과 대조했다.

촬영한 대상은 보스전 레벨의 실제 플레이어와 장착 검으로 재생한 검수 시퀀스 및 몽타주다. 플레이어 BP의 정식 패링 연결은 영상 검토 대기다. 시안 5개는 `D:/UE5_Archive/ProjectStellar/2026-12-08-W09-Parry-GuardReturn-Review/preview`에 보관했다. [원본과 시안의 프레임·PIE 대조](</D:/UE5_Archive/ProjectStellar/2026-12-08-W09-Parry-GuardReturn-Review/evidence/motion8-results.json>)

### 우상·우하 패링 정식 채택과 보스 101 연속 패링

사용자가 앞의 GuardReturn 시안 두 방향을 채택했다. 정식 체크아웃은 `w09-encounters-fresh/Portfolio`이며 기준 HEAD는 `acd6ad24`이다. `/Game/04_Montage/Stellar/Defense/AM_Stellar_Parry_UpR`과 `AM_Stellar_Parry_LowR`가 읽는 정식 시퀀스 세 개를 갱신했다. 우상은 접촉(`UpR_Settle`)과 회수(`UpR_Recovery`), 우하는 회수(`LowR_Recovery`)다. 새 에디터에서 접촉 각 31개·회수 각 151개와 31개 샘플의 본 147개를 승인 시안과 대조했다. 두 몽타주의 세그먼트·슬롯·재생률·완료 노티파이도 대조했다. [재로드 대조 결과](</D:/UE5_Archive/ProjectStellar/2026-12-08-W09-Parry-GuardReturn-Release/evidence/motion9-verified.json>)

| 최종 SciFi 1배속 PIE | 관찰 결과 |
| --- | --- |
| 보스 101 연속 패링 | `L_SciFi_Annihilator`에서 시작 간격 145cm로 락온하고 포즈에 맞춰 E를 자동 입력했다. 다섯 번 모두 보스 검 충돌로 패링됐다. 순서는 좌하 → 우하 → 좌하 → 우상 → 우하다. 플레이어 HP 3,000과 실드 200이 유지됐고 BE가 0에서 500, 보스 Balance 누적이 0에서 5가 됐다. |
| 마지막 우하 회수와 첫 평타 | 영상 F462에서 좌클릭하고 F463에 `AM_Stellar_Combo_01_01`이 시작됐다. 검을 내리는 회수에서 평타로 이어졌고 전환 전후 연속 프레임에서 팔이 뒤집히거나 막은 자세를 다시 찍는 모습은 관찰되지 않았다. 보스 HP가 10,000에서 9,955로 줄었다. |
| 입력 시점 대조 | 같은 거리에서 마지막 타격 0.767초 뒤에 누른 입력은 평타로 연결되지 않았다. 우하 완료 노티파이는 몽타주 0.783초이고, 적중 0.800초 뒤에 입력한 촬영분에서 첫 평타가 시작됐다. |
| 복원 | 변경 전 패키지를 놓은 별도 복원 위치에서 정식 번들로 세 시퀀스를 복원해 SHA-256 일치를 확인했다. |

[최종 보스전 1배속 영상](</D:/UE5_Archive/ProjectStellar/2026-12-08-W09-Parry-GuardReturn-Release/evidence/SciFi-101-Parry-FirstLight-1x.mp4>) · [입력·패링 시각](</D:/UE5_Archive/ProjectStellar/2026-12-08-W09-Parry-GuardReturn-Release/evidence/motion9-filmA.json>) · [회수와 첫 평타 연속 프레임](</D:/UE5_Archive/ProjectStellar/2026-12-08-W09-Parry-GuardReturn-Release/evidence/handoff.jpg>) · [복원 결과](</D:/UE5_Archive/ProjectStellar/2026-12-08-W09-Parry-GuardReturn-Release/evidence/restore.txt>)

### Defense 폴더와 패링 단계 이름

현재 가드 시퀀스·몽타주는 각 캐릭터의 `Defense/Guard`, 패링은 `Defense/Parry`에서 연다. Stellar 네 방향의 접촉은 `Impact`, 회수는 `Recovery`다. 위 채택 기록에 나온 직전 경로와 이름의 현재 위치는 [W09 에셋 이동표](W09_Content_Asset_Ledger_KR.md#defense-후속-이동--guard와-parry)에서 찾을 수 있다. 이동 후 보스 101 다섯 번 연속 패링과 회수 후 첫 평타, 드로이드 일반전 단발·탄 반사 PIE를 확인했다. Stellar 구형 좌상 두 파일은 제거 후보로 보존했다.

### 폴더·작명과 구버전 처리

기존 패키지 1,640개를 대조해 1,208개의 경로 또는 이름을 변경했다. 보관 후 제거한 395개 패키지 중 321개는 리디렉터, 74개는 실제 에셋이다. 빈 디렉터리 311개를 정리했다. 최종 Content에는 1,576개 패키지가 있다. [에셋 1,640개 이동표](W09_Content_Asset_Ledger_KR.md)

| 종류 | 새 에셋을 둘 위치와 이름 |
| --- | --- |
| 캐릭터·컨트롤러 | 캐릭터 BP·ABP는 `01_Character/<분류>/<캐릭터>` 아래 함께 둔다. 소유자별 AI 컨트롤러는 `02_Controller/02_Enemy` 아래에 둔다. 공용 플레이어 컨트롤러는 `02_Controller/01_Player/Shared`에 둔다. |
| 동작·몽타주 | `03_Animation/<소유자>/<동작>/AS_<소유자>_<동작>`, `04_Montage/<소유자>/<동작>/AM_<소유자>_<동작>`을 기준으로 삼는다. 방향은 승인된 `UpL`·`LowL`·`UpR`·`LowR` 표기를 따른다. Blend Space는 `05_BlendSpace`, 접두사는 `BS_`다. |
| FX·무기 | 프로젝트 FX는 `07_FX/<소유자 또는 Shared>/<용도>` 아래 재질·텍스처·Niagara 등 타입별로 둔다. 접두사는 `NS_`, `M_`, `MI_`, `MF_`, `T_`를 사용한다. 공급사 구조를 보관할 때는 각 도메인의 `SourcePacks` 아래 둔다. Striker 검 공급본은 `06_Weapon/Droids/Striker/SourcePacks/Fab/GivatSword`에 있다. |
| 비교·이후 채택 | 검수 시안은 기능별 버전과 타입을 구분한다. 채택본은 정식 경로·이름으로 저장하고 맵·프로그래밍 경로·프로파일링 참조를 확인한다. 비교본은 SHA-256과 복구 위치를 확보한 뒤 제거 여부를 판정한다. Root Motion이나 Root Lock 값이 다른 두 애니메이션은 본 포즈가 같아도 별개로 취급한다. |

### 이번 체크아웃 검증

| 항목 | 관찰한 결과 |
| --- | --- |
| 최종 보스전 1배속 PIE | 패턴 101의 다섯 타격을 연속 패링했다. BE는 0에서 500으로 증가했고 HP 3,000과 실드 200을 유지했다. |
| 드로이드 일반전 1배속 PIE | `SingleShotPIE`와 `ReflectionPIE` 모두 성공했다. 실제 PIE Pawn은 `BP_Player_Stellar`, 락온 기본값은 −10°였다. 두 전투 검증은 자동 입력을 사용했다. 사용자 수동 조작감은 별도다. |
| 빌드·회귀 | Win64 Development Editor 빌드와 자동 회귀 7개를 통과했다. 방향 입력 없는 연속 패링 검사에서 첫 번째 방향 행을 고르던 테스트 픽스처를 실제 기본 행 `INDEX_NONE`으로 수정하고 재실행했다. |
| Windows Cook | 두 정식 맵 모두 Cook 산출물이 있으며 최종 로그는 오류 0건·경고 0건이다. |
| 참조·재질 | 프로파일링 26개 맵을 포함해 보호 참조에서 옛 리디렉터 0개. 기존 미해결 소프트 경로 8개가 그대로다. 공급 재질 인스턴스 15개는 에셋 레지스트리 텍스처 의존성 표기가 달라져 부모·오버라이드·실효 텍스처를 비교했다. 복원본 UE에서도 일치했다. 프로파일링 성능은 재측정하지 않았다. |
| 이관 전 백업 | D: 체크포인트에 파일 3,003개를 기록하고 별도 경로에 2,244개를 복원해 두 맵을 UE에서 열었다. 에디터를 닫은 뒤 작업 직전 상태도 증분 보관했다. |
| 이관 후 복원 | 정식 맵·프로파일링·네이티브 설정용 복원 목록은 1,354개다. 별도 복원 경로의 Content 전체와 빌드·실행 파일 등 2,231개의 SHA-256이 일치했다. UE에서 복원본의 패키지 1,576개, 참조 그래프, 두 맵 액터·GameMode, 프로파일링 맵 목록도 작업본과 일치했다. |

[보스 PIE](</D:/UE5_Archive/ProjectStellar/2026-12-08-W09-Fresh-Content/evidence/final/dec08-boss101-after-moves.log>) · [일반전 PIE](</D:/UE5_Archive/ProjectStellar/2026-12-08-W09-Fresh-Content/evidence/final/dec08-rifle-final.log>) · [자동 회귀](</D:/UE5_Archive/ProjectStellar/2026-12-08-W09-Fresh-Content/evidence/final/dec08-asset-regressions.log>) · [Windows Cook](</D:/UE5_Archive/ProjectStellar/2026-12-08-W09-Fresh-Content/evidence/final/dec08-cook-final.log>) · [복원본 재로드](</D:/UE5_Archive/ProjectStellar/2026-12-08-W09-Fresh-Content/evidence/final/dec08-restored-final.log>) · [코드·경로 변경 비교 18개 파일](../../../output/code-review/W09-encounter-assets/Code_Review.html)

### 남겨 둔 항목

- `/Game/Movement_VFX` 아래 2개와 `/Game/SlashFX_SoftTofu` 아래 7개는 옛 경로 리디렉터다. `/Game/SlashTrail_SoftTofu/Niagara/LightSaber/NS_SlashTrail_LightSaber_Loop`은 공급사 비교본이다. 두 전투와 프로파일링은 이 10개를 참조하지 않는다. 재질 의존성 차이와 공급사 재임포트 원본 확인 범위를 이유로 자동 승인 검토가 마지막 삭제를 거절해 보존했다. 85개 재임포트 경로 중 14개를 이동 전후 모두 읽을 수 있었고, 나머지 71개는 이관 전부터 파일이 없었다. 이관으로 새로 끊어진 원본 경로는 0개다.
- 위 10개와 별개로 구형 `AM_Stellar_Parry_Sword_UpL`은 프로젝트 내 수신 참조가 0개이고, 해당 몽타주만 `AS_Stellar_Parry_Sword_UpL_Short`를 참조한다. 둘 다 정식 경로에 보존한 후속 정리 후보이다. 두 맵이 실제로 재생하는 좌상은 `AM_Stellar_Parry_UpL`이다. 문의했던 `MF_Idle_Stellar`는 D:에 보관하고 프로젝트에서 제거했다.
- 공급 원본 `MF_logo3layers`는 Windows 및 UE 이름 대소문자 동등성 때문에 원래 표기를 유지했다. Miyoko 텍스처 7개와 Celeste 메시 1개는 이전 릴리스부터 남은 소프트 참조다. 외부 에셋의 공개 재배포 권한은 미확인이며 번들은 로컬에 보관한다.

**복원 위치**는 `D:/UE5_Archive/ProjectStellar/2026-12-08-W09-Fresh-Content`이다. 이전본은 `before/checkpoint.json`, 제거본은 `retirement.json`, 새 실행본은 `after/restore-check/Portfolio/Portfolio.uproject`, 파일별 SHA-256은 `after/restore-manifest.json`에서 찾을 수 있다. 이번 작업은 지정한 로컬 체크아웃에 적용했다.

## 이전 릴리스의 에셋 복원 및 참조

- 소유자의 원본·P01·보스 검수 작업 트리를 별도로 증분 보관했다. SHA-256 22,852개를 다시 읽고 양쪽 정식 맵의 복구 파일을 원본과 대조했다.
- 새 체크아웃에서 일치한 파일 565개와 복원한 파일 795개를 포함해 1,360개가 배포 목록의 SHA-256과 일치했다. 라이선스 보유자용 번들의 크기는 1,856,552,470바이트다. 외부 제작 패키지의 공개 재배포 권한은 확인되지 않아 공개 저장소에는 복원 스크립트와 해시를 제공한다. [복원 절차](../../../README.md#getting-started) · [파일별 SHA-256](../../../Scripts/Release/encounters-content-hashes.json)
- UE 에셋 레지스트리에서 이관 전후 경로를 대응해 일반전 780개, 보스전 1,137개, 프로파일링 342개를 대조했다. 세 그래프에서 추가·소실된 경로와 옛 테스트 폴더 참조는 모두 0개였다. 프로파일링 26개 레벨을 직접 열어 GameMode와 배치 액터 수, 라벨을 원본과 대조했다.
- Miyoko 재질의 옛 텍스처 7경로와 뒤회피의 옛 Celeste 메시 1경로는 이관 전부터 해석되지 않는 소프트 참조였다. 두 전투 맵의 Windows Cook은 오류·경고 0건으로 종료했고 두 `.umap` 산출물을 확인했다. 프로파일링 성능 재측정과 패키징된 실행 파일 플레이는 이번 검증 범위 밖이다.
- 복원된 옛 경로 577개 중 Git에서 추적하던 560개를 제거했다. `/Game/01_Character/01_Player/BP_CPlayer_Stellar`가 직접 읽는 `/Game/SciFi/Combat/Player/CounterRush/Montages/M_CounterRush_Stellar`는 보존했다.

## 이전 릴리스의 승인값과 기능별 검증

| 대상 | 확인한 결과 |
| --- | --- |
| 화이트·밀리터리 | 두 드로이드의 최대 HP 200·실드 100·Balance 임계 3, 이동 설정과 공격 데이터가 원본과 일치했다. 화이트 첫 베기의 휘두르기 구간은 0.8배속, 충돌 창은 0.375~0.604초다. 총탄 속도 2,000 cm/s, 사거리 1,500 cm. |
| 락온·실드브레이커 | 일반전 카메라의 수평 보정 −6°, 대상의 화면 가로 위치 53.6%를 확인했다. 전환과 해제를 검사하고 실제 4번 입력이 DirectLaunch 1.2배속으로 이어짐을 확인했다. |
| 보스전·러시 | 보스 시작 HP 10,000·실드 1,000. Q의 백색 피격과 카운터 러시의 주홍색 피격은 적중 1회, 헛침 0회였다. 후속 반격의 적중색도 대조했다. |
| 새 체크아웃 | Win64 Development Editor 빌드, 두 정식 맵 1배속 PIE, Windows Cook, 로컬 번들 복원 후 전체 해시 확인을 통과했다. |

## 기능별 병합

| 변경 | 실제 diff | 병합 SHA |
| --- | --- | --- |
| 드로이드 머리 위 HUD | [#170](https://github.com/Razria93/Portfolio_UE5.4_verGit/pull/170) | `bf1ecefb73003a61b202740b66a0608a2b3c7d67` |
| 화이트 드로이드 무기 부착·디졸브 | [#171](https://github.com/Razria93/Portfolio_UE5.4_verGit/pull/171) | `38a059363662d6f3d9cb9b904f347392634683af` |
| 소총 단발·반사 | [#172](https://github.com/Razria93/Portfolio_UE5.4_verGit/pull/172) | `becc7272af165bae2679ef7261fb36b3fbe5f332` |
| 드로이드 락온 카메라 | [#173](https://github.com/Razria93/Portfolio_UE5.4_verGit/pull/173) | `26c13c4c0506c5ab299d80e0b1713858f23ee539` |
| Q 러시·카운터 러시 적중 연출 | [#174](https://github.com/Razria93/Portfolio_UE5.4_verGit/pull/174) | `96575065b46c0324d1c115f6580b4725384abff8` |
| 두 전투 맵 에셋 복원·기본 경로 | [#175](https://github.com/Razria93/Portfolio_UE5.4_verGit/pull/175) | `8f10c95703a2b3fad3955531964e23bec9228e5c` |
| 옛 검수 에셋 정리 | [#176](https://github.com/Razria93/Portfolio_UE5.4_verGit/pull/176) | `b5bd68a7d1f23aeffee320ed5aed8829cd3b9bfc` |

공개 포트폴리오 실행 안내의 병합 SHA는 `a756d6f6d9aa1d9531cf15208797e0d5f62cb1b5`다. [게시 원본 PR](https://github.com/Razria93/razria93.github.io/pull/1)

비교본 정리 PR의 첫 리뷰에서 삭제할 TestRoom을 실행 안내가 계속 가리키는 문제가 발견됐다. 같은 PR에서 두 문서를 수정하고 새 커밋의 실제 diff를 다시 검토했다. [리뷰와 수정](https://github.com/Razria93/Portfolio_UE5.4_verGit/pull/176#discussion_r4827205649)

## 2026-12-08 이관 도중의 점검 이력

작업 체크아웃은 `w09-encounters-fresh/Portfolio`이고 기준 커밋은 `acd6ad24387f1021531c653f034c334b2f53a55c`이다. 다음 표는 대표 에셋을 만든 직후의 기록이다. 당시 대기 항목의 최종 결과는 이 문서 앞부분에 있다.

| 항목 | 확인한 상태 |
| --- | --- |
| 이관 전 백업·복원 | D: 증분 백업에서 파일 3,003개를 확인했다. 기존 객체 2,184개를 재사용하고 804개를 추가했다. 2,244개 파일을 별도 경로에 복원해 UE 5.4에서 보스전과 일반전을 각각 로드했다. 복원본의 락온 기본값은 0°와 −6°였다. |
| 플레이어 정식 에셋 | `/Game/01_Character/01_Player/Stellar/BP_Player_Stellar`와 `ABP_Stellar`를 생성했다. 새 에디터에서 인스턴스의 락온 −10°, 컴포넌트 34개, 액션 18개·리액션 14개·피해 설정 11개를 확인했다. 두 GameMode 연결은 대기 중이다. |
| 보스 ABP | 기존 배치 보스와 클래스 기본값의 그래프에서 같은 네 시퀀스와 FullBody·UpperBody 슬롯을 확인했다. 대표본 `/Game/01_Character/03_Boss/Annihilator/ABP_Annihilator`를 저장했다. 배치·신규 스폰에 연결한 뒤 전투 검증이 필요하다. |
| 경로 검토 | 기존 패키지 1,640개의 이동표에 Stellar 단일 BP, 드로이드 공용 디졸브, 백색 검 적중과 GroundDash 재질의 목적지를 반영했다. 이동 완료와 후보 판정을 구별한다. |
| 임시 연결 1배속 PIE | 보스 101 다섯 타격 모두 패링. BE 0→500, HP 3,000·실드 200 유지. 일반전 단발·반사 테스트 모두 성공. 실제 PIE Pawn에서 −10°를 확인했다. 별도 에디터 프로세스 메모리에서 대표 에셋을 지정한 결과이며 저장된 GameMode·레벨 연결 후 재검증한다. |
| 중복 애니메이션 대조 | Lucy Sprint 두 사본은 37개 키에서 89개 본 포즈가 같지만 Enable Root Motion이 각각 꺼짐·켜짐이다. PF_Parry_Sword_Break와 Stagger는 81개 키에서 본 포즈가 같고 Force Root Lock이 각각 꺼짐·켜짐이다. 두 쌍 모두 자동 통합 대상에서 제외했다. |
| 남은 검증 | 두 맵의 최종 PIE와 Windows Cook, 이관 후 번들에서의 복원은 대기 중이다. |

로컬 복원·근거 폴더는 `D:/UE5_Archive/ProjectStellar/2026-12-08-W09-Fresh-Content`이다. `before/checkpoint.json`은 각 파일의 실제 백업 위치와 SHA-256을, `evidence/dec08-asset-route.json`은 이관 후보와 기존 소비자를 기록한다.

### 공용 플레이어와 보스 ABP를 정식 맵에 연결한 결과

대상은 `w09-encounters-fresh/Portfolio`이다. 에디터가 닫힌 뒤 Content 패키지 1,640개를 이관 전 목록과 대조하고 새 대표 에셋 3개를 별도로 백업했다. 아래 결과는 드로이드 개명과 애니메이션·FX 이동 전의 저장본을 기준으로 한다.

| 확인 항목 | 저장본에서 관찰한 결과 |
| --- | --- |
| 두 GameMode | 별도의 UE 프로세스에서 보스전과 일반전 GameMode의 DefaultPawnClass가 모두 `/Game/01_Character/01_Player/Stellar/BP_Player_Stellar`임을 확인했다. 공용 Pawn의 TargetLockOrbitYaw는 −10°이고 ABP는 `ABP_Stellar`이다. |
| 보스 기본값·배치 인스턴스 | `/Game/01_Character/03_Boss/Annihilator/ABP_Annihilator`를 연결했고, 레벨에 저장된 보스와 동일 BP에서 새로 스폰한 보스의 AnimClass를 다시 확인했다. |
| 보스전 1배속 PIE | 101 다섯 타격을 연속 패링해 BE가 100씩 총 500 증가했다. HP 3,000과 실드 200을 유지했다. |
| 일반전 1배속 PIE | 실제 플레이어에서 −10°를 확인했다. `Portfolio.Combat.Rifle.SingleShotPIE`와 `Portfolio.Combat.Rifle.ReflectionPIE`가 모두 성공했다. |

증거는 D: 백업의 `evidence/map-binding`에 저장했다. 이 시점의 결과와 이후 패키지 개명 뒤 재검증을 별도로 기록한다.
