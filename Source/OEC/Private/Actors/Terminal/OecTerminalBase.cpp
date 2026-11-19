// Fill out your copyright notice in the Description page of Project Settings.


#include "Actors/Terminal/OecTerminalBase.h"
#include "Actors/Interactable/Interact/OecQuestionButton.h"
#include "Components/StaticMeshComponent.h"
#include "Components/WidgetComponent.h"
#include "Components/OecSanityComponent.h"
#include "UI/Ingame/OecTerminalWidget.h"
#include "Data/OecDataStruct.h"
#include "Settings/OecGameDataSettings.h"
#include "TimerManager.h"

#include "Question/OecQuestionSubsystem.h"
#include "Subsystems/OecStageManagerSubsystem.h"
#include "Choice/OecChoiceSubsystem.h"

// Sets default values
AOecTerminalBase::AOecTerminalBase()
{
	PrimaryActorTick.bCanEverTick = true;

    MeshComponent = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("MeshComponent"));
    RootComponent = MeshComponent;

    ScreenWidget = CreateDefaultSubobject<UWidgetComponent>(TEXT("ScreenWidget"));
    ScreenWidget->SetupAttachment(RootComponent);

    ScreenWidget->SetWidgetSpace(EWidgetSpace::World);
}

void AOecTerminalBase::BeginPlay()
{
	Super::BeginPlay();

    // 페이즈 전환 연출 (가짜 탈출 → 메인 문 개방 → 조롱 → 질문 재개)
    if (UOecStageManagerSubsystem* stageManager = GetGameInstance()->GetSubsystem<UOecStageManagerSubsystem>())
    {
        LastPhase = stageManager->GetCurrentPhase();
        stageManager->OnPhaseChanged.AddDynamic(this, &AOecTerminalBase::OnPhaseChanged);
        stageManager->OnMainDoorOpened.AddDynamic(this, &AOecTerminalBase::OnMainDoorOpened);
    }

    BindSanityComponent();

    InitializeTerminal();

    if (RedButton)
    {
        RedButton->OnButtonClicked.AddDynamic(this, &AOecTerminalBase::InitializeTerminal);
    }

    if (BlueButton)
    {
        BlueButton->OnButtonClicked.AddDynamic(this, &AOecTerminalBase::InitializeTerminal);
    }

    // 질문 변경권을 쓰면 새 질문을 뽑는다
    if (UOecQuestionSubsystem* questionSubsystem = GetGameInstance()->GetSubsystem<UOecQuestionSubsystem>())
    {
        questionSubsystem->OnQuestionRerollRequested.AddDynamic(this, &AOecTerminalBase::InitializeTerminal);
    }
}

void AOecTerminalBase::EndPlay(const EEndPlayReason::Type InEndPlayReason)
{
    if (UOecQuestionSubsystem* questionSubsystem = GetGameInstance()->GetSubsystem<UOecQuestionSubsystem>())
    {
        questionSubsystem->OnQuestionRerollRequested.RemoveDynamic(this, &AOecTerminalBase::InitializeTerminal);
    }

    if (UOecStageManagerSubsystem* stageManager = GetGameInstance()->GetSubsystem<UOecStageManagerSubsystem>())
    {
        stageManager->OnPhaseChanged.RemoveDynamic(this, &AOecTerminalBase::OnPhaseChanged);
        stageManager->OnMainDoorOpened.RemoveDynamic(this, &AOecTerminalBase::OnMainDoorOpened);
    }

    if (UOecSanityComponent* sanityComponent = SanityComponent.Get())
    {
        sanityComponent->OnSanityStateChanged.RemoveDynamic(this, &AOecTerminalBase::OnSanityStateChanged);
    }

    GetWorldTimerManager().ClearTimer(TauntTimerHandle);

    Super::EndPlay(InEndPlayReason);
}

