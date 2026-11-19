// Fill out your copyright notice in the Description page of Project Settings.


#include "Components/OecSanityComponent.h"
#include "AbilitySystemComponent.h"
#include "AbilitySystemGlobals.h"
#include "GameplayEffect.h"
#include "GameplayEffectExtension.h"
#include "Engine/GameInstance.h"
#include "Kismet/GameplayStatics.h"
#include "GAS/Attributeset/OecPlayerAttributeSet.h"
#include "GAS/OecGameplayTags.h"
#include "Data/OecChoiceTypes.h"
#include "Choice/OecChoiceSubsystem.h"
#include "Subsystems/OecGameDataSubsystem.h"
#include "Settings/OecGameDataSettings.h"

UOecSanityComponent::UOecSanityComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

UOecSanityComponent* UOecSanityComponent::FindPlayerSanityComponent(const UObject* InWorldContextObject)
{
	const APawn* playerPawn = UGameplayStatics::GetPlayerPawn(InWorldContextObject, 0);
	return playerPawn ? playerPawn->FindComponentByClass<UOecSanityComponent>() : nullptr;
}

void UOecSanityComponent::BeginPlay()
{
	Super::BeginPlay();

	UAbilitySystemComponent* asc = UAbilitySystemGlobals::GetAbilitySystemComponentFromActor(GetOwner());
	if (!asc || !asc->HasAttributeSetForAttribute(UOecPlayerAttributeSet::GetSanityAttribute()))
	{
		UE_LOG(LogTemp, Error, TEXT("[%s] 정신력 어트리뷰트가 없어 정신력 규칙을 쓰지 않습니다"), *GetNameSafe(GetOwner()));
		return;
	}
	CachedASC = asc;

	// 단계 데이터 (MinValue가 높은 단계부터 검사)
	if (const UOecGameDataSubsystem* dataSubsystem = GetWorld()->GetGameInstance()->GetSubsystem<UOecGameDataSubsystem>())
	{
		dataSubsystem->GetAllSanityData().GenerateValueArray(SortedStages);
	}
	SortedStages.Sort([](const FSanityStaticData& InA, const FSanityStaticData& InB) { return InA.MinValue > InB.MinValue; });

	if (SortedStages.Num() == 0)
	{
		UE_LOG(LogTemp, Warning, TEXT("정신력 단계 데이터(프로젝트 설정 Sanity Data Table)가 없어 단계 효과를 쓰지 않습니다"));
	}

	HealthChangedHandle = asc->GetGameplayAttributeValueChangeDelegate(UOecAttributeSetBase::GetHealthAttribute()).AddUObject(this, &UOecSanityComponent::OnHealthChanged);
	SanityChangedHandle = asc->GetGameplayAttributeValueChangeDelegate(UOecPlayerAttributeSet::GetSanityAttribute()).AddUObject(this, &UOecSanityComponent::OnSanityChanged);

	// 시작 단계 (알림 없이 GE만 건다)
	RefreshSanityState(asc->GetNumericAttribute(UOecPlayerAttributeSet::GetSanityAttribute()), false);
}

void UOecSanityComponent::EndPlay(const EEndPlayReason::Type InEndPlayReason)
{
	if (UAbilitySystemComponent* asc = CachedASC.Get())
	{
		asc->GetGameplayAttributeValueChangeDelegate(UOecAttributeSetBase::GetHealthAttribute()).Remove(HealthChangedHandle);
		asc->GetGameplayAttributeValueChangeDelegate(UOecPlayerAttributeSet::GetSanityAttribute()).Remove(SanityChangedHandle);
	}

	Super::EndPlay(InEndPlayReason);
}

