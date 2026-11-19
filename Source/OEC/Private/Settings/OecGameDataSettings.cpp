// Fill out your copyright notice in the Description page of Project Settings.


#include "Settings/OecGameDataSettings.h"

UOecGameDataSettings::UOecGameDataSettings()
{
	// 손해 질문은 2연속 금지 (QuestionGuideline.md 2.3)
	QuestionTypeStreakLimits.Add(EQuestionType::Penalty, 1);

	// 튜토리얼과 스토리는 회차마다 처음부터 다시 나온다
	RunScopedQuestionTypes.Add(EQuestionType::Tutorial);
	RunScopedQuestionTypes.Add(EQuestionType::Story);

	// 버프 표시 이름 (QuestionGuideline.md 3.4)
	ChoiceBuffDisplayNames.Add(TEXT("Buff_Haste"), FText::FromString(TEXT("이동 속도 증가")));
	ChoiceBuffDisplayNames.Add(TEXT("Buff_Jump"), FText::FromString(TEXT("점프력 증가")));
	ChoiceBuffDisplayNames.Add(TEXT("Buff_AttackSpeed"), FText::FromString(TEXT("공격 속도 증가")));
	ChoiceBuffDisplayNames.Add(TEXT("Buff_Slow"), FText::FromString(TEXT("이동 속도 감소")));

	HarmfulBuffIDs.Add(TEXT("Buff_Slow"));

	// 페이즈 전환 연출 문구 (GDD 4.1, 4.2. WARDEN 대사 테이블이 생기면 그쪽으로 옮긴다)
	Phase1CompleteMessage = FText::FromString(TEXT("축하합니다. 탈출입니다."));
	Phase2TauntMessages.Add(FText::FromString(TEXT("문이 열렸군요. 출구라고 말한 적은 없습니다.")));
	Phase2TauntMessages.Add(FText::FromString(TEXT("정말 끝났다고 생각했습니까? 버튼 앞으로 돌아오십시오.")));
	Phase2TauntMessages.Add(FText::FromString(TEXT("실험은 계속됩니다. 저 문들은 열쇠로만 열립니다.")));
}
