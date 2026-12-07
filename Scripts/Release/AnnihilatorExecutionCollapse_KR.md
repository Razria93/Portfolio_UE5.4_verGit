# Project Stellar ANNIHILATOR 처형과 무력화 자세

최종 SciFi의 보스 AnimBP는 FullBody 몽타주 중에도 하위 포즈를 갱신해 일반 처형 다운과 기상 연결을 보완합니다. Balance 무력화 중 후속타는 기존 피해를 적용하고 서 있는 무력화 자세를 유지합니다. 이 반응 설정은 최종 맵의 ANNIHILATOR 액터에 지정합니다.

[ANNIHILATOR 패턴 이관](AnnihilatorPatternAssets_KR.md)까지 설치한 뒤 PowerShell 7에서 실행합니다.

```powershell
$collapseBase = Get-Content -Raw ./Scripts/Release/annihilator-execution-collapse-base-hashes.json | ConvertFrom-Json -AsHashtable
./Scripts/Release/Restore-StellarContent.ps1 `
  -BundleRoot '<local-annihilator-execution-collapse-bundle 경로>' `
  -ManifestPath ./Scripts/Release/annihilator-execution-collapse-content-hashes.json `
  -KnownBaseHashes $collapseBase
```
