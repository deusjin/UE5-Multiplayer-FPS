// Copyright yes

#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "Animation/AnimMontage.h"
#include "Components/ActorComponent.h"
#include "GameFramework/Actor.h"
#include "ShooterTypes/ShooterTypes.h"
#include "CombatComponent.generated.h"


struct FHitResult;
class AWeapon;
class UWeaponData;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FWeaponChanged, AWeapon*, Weapon, FReticleParams, ReticleParams, int32,
                                               RoundInReserve);

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FReticleChanged, UMaterialInstanceDynamic*, MatDynInst_Reticle);

DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FAmmoCounterChanged, UMaterialInstanceDynamic*, MatDynInst_AmmoCounter,
                                               int32, RoundCurrent, int32, RoundMax);

DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FRoundFired, int32, RoundsCurrent, int32, RoundsMax, int32,
                                               RoundsInReserve);

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FAimingStatusChanged, bool, bIsAiming);

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FTargetingPlaterStatusChanged, bool, bIsAiming);

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FCurrentReserveAmmoChanged, int32, RoundInReserve, int32, RoundInWeapon);

DECLARE_DYNAMIC_MULTICAST_DELEGATE_FiveParams(FRoundReported, AActor*, Attacker, AActor*, Victim, bool, bHit, bool,
                                              bHeadShot, bool, bLethal);

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FRecoilGenerated, const FRecoilSettings&, RecoilSettings);

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FReloadStarted);

UCLASS(ClassGroup=(Custom), meta=(BlueprintSpawnableComponent))
class FPS_API UCombatComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UCombatComponent();
	virtual void TickComponent(float DeltaTime, ELevelTick TickType,
	                           FActorComponentTickFunction* ThisTickFunction) override;
	virtual void GetLifetimeReplicatedProps(TArray<class FLifetimeProperty>& OutLifetimeProps) const override;

	/* ===================== 开火 ===================== */
	void Initiate_FireWeapon_Pressed();
	void Initiate_FireWeapon_Released();

	/* ===================== 装弹 ===================== */
	void Initiate_ReloadWeapon();
	void Local_ReloadWeapon();

	UFUNCTION(Server, Reliable)
	void Server_ReloadWeapon();

	UFUNCTION(NetMulticast, Reliable)
	void Multicast_Reload(bool bPlayForOwner);

	void Notify_ReloadWeapon();

	UFUNCTION(Client, Reliable)
	void Client_ReloadWeapon(int32 NewWeaponAmmo, int32 NewCarriedAmmo);

	void AddAmmo(const FGameplayTag& WeaponType, int32 AmmoAmount);

	/* ===================== 切枪 ===================== */
	void Initiate_CycleWeapon();
	void Notify_CycleWeapon();


	/* ===================== 瞄准 ===================== */
	void Initiate_Aim_Pressed();
	void Initiate_Aim_Released();

	/* ===================== 委托 ===================== */
	UPROPERTY(BlueprintAssignable)
	FWeaponChanged OnWeaponChanged;

	UPROPERTY(BlueprintAssignable)
	FReticleChanged OnReticleChanged;

	UPROPERTY(BlueprintAssignable)
	FAmmoCounterChanged OnAmmoCounterChanged;

	UPROPERTY(BlueprintAssignable)
	FRoundFired OnRoundFired;

	UPROPERTY(BlueprintAssignable)
	FAimingStatusChanged OnAimingStatusChanged;

	UPROPERTY(BlueprintAssignable)
	FTargetingPlaterStatusChanged OnTargetingPlaterStatusChanged;

	UPROPERTY(BlueprintAssignable)
	FCurrentReserveAmmoChanged OnCurrentReserveAmmoChanged;
	
	UPROPERTY(BlueprintAssignable)
	FRoundReported OnRoundReported;
	
	UPROPERTY(BlueprintAssignable)
	FRecoilGenerated OnRecoilGenerated;
	
	UPROPERTY(BlueprintAssignable)
	FReloadStarted OnReloadStarted;

	/* ===================== 伤害相关 ===================== */
	bool DoDamage(float DamageAmount, AActor* DamageInstigator);

	/* ===================== 死亡状态处理 ===================== */
	void StopFiringOnDeath();

	/* ===================== others ===================== */
	void Equip(AWeapon* Weapon);
	void SpawnInventory();
	void DestroyInventory();
	void UpdateWeaponWidget() const;
	AWeapon* GetCurrent_Weapon() const;

	UFUNCTION(BlueprintPure, Category="FPS|Combat")
	static UCombatComponent* FindCombatComponent(const AActor* Actor)
	{
		return IsValid(Actor) ? Actor->FindComponentByClass<UCombatComponent>() : nullptr;
	};


	UPROPERTY(ReplicatedUsing=OnRep_CurrentReserveAmmo)
	int32 CurrentReservedAmmo;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="FPS|Weapon")
	TObjectPtr<UWeaponData> WeaponData;

	UPROPERTY(BlueprintReadOnly, Replicated)
	bool bAiming;

	// 上一帧是否准心对准了玩家
	bool bHitPlayerLastFrame;

