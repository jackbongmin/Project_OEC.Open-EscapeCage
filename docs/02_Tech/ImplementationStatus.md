# 구현 현황 (기획 대비)

기준: `develop` 브랜치, 2026-11-16 (전구 점등 액터, 몬스터 사망 시 시야 정리까지)
코드 규모: C++ 약 6,000줄 (`Source/OEC`)

상태 표기: ✅ 완료 · ⚠️ 일부 · ❌ 미구현

## 1. 기획 항목별 상태

| GDD 항목 | 상태 | 관련 코드 | 비고 |
|---|---|---|---|
| 1인칭 이동, 달리기, 점프, 스태미나 | ✅ | `OecPlayerCharacter` | |
| E 상호작용 | ✅ (에디터 확인 대기) | `OecInteractionComponent`, `OecInteractRangeComponent`, `OecInteractableBase` | 범위 콜리전으로 후보, 시선 각도로 선택. 후보가 있을 때만 Tick ([InteractionAndMelee.md](InteractionAndMelee.md)) |
| 단말기 질문 표시 (가중치 랜덤, 중복 방지) | ✅ | `OecTerminalBase`, `OecTerminalWidget` | |
| 회차 반복 (사망·붕괴 → 종료 화면 → 다음 회차, 회차 단위 초기화) | 🔧 | `Subsystems/OecRunSubsystem`, `UI/Ingame/OecRunEndWidget`, `OecHUD` | 빌드 확인, 플레이 미확인 (2026-11-18). 탈출 엔딩은 `OecRunEndTrigger` 배치 필요. [RunSystem.md](RunSystem.md) |
| 버프 4종(이동 속도·점프·공격 속도·감속) + 답변마다 체력·정신력 패시브 | 🔧 | `OecChoiceEffect_AnswerStat`/`_AnswerHealth`/`_AnswerSanity`, `AttackSpeed` 어트리뷰트 | 빌드 확인, 플레이 미확인 (2026-11-18). 버프 GE 4개는 에디터 작업. [ChoiceSystem.md](ChoiceSystem.md) 8장 |
| 방 이벤트 12종 + 보상형 + 이벤트 아이템 5종 | 🔧 | `Actors/Room/Event/*`, `OecChoiceEffect_StartEvent`/`_Charge`/`_QuestionReroll` | 빌드 확인, 플레이 미확인 (2026-11-18). [EventSystem.md](EventSystem.md) |
| 열쇠 아이템과 문 (페이즈 2 스택 → 열쇠 투하, 메인 문 포함 열쇠 1개 소모, 아이템 낙하·착지 소리) | 🔧 | `OecStageManagerSubsystem::GrantKeys`, `OecDoorBase`, `OecItemPickupBase::StartDrop` | 빌드 확인, 플레이 미확인 (2026-11-18). 열쇠 스택 삭제. [ChoiceSystem.md](ChoiceSystem.md) 9장 |
| 답변당 정신력 감소 | 🔧 | `OecChoiceSubsystem` | 설정 `SanityChangePerAnswer` (-1) |
| 질문 출제 규칙 (비활성, 페이즈 제한, 튜토리얼 순서, 연쇄, 스택 보정, 연속 제한) | 🔧 | `Question/OecQuestionSubsystem`, `Question/Filters/*`, `Question/Selectors/*` | 빌드 확인, 에디터 플레이 미확인 (2026-11-17). [QuestionSystem.md](QuestionSystem.md) |
| 빨강/파랑 물리 버튼 | ✅ | `OecQuestionButton` | |
| 질문 결과 → 실제 효과 | ✅ | `Choice/OecChoiceSubsystem`, `Choice/Effects/*` | 효과 10종, 확률 결과, 지속 효과, 문구 자동 생성. 에디터 동작 확인 완료. [ChoiceSystem.md](ChoiceSystem.md) |
| 천장 스폰구·투하구 | ✅ | `Actors/Room/OecChoiceSpawnPoint`, `OecSpawnPointSubsystem` | |
| 환경 효과 (방 어두워짐) | ✅ (에디터 확인 대기) | `Actors/Room/OecRoomEnvironmentActor` | 지정한 조명 밝기를 배율로 낮췄다가 복구 (C++) |
| 페이즈 1 전구 점등 | ✅ | `Actors/Room/OecStackIndicator`, `OecStackBulb`, `Interfaces/OecStackDisplayInterface` | `OnStackChanged` 구독, 전구별 `StackOrder`(1~5)로 자동 정렬, 바뀐 칸만 켜고 끔. 꺼짐/켜짐 머티리얼 교체 + 포인트 라이트 |
| 치트 커맨드 | ✅ | `Core/OecCheatManager` | |
| 스택(전구) | ⚠️ | `OecEventSubsystem`, `OecStageManagerSubsystem` | **두 곳에 따로 존재** (아래 버그 1) |
| 페이즈 전환 연출 (가짜 탈출 → 메인 문 → 조롱 → 질문 재개) | 🔧 | `OecTerminalBase` (`EOecTerminalState`), `OecStageManagerSubsystem::NotifyMainDoorOpened` | 빌드 확인, 플레이 미확인 (2026-11-19). [PhaseTransition.md](PhaseTransition.md) |
| 문 (스택 소모 개방) | ✅ | `OecDoorBase` | |
| 복도 방 랜덤 배치 | ✅ | `GeneratePhase2Rooms` | 문 8개 위치에 방 레벨 인스턴스 스트리밍 |
| 에어락 → 복도 2 이동 | ❌ | | GDD 5.4 신규 |
| 미니맵에서 방 선택 | ❌ | | |
| 원거리 무기 (권총, 라이플 N/R/SR) | ✅ | `OecRangedWeapon`, `OecGA_WeaponFire`, `OecGA_WeaponReload` | 반동, 줌, VFX 포함 |
| 근접 무기 | ✅ (에디터 연결 대기) | `OecMeleeWeapon`, `OecGA_MeleeAttack` | 몽타주 노티파이 순간 카메라 앞 구체 스윕, 벽 너머 제외. 무기 교체 시 이전 무기 어빌리티 회수 ([InteractionAndMelee.md](InteractionAndMelee.md)) |
| 샷건 | ❌ | | |
| 인벤토리 20칸, 퀵슬롯 5칸 | ✅ | `OecInventorySubsystem`, `OecQuickSlotSubsystem` | 아이템 설명창 TODO |
| 소모품 사용 (체력·정신력 회복, 추가 효과) | 🔧 | `OecGA_UseItem` | 모든 소모품 공용, 아이템 코드를 이벤트로 전달 (2026-11-18, 빌드 확인·플레이 미확인). [ChoiceSystem.md](ChoiceSystem.md) 7장 |
| 몬스터 AI (시야, BT, 공격, 사망) | ✅ | `OecAIController`, `OecMonsterBase`, `OecGA_MonsterAttack` | 골렘 N/R/SR |
| 풀링 | ✅ | `OecPoolingSubsystem` | 몬스터에 적용. 사망·반납 시 AI 시야·BT·어빌리티·이동 정지, 중복 반납 방지 ([TS-003](../03_Troubleshooting/TS-003_몬스터_사망_후_시야_유지.md)) |
| 정신력 수치와 UI 바 | ⚠️ | `OecPlayerAttributeSet`, `OecStatPanelWidget` | 시작값 80, MaxSanity 100, 0~Max 클램프 추가 (M1). 답변·피격 감소와 단계 효과는 M2 |
| 정신력 5단계 효과, 피격 30당 -5, 패닉 글자 깨짐 | 🔧 | `Components/OecSanityComponent`, `FSanityStaticData`, `OecTerminalBase::GarbleText` | 빌드 확인, 플레이 미확인 (2026-11-19). 데이터 테이블·GE 3개는 에디터 작업. [SanitySystem.md](SanitySystem.md) |
| 체력 변화 화면 테두리 (회복 초록, 피해 빨강) | 🔧 | `UI/Ingame/OecHealthFeedbackWidget`, `OecHUD` | 화면 가장자리 그라데이션이 차올랐다 사라짐. 텍스처는 실행 시 코드로 생성 (에셋 불필요). 빌드 확인, 플레이 미확인 (2026-11-19) |
| AnswerCount | ❌ | | TODO |
| 플레이어 사망 | ❌ | | |
| 엔딩 | ❌ | | |
| WARDEN 대사, 연출 | ❌ | | |
| 글리치/픽셀 포스트 프로세스 | ❌ | | |

