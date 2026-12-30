// Copyright yes


#include "UI/ShooterReticle.h"

#include "Character/ShooterCharacter.h"
#include "Combat/CombatComponent.h"
#include "Components/Image.h"
#include "Materials/MaterialInstanceDynamic.h"

namespace Ammo
{
	const FName Rounds_Current(TEXT("Rounds_Current"));
	const FName Rounds_Max(TEXT("Rounds_Max"));
}

namespace Reticle
{
	const FName RoundedCornerScale = FName("RoundedCornerScale");
	const FName ShapeCutThickness = FName("ShapeCutThickness");
	const FName Inner_RGBA = FName("Inner_RGBA");
}

void UShooterReticle::NativeOnInitialized()
{
	Super::NativeOnInitialized();

	// 初始化时设置这两个控件透明度为 0，以防止 “先看到错误图案，再切成正确图案”。
	Image_AmmoCounter->SetRenderOpacity(0.0f);
	Image_Reticle->SetRenderOpacity(0.0f);

	// 设置 所有准心影响力 为 0
	RoundFiredScaleOffset = 0.0f;
	RoundFiredShapeOffset = 0.0f;
	AimingOrNotScaleOffset = 0.0f;
	AimingOrNotShapeOffset = 0.0f;
	TargetingPlayerScaleOffset = 0.0f;
	TargetingPlayerShapeOffset = 0.0f;

	bIsAiming = false;
	bIsTargetingPlayer = false;


	GetOwningPlayer()->OnPossessedPawnChanged.AddDynamic(this, &ThisClass::OnPossessedPawnChanged);

	TObjectPtr<APawn> Pawn = GetOwningPlayer()->GetPawn();
	OnPossessedPawnChanged(nullptr, Pawn);
}

void UShooterReticle::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);


	// 每帧恢复 准心的变化

	// 开火准心影响力恢复
	RoundFiredScaleOffset = FMath::FInterpTo(RoundFiredScaleOffset, 0.0f, InDeltaTime,
	                                         CurrentReticleParams.RoundFiredInterpSpeed);

	RoundFiredShapeOffset = FMath::FInterpTo(RoundFiredShapeOffset, 0.0f, InDeltaTime,
	                                         CurrentReticleParams.RoundFiredInterpSpeed);

	// ‘瞄准’ 与 ‘非瞄准’ 的影响力恢复
	AimingOrNotScaleOffset = FMath::FInterpTo(AimingOrNotScaleOffset,
	                                          bIsAiming
		                                          ? CurrentReticleParams.ScaleFactor_Aiming
		                                          : CurrentReticleParams.ScaleFactor_NotAiming, InDeltaTime,
	                                          CurrentReticleParams.AimingInterpSpeed);
	AimingOrNotShapeOffset = FMath::FInterpTo(AimingOrNotShapeOffset,
	                                          bIsAiming
		                                          ? CurrentReticleParams.ShapeCutFactor_Aiming
		                                          : CurrentReticleParams.ShapeCutFactor_NotAiming, InDeltaTime,
	                                          CurrentReticleParams.AimingInterpSpeed);

	// ‘瞄中’ 与 ‘非瞄中’ 的影响力恢复
	TargetingPlayerScaleOffset = FMath::FInterpTo(TargetingPlayerScaleOffset,
	                                              bIsTargetingPlayer
		                                              ? CurrentReticleParams.TargetingPlayerScaleOffset
		                                              : 0, InDeltaTime,
	                                              CurrentReticleParams.TargetingPlayerInterpSpeed);
	
	TargetingPlayerShapeOffset = FMath::FInterpTo(TargetingPlayerShapeOffset,
	                                              bIsTargetingPlayer
		                                              ? CurrentReticleParams.TargetingPlayerShapeOffset
		                                              : 0, InDeltaTime,
	                                              CurrentReticleParams.TargetingPlayerInterpSpeed);

	BaseCornerScaleFactor = RoundFiredScaleOffset + AimingOrNotScaleOffset + TargetingPlayerScaleOffset;
	BaseShapeCutFactor = RoundFiredShapeOffset + AimingOrNotShapeOffset + TargetingPlayerShapeOffset;

	if (CurrentReticle_DynMatInst.IsValid())
	{
		CurrentReticle_DynMatInst->SetScalarParameterValue(Reticle::RoundedCornerScale, BaseCornerScaleFactor);
		CurrentReticle_DynMatInst->SetScalarParameterValue(Reticle::ShapeCutThickness, BaseShapeCutFactor);
	}
}