protected:
	UPROPERTY(Transient, BlueprintReadOnly, ReplicatedUsing=OnRep_CurrentWeapon)
	TObjectPtr<AWeapon> CurrentWeapon;

	UPROPERTY(EditDefaultsOnly, Category="FPS|Weapon")
	float TraceLength;

	UFUNCTION()
	void BlendOut_CycleWeapon(UAnimMontage* Montage, bool Interrupted);

private:
	/* ===================== 切枪 ===================== */
	void TryFinishedLocalCycle();


	UPROPERTY(Transient, Replicated)
	TArray<AWeapon*> Inventory;
	UPROPERTY(EditDefaultsOnly, Category="FPS|Weapon")
	TArray<TSubclassOf<AWeapon>> DefaultWeaponClasses;


	bool bTriggerPressed;
	FTimerHandle FireTimer;
	// 当前武器下标
	int32 CurrentWeaponIndex;
	// 下把武器下标
	int32 NextWeaponIndex;
	bool bEquipRequested;
	// 服务器专属，存储各个武器的 ReserveAmmo
	TMap<FGameplayTag, int32> ReservedAmmo;


	// 射线检测是否瞄准了敌人，并根据结果和上一阵结果的情况进行广播
	void UpdateTargetingPlayerStatus();
	void FireTimerFinished();
	AWeapon* SpawnWeapon(TSubclassOf<AWeapon> WeaponClass) const;
	void LocalCycleWeapon(int32 InNextWeaponIndex);
	void EquipWeapon(AWeapon* NewWeapon);
	void SetCurrentWeapon(AWeapon* LastWeapon, AWeapon* NewWeapon);
	void Local_Aim(bool bPressed);
	void Local_FireWeapon();


	UFUNCTION()
	void OnRep_CurrentWeapon(AWeapon* LastWeapon);

	UFUNCTION(Server, Reliable)
	void Server_Aim(bool bPressed);

	UFUNCTION(Server, Reliable)
	void Server_FireWeapon(const FHitResult& Hit);

	UFUNCTION(NetMulticast, Reliable)
	void Multicast_FireWeapon(const FHitResult& Hit, int32 AuthAmmon);

	UFUNCTION()
	void OnRep_CurrentReserveAmmo();

	UFUNCTION(Server, Reliable)
	void Server_CyclingWeapon(int32 InNextWeaponIndex);

	UFUNCTION(NetMulticast, Reliable)
	void Multicast_StartCyclingWeapon(int32 InNextWeaponIndex);

	UFUNCTION(Server, Reliable)
	void Server_EquipWeapon(AWeapon* NewWeapon);

	/* ===================== 伤害相关 ===================== */
	UPROPERTY(EditDefaultsOnly, Category="FPS|HitReact")
	TArray<TObjectPtr<UAnimMontage>> HitReacts;

	UFUNCTION(NetMulticast, Reliable)
	void Multicast_HitReact(int32 MontageSelection);
};
