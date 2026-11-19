# 정신력 시스템 (단계 효과, 피격 감소, 패닉)

작성: 2026-11-19. GDD 3.2의 정신력 규칙을 구현했다. 빌드만 확인했고 플레이 확인은 아직이다.

## 1. 정신력이 바뀌는 경우
| 원인 | 양 | 구현 |
|---|---|---|
| 답변 1회 | -1 | `OecChoiceSubsystem` (설정 `SanityChangePerAnswer`) |
| 질문 효과 | 질문마다 다름 | `Effect.Stat.Sanity`, `Effect.Passive.AnswerSanity` |
| **체력이 30 깎일 때마다** | **-5** | `UOecSanityComponent` (설정 `SanityPenaltyHealthLoss`, `SanityChangePerHealthLoss`) |
| 0 도달 | 붕괴 엔딩 | `AOecPlayerCharacter` → `OecRunSubsystem::EndRun(Collapse)` |

피격 감소 규칙
- GE로 깎인 체력만 센다. 몬스터 공격, 이벤트 피해, "체력 -20" 같은 선택지 효과가 모두 포함된다. 최대 체력이 줄면서 맞춰진 체력이나 치트 `OecSetHealth`는 세지 않는다.
- 누적은 회복해도 줄지 않는다. 예: 20을 맞고 → 회복 → 15를 맞으면 누적 35가 되어 -5, 남은 누적은 5.
- 정신력 감소는 선택지 효과와 같은 GE(`GE_Choice_Sanity`)로 적용한다.

## 2. 단계
| 행 | 단계 | 판정 (정신력) | GE | 효과 (GDD 3.2) |
|---|---|---|---|---|
| `Sanity_Awake` | 각성 | 80 초과 | `GE_Sanity_Awake` | 최대 체력, 공격력, 이동 속도 증가 |
| `Sanity_Normal` | 노멀 | 30 초과 ~ 80 | 없음 | 없음 (시작값 80은 노멀) |
| `Sanity_Fear` | 두려움 | 15 초과 ~ 30 | `GE_Sanity_Fear` | 최대 체력 감소 |
| `Sanity_Terror` | 공포 | 5 초과 ~ 15 | `GE_Sanity_Terror` | 최대 체력, 이동 속도 감소 |
| `Sanity_Panic` | 패닉 | 0 ~ 5 | `GE_Sanity_Terror` | 공포 효과 + **단말기 글자 깨짐** |

- 판정: `MinValue`가 높은 행부터 "정신력 > MinValue"를 검사한다. 어디에도 걸리지 않으면 가장 낮은 행이다. `MaxValue`는 표를 읽기 쉽게 적어 둘 뿐 판정에는 쓰지 않는다.
- 단계가 바뀌면 이전 단계의 GE를 제거하고 새 단계의 GE를 건다. 단계 GE는 모두 무한 (Infinite)이다.
- 최대 체력이 줄면 현재 체력도 새 최대치로 맞춘다 (`UOecAttributeSetBase::PostAttributeChange`). 최대 체력이 늘 때는 현재 체력을 채우지 않는다.
- 단계가 바뀌면 `OnSanityStateChanged(새 단계, 이전 단계)`를 알린다. HUD 아이콘이나 비네팅 같은 화면 연출은 이 이벤트에 연결한다.

## 3. 패닉: 글자 깨짐
- 단말기가 정신력 컴포넌트를 구독해서, 패닉이면 질문과 선택지 글자를 무작위 기호와 한글(`#%&@?!*$뷁똠...`)로 바꿔 그린다.
- 공백과 줄바꿈은 남겨서 글자 수와 줄 모양만 보인다.
- 설정 `PanicChoiceGarbleRatio`(기본 1, 선택지 전부)와 `PanicQuestionGarbleRatio`(기본 0.4, 질문 40%)로 비율을 조절한다.
- 질문 도중 패닉에 들어가거나 벗어나면 바로 다시 그린다.

## 4. 구조
| 클래스 | 역할 |
|---|---|
| `UOecSanityComponent` (플레이어에 기본 부착) | 체력·정신력 어트리뷰트 변화 구독, 단계 판정과 GE 교체, 피격 누적 |
| `FSanityStaticData` | 단계 데이터. GE를 소프트 레퍼런스(`TSoftClassPtr`)로 바꾸고 멤버 기본값을 넣었다 |
| `UOecGameDataSubsystem::GetAllSanityData` | 단계 전체 조회 |
| `AOecTerminalBase` | 패닉 글자 깨짐 (`RefreshScreen`, `GarbleText`) |

## 5. 에디터 작업
1. **데이터 테이블**: `ProjectData/SanityStaticData.json`을 `05_Data`에 끌어다 놓기 → 행 타입 (Row Type) **SanityStaticData** → 이름 `DT_SanityStaticData`
2. **등록**: 프로젝트 설정 › OEC Game Data Settings › DataTables › **Sanity Data Table**에 지정
3. **GE 3개** (`Content/01_OEC/07_GAS/GE/`, 지속 시간 정책 (Duration Policy) 무한 (Infinite), 모디파이어는 곱하기 (Multiply)). JSON에 이 경로가 미리 들어 있으므로 이름을 똑같이 만든다.

| 에셋 | 모디파이어 (배율) |
|---|---|
| `GE_Sanity_Awake` | `MaxHealth` 1.1, `AttackPower` 1.1, `Speed` 1.1, `SprintSpeed` 1.1 |
| `GE_Sanity_Fear` | `MaxHealth` 0.9 |
| `GE_Sanity_Terror` | `MaxHealth` 0.8, `Speed` 0.9, `SprintSpeed` 0.9 |

- 수치는 첫 제안값이다 (미측정). 플레이 후 조정한다.
- GE를 나중에 만들었다면 데이터 테이블을 다시 열어 Sanity Effect Class 칸에 경로가 들어 있는지 확인한다.
- 데이터 테이블이 없으면 단계 효과와 패닉은 동작하지 않는다 (로그 "정신력 단계 데이터 ... 없어"). 피격 감소는 테이블 없이도 동작한다.

## 6. 확인 방법
| 콘솔 | 기대 결과 |
|---|---|
| `OecSetSanity 90` | 로그 `정신력 단계: 노말 → 각성`, 이동이 빨라짐 |
| `OecSetSanity 20` | 두려움, 최대 체력 90 (체력이 90보다 많았으면 90으로) |
| `OecSetSanity 3` | 패닉, 단말기 선택지 글자가 깨짐. `OecShowState`에 `정신력 단계 패닉 (패닉: 글자 깨짐)` |
| `OecSetSanity 50` | 노멀, 글자 정상, 최대 체력 100 |
| `OecRunEffect Effect.Stat.Health -30` | 로그 `피격 누적으로 정신력 -5` |