## 2. 알려진 버그와 기술 부채

1. **페이즈 1 스택이 끊겨 있다** (2026-11-14 확인)
   - `UOecStageManagerSubsystem::CurrentStack`: 페이즈 1 전구용 (최대 5, 다 차면 페이즈 2로 전환).
   - `UOecEventSubsystem::PlayerStacks`: 페이즈 2 문 열쇠용 (문을 열 때 소모, 초기값 3은 테스트용).
   - 히스토리
     - `0724de8` (04-06): 이벤트 서브시스템이 `StageManager->AddStack()`을 호출 → 페이즈 1 스택이 연결돼 있었다.
     - `03650d6` (04-06): 그 호출이 삭제됨.
     - `6d78dde` (04-08): 페이즈 2 문을 만들면서 `PlayerStacks` 추가.
   - 현재: `AddStack`, `ChangePhase`, `OnStackChanged`, `OnPhaseChanged`, `GetCurrentPhase`를 C++과 블루프린트 어디에서도 호출하지 않는다. 버튼으로 얻은 스택은 전부 `PlayerStacks`로만 들어가서 **페이즈 전환이 일어나지 않는다.**
   - 블루프린트 추정: `BP_PhaseDoor1/2`, `BP_RandomRoom`은 `OecDoorBase` 기본값(스택 1 필요, 소모)을 그대로 쓰는 것으로 보인다 (에셋에 `RequiredStacks` 변경 기록이 없음). 에디터에서 확인 필요.
   - → 두 스택을 나눈 의도는 유지하되, 질문 결과가 현재 페이즈에 맞는 스택으로 가도록 다시 연결한다.
   - **수정 (2026-11-14)**
     - `OecEventSubsystem::ProcessQuestionResult`: `Event.Stack.Add` 결과가 페이즈 1이면 `StageManager->AddStack`(전구), 페이즈 2면 `ModifyStacks`(열쇠)로 들어간다.
     - `OecDoorBase`: `DoorType == MainDoor`인 문은 열쇠 스택을 쓰지 않고, 페이즈 2 전환(`OnPhaseChanged`) 때 자동으로 열린다. 페이즈 1에 상호작용하면 잠김 로그만 출력한다.
     - **에디터 작업 필요**: 메인 방 문 블루프린트가 아직 없다. `BP_PhaseDoor1/2`는 랜덤 방의 첫 번째·두 번째 문이다 (사용자 확인). `BP_MainDoor`를 만들고 `DoorType`을 `MainDoor`로 설정해야 동작한다.
     - 참고: `BP_PhaseDoor1/2`의 이벤트 그래프는 동일하다 (`BP_OnDoorStateChanged` → `TL_DoorSlide` → 0~120 Lerp → 오른쪽 문 +X, 왼쪽 문 -X). 문 열림 연출이 블루프린트마다 복사되어 있다.
     - 남은 것: 열쇠 스택 초기값 3(테스트용), 전구 UI(`OnStackChanged` 바인딩)는 M2에서 처리.
