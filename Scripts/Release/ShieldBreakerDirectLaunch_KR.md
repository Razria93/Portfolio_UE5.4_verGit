# Project Stellar 실드브레이커 즉시 도약 검수

최종 SciFi의 4번 실드브레이커를 DirectLaunch 1.2배속으로 재생합니다. 가까울 때는 제자리에서 차고, 사거리가 조금 모자라면 최대 18cm를 전진합니다. 전진은 0.11초 동안 적용되며, 목표 간격은 110cm입니다. 비용은 400 BE입니다.

## 로컬 최종 SciFi 설치

먼저 [P18 최종 맵](FinalSciFiContent_KR.md)과 [카운터 러시 연출](FirstRCounterRush_KR.md)의 로컬 번들을 순서대로 설치합니다. 이어서 PowerShell 7에서 아래 명령을 실행합니다. `-VerifyOnly`를 추가하면 기존 파일과 설치 번들의 해시를 확인합니다.

```powershell
$shieldBase = Get-Content -Raw ./Scripts/Release/shield-breaker-direct-launch-base-hashes.json | ConvertFrom-Json -AsHashtable
./Scripts/Release/Restore-StellarContent.ps1 `
  -BundleRoot '<local-shield-breaker-bundle 경로>' `
  -ManifestPath ./Scripts/Release/shield-breaker-direct-launch-content-hashes.json `
  -KnownBaseHashes $shieldBase
```

에디터에서 `/Game/SciFi/SciFiMap_Annihilator_Final`을 열고 Play를 누릅니다. `5`로 검을 장착하고 400 BE를 확보한 뒤, 보스에 붙어서 `4`, 조금 떨어져서 `4`, 첫 평타 후반에 `4`를 각각 확인합니다. 벽으로 캐릭터와 적을 가르면 킥이 적중하지 않습니다.
