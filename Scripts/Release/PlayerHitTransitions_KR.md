# Project Stellar 플레이어 실드 파괴와 피격 전환

실드가 남은 상태에서 타격으로 0이 되면 스태거를 재생합니다. 공격별 스태거 설정을 먼저 찾고, 해당 설정이 없으면 공용 스태거를 사용합니다. 실드가 이미 0이면 다음 일반 공격은 기본 또는 방향별 피격으로 이어집니다. 가드 피격 중 가드 불가 공격이 들어올 때도 실제 피격 결과에 맞춰 반응을 전환합니다.

## 로컬 최종 SciFi 설치

[플레이어 4방향 피격](DirectionalHitReactions_KR.md)까지 설치한 뒤 PowerShell 7에서 실행합니다. 이 번들에는 최종 플레이어 블루프린트의 반응 설정이 들어 있습니다.

```powershell
$transitionsBase = Get-Content -Raw ./Scripts/Release/player-hit-transitions-base-hashes.json | ConvertFrom-Json -AsHashtable
./Scripts/Release/Restore-StellarContent.ps1 `
  -BundleRoot '<local-player-hit-transitions-bundle 경로>' `
  -ManifestPath ./Scripts/Release/player-hit-transitions-content-hashes.json `
  -KnownBaseHashes $transitionsBase
```
