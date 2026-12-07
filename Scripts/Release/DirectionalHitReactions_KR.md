# Project Stellar 플레이어 4방향 피격

일반 피격은 플레이어 기준 앞·오른쪽·뒤·왼쪽의 네 몽타주로 재생합니다. 검을 든 상태와 집어넣은 상태 모두 같은 네 방향을 사용합니다. 근접 공격은 공격자가 있는 방향을, 쇼크웨이브는 접근하는 방향을 읽습니다. 방향을 구할 수 없거나 연결된 몽타주 데이터가 빠졌으면 기본 피격으로 이어집니다. 가드, 패링, 실드 파괴, 사망은 각각의 피격 결과에서 기존 반응을 사용합니다.

## 로컬 최종 SciFi 설치

[실드브레이커 즉시 도약](ShieldBreakerDirectLaunch_KR.md)까지 순서대로 설치한 뒤 PowerShell 7에서 실행합니다. `-VerifyOnly`를 추가하면 기존 파일과 설치 번들의 해시를 확인합니다.

```powershell
$directionalBase = Get-Content -Raw ./Scripts/Release/directional-hit-reactions-base-hashes.json | ConvertFrom-Json -AsHashtable
./Scripts/Release/Restore-StellarContent.ps1 `
  -BundleRoot '<local-directional-hit-bundle 경로>' `
  -ManifestPath ./Scripts/Release/directional-hit-reactions-content-hashes.json `
  -KnownBaseHashes $directionalBase
```

번들은 최종 플레이어 블루프린트와 정식 경로의 방향별 몽타주·시퀀스 네 쌍으로 구성합니다. 에디터에서 `/Game/SciFi/SciFiMap_Annihilator_Final`을 열고, 카메라 기준이 아닌 플레이어의 바라보는 방향을 기준으로 보스의 공격을 받아 확인합니다.