void UOecSanityComponent::OnHealthChanged(const FOnAttributeChangeData& InData)
{
	// GE로 깎인 체력만 센다 (최대 체력 감소에 따른 보정, 치트 SetHealth는 제외)
	if (!InData.GEModData) return;

	const float healthLoss = InData.OldValue - InData.NewValue;
	if (healthLoss <= 0.0f || InData.NewValue <= 0.0f) return;

	const UOecGameDataSettings* settings = GetDefault<UOecGameDataSettings>();
	if (settings->SanityPenaltyHealthLoss <= 0.0f || FMath::IsNearlyZero(settings->SanityChangePerHealthLoss)) return;

	AccumulatedHealthLoss += healthLoss;

	const int32 penaltyCount = FMath::FloorToInt(AccumulatedHealthLoss / settings->SanityPenaltyHealthLoss);
	if (penaltyCount <= 0) return;

	AccumulatedHealthLoss -= penaltyCount * settings->SanityPenaltyHealthLoss;

	UOecChoiceSubsystem* choiceSubsystem = GetWorld()->GetGameInstance()->GetSubsystem<UOecChoiceSubsystem>();
	if (!choiceSubsystem) return;

	// 정신력 변화는 선택지 효과와 같은 GE 경로로 적용한다
	FOecChoiceEffect sanityEffect;
	sanityEffect.EffectTag = OecGameplayTags::Effect_Stat_Sanity;
	sanityEffect.Value = penaltyCount * settings->SanityChangePerHealthLoss;
	choiceSubsystem->ExecuteEffect(sanityEffect, GetOwner());

	UE_LOG(LogTemp, Log, TEXT("피격 누적으로 정신력 %+g (남은 누적 체력 손실 %g)"), sanityEffect.Value, AccumulatedHealthLoss);
}

void UOecSanityComponent::OnSanityChanged(const FOnAttributeChangeData& InData)
{
	RefreshSanityState(InData.NewValue, true);
}

void UOecSanityComponent::RefreshSanityState(float InSanity, bool bInBroadcast)
{
	const FSanityStaticData* stageData = FindStageData(InSanity);
	const ESanityState newState = stageData ? stageData->SanityState : ESanityState::Normal;
	const bool bNewPanic = stageData && stageData->bIsPanic;

	if (bHasState && newState == CurrentState && bNewPanic == bIsPanic) return;

	const ESanityState oldState = CurrentState;
	CurrentState = newState;
	bIsPanic = bNewPanic;
	bHasState = true;

	ApplyStageEffect(stageData);

	UE_LOG(LogTemp, Log, TEXT("정신력 단계: %s → %s (정신력 %g)"),
		*UEnum::GetDisplayValueAsText(oldState).ToString(), *UEnum::GetDisplayValueAsText(newState).ToString(), InSanity);

	if (bInBroadcast)
	{
		OnSanityStateChanged.Broadcast(CurrentState, oldState);
	}
}

const FSanityStaticData* UOecSanityComponent::FindStageData(float InSanity) const
{
	if (SortedStages.Num() == 0) return nullptr;

	for (const FSanityStaticData& stageData : SortedStages)
	{
		if (InSanity > stageData.MinValue)
		{
			return &stageData;
		}
	}

	// 가장 낮은 단계 (정신력 0 포함)
	return &SortedStages.Last();
}

void UOecSanityComponent::ApplyStageEffect(const FSanityStaticData* InStageData)
{
	UAbilitySystemComponent* asc = CachedASC.Get();
	if (!asc) return;

	// 이전 단계 효과 제거
	if (StageEffectHandle.IsValid())
	{
		asc->RemoveActiveGameplayEffect(StageEffectHandle);
		StageEffectHandle.Invalidate();
	}

	if (!InStageData) return;

	TSubclassOf<UGameplayEffect> effectClass = InStageData->SanityEffectClass.LoadSynchronous();
	if (!effectClass) return;

	FGameplayEffectContextHandle contextHandle = asc->MakeEffectContext();
	contextHandle.AddSourceObject(GetOwner());

	const FGameplayEffectSpecHandle specHandle = asc->MakeOutgoingSpec(effectClass, 1.0f, contextHandle);
	if (specHandle.IsValid())
	{
		StageEffectHandle = asc->ApplyGameplayEffectSpecToSelf(*specHandle.Data.Get());
	}
}
