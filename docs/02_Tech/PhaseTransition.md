# 페이즈 전환 연출 (페이즈 1 → 2)

작성: 2026-11-19. GDD 4.1, 4.2의 "가짜 탈출 → 조롱 → 질문 재개"를 단말기 상태로 구현했다. 빌드만 확인했고 플레이 확인은 아직이다.

## 1. 흐름
```
전구 5개 점등 ─ StageManager::ChangePhase(Phase2) ─▶ 단말기 PhaseComplete
                 └ GrantKeys(1): 투하구에서 열쇠 낙하       "축하합니다. 탈출입니다." (선택지 없음, 버튼 잠김)
                                                                 │
플레이어가 열쇠로 메인 문을 엶 ─ StageManager::NotifyMainDoorOpened ─┘
                                                                 ▼ TauntDelaySeconds (1.5초)
                                                          단말기 Taunt: 조롱 문구 무작위 1개 (버튼 잠김)
                                                                 ▼ TauntDisplaySeconds (5초)
                                                          단말기 Question: 페이즈 2 질문 재개
```
- 메인 문을 열기 전까지는 질문이 나오지 않는다. "내 손으로 연 문이 출구가 아니었다"를 보여 주기 위함이다 (GDD 2.5).
- 연출 중에는 빨강·파랑 버튼의 상호작용을 끈다. 끄지 않으면 이전 질문의 선택지가 다시 실행된다.

## 2. 구조
| 클래스 | 역할 |
|---|---|
| `UOecStageManagerSubsystem` | `OnPhaseChanged`, 새 `NotifyMainDoorOpened()` / `OnMainDoorOpened` |
| `AOecDoorBase` | `DoorType`이 메인 문이면 열린 직후 `NotifyMainDoorOpened()` 호출 |
| `AOecTerminalBase` | 상태 `EOecTerminalState` (Question / PhaseComplete / Taunt). 두 델리게이트를 구독해 상태를 바꾸고, Question이 아닐 때는 `InitializeTerminal`이 질문을 내지 않는다 |

- 단말기는 직전 페이즈를 기억해서 **페이즈 1 → 2로 바뀔 때만** 연출한다. 페이즈 1로 돌아오면(치트, 회차 초기화) 연출을 끊고 질문을 다시 낸다.
- 문구는 화면 위젯의 기존 `UpdateTerminalUI(문구, "", "")`로 그린다. 위젯 디자인을 바꿔도 C++은 그대로다.
- 블루프린트 연출: 단말기의 `BP_OnTerminalStateChanged(새 상태)`에서 소리, 글리치, 조명 깜빡임을 붙인다.

## 3. 설정 (프로젝트 설정 › OEC Game Data Settings › Stage)
| 항목 | 기본값 | 설명 |
|---|---|---|
| Phase 1 Complete Message | 축하합니다. 탈출입니다. | 페이즈 1 완료 문구 |
| Phase 2 Taunt Messages | 3개 | 메인 문을 연 뒤 조롱 문구 (무작위 1개, 비우면 바로 질문 재개) |
| Taunt Delay Seconds | 1.5 | 문이 열리고 조롱 문구가 뜨기까지 |
| Taunt Display Seconds | 5 | 조롱 문구를 보여 주는 시간 (0이면 바로 질문 재개) |

WARDEN 대사 테이블(GDD 7)을 만들면 문구를 그쪽으로 옮긴다.

## 4. 확인 방법
1. `OecAddStack 5` → 단말기에 "축하합니다. 탈출입니다.", 버튼에 다가가도 E 표시가 없음, 투하구에서 열쇠 낙하
2. 열쇠를 줍고 메인 문 E → 문 열림 → 1.5초 뒤 조롱 문구 → 5초 뒤 페이즈 2 질문
3. 출력 로그: `[단말기] 페이즈 1 완료 문구 표시`, `메인 문 개방`, `[단말기] 조롱 문구: ...`, `[단말기] 질문 재개`

치트 `OecSetPhase 2`도 같은 연출에 들어간다. 이때는 열쇠가 떨어지지 않으므로 `OecGiveItem Key_Door`로 열쇠를 받아 메인 문을 연다.
