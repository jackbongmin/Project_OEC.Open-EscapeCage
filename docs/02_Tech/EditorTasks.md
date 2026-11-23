# 에디터 작업 목록 (사용자)

C++만으로는 끝나지 않고 **언리얼 에디터에서 직접 해야 하는 작업**을 한곳에 모은 목록이다. 상세 방법은 각 항목의 링크를 따라간다.

## 사용법
- 끝낸 항목은 `- [ ]`를 `- [x]`로 바꾸고 뒤에 날짜를 적는다. 예: `- [x] ... (2026-11-20)`
- 직접 고치기 번거로우면 Claude에게 "A-3 했어"처럼 번호로 말하면 대신 체크한다.
- **완료 기준**은 "했는지 헷갈릴 때 무엇을 보면 되는지"다. 에셋을 새로 만드는 항목은 Claude가 파일이 있는지로 확인할 수 있다 ("에디터 작업 확인해줘"). 데이터 테이블 안의 행·디테일 값은 바이너리라 Claude가 볼 수 없으므로 에디터에서 확인한다.
- 새 기능을 만들 때마다 Claude가 이 문서에 항목을 추가한다.

상태 요약 (2026-11-19 기준, 파일로 확인 가능한 것만 확인)

| 구분 | 남음 | 완료 |
|---|---|---|
| A. 페이즈 1 플레이 확인 전에 필요 | 12 | 0 |
| B. 이전부터 남은 연결·확인 | 5 | 0 |
| C. 선택 (연출) | 4 | 0 |
| D. 완료 | - | 8 |

---

## A. 페이즈 1 플레이 확인 전에 필요
[플레이 확인 목록](PlaytestChecklist.md)을 돌리기 전에 끝내야 하는 작업. 위에서부터 하면 된다.

### 질문·단말기
- [ ] **A-1. 질문 테이블 다시 임포트**: `DT_QuestionStaticData` 우클릭 → 새 파일로 리임포트 (Reimport With New File) → `ProjectData/QuestionStaticData_All.json` ([QuestionSystem.md 7.1](QuestionSystem.md))
  - 완료 기준: 행 207개. 마지막 임포트(11-17) 뒤에 버프·이벤트·열쇠 질문이 바뀌었으므로 다시 해야 한다.
- [ ] **A-2. 단말기 가중치 입력**: 맵의 단말기 › 디테일 (Details) › OEC | Data › Question Type Weights / Phase 2 Question Type Weights ([QuestionSystem.md 7.2](QuestionSystem.md))
  - 완료 기준: 7개 타입(보너스·패널티·밸런스·도박·이벤트·무의미·스토리)이 모두 있고, 이벤트가 10 / 15.

### 버프
- [ ] **A-3. 버프 GE 4개 생성**: `GE_Buff_Haste`, `GE_Buff_Jump`, `GE_Buff_AttackSpeed`, `GE_Buff_Slow` (모두 무한 (Infinite)) ([ChoiceSystem.md 8.2](ChoiceSystem.md))
  - 완료 기준: `Content/01_OEC/07_GAS/GE/`에 4개 파일. Claude가 확인 가능.
- [ ] **A-4. 버프 GE 등록**: 프로젝트 설정 › OEC Game Data Settings › Choice › **Choice Buff Effects**에 키 4개 → GE 4개
  - 완료 기준: 콘솔 `OecRunEffect Effect.Buff 3 Buff_Haste` 때 로그 `버프 [Buff_Haste] 적용 (답변 3번 동안)` (오류 "프로젝트 설정에 등록되지 않았습니다"가 안 뜸).

### 이벤트
- [ ] **A-5. `DT_RoomEvent` 임포트 + 등록**: `ProjectData/RoomEventData.json` → 행 타입 (Row Type) **OecRoomEventData** → 프로젝트 설정 › DataTables › **Room Event Data Table** ([EventSystem.md 5.1](EventSystem.md))
  - 완료 기준: 행 13개, `05_Data/DT_RoomEvent` 파일. Claude가 확인 가능.
- [ ] **A-6. 이벤트 기준점 배치**: 메인 방에 `OecChoiceSpawnPoint` 하나 더, Spawn Type **이벤트 기준점**, Spawn Radius 0 ([EventSystem.md 5.2](EventSystem.md))
  - 완료 기준: 이벤트 실행 시 경고 "이벤트 기준점 ... 없어 플레이어 위치에 생성"이 안 뜨고 방 가운데에 생김.
- [ ] **A-7. 이벤트 아이템 5행**: `DT_ItemStaticData`에 `EV_ChaosCube`, `EV_Reroll`, `EV_Peek`, `EV_Insurance`, `EV_Silencer` ([EventSystem.md 5.3](EventSystem.md))
  - 완료 기준: `OecGiveItem EV_Reroll`로 받아짐.

### 열쇠·문
- [ ] **A-8. 열쇠 행**: `DT_ItemStaticData`에 `Key_Door` (Item Type 퀘스트아이템 (KeyItem)) ([ChoiceSystem.md 9.2](ChoiceSystem.md))
  - 완료 기준: `OecAddStack 5` 때 열쇠가 떨어짐 (오류 "아이템 데이터가 없습니다: Key_Door"가 안 뜸).
- [ ] **A-9. 착지 소리**: 프로젝트 설정 › Choice › **Default Item Drop Sound**에 공통 소리 하나 (아이템마다 다르게 하려면 행의 Drop Sound)
  - 완료 기준: 아이템이 떨어질 때 소리가 남.
