# Project Stellar 회피 반격 시연 에셋

P03은 Unreal Engine 5.4에서 `Shift` 퍼펙트 회피 → 첫 `R` 카운터 러시 → 두 번째 `R` 후속타의 코드와 자동 테스트를 제공한다. 포트폴리오 시연에 쓴 Stellar 동작까지 확인할 때는 권한이 있는 프로젝트 작업 사본에서 보관한 에셋이 필요하다.

검증한 `Content` 사본은 `counter-content-hashes.json`의 일곱 패키지로 구성된다. 후속 모션의 원본 팩만 설치한 경우에는 네 개의 리타깃·루트 모션 편집 클립, 타격창 다섯 개를 가진 몽타주, 리본 및 해당 참조를 가진 Stellar BP가 추가로 필요하다. [Sword Animset Pro](https://www.fab.com/listings/12783d2f-2bcf-4f3e-9a4a-d554cc3c579a?lang=en)

1. Git LFS 실파일이 있는 별도 프로젝트 체크아웃과 `Content`를 포함한 에셋 작업 사본을 준비한다.
2. 리포지토리 루트에서 `-VerifyOnly`로 에셋과 대상 파일을 대조한다. 새 체크아웃에 설치하려면 같은 명령에서 `-VerifyOnly`를 뺀다.

   ```powershell
   .\Scripts\Release\Restore-CounterRushContent.ps1 -BundleRoot 'D:\StellarContent' -VerifyOnly
   ```

3. 설치 후 에셋이 프로젝트 안의 원래 패키지 경로에 놓인다. 이 환경에서 로드할 플레이어는 `/Game/01_Character/01_Player/BP_CPlayer_Stellar`다. BU 상한 1,200, 퍼펙트 회피당 +200, 후속 R 비용 600으로 저장돼 있다.
4. 전투 코드 회귀는 `Automation RunTests Portfolio.Combat.Dodge+Portfolio.Combat.CounterRush+Portfolio.Combat.Presentation+Portfolio.Combat.ActionFacing`으로 반복할 수 있다.

복원으로 기존 Stellar BP가 바뀌면 Git 변경으로 표시된다. 로컬 복원 파일은 작업 사본에서 사용한다.
