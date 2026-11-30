# Project Stellar 처형 시연 에셋

P08은 처형 확정을 현재 실행자에게 연결한다. 최종 보스 HP 10,000에서는 HP 2,501이 일반, 2,500이 치명 처형 판정 범위다. 실제 처형 기회를 열려면 보스의 붕괴 조건도 충족해야 한다.

기존 플레이어 처형 몽타주는 Git에 있다. Annihilator 쪽 최종 대상 몽타주와 클립, 보스 메시·스켈레톤의 필수 패키지는 별도 시연 사본의 `Scripts/Release/execution-content-hashes.json`에 대응하는 `Content` 파일을 사용한다. 파일을 가지고 있는 작업자가 실행하는 복원 절차다.

```powershell
.\Scripts\Release\Restore-StellarContent.ps1 -BundleRoot 'D:\StellarContent' `
    -ManifestPath '.\Scripts\Release\execution-content-hashes.json' -VerifyOnly
```

같은 명령에서 `-VerifyOnly`를 빼면 새 체크아웃의 원래 패키지 경로로 복원한다. `Portfolio.Balance.ExecutionHealthBoundary`에서 HP 경계, `Portfolio.Balance.LifecycleBoundaries`에서 붕괴와 처형 기회 수명을 확인할 수 있다. 최종 플레이어·보스 BP와 SciFi 통합은 P18에서 연결한다.
