// Fill out your copyright notice in the Description page of Project Settings.


#include "UI/Ingame/OecHealthFeedbackWidget.h"
#include "GAS/Attributeset/OecAttributeSetBase.h"
#include "AbilitySystemComponent.h"
#include "AbilitySystemGlobals.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Image.h"
#include "Engine/Texture2D.h"
#include "GameFramework/PlayerController.h"

namespace OecHealthFeedback
{
	// 코드로 만드는 테두리 텍스처 크기 (화면에 늘려 그리므로 작아도 부드럽다)
	constexpr int32 TextureSize = 256;

	// 테두리 모양: 2 = 원형, 클수록 화면 가장자리를 따라 네모에 가까워진다
	constexpr float EdgeShapePower = 4.0f;
}

void UOecHealthFeedbackWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();

	// 위젯 블루프린트 없이 C++ 클래스로 만들었으면 기본 화면을 직접 구성
	if (WidgetTree && !WidgetTree->RootWidget)
	{
		BuildDefaultLayout();
	}

	// 이미지에 텍스처·머티리얼이 지정돼 있지 않으면 코드로 만든 테두리 텍스처 사용
	if (Img_Vignette && !Img_Vignette->GetBrush().GetResourceObject())
	{
		GeneratedTexture = CreateVignetteTexture();
		if (GeneratedTexture)
		{
			Img_Vignette->SetBrushFromTexture(GeneratedTexture, false);
		}
	}

	if (!Img_Vignette)
	{
		UE_LOG(LogTemp, Warning, TEXT("[UOecHealthFeedbackWidget] Img_Vignette가 없어 기본 페이드를 쓰지 않습니다 (BP_OnHealthFeedback만 호출)"));
	}
}

void UOecHealthFeedbackWidget::NativeConstruct()
{
	Super::NativeConstruct();

	// 클릭을 막지 않도록 항상 히트 테스트 제외. 기본 페이드를 쓰면 재생 중이 아닐 때 접어서 Tick도 멈춘다
	if (bUseDefaultFade && Img_Vignette)
	{
		ApplyOpacity(0.0f);
		SetVisibility(ESlateVisibility::Collapsed);
	}
	else
	{
		SetVisibility(ESlateVisibility::HitTestInvisible);
	}

	if (APlayerController* playerController = GetOwningPlayer())
	{
		NewPawnHandle = playerController->GetOnNewPawnNotifier().AddUObject(this, &UOecHealthFeedbackWidget::OnPossessedPawnChanged);
		BindToPawn(playerController->GetPawn());
	}
	else
	{
		UE_LOG(LogTemp, Warning, TEXT("[UOecHealthFeedbackWidget] 소유 플레이어 컨트롤러가 없어 체력 변화를 구독하지 못했습니다"));
	}
}

void UOecHealthFeedbackWidget::NativeDestruct()
{
	if (APlayerController* playerController = GetOwningPlayer())
	{
		playerController->GetOnNewPawnNotifier().Remove(NewPawnHandle);
	}
	NewPawnHandle.Reset();

	UnbindFromPawn();

	Super::NativeDestruct();
}

void UOecHealthFeedbackWidget::NativeTick(const FGeometry& InMyGeometry, float InDeltaTime)
{
	Super::NativeTick(InMyGeometry, InDeltaTime);

	if (!bIsPlaying) return;

	ElapsedSeconds += InDeltaTime;

	const float holdEnd = FadeInSeconds + HoldSeconds;
	const float fadeOutEnd = holdEnd + FadeOutSeconds;

	if (ElapsedSeconds < FadeInSeconds)
	{
		// 차오르기: 빠르게 들어오도록 ease-out
		const float alpha = ElapsedSeconds / FadeInSeconds;
		ApplyOpacity(PeakOpacity * (1.0f - FMath::Square(1.0f - alpha)));
	}
	else if (ElapsedSeconds < holdEnd)
	{
		ApplyOpacity(PeakOpacity);
	}
	else if (ElapsedSeconds < fadeOutEnd)
	{
		// 사라지기: 처음과 끝이 부드럽게
		const float alpha = (ElapsedSeconds - holdEnd) / FadeOutSeconds;
		ApplyOpacity(PeakOpacity * (1.0f - FMath::SmoothStep(0.0f, 1.0f, alpha)));
	}
	else
	{
		bIsPlaying = false;
		ApplyOpacity(0.0f);
		SetVisibility(ESlateVisibility::Collapsed);
	}
}

void UOecHealthFeedbackWidget::PlayHealthFeedback(float InAmount, float InMaxHealth)
{
	if (FMath::IsNearlyZero(InAmount)) return;

	const bool bIsHeal = InAmount > 0.0f;
	const float maxHealth = InMaxHealth > 0.0f ? InMaxHealth : 100.0f;
	const float intensity = FMath::Clamp(FMath::Abs(InAmount) / maxHealth * IntensityScale, MinIntensity, 1.0f);

	BP_OnHealthFeedback(bIsHeal, intensity);

	if (!bUseDefaultFade || !Img_Vignette) return;

	// 재생 중에 다시 맞거나 회복하면 지금 진하기에서 이어서 차오른다 (색은 새 변화 쪽으로 바로 바뀜)
	CurrentColor = bIsHeal ? HealColor : DamageColor;
	PeakOpacity = FMath::Max(intensity * MaxOpacity, CurrentOpacity);
	ElapsedSeconds = PeakOpacity > 0.0f ? FadeInSeconds * (CurrentOpacity / PeakOpacity) : 0.0f;
	bIsPlaying = true;

	SetVisibility(ESlateVisibility::HitTestInvisible);
	ApplyOpacity(CurrentOpacity);
}

