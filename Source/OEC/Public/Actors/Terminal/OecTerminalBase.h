// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Data/OecEnumType.h"
#include "OecTerminalBase.generated.h"

class UStaticMeshComponent;
class UWidgetComponent;
class AOecQuestionButton;
class UDataTable;
class UOecSanityComponent;

UCLASS()
class OEC_API AOecTerminalBase : public AActor
{
	GENERATED_BODY()
	
public:	
	AOecTerminalBase();

	UFUNCTION(BlueprintCallable, Category = "OEC|Terminal")
	void InitializeTerminal();

    UFUNCTION(BlueprintImplementableEvent, Category = "OEC|Terminal")
    void UpdateTerminalUI(const FString& InQuestionText);

    UFUNCTION(BlueprintPure, Category = "OEC|Terminal")
    EOecTerminalState GetTerminalState() const { return TerminalState; }

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type InEndPlayReason) override;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "OEC|Components")
    UStaticMeshComponent* MeshComponent;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "OEC|Components")
    UWidgetComponent* ScreenWidget;

    UPROPERTY(EditInstanceOnly, BlueprintReadWrite, Category = "OEC|Buttons")
    AOecQuestionButton* RedButton;

    UPROPERTY(EditInstanceOnly, BlueprintReadWrite, Category = "OEC|Buttons")
    AOecQuestionButton* BlueButton;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "OEC|Data")
    UDataTable* QuestionDataTable;

    // 타입별 출제 가중치 (페이즈 1, 그리고 아래 페이즈 2 가중치를 비워 뒀을 때)
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "OEC|Data")
    TMap<EQuestionType, float> QuestionTypeWeights;

    // 페이즈 2 가중치. 비워 두면 위 가중치를 그대로 쓴다
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "OEC|Data")
    TMap<EQuestionType, float> Phase2QuestionTypeWeights;

    // 현재 페이즈에 맞는 가중치
    const TMap<EQuestionType, float>& GetCurrentTypeWeights() const;

    // 화면 상태가 바뀜 (가짜 탈출·조롱 연출의 소리, 화면 효과는 블루프린트에서)
    UFUNCTION(BlueprintImplementableEvent, Category = "OEC|Terminal")
    void BP_OnTerminalStateChanged(EOecTerminalState InNewState);

private:
    UFUNCTION()
    void OnPhaseChanged();

    UFUNCTION()
    void OnMainDoorOpened();

    UFUNCTION()
    void OnSanityStateChanged(ESanityState InNewState, ESanityState InOldState);

    // 상태 변경 + 버튼 잠금 (질문 출제 상태에서만 버튼을 누를 수 있다)
    void SetTerminalState(EOecTerminalState InNewState, const FString& InMessage);

    void ShowTaunt();
    void ResumeQuestions();

    // 현재 상태·정신력에 맞게 화면을 다시 그린다 (패닉이면 글자를 깨뜨림)
    void RefreshScreen();

    // 플레이어 정신력 컴포넌트 구독 (플레이어가 단말기보다 늦게 생길 수 있어 질문마다 재시도)
    void BindSanityComponent();

    static FString GarbleText(const FString& InText, float InRatio);

    EOecTerminalState TerminalState = EOecTerminalState::Question;

    // 페이즈 1 → 2 전환만 연출하기 위해 직전 페이즈를 기억
    EOecGamePhase LastPhase = EOecGamePhase::Phase1_MainRoom;

    FString CurrentQuestionText;
    FString CurrentRedText;
    FString CurrentBlueText;
    FString CurrentMessageText;

    FTimerHandle TauntTimerHandle;

    TWeakObjectPtr<UOecSanityComponent> SanityComponent;

public:	
	virtual void Tick(float DeltaTime) override;

};
