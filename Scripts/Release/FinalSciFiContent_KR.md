# Annihilator 최종 SciFi 보스전 실행

UE 5.4와 Visual Studio 2022 C++ 환경에서 `Portfolio.uproject`를 엽니다. 공개 저장소는 기능별 구현과 HUD 에셋을 포함합니다. 최종 맵과 유료 캐릭터·애니메이션·환경·이펙트에 의존하는 편집용 패키지는 해당 에셋 사용 권한이 있는 프로젝트의 로컬 번들에서 준비합니다. 공개 체크아웃의 기본 TestRoom은 [README 실행 절차](../../README.md#getting-started)에서 열 수 있습니다.

## 로컬 에셋이 준비된 경우

`local-final-scifi-bundle`은 프로젝트 보관본의 최종 맵과 연결 에셋을 원래 상대 경로로 묶은 폴더입니다. Git LFS 실파일을 받은 체크아웃의 프로젝트 루트에서 PowerShell 7로 다음을 실행합니다. `-VerifyOnly`를 붙이면 파일을 바꾸기 전에 본체·번들 해시와 충돌 여부를 확인합니다.

```powershell
git lfs pull
$baseHashes = Get-Content -Raw ./Scripts/Release/final-scifi-base-hashes.json | ConvertFrom-Json -AsHashtable
./Scripts/Release/Restore-StellarContent.ps1 `
  -BundleRoot '<local-final-scifi-bundle 경로>' `
  -ManifestPath ./Scripts/Release/final-scifi-content-hashes.json `
  -KnownBaseHashes $baseHashes
```

에디터에서 `/Game/SciFi/SciFiMap_Annihilator_Final`을 열고 Play를 누릅니다. 시작하면 플레이어 HP 3,000·실드 200, 보스 HP 10,000·실드 1,000·Balance 12이며, 플레이어 실드는 피해 후 7초가 지나면 초당 10 회복합니다.

| 입력 | 동작 |
| --- | --- |
| `5` · 마우스 가운데 · 왼쪽 클릭 | 검 장착 · 대상 고정 · 평타 |
| `Q` · `E` · `Shift` | 러시 · 가드/패링 · 후방 회피 |
| `Shift → R → R` | 퍼펙트 회피 후 카운터 러시 · 600 BU 후속 반격 |
| `1` · `2` · `3` · `4` | 트리플렛 · 슬래시 · 쇼크웨이브 · 실드브레이커. 각각 400 BE |
| `F` · `P` | 붕괴 후 처형 · 승패 화면에서 재시작 |

[최종 보스전 시연](https://razria93.github.io/site/source-records/Portfolio_UE5.4_verGit/videos/annihilator-boss/index.html)
