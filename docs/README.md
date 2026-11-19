# OEC 문서 목차

> 두 개의 버튼으로 수수께끼를 풀고, 우주 감옥을 탈출하라.

| 폴더 | 문서 | 내용 |
|---|---|---|
| 00_Rules | [GitConvention.md](00_Rules/GitConvention.md) | 커밋·브랜치 규칙, **Claude 기여자 표기 금지** |
| 00_Rules | [Architecture.md](00_Rules/Architecture.md) | 폴더 구조, 계층, 확장성 설계 원칙 |
| 00_Rules | [CodingConvention.md](00_Rules/CodingConvention.md) | C++ 코드 작성 양식 |
| 01_Design | [GDD.md](01_Design/GDD.md) | 게임 기획서 (노션 초기 기획 + 보완안) |
| 01_Design | [QuestionGuideline.md](01_Design/QuestionGuideline.md) | 질문지 작성 기준·Fable 작업 지시서: 질문 207개 구성, 몬스터·아이템·이벤트 목록, 가치 환산표, 스택 시뮬레이션, 스토리 연쇄 규칙 |
| 01_Design | [QuestionBalanceReport.md](01_Design/QuestionBalanceReport.md) | 작성된 질문 207개의 밸런스 리포트: 카테고리별 통계, 스택 시뮬레이션, 정신력 계산, 꺼 둔 질문과 필요한 콘텐츠 |
| 01_Design | [DesignReview.md](01_Design/DesignReview.md) | 초기 기획의 부족한 점과 개선 제안 |
| 02_Tech | [EventSystem.md](02_Tech/EventSystem.md) | 방 이벤트 시스템과 이벤트 아이템 5종: 구조, 이벤트 표, 에디터 작업 |
| 02_Tech | [QuestionSystem.md](02_Tech/QuestionSystem.md) | 질문 출제 시스템: 필터·선택기 구조, 출제 조건 필드, 프로젝트 설정, 에디터 연결 가이드 |
| 02_Tech | [RunSystem.md](02_Tech/RunSystem.md) | 회차(반복) 시스템: 사망·붕괴 → 종료 화면 → 다음 회차, 회차마다 초기화되는 것, 종료 화면 위젯 |
| 02_Tech | [PhaseTransition.md](02_Tech/PhaseTransition.md) | 페이즈 1 → 2 전환 연출: 가짜 탈출 문구 → 메인 문 개방 → 조롱 문구 → 질문 재개, 단말기 상태 |
| 02_Tech | [SanitySystem.md](02_Tech/SanitySystem.md) | 정신력 5단계 효과(GE), 피격 30당 -5, 패닉 글자 깨짐, 에디터 작업 |
| 02_Tech | [EditorTasks.md](02_Tech/EditorTasks.md) | **에디터 작업 목록 (사용자)**: 데이터 테이블 임포트, GE 생성, 배치 등 체크박스로 완료 관리 |
| 02_Tech | [PlaytestChecklist.md](02_Tech/PlaytestChecklist.md) | 플레이 확인 목록 (페이즈 1): 빌드만 확인한 기능을 흐름 순서로 점검 |
| 02_Tech | [Roadmap.md](02_Tech/Roadmap.md) | 개발 순서 (마일스톤 M0~M5) |
| 02_Tech | [ChoiceSystem.md](02_Tech/ChoiceSystem.md) | 선택지 효과 시스템 설계, 치트 커맨드, 에디터 연결 가이드 (M1) |
| 02_Tech | [InteractionAndMelee.md](02_Tech/InteractionAndMelee.md) | 상호작용(E키) 범위 콜리전 + 시선 선택, 근접 무기 구조와 에디터 연결 |
| 02_Tech | [ImplementationStatus.md](02_Tech/ImplementationStatus.md) | 기획 대비 현재 구현 상태, 알려진 버그 |
| 02_Tech | [OptimizationBacklog.md](02_Tech/OptimizationBacklog.md) | 최적화·개발 효율용 추가 기능 목록 |
| 02_Tech | [UnrealWorkflow.md](02_Tech/UnrealWorkflow.md) | Claude와 언리얼 에디터 연동 방법 |
| 03_Troubleshooting | [README.md](03_Troubleshooting/README.md) | 트러블슈팅 기록 규칙과 목록 (전후 수치, 스크린샷) |

## 문서 관리 규칙
- 모든 기획·설계 문서는 이 `docs/` 폴더에서 Markdown으로 관리한다.
- 결정된 사항은 GDD에 반영하고, 논의 중인 사항은 문서 안에 `> 논의 필요` 표시로 남긴다.
- 원본 초기 기획(노션)은 참고용으로만 두고, 이후 변경은 여기서 한다.
