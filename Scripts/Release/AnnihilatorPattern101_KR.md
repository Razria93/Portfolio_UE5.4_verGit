# Project Stellar ANNIHILATOR 101번 연속기

최종 SciFi는 `/Game/SciFi/Combat/Bosses/Annihilator/Patterns/P101_ChargedCombo`의 몽타주와 애니메이션을 사용합니다. 안광과 다섯 타격의 충돌 구간은 기존 몽타주의 설정을 따릅니다.

[플레이어 4방향 패링](DirectionalParry_KR.md)까지 설치한 뒤 PowerShell 7에서 실행합니다.

```powershell
$pattern101Base = Get-Content -Raw ./Scripts/Release/annihilator-pattern-101-base-hashes.json | ConvertFrom-Json -AsHashtable
./Scripts/Release/Restore-StellarContent.ps1 `
  -BundleRoot '<local-annihilator-pattern-101-bundle 경로>' `
  -ManifestPath ./Scripts/Release/annihilator-pattern-101-content-hashes.json `
  -KnownBaseHashes $pattern101Base
```