void UOecHealthFeedbackWidget::BuildDefaultLayout()
{
	// 뷰포트에 올리면 루트 위젯이 화면 전체를 채운다
	Img_Vignette = WidgetTree->ConstructWidget<UImage>(UImage::StaticClass(), TEXT("Img_Vignette"));
	WidgetTree->RootWidget = Img_Vignette;
}

UTexture2D* UOecHealthFeedbackWidget::CreateVignetteTexture() const
{
	using namespace OecHealthFeedback;

	UTexture2D* texture = UTexture2D::CreateTransient(TextureSize, TextureSize, PF_B8G8R8A8);
	if (!texture || !texture->GetPlatformData() || texture->GetPlatformData()->Mips.Num() == 0)
	{
		UE_LOG(LogTemp, Error, TEXT("[UOecHealthFeedbackWidget] 테두리 텍스처 생성 실패"));
		return nullptr;
	}

	texture->Filter = TF_Bilinear;
	texture->AddressX = TA_Clamp;
	texture->AddressY = TA_Clamp;

	FTexture2DMipMap& mip = texture->GetPlatformData()->Mips[0];
	FColor* pixels = static_cast<FColor*>(mip.BulkData.Lock(LOCK_READ_WRITE));

	const float innerRadius = FMath::Clamp(VignetteInnerRadius, 0.0f, 0.99f);
	for (int32 y = 0; y < TextureSize; ++y)
	{
		for (int32 x = 0; x < TextureSize; ++x)
		{
			// 화면 중심 0, 가장자리 1 (가로세로 각각 정규화하므로 화면 비율에 맞게 늘어난다)
			const float normalizedX = FMath::Abs((x + 0.5f) / TextureSize * 2.0f - 1.0f);
			const float normalizedY = FMath::Abs((y + 0.5f) / TextureSize * 2.0f - 1.0f);
			const float distance = FMath::Pow(FMath::Pow(normalizedX, EdgeShapePower) + FMath::Pow(normalizedY, EdgeShapePower), 1.0f / EdgeShapePower);

			// 가운데는 투명, 가장자리로 갈수록 진하게 (색은 흰색, 실제 색은 이미지 틴트로 입힌다)
			const float alpha = FMath::SmoothStep(innerRadius, 1.0f, distance);
			pixels[y * TextureSize + x] = FColor(255, 255, 255, static_cast<uint8>(FMath::RoundToInt(alpha * 255.0f)));
		}
	}

	mip.BulkData.Unlock();
	texture->UpdateResource();

	return texture;
}

void UOecHealthFeedbackWidget::BindToPawn(APawn* InPawn)
{
	UnbindFromPawn();

	if (!InPawn) return;

	UAbilitySystemComponent* asc = UAbilitySystemGlobals::GetAbilitySystemComponentFromActor(InPawn);
	if (!asc)
	{
		UE_LOG(LogTemp, Warning, TEXT("[UOecHealthFeedbackWidget] %s에 어빌리티 시스템이 없어 체력 변화를 구독하지 못했습니다"), *InPawn->GetName());
		return;
	}

	BoundAbilitySystem = asc;
	HealthChangedHandle = asc->GetGameplayAttributeValueChangeDelegate(UOecAttributeSetBase::GetHealthAttribute()).AddUObject(this, &UOecHealthFeedbackWidget::OnHealthChanged);

	if (const UWorld* world = GetWorld())
	{
		IgnoreUntilTime = world->GetTimeSeconds() + StartupIgnoreSeconds;
	}
}

void UOecHealthFeedbackWidget::UnbindFromPawn()
{
	if (UAbilitySystemComponent* asc = BoundAbilitySystem.Get())
	{
		asc->GetGameplayAttributeValueChangeDelegate(UOecAttributeSetBase::GetHealthAttribute()).Remove(HealthChangedHandle);
	}

	BoundAbilitySystem.Reset();
	HealthChangedHandle.Reset();
}

void UOecHealthFeedbackWidget::OnPossessedPawnChanged(APawn* InNewPawn)
{
	BindToPawn(InNewPawn);
}

void UOecHealthFeedbackWidget::OnHealthChanged(const FOnAttributeChangeData& InData)
{
	const float changeAmount = InData.NewValue - InData.OldValue;
	if (FMath::Abs(changeAmount) < MinChangeAmount) return;

	const UWorld* world = GetWorld();
	if (world && world->GetTimeSeconds() < IgnoreUntilTime) return;

	float maxHealth = 0.0f;
	if (const UAbilitySystemComponent* asc = BoundAbilitySystem.Get())
	{
		maxHealth = asc->GetNumericAttribute(UOecAttributeSetBase::GetMaxHealthAttribute());
	}

	PlayHealthFeedback(changeAmount, maxHealth);
}

void UOecHealthFeedbackWidget::ApplyOpacity(float InOpacity)
{
	CurrentOpacity = InOpacity;

	if (Img_Vignette)
	{
		Img_Vignette->SetColorAndOpacity(FLinearColor(CurrentColor.R, CurrentColor.G, CurrentColor.B, InOpacity));
	}
}
