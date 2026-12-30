// Copyright yes

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "ReserveAmmo.generated.h"

struct FReticleParams;
class UTextBlock;
class UImage;
/**
 * 
 */
UCLASS()
class FPS_API UReserveAmmo : public UUserWidget
{
	GENERATED_BODY()

public:
	virtual void NativeOnInitialized() override;

private:
	// 显示的武器图标
	UPROPERTY(meta=(BindWidget))
	TObjectPtr<UImage> Image_WeaponIcon;
	
	
	// 当前备用子弹数量
	UPROPERTY(meta=(BindWidget))
	TObjectPtr<UTextBlock> Text_Ammo;

	// 所有回调函数
	UFUNCTION()
	void OnPossessedPawnChanged(APawn* OldPawn, APawn* NewPawn);
	
	UFUNCTION()
	void OnWeaponChanged(AWeapon* Weapon, FReticleParams ReticleParams, int32 RoundInReserve);
	
	UFUNCTION()
	void OnRoundFired(int32 RoundCurrent, int32 RoundMax, int32 RoundInReserve);
	
	UFUNCTION()
	void OnCurrentReserveAmmoChanged(int32 RoundInReserve, int32 RoundInWeapon);
};