void UShooterReticle::OnPossessedPawnChanged(APawn* OldPawn, APawn* NewPawn)
{
	UCombatComponent* OldCombatComponent = UCombatComponent::FindCombatComponent(OldPawn);
	// 1. 旧的解绑
	if (IsValid(OldCombatComponent))
	{
		// 1.1 移除 “武器变化” 委托
		OldCombatComponent->OnWeaponChanged.RemoveDynamic(this, &ThisClass::OnWeaponChanged);

		// 1.2 移除 “AmmoCounter” 和 “Reticle” 委托
		OldCombatComponent->OnReticleChanged.RemoveDynamic(this, &ThisClass::OnReticleChanged);
		OldCombatComponent->OnAmmoCounterChanged.RemoveDynamic(this, &ThisClass::OnAmmoCounterChanged);

		// 1.3 移除 “开火” 委托
		OldCombatComponent->OnRoundFired.RemoveDynamic(this, &ThisClass::OnRoundFired);

		// 1.4 移除 ‘瞄准状态’ 委托
		OldCombatComponent->OnAimingStatusChanged.RemoveDynamic(this, &ThisClass::OnAimingStatusChanged);

		// 1.5 移除 ‘瞄准玩家’ 委托
		OldCombatComponent->OnTargetingPlaterStatusChanged.RemoveDynamic(
			this, &ThisClass::OnTargetingPlayerStatusChanged);
	}

	// 2. 新的订阅 且判断是否已绑定过NewPawn
	UCombatComponent* NewCombatComponent = UCombatComponent::FindCombatComponent(NewPawn);
	if (IsValid(NewCombatComponent) && !NewCombatComponent->OnWeaponChanged.IsAlreadyBound(this, &ThisClass::OnWeaponChanged))
	{
		AWeapon* Weapon = IPlayerInterface::Execute_GetCurrentWeapon(CastChecked<AShooterCharacter>(NewPawn));
		// 2.1 订阅 “武器变化” 委托
		NewCombatComponent->OnWeaponChanged.AddDynamic(this, &ThisClass::OnWeaponChanged);
		if (IsValid(Weapon))
			OnWeaponChanged(Weapon, Weapon->ReticleParams, NewCombatComponent->CurrentReservedAmmo);

		// 2.2 订阅 “AmmoCounter” 和 “Reticle” 委托
		NewCombatComponent->OnReticleChanged.AddDynamic(this, &ThisClass::OnReticleChanged);
		if (IsValid(Weapon))
			OnReticleChanged(Weapon->GetReticleDynamicMaterialInstance());

		NewCombatComponent->OnAmmoCounterChanged.AddDynamic(this, &ThisClass::OnAmmoCounterChanged);
		if (IsValid(Weapon))
			OnAmmoCounterChanged(Weapon->GetAmmoCounterDynamicMaterialInstance(),
			                     Weapon->Ammo,
			                     Weapon->MagCapacity);

		// 2.3 订阅 “开火” 委托
		NewCombatComponent->OnRoundFired.AddDynamic(this, &ThisClass::OnRoundFired);

		// 2.4 订阅 ‘瞄准状态’ 委托
		NewCombatComponent->OnAimingStatusChanged.AddDynamic(this, &ThisClass::OnAimingStatusChanged);
		OnAimingStatusChanged(NewCombatComponent->bAiming);

		// 2.5 移除 ‘瞄准玩家’ 委托
		NewCombatComponent->OnTargetingPlaterStatusChanged.AddDynamic(this, &ThisClass::OnTargetingPlayerStatusChanged);
		OnTargetingPlayerStatusChanged(NewCombatComponent->bHitPlayerLastFrame);
	}
}

