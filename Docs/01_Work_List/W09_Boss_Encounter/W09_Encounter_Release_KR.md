# W09 전투 마감 · 실행 및 검증

UE 5.4와 Win64 Development Editor로 Annihilator 보스전과 드로이드 일반전을 한 체크아웃에서 검증했다. 에디터·게임의 기본 맵은 보스전이다.

| 전투 | 에디터 패키지 경로 | 확인한 플레이 |
| --- | --- | --- |
| Annihilator | `/Game/99_Environment/SciFi/Maps/Annihilator/L_SciFi_Annihilator` | 패턴 101의 다섯 타격을 연속 패링. BE는 100씩 500까지 올랐고 플레이어 HP 3,000·실드 200이 유지됐다. |
| 드로이드 일반전 | `/Game/99_Environment/Droids/Maps/L_Droid_Skirmish` | 단발·반사 PIE 통과. 패링할 때 BE를 1회 지급하고 반사탄이 실제 적중할 때 대상의 피해·Balance를 처리했다. |

## 에셋 복원 및 참조

- 소유자의 원본·P01·보스 검수 작업 트리를 별도로 증분 보관했다. SHA-256 22,852개를 다시 읽고 양쪽 정식 맵의 복구 파일을 원본과 대조했다.
- 새 체크아웃에서 일치한 파일 565개와 복원한 파일 795개를 포함해 1,360개가 배포 목록의 SHA-256과 일치했다. 라이선스 보유자용 번들의 크기는 1,856,552,470바이트다. 외부 제작 패키지의 공개 재배포 권한은 확인되지 않아 공개 저장소에는 복원 스크립트와 해시를 제공한다. [복원 절차](../../../README.md#getting-started) · [파일별 SHA-256](../../../Scripts/Release/encounters-content-hashes.json)
- UE 에셋 레지스트리에서 이관 전후 경로를 대응해 일반전 780개, 보스전 1,137개, 프로파일링 342개를 대조했다. 세 그래프에서 추가·소실된 경로와 옛 테스트 폴더 참조는 모두 0개였다. 프로파일링 26개 레벨을 직접 열어 GameMode와 배치 액터 수, 라벨을 원본과 대조했다.
- Miyoko 재질의 옛 텍스처 7경로와 뒤회피의 옛 Celeste 메시 1경로는 이관 전부터 해석되지 않는 소프트 참조였다. 두 전투 맵의 Windows Cook은 오류·경고 0건으로 종료했고 두 `.umap` 산출물을 확인했다. 프로파일링 성능 재측정과 패키징된 실행 파일 플레이는 이번 검증 범위 밖이다.
- 복원된 옛 경로 577개 중 Git에서 추적하던 560개를 제거했다. `/Game/01_Character/01_Player/BP_CPlayer_Stellar`가 직접 읽는 `/Game/SciFi/Combat/Player/CounterRush/Montages/M_CounterRush_Stellar`는 보존했다.

## 승인값과 기능별 검증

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
