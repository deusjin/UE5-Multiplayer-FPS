// Copyright yes

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Weapon/Weapon.h"
#include "RecoilComponent.generated.h"


struct FActiveRecoil
{
	FVector2D TotalRecoil;
	float Duration;
	float ElapsedTime{0};
};


UCLASS(ClassGroup=(Custom), meta=(BlueprintSpawnableComponent))
class FPS_API URecoilComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	URecoilComponent();
	virtual void BeginPlay() override;

	UFUNCTION()
	void OnRecoilGenerated(const FRecoilSettings& CurrentRecoilSettings);

	UPROPERTY(EditDefaultsOnly, Category="FPS|Recoil")
	FRecoilSettings RecoilSettings;

	/* 产生后坐力 */
	bool HasAccumulatedRecoil() const;
	FVector2D ConsumeRecoil(float DeltaTime);

	/* 恢复后坐力 */
	FVector2D RemainingRecoveryRecoil{0, 0};
	double LastShootingTime{0.0};
	bool CanRecoveryRecoil() const;
	FVector2D RecoverRecoil(float DeltaTime);

	/* 处理玩家手动压枪对待恢复量的抵消 */
	void ApplyRecoilCompensation(FVector2D ManualCompensation);


	/* 生命周期相关 */
	void ResetRecoil();
	void ResetBurst();

	UFUNCTION()
	void OnWeaponChanged(AWeapon* Weapon, FReticleParams ReticleParams, int32 RoundInReserve);

	UFUNCTION()
	void OnReloadStarted();
	
	UFUNCTION()
	void OnDeathStart();

private:
	/* 当前子弹的的总共后坐力 */
	void SetCurrentShotVariables();

	/* 射击曲线 */
	int32 ShotIndex{INDEX_NONE};

	bool bAiming{false};

	float CurrentADSMultiplier{1.0f};
	float CF_VerticalRecoilMultiplier{1.0f};
	float CF_HorizontalRecoilMultiplier{1.0f};

	/* 所有仍在生效的子弹的后坐力 */
	TArray<FActiveRecoil> ActiveRecoils;
	FVector2D CalculateCurrentRecoils(float DeltaTime);


	float CalculateSignedStep(float OriginVal, float RemainingVal) const;
};