void AOecTerminalBase::InitializeTerminal()
{
    // 페이즈 전환 연출 중에는 질문을 내지 않는다 (버튼도 잠겨 있음)
    if (TerminalState != EOecTerminalState::Question)
    {
        return;
    }

    if (!QuestionDataTable)
    {
        UE_LOG(LogTemp, Error, TEXT("단말기에 질문 데이터 테이블이 연결되지 않았음"));
        return;
    }

    // 어떤 질문을 낼지는 질문 서브시스템이 정한다 (필터와 선택기 규칙)
    UOecQuestionSubsystem* questionSubsystem = GetGameInstance()->GetSubsystem<UOecQuestionSubsystem>();
    if (!questionSubsystem) return;

    const FQuestionStaticData* finalQuestion = questionSubsystem->PickQuestion(QuestionDataTable, GetCurrentTypeWeights());

    // 단말기 로그 출력 및 버튼에 데이터 덮어씌우기
    if (finalQuestion)
    {
        UE_LOG(LogTemp, Log, TEXT("===================================="));
        UE_LOG(LogTemp, Log, TEXT("뽑힌 타입: %d | 단말기 화면: %s"), (int32)finalQuestion->QuestionType, *finalQuestion->QuestionText);
        UE_LOG(LogTemp, Log, TEXT("===================================="));

        // 버튼 문구는 선택지 데이터에서 생성 (DisplayText가 비어 있으면 효과로 자동 생성)
        // (WARDEN의 메모가 있으면 확률 결과를 미리 굴려 문구에 보여 준다)
        UOecChoiceSubsystem* choiceSubsystem = GetGameInstance()->GetSubsystem<UOecChoiceSubsystem>();
        if (choiceSubsystem)
        {
            choiceSubsystem->PresentQuestion(*finalQuestion);
        }

        const FString redText = choiceSubsystem ? choiceSubsystem->BuildPresentedChoiceText(finalQuestion->QuestionID, EOecChoiceButton::Red, finalQuestion->RedChoice) : finalQuestion->RedChoice.DisplayText;
        const FString blueText = choiceSubsystem ? choiceSubsystem->BuildPresentedChoiceText(finalQuestion->QuestionID, EOecChoiceButton::Blue, finalQuestion->BlueChoice) : finalQuestion->BlueChoice.DisplayText;

        CurrentQuestionText = finalQuestion->QuestionText;
        CurrentRedText = redText;
        CurrentBlueText = blueText;

        BindSanityComponent();
        RefreshScreen();

        if (RedButton)
        {
            RedButton->SetChoiceData(finalQuestion->QuestionID, finalQuestion->RedChoice, EOecChoiceButton::Red);
        }

        if (BlueButton)
        {
            BlueButton->SetChoiceData(finalQuestion->QuestionID, finalQuestion->BlueChoice, EOecChoiceButton::Blue);
        }
    }
}


const TMap<EQuestionType, float>& AOecTerminalBase::GetCurrentTypeWeights() const
{
    const UOecStageManagerSubsystem* stageManager = GetGameInstance()->GetSubsystem<UOecStageManagerSubsystem>();
    const bool bIsPhase2 = stageManager && stageManager->GetCurrentPhase() == EOecGamePhase::Phase2_Corridor;

    return (bIsPhase2 && Phase2QuestionTypeWeights.Num() > 0) ? Phase2QuestionTypeWeights : QuestionTypeWeights;
}

void AOecTerminalBase::OnPhaseChanged()
{
    UOecStageManagerSubsystem* stageManager = GetGameInstance()->GetSubsystem<UOecStageManagerSubsystem>();
    if (!stageManager) return;

    const EOecGamePhase newPhase = stageManager->GetCurrentPhase();
    const EOecGamePhase oldPhase = LastPhase;
    LastPhase = newPhase;

    // 페이즈 1 완료: 가짜 탈출 문구를 띄우고, 플레이어가 메인 문을 열 때까지 질문을 멈춘다
    if (oldPhase == EOecGamePhase::Phase1_MainRoom && newPhase == EOecGamePhase::Phase2_Corridor)
    {
        GetWorldTimerManager().ClearTimer(TauntTimerHandle);
        SetTerminalState(EOecTerminalState::PhaseComplete, GetDefault<UOecGameDataSettings>()->Phase1CompleteMessage.ToString());
        UE_LOG(LogTemp, Log, TEXT("[단말기] 페이즈 1 완료 문구 표시, 메인 문이 열릴 때까지 질문 중지"));
        return;
    }

    // 페이즈 1로 돌아옴 (치트, 회차 초기화): 연출을 끊고 질문 재개
    if (newPhase == EOecGamePhase::Phase1_MainRoom && TerminalState != EOecTerminalState::Question)
    {
        ResumeQuestions();
    }
}

void AOecTerminalBase::OnMainDoorOpened()
{
    if (TerminalState != EOecTerminalState::PhaseComplete) return;

    const float delaySeconds = GetDefault<UOecGameDataSettings>()->TauntDelaySeconds;
    if (delaySeconds > 0.0f)
    {
        GetWorldTimerManager().SetTimer(TauntTimerHandle, this, &AOecTerminalBase::ShowTaunt, delaySeconds, false);
    }
    else
    {
        ShowTaunt();
    }
}

