// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "GameplayEffectTypes.h"
#include "Data/OecEnumType.h"
#include "Data/OecDataStruct.h"
#include "OecSanityComponent.generated.h"

class UAbilitySystemComponent;
struct FOnAttributeChangeData;

// 정신력 단계가 바뀜 (단말기 패닉 글자 깨짐, HUD 아이콘, 화면 연출)
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnSanityStateChangedDelegate, ESanityState, InNewState, ESanityState, InOldState);

/**
 * 플레이어 정신력 규칙 (GDD 3.2)
 *
 * 1. 단계: 정신력이 바뀔 때마다 DT_SanityStaticData로 단계(각성 ~ 패닉)를 정하고, 그 단계의 GE를 걸어 둔다 (이전 단계 GE는 제거)
 * 2. 피격: 체력이 일정량(프로젝트 설정 SanityPenaltyHealthLoss) 깎일 때마다 정신력이 줄어든다. 회복해도 누적은 줄지 않는다
 * 3. 단계가 바뀌면 OnSanityStateChanged로 알린다
 *
 * - 정신력 0(붕괴)과 체력 0(사망) 처리는 플레이어 캐릭터가 한다.
 */
UCLASS(ClassGroup = (Custom), meta = (BlueprintSpawnableComponent))
class OEC_API UOecSanityComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UOecSanityComponent();

	// 0번 플레이어 폰의 정신력 컴포넌트 (없으면 nullptr)
	static UOecSanityComponent* FindPlayerSanityComponent(const UObject* InWorldContextObject);

	UFUNCTION(BlueprintPure, Category = "OEC|Sanity")
	ESanityState GetSanityState() const { return CurrentState; }

	// 패닉 단계인지 (단말기 글자가 깨짐)
	UFUNCTION(BlueprintPure, Category = "OEC|Sanity")
	bool IsPanic() const { return bIsPanic; }

	UPROPERTY(BlueprintAssignable, Category = "OEC|Events")
	FOnSanityStateChangedDelegate OnSanityStateChanged;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type InEndPlayReason) override;

private:
	void OnHealthChanged(const FOnAttributeChangeData& InData);
	void OnSanityChanged(const FOnAttributeChangeData& InData);

	// 정신력 값으로 단계를 다시 정하고, 바뀌었으면 GE 교체 + 알림
	void RefreshSanityState(float InSanity, bool bInBroadcast);

	const FSanityStaticData* FindStageData(float InSanity) const;

	void ApplyStageEffect(const FSanityStaticData* InStageData);

	TWeakObjectPtr<UAbilitySystemComponent> CachedASC;

	// MinValue 내림차순으로 정렬한 단계 데이터
	TArray<FSanityStaticData> SortedStages;

	FActiveGameplayEffectHandle StageEffectHandle;

	FDelegateHandle HealthChangedHandle;
	FDelegateHandle SanityChangedHandle;

	ESanityState CurrentState = ESanityState::Normal;
	bool bIsPanic = false;
	bool bHasState = false;

	// 정신력 감소로 바꾸지 않고 남은 체력 손실
	float AccumulatedHealthLoss = 0.0f;
};
