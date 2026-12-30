// Copyright yes

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "ShooterTypes/ShooterTypes.h"
#include "ShooterReticle.generated.h"

class AWeapon;
class UImage;


UCLASS()
class FPS_API UShooterReticle : public UUserWidget
{
	GENERATED_BODY()

public:
	virtual void NativeOnInitialized() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

	// 准心 和 弹药计数器 的 UImage
	UPROPERTY(meta=(BindWidget))
	TObjectPtr<UImage> Image_Reticle;

	UPROPERTY(meta=(BindWidget))
	TObjectPtr<UImage> Image_AmmoCounter;

private:
	// 准心 和 弹药计数器 的动态材质实例
	TWeakObjectPtr<UMaterialInstanceDynamic> CurrentReticle_DynMatInst;
	TWeakObjectPtr<UMaterialInstanceDynamic> CurrentAmmoCounter_DynMatInst;

	// 此武器准心的固有影响力
	FReticleParams CurrentReticleParams;
	
	// 当前时刻的总影响力
	float BaseCornerScaleFactor;
	float BaseShapeCutFactor;
	
	// 当前关于 ‘瞄准’ 与 ‘非瞄准’ 的影响力参数，最终需要恢复到  ‘瞄准’ 与 ‘非瞄准’ 的固有参数
	float AimingOrNotScaleOffset;
	float AimingOrNotShapeOffset;
	
	// 开火的剩余影响，最终需要恢复到 0
	float RoundFiredScaleOffset;
	float RoundFiredShapeOffset;
	
	// 当前的‘瞄准’状态
	bool bIsAiming;
	
	// 是否瞄准了玩家
	bool bIsTargetingPlayer;
	
	// 瞄中玩家影响力
	float TargetingPlayerScaleOffset;
	float TargetingPlayerShapeOffset;

	// 回调函数大全
	UFUNCTION()
	void OnPossessedPawnChanged(APawn* OldPawn, APawn* NewPawn);

	UFUNCTION()
	void OnWeaponChanged(AWeapon* Weapon, FReticleParams ReticleParams, int32 RoundInReserve);

	UFUNCTION()
	void OnAmmoCounterChanged(UMaterialInstanceDynamic* MatDynInst_AmmoCounter, int32 RoundCurrent, int32 RoundMax);

	UFUNCTION()
	void OnReticleChanged(UMaterialInstanceDynamic* MarInstDyn_Reticle);

	UFUNCTION()
	void OnRoundFired(int32 RoundCurrent, int32 RoundMax, int32 RoundInReserve);
	
	UFUNCTION()
	void OnAimingStatusChanged(bool AimingStatus);
	
	UFUNCTION()
	void OnTargetingPlayerStatusChanged(bool bAimingResult);
};