void UShooterReticle::OnWeaponChanged(AWeapon* Weapon, FReticleParams ReticleParams, int32 RoundInReserve)
{
	if (!IsValid(Weapon))
		return;

	OnReticleChanged(Weapon->GetReticleDynamicMaterialInstance());
	OnAmmoCounterChanged(Weapon->GetAmmoCounterDynamicMaterialInstance(),
	                     Weapon->Ammo,
	                     Weapon->MagCapacity);

	// 更新 武器射击时的变化参数
	CurrentReticleParams = ReticleParams;
}

void UShooterReticle::OnAmmoCounterChanged(UMaterialInstanceDynamic* MatDynInst_AmmoCounter, int32 RoundCurrent,
                                           int32 RoundMax)
{
	// 赋值本地 MID
	CurrentAmmoCounter_DynMatInst = MatDynInst_AmmoCounter;

	// 更新 UImage 及其内部 Brush
	FSlateBrush Brush;
	Brush.SetResourceObject(CurrentAmmoCounter_DynMatInst.Get());
	Image_AmmoCounter->SetBrush(Brush);

	// 更新 弹药数量 和 弹药容量
	if (CurrentAmmoCounter_DynMatInst.IsValid())
	{
		CurrentAmmoCounter_DynMatInst->SetScalarParameterValue(Ammo::Rounds_Current, RoundCurrent);
		CurrentAmmoCounter_DynMatInst->SetScalarParameterValue(Ammo::Rounds_Max, RoundMax);
	}

	// 防止 “先看到错误图案，再切成正确图案”，此时再恢复
	Image_AmmoCounter->SetRenderOpacity(1.0f);
}

void UShooterReticle::OnReticleChanged(UMaterialInstanceDynamic* MarInstDyn_Reticle)
{
	CurrentReticle_DynMatInst = MarInstDyn_Reticle;

	FSlateBrush Brush;
	Brush.SetResourceObject(CurrentReticle_DynMatInst.Get());
	Image_Reticle->SetBrush(Brush);
	
	// 切换准星时，保证颜色设置正确
	OnTargetingPlayerStatusChanged(bIsTargetingPlayer);

	// 防止 “先看到错误图案，再切成正确图案”，此时再恢复
	Image_Reticle->SetRenderOpacity(1.0f);
}

void UShooterReticle::OnRoundFired(int32 RoundCurrent, int32 RoundMax, int32 RoundInReserve)
{
	// 对 残留准心变化影响 叠加影响
	RoundFiredScaleOffset += CurrentReticleParams.ScaleFactor_RoundFired;
	RoundFiredShapeOffset += CurrentReticleParams.ShapeCutFactor_RoundFired;

	// 更新弹药UI显示
	if (CurrentAmmoCounter_DynMatInst.IsValid())
	{
		CurrentAmmoCounter_DynMatInst->SetScalarParameterValue(Ammo::Rounds_Current, RoundCurrent);
		CurrentAmmoCounter_DynMatInst->SetScalarParameterValue(Ammo::Rounds_Max, RoundMax);
	}
}

void UShooterReticle::OnAimingStatusChanged(bool AimingStatus)
{
	bIsAiming = AimingStatus;
}

void UShooterReticle::OnTargetingPlayerStatusChanged(bool bAimingResult)
{
	bIsTargetingPlayer = bAimingResult;

	// 根据结果设置准心颜色，并设置准心影响力
	if (CurrentReticle_DynMatInst.IsValid())
		CurrentReticle_DynMatInst->SetVectorParameterValue(Reticle::Inner_RGBA,
		                                                   bIsTargetingPlayer
			                                                   ? FLinearColor::Red
			                                                   : FLinearColor::White);
}
