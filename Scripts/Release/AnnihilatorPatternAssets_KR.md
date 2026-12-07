# Project Stellar ANNIHILATOR 패턴 에셋 정식 이관

최종 SciFi는 0번 베기, 100번 손과 대검 연타, 101번 차지 연속기, 103번 돌진과 104번 올려베기 에셋을 `/Game/SciFi/Combat/Bosses/Annihilator/Patterns`의 각 패턴 폴더에서 읽습니다. 몽타주, 애니메이션, 해당 패턴의 효과음과 효과는 각 패턴 안의 종류별 폴더에 둡니다. 기존 검수용 버전은 로컬 검수 프로젝트에서 조회합니다.

## 로컬 최종 SciFi 설치

[101번 차지 연속기](AnnihilatorPattern101_KR.md)까지 순서대로 설치한 뒤 PowerShell 7에서 실행합니다.

```powershell
$patternsBase = Get-Content -Raw ./Scripts/Release/annihilator-pattern-assets-base-hashes.json | ConvertFrom-Json -AsHashtable
./Scripts/Release/Restore-StellarContent.ps1 `
  -BundleRoot '<local-annihilator-pattern-assets-bundle 경로>' `
  -ManifestPath ./Scripts/Release/annihilator-pattern-assets-content-hashes.json `
  -KnownBaseHashes $patternsBase
```

최종 SciFi를 에디터에서 열고 101번 안광과 다섯 타격, 0·100·103·104번 공격에서 예고 연출과 실제 타격 구간을 확인합니다.