void AOecTerminalBase::ShowTaunt()
{
    const UOecGameDataSettings* settings = GetDefault<UOecGameDataSettings>();
    const TArray<FText>& tauntMessages = settings->Phase2TauntMessages;
    if (tauntMessages.Num() == 0)
    {
        ResumeQuestions();
        return;
    }

    const FString tauntText = tauntMessages[FMath::RandRange(0, tauntMessages.Num() - 1)].ToString();
    SetTerminalState(EOecTerminalState::Taunt, tauntText);
    UE_LOG(LogTemp, Log, TEXT("[단말기] 조롱 문구: %s"), *tauntText);

    if (settings->TauntDisplaySeconds > 0.0f)
    {
        GetWorldTimerManager().SetTimer(TauntTimerHandle, this, &AOecTerminalBase::ResumeQuestions, settings->TauntDisplaySeconds, false);
    }
    else
    {
        ResumeQuestions();
    }
}

void AOecTerminalBase::ResumeQuestions()
{
    GetWorldTimerManager().ClearTimer(TauntTimerHandle);
    SetTerminalState(EOecTerminalState::Question, FString());
    UE_LOG(LogTemp, Log, TEXT("[단말기] 질문 재개"));

    InitializeTerminal();
}

void AOecTerminalBase::SetTerminalState(EOecTerminalState InNewState, const FString& InMessage)
{
    TerminalState = InNewState;
    CurrentMessageText = InMessage;

    // 질문을 낼 때만 버튼을 누를 수 있다 (연출 중 누르면 이전 선택지가 다시 실행되는 것 방지)
    const bool bButtonsEnabled = TerminalState == EOecTerminalState::Question;
    if (RedButton)
    {
        RedButton->SetInteractionEnabled(bButtonsEnabled);
    }

    if (BlueButton)
    {
        BlueButton->SetInteractionEnabled(bButtonsEnabled);
    }

    if (TerminalState != EOecTerminalState::Question)
    {
        RefreshScreen();
    }

    BP_OnTerminalStateChanged(TerminalState);
}

void AOecTerminalBase::RefreshScreen()
{
    UOecTerminalWidget* terminalUI = Cast<UOecTerminalWidget>(ScreenWidget->GetUserWidgetObject());
    if (!terminalUI)
    {
        UE_LOG(LogTemp, Error, TEXT("UI 캐스트 실패 단말기 위젯 클래스가 잘못 지정되었습니다."));
        return;
    }

    // 연출 문구: 선택지 없이 문구만
    if (TerminalState != EOecTerminalState::Question)
    {
        terminalUI->UpdateTerminalUI(CurrentMessageText, FString(), FString());
        return;
    }

    // 패닉: 글자가 깨져서 무엇을 고르는지 알 수 없다 (GDD 2.4, 3.2)
    if (SanityComponent.IsValid() && SanityComponent->IsPanic())
    {
        const UOecGameDataSettings* settings = GetDefault<UOecGameDataSettings>();
        terminalUI->UpdateTerminalUI(
            GarbleText(CurrentQuestionText, settings->PanicQuestionGarbleRatio),
            GarbleText(CurrentRedText, settings->PanicChoiceGarbleRatio),
            GarbleText(CurrentBlueText, settings->PanicChoiceGarbleRatio));
        return;
    }

    terminalUI->UpdateTerminalUI(CurrentQuestionText, CurrentRedText, CurrentBlueText);
}

void AOecTerminalBase::OnSanityStateChanged(ESanityState InNewState, ESanityState InOldState)
{
    // 질문 도중 패닉에 들어가거나 벗어나면 바로 다시 그린다
    if (TerminalState == EOecTerminalState::Question)
    {
        RefreshScreen();
    }
}

void AOecTerminalBase::BindSanityComponent()
{
    if (SanityComponent.IsValid()) return;

    UOecSanityComponent* sanityComponent = UOecSanityComponent::FindPlayerSanityComponent(this);
    if (!sanityComponent) return;

    SanityComponent = sanityComponent;
    sanityComponent->OnSanityStateChanged.AddUniqueDynamic(this, &AOecTerminalBase::OnSanityStateChanged);
}

FString AOecTerminalBase::GarbleText(const FString& InText, float InRatio)
{
    // 화면에 쓰는 폰트에 있는 글자만 사용 (기호 + 한글)
    static const FString garbleChars = TEXT("#%&@?!*$뷁똠뙑쀓휅잌");

    FString result = InText;
    for (int32 i = 0; i < result.Len(); ++i)
    {
        // 공백·줄바꿈은 남겨서 글자 수와 줄 모양만 보이게 한다
        if (FChar::IsWhitespace(result[i])) continue;

        if (FMath::FRand() < InRatio)
        {
            result[i] = garbleChars[FMath::RandRange(0, garbleChars.Len() - 1)];
        }
    }
    return result;
}

// Called every frame
void AOecTerminalBase::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

}