- [ ] **A-10. 문 디테일 확인**: `BP_MainDoor`, `BP_PhaseDoor1/2`, 랜덤 방 문 › OEC | Door › **Required Key Count** (기본 1). 거절 연출은 `BP_OnOpenDenied`에 (선택)
  - 완료 기준: 열쇠 없이 E → 안 열리고 로그 "열쇠 부족".

### 정신력
- [ ] **A-11. `DT_SanityStaticData` 임포트 + 등록**: `ProjectData/SanityStaticData.json` → 행 타입 **SanityStaticData** → 프로젝트 설정 › DataTables › **Sanity Data Table** ([SanitySystem.md 5장](SanitySystem.md))
  - 완료 기준: 행 5개, `05_Data/DT_SanityStaticData` 파일. Claude가 확인 가능.
- [ ] **A-12. 정신력 GE 3개**: `GE_Sanity_Awake`, `GE_Sanity_Fear`, `GE_Sanity_Terror` (무한, 곱하기). **A-11보다 먼저** 만들면 테이블의 경로가 바로 연결된다.
  - 완료 기준: `07_GAS/GE/`에 3개 파일 (Claude가 확인 가능), `OecSetSanity 20` 때 최대 체력 90.

---

## B. 이전부터 남은 연결·확인
- [ ] **B-1. 방 어두워짐**: `OecRoomEnvironmentActor` › Darken Lights에 방 조명 지정 → `OecRunEffect Effect.Env.Darken 2` ([ChoiceSystem.md 6.4](ChoiceSystem.md))
  - 완료 기준: 방이 어두워지고 답변 2번 뒤 밝아짐.
- [ ] **B-2. 탈출 트리거 배치**: `L_Test_Exit`에 `OecRunEndTrigger` ([RunSystem.md 9장](RunSystem.md))
  - 완료 기준: 닿으면 "탈출" 종료 화면.
- [ ] **B-3. 근접 무기 연결 (도끼)**: `BP_Weapon_FireAxe` (부모 `OecMeleeWeapon`), `GA_MeleeAttack` (부모 `OecGA_MeleeAttack`), `Weapon_FireAxe` 행의 Item Actor Class·Weapon Ability Class, 몽타주 노티파이 `Event.Weapon.MeleeHit` ([InteractionAndMelee.md 2.3, 2.5](InteractionAndMelee.md))
  - 완료 기준: 도끼로 좌클릭 → 로그 `휘두르기: 1명 적중`. 파일 확인 결과 `BP_Weapon_FireAxe`, `GA_MeleeAttack`은 아직 없다 (`GA_Melee`가 있는데 이것을 쓰는 중이면 체크).
- [ ] **B-4. 검 포즈 (ABP_Player)**: Blend Poses의 Sword 핀, Two Bone IK Alpha에 `Left Hand IK Alpha` 연결 ([InteractionAndMelee.md 2.4](InteractionAndMelee.md))
  - 완료 기준: 도끼를 들 때 왼손이 허공으로 끌려가지 않음.
- [ ] **B-5. 상호작용 범위 조절**: 문·버튼의 `InteractRange` 반경 ([InteractionAndMelee.md 1.3](InteractionAndMelee.md))
  - 완료 기준: 버튼 앞에서 시선을 옮기면 E가 따라감, 문을 연 뒤 E가 사라짐.

## C. 선택 (연출, 나중에 해도 됨)
- [ ] **C-1. 단말기 상태 연출**: 단말기 블루프린트의 `BP_OnTerminalStateChanged`에 가짜 탈출·조롱 문구 때의 소리·글리치 ([PhaseTransition.md](PhaseTransition.md))
- [ ] **C-2. 전구 점등 소리**: `BP_StackBulb`의 `BP_OnLitChanged` (In Play Effect가 true일 때)
- [ ] **C-3. 상태 아이콘 임포트**: `ProjectData/Icons/Status/png/` 10개 → HUD 아이콘 위젯을 만들 때 (`Content/01_OEC/06_UI/Icons/`에 이미 일부 가져온 것으로 보임)
- [ ] **C-4. 체력 변화 테두리 조절**: 색·진하기·시간·두께를 바꾸고 싶을 때만. `OecHealthFeedbackWidget`을 부모로 위젯 블루프린트 `WBP_HealthFeedback` 생성 → 클래스 디폴트 (Class Defaults) › OEC | HealthFeedback에서 Heal Color, Damage Color, Max Opacity, Fade Out Seconds, Vignette Inner Radius 등 → HUD 블루프린트 › **Health Feedback Widget Class**에 지정. 하지 않아도 C++ 기본값으로 동작한다.
  - 직접 만든 텍스처·머티리얼을 쓰려면 그 위젯에 Image `Img_Vignette`를 화면 전체로 배치하고 브러시에 지정 (색은 코드가 틴트로 입힘).

---

## D. 완료
파일이나 커밋으로 확인된 것.

- [x] `GE_Choice_Health`, `GE_Choice_Sanity` 생성 + 프로젝트 설정 (M1, 2026-11-14 사용자 확인)
- [x] 메인 방 스폰구·투하구 배치 (M1)
- [x] `BP_MainDoor` 생성, DoorType = MainDoor
- [x] 전구 `BP_StackBulb` 5개 + `OecStackIndicator` 배치 (2026-11-16 사용자 확인)
- [x] 질문 합본 207개 임포트, 테스트 단말기·맵 연결 (커밋 1029bcd)
- [x] 좀비 3종 `DT_MonsterStaticData`, 회복 아이템 3종 `DT_ItemStaticData` 행 (커밋 3f15d98)
- [x] `BP_Pickup_Axe` 생성
- [x] 소모품 사용 어빌리티 `GA_Heal10` 유지
