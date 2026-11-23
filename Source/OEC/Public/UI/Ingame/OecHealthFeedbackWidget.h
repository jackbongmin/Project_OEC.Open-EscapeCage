// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "UI/OecBaseWidget.h"
#include "OecHealthFeedbackWidget.generated.h"

class UImage;
class UTexture2D;
class UAbilitySystemComponent;
struct FOnAttributeChangeData;

/**
 * 체력 변화 화면 테두리 (회복 = 초록, 피해 = 빨강)
 *
 * - 플레이어 체력이 오르거나 내리면 화면 가장자리가 투명 → 색으로 그라데이션되며 잠깐 차올랐다가 사라진다.
 * - 블루프린트 없이 C++ 클래스만 써도 동작한다. 테두리 텍스처는 실행할 때 코드로 만든다 (에셋·머티리얼 불필요).
 * - 디자인할 때는 이 클래스를 부모로 위젯 블루프린트를 만들고 Image 위젯 `Img_Vignette`를 배치하면 그쪽을 쓴다.
 *   그 이미지에 텍스처·머티리얼을 넣으면 코드가 만든 텍스처 대신 그것을 쓰고, 색과 투명도만 코드가 바꾼다.
 * - 연출을 블루프린트 애니메이션으로 직접 하려면 bUseDefaultFade를 끄고 BP_OnHealthFeedback에서 처리한다.
 */
UCLASS()
class OEC_API UOecHealthFeedbackWidget : public UOecBaseWidget
{
	GENERATED_BODY()

public:
	// 체력 변화 연출 재생 (치트·테스트용으로 직접 호출 가능). InAmount: 양수 = 회복, 음수 = 피해
	UFUNCTION(BlueprintCallable, Category = "OEC|HealthFeedback")
	void PlayHealthFeedback(float InAmount, float InMaxHealth);

protected:
	virtual void NativeOnInitialized() override;
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;
	virtual void NativeTick(const FGeometry& InMyGeometry, float InDeltaTime) override;

	// 블루프린트 연출용 (소리, 직접 만든 애니메이션 등). InIntensity: 0 ~ 1
	UFUNCTION(BlueprintImplementableEvent, Category = "OEC|HealthFeedback")
	void BP_OnHealthFeedback(bool InbIsHeal, float InIntensity);

private:
	// 위젯 블루프린트로 배치하지 않았을 때 쓰는 기본 화면 (화면 전체 이미지 1장)
	void BuildDefaultLayout();

	// 가운데는 투명, 가장자리로 갈수록 불투명해지는 흰색 텍스처를 코드로 생성
	UTexture2D* CreateVignetteTexture() const;

	// 플레이어 폰의 체력 변화 구독 (폰이 늦게 생기거나 바뀌면 다시 구독)
	void BindToPawn(APawn* InPawn);
	void UnbindFromPawn();
	void OnPossessedPawnChanged(APawn* InNewPawn);
	void OnHealthChanged(const FOnAttributeChangeData& InData);

	void ApplyOpacity(float InOpacity);

protected:
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UImage> Img_Vignette;

	// 회복 색
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "OEC|HealthFeedback")
	FLinearColor HealColor = FLinearColor(0.1f, 1.0f, 0.3f, 1.0f);

	// 피해 색
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "OEC|HealthFeedback")
	FLinearColor DamageColor = FLinearColor(1.0f, 0.03f, 0.03f, 1.0f);

	// 최대 체력 대비 변화량에 곱하는 배율 (최대 체력 100에서 10 변화 → 0.1 × 4 = 0.4)
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "OEC|HealthFeedback", meta = (ClampMin = "0"))
	float IntensityScale = 4.0f;

	// 아주 작은 변화도 이만큼은 보이게
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "OEC|HealthFeedback", meta = (ClampMin = "0", ClampMax = "1"))
	float MinIntensity = 0.35f;

	// 가장 진할 때의 불투명도 (1이면 가장자리가 완전히 색으로 덮임)
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "OEC|HealthFeedback", meta = (ClampMin = "0", ClampMax = "1"))
	float MaxOpacity = 0.75f;

	// 차오르는 시간 / 유지 시간 / 사라지는 시간 (초)
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "OEC|HealthFeedback", meta = (ClampMin = "0.01"))
	float FadeInSeconds = 0.12f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "OEC|HealthFeedback", meta = (ClampMin = "0"))
	float HoldSeconds = 0.1f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "OEC|HealthFeedback", meta = (ClampMin = "0.01"))
	float FadeOutSeconds = 0.8f;

	// 이보다 작은 변화는 무시 (답변 패시브 등 아주 작은 변화로 화면이 깜빡이지 않게)
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "OEC|HealthFeedback", meta = (ClampMin = "0"))
	float MinChangeAmount = 0.5f;

	// 구독 직후 이 시간 동안은 무시 (시작할 때 체력 초기화로 번쩍이지 않게)
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "OEC|HealthFeedback", meta = (ClampMin = "0"))
	float StartupIgnoreSeconds = 0.5f;

	// 코드 텍스처의 테두리 두께: 화면 중심에서 가장자리까지를 1로 볼 때 색이 시작되는 위치 (작을수록 두꺼움)
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "OEC|HealthFeedback", meta = (ClampMin = "0", ClampMax = "1"))
	float VignetteInnerRadius = 0.55f;

	// 끄면 코드 페이드를 쓰지 않고 BP_OnHealthFeedback만 호출
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "OEC|HealthFeedback")
	bool bUseDefaultFade = true;

private:
	UPROPERTY(Transient)
	TObjectPtr<UTexture2D> GeneratedTexture;

	TWeakObjectPtr<UAbilitySystemComponent> BoundAbilitySystem;
	FDelegateHandle HealthChangedHandle;
	FDelegateHandle NewPawnHandle;

	double IgnoreUntilTime = 0.0;

	// 재생 상태
	bool bIsPlaying = false;
	float ElapsedSeconds = 0.0f;
	float PeakOpacity = 0.0f;
	float CurrentOpacity = 0.0f;
	FLinearColor CurrentColor = FLinearColor::White;
};
