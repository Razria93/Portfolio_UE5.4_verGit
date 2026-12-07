# Project Stellar 첫 R 카운터 러시 검수

첫 R은 저스트 회피 직후 사용하는 카운터 러시입니다. 최종 SciFi에서 기존 검신 발광과 빔세이버 리본을 쓰고, 적중 때 흰 충격파와 검 접촉점의 주홍색 검격을 한 번씩 재생합니다. 새 연출은 레벨에 배치된 `CGroundDashPresentation`에서 활성화합니다.

## 최종 SciFi 로컬 실행

UE 5.4에서 [최종 SciFi 설치 안내](FinalSciFiContent_KR.md)에 따라 P18 로컬 번들을 먼저 설치합니다. 이어서 `local-first-r-bundle`의 다섯 패키지를 복원하면 첫 R의 최종 맵 설정과 몽타주 경로가 적용됩니다. 아래 명령은 PowerShell 7의 프로젝트 루트에서 실행합니다.

```powershell
$firstRBase = Get-Content -Raw ./Scripts/Release/first-r-base-hashes.json | ConvertFrom-Json -AsHashtable
./Scripts/Release/Restore-StellarContent.ps1 `
  -BundleRoot '<local-first-r-bundle 경로>' `
  -ManifestPath ./Scripts/Release/first-r-content-hashes.json `
  -KnownBaseHashes $firstRBase
```

명령에 `-VerifyOnly`를 붙이면 P18 원본과 번들 해시를 설치 전에 확인할 수 있습니다. 스크립트는 P18 원본 해시와 다른 로컬 편집을 발견하면 중단합니다.

에디터에서 `/Game/SciFi/SciFiMap_Annihilator_Final`을 열고 Play를 누릅니다. `5`로 검을 들고 마우스 가운데 버튼으로 보스를 락온합니다. 보스의 타격이 닿기 직전에 `Shift`로 저스트 회피한 뒤 `R`을 한 번 누릅니다. 검이 닿으면 충격파와 접촉점의 주홍색 검격이 각각 한 번 보입니다. 빗나가면 이동 연출과 검 궤적이 재생되고 보스의 HP·실드는 유지됩니다.
