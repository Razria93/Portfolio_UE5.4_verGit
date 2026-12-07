# Project Stellar ANNIHILATOR 실드 파괴 스태거

실드가 최초로 깨질 때 스태거가 재생됩니다. 초반 후속타는 피해와 상체 반동을 적용합니다. 몽타주의 0.65~1.10초 구간에는 일반 피격이 스태거를 이어받을 수 있습니다. 구간 Notify는 발신 몽타주 인스턴스가 현재 보스 리액션의 인스턴스와 일치할 때만 적용합니다.

[ANNIHILATOR 처형과 무력화 자세](AnnihilatorExecutionCollapse_KR.md)까지 설치한 뒤 PowerShell 7에서 실행합니다.

```powershell
$staggerBase = Get-Content -Raw ./Scripts/Release/annihilator-shield-stagger-base-hashes.json | ConvertFrom-Json -AsHashtable
./Scripts/Release/Restore-StellarContent.ps1 `
  -BundleRoot '<local-annihilator-shield-stagger-bundle 경로>' `
  -ManifestPath ./Scripts/Release/annihilator-shield-stagger-content-hashes.json `
  -KnownBaseHashes $staggerBase
```