2. ~~**체력 상한 하드코딩**~~ → **해결 (2026-11-14)**: `GetMaxHealth()`로 클램프. [TS-001](../03_Troubleshooting/TS-001_GAS_체력_클램프.md)
3. **AttackPower 의미 불일치**: MMC는 퍼센트 보너스, 몬스터 공격은 고정 피해로 사용 ([DesignReview 2.13](../01_Design/DesignReview.md)).
4. ~~**플레이어 체력 시작값 50**~~ → **해결 (2026-11-14)**: 덮어쓰기 코드 제거, 기본값 100 사용.
5. ~~**`MonsterBase::BeginPlay`의 중복 초기화**~~ → **해결 (2026-11-23)**: 100 덮어쓰기 두 곳을 지우고 어트리뷰트 세트 생성자 기본값(체력 100, 공격력 10)을 쓴다. 데이터는 최대 체력 → 체력 순으로 적용하고, 코드는 있는데 행이 없을 때도 경고를 출력한다.
6. **Tick 남용**: 단말기는 Tick이 필요 없는데 켜져 있다. AI 컨트롤러 디버그 원뿔은 `bDrawSightDebug`로 끌 수 있게 했고, 죽은 몬스터는 Tick이 꺼진다 (2026-11-16). 출시 전 기본값을 false로 바꾼다.
7. ~~**게임플레이 태그 문자열 조회**~~ → **해결 (2026-11-14)**: `OecGameplayTags` 네임스페이스의 네이티브 태그로 교체 (8곳). `DefaultGameplayTags.ini`의 태그 10개도 네이티브로 이전.
8. **데이터 테이블 하드 레퍼런스**: `FItemStaticData`의 `UTexture2D*`, `UAnimMontage*`, `FMonsterStaticData`의 몽타주가 하드 레퍼런스라, 데이터 테이블을 로드하는 순간 모든 아이콘과 몽타주가 메모리에 올라간다.
9. **로그 과다**: `LogTemp` + 이모지 로그가 발사·피격마다 출력된다. 전용 로그 카테고리로 분리 필요.
10. ~~**`OEC_TestClass`**~~ → **해결 (2026-11-23)**: 삭제 (UObject가 아니고 참조 없음).
12. ~~**데이터 구조체 멤버 미초기화**~~ (2026-11-14 에디터 로그에서 발견) → **해결 (2026-11-23)**: `OecDataStruct.h`의 enum, float, 포인터 멤버 15개에 기본값(`= 0.0f`, `= nullptr`, enum 첫 값)을 넣었다 (정신력 4개는 M2 때, 나머지 11개). 에디터 시작 시 `LogClass: Error: ... is not initialized properly`가 사라졌는지는 에디터 실행 후 확인.
11. **저장소 용량**: `.uasset`/`.umap`을 일반 git으로 관리 중이고 `.git` 폴더가 1.3GB. Git LFS는 쓰지 않기로 결정했다 ([OptimizationBacklog](OptimizationBacklog.md)).

## 3. 블루프린트 쪽 확인이 필요한 것
`.uasset`은 바이너리라 코드 분석으로 확인하지 못했다. 에디터에서 직접 확인 필요.
- `BP_PhaseDoor1/2`, `BP_RandomRoom`, `BP_EscapeBtn`에서 `AddStack`, `GeneratePhase2Rooms`를 호출하는지
- `GM_OEC`, `OECHUD`의 구성
- `BT_Monster`의 노드 구성
