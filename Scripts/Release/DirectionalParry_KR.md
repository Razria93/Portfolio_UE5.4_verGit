# Project Stellar 플레이어 4방향 패링

패링 판정에 성공하면 공격 접촉점의 높이와 좌우 위치에 맞춰 몽타주를 재생합니다. 좌상 V02, 좌하 V09, 우상 V09, 우하 V08을 사용합니다. 방향을 구할 수 없으면 우상 V09가 기본으로 재생됩니다.

## 로컬 최종 SciFi 설치

[플레이어 실드 파괴와 피격 전환](PlayerHitTransitions_KR.md)까지 순서대로 설치한 뒤 PowerShell 7에서 실행합니다. 번들에는 최종 플레이어 블루프린트와 방향별 몽타주·접촉·회수 애니메이션이 들어 있습니다.

```powershell
$parryBase = Get-Content -Raw ./Scripts/Release/directional-parry-base-hashes.json | ConvertFrom-Json -AsHashtable
./Scripts/Release/Restore-StellarContent.ps1 `
  -BundleRoot '<local-directional-parry-bundle 경로>' `
  -ManifestPath ./Scripts/Release/directional-parry-content-hashes.json `
  -KnownBaseHashes $parryBase
```
