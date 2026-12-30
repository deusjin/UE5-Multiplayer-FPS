// Copyright yes

#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "GameFramework/Actor.h"
#include "ShooterTypes/ShooterTypes.h"
#include "Weapon.generated.h"


class UMaterialInstanceDynamic;
enum EPhysicalSurface : int;

UENUM()
enum class EFireType:uint8
{
	Auto UMETA(DisplayName="Automatic"),
	SemiAuto UMETA(DisplayName="SemiAutomatic")
};

UENUM()
enum class WeaponStatus
{
	Idle,
	Reloading,
	Firing,
	Cycling,
	UnEquipped
};

USTRUCT()
struct FRecoilSettings
{
	GENERATED_BODY()

	UPROPERTY(EditDefaultsOnly)
	float VerticalRecoil{1.0f};

	UPROPERTY(EditDefaultsOnly)
	float HorizontalRecoil{0.2f};

	UPROPERTY(EditDefaultsOnly)
	float MaxVerticalRecoil{12.0f};

	UPROPERTY(EditDefaultsOnly)
	float MaxHorizontalRecoil{4.0f};
	
	UPROPERTY(EditDefaultsOnly, meta=(ClampMin="0.001"))
	float KickDuration{0.06f}; // 完成一次抖动需要的时间

	
	
	UPROPERTY(EditDefaultsOnly)
	float RecoveryDelay{0.18f};

	UPROPERTY(EditDefaultsOnly)
	float RecoverySpeed{8.0f};


	UPROPERTY(EditDefaultsOnly)
	float ADSMultiplier{0.7f}; // 开镜时的后坐力倍率

	
	
	UPROPERTY(EditDefaultsOnly)
	float BurstResetTime{0.35f}; // 连续射击序号重置时间
	
	UPROPERTY(EditDefaultsOnly)
	TObjectPtr<UCurveFloat> CF_VerticalRecoil;
	
	UPROPERTY(EditDefaultsOnly)
	TObjectPtr<UCurveFloat> CF_HorizontalRecoil;
};


UCLASS()
class FPS_API AWeapon : public AActor
{
	GENERATED_BODY()

public:
	AWeapon();
	virtual void OnRep_Instigator() override;

	USkeletalMeshComponent* GetMesh1P() const;
	USkeletalMeshComponent* GetMesh3P() const;

	void AttachToOwningPawn() const;
	void WeaponTrace(FHitResult& OutHit, float TraceLength);

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="FPS|WeaponType")
	FGameplayTag WeaponType;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="FPS|Aiming")
	float AimFieldOfView;

	UPROPERTY(EditDefaultsOnly, Category="FPS|FABRIK")
	FName FABRIK_SocketName{"FABRIK_Socket"};

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="FPS|Trace")
	float TraceRadius;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="FPS|FireType")
	EFireType FireType;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="FPS|Damage")
	float DamageAmount;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="FPS|FireType")
	float FireTime;

	void Local_Fire(const FVector& ImpactPoint, const FVector& ImpactNormal,
	                TEnumAsByte<EPhysicalSurface> ImpactSurfaceType, bool bIsFirstPerson);

	void AuthFire();

	void Rep_Fire(int32 AuthAmmo);
	UFUNCTION(BlueprintImplementableEvent)
	void FireEffects(const FVector& ImpactPoint, const FVector& ImpactNormal,
	                 EPhysicalSurface ImpactSurfaceType, bool bIsFirstPerson);

	UPROPERTY(EditAnywhere, Category="FPS|Ammo")
	int32 Ammo;

	UPROPERTY(EditAnywhere, Category="FPS|Ammo")
	int32 MagCapacity;

	UPROPERTY(EditAnywhere, Category="FPS|Ammo")
	int32 StartingCarriedAmmo;

	// 动态材质实例
	UMaterialInstanceDynamic* GetReticleDynamicMaterialInstance();
	UMaterialInstanceDynamic* GetAmmoCounterDynamicMaterialInstance();

	// 静态材质实例
	UPROPERTY(EditDefaultsOnly, Category="FPS|Icon")
	TObjectPtr<UMaterialInterface> WeaponIcon;

	// 射击时准星变化参数
	UPROPERTY(EditDefaultsOnly, Category="FPS|Reticle")
	FReticleParams ReticleParams;

	// 武器当前状态
	WeaponStatus WeaponStatus;

	// 服务器切枪等待时间
	UPROPERTY(EditDefaultsOnly, Category="FPS|Cycling")
	double ServerCyclingWeaponWaitTime;


	void DetachFromOwner();

	/* ===================== 后坐力 ===================== */
	UPROPERTY(EditDefaultsOnly, Category="FPS|Recoil")
	FRecoilSettings RecoilSettings;

protected:
	virtual void BeginPlay() override;
	// Weapon Mesh: 1st person view
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="FPS|Weapon")
	TObjectPtr<USkeletalMeshComponent> Mesh1P;

	// Weapon Mesh: 3rd person view
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="FPS|Weapon")
	TObjectPtr<USkeletalMeshComponent> Mesh3P;

private:
	void SetMeshVisibilities(APawn* OwningPawn) const;

	int32 Sequence;

	UPROPERTY(EditDefaultsOnly, Category="FPS|Weapon")
	TObjectPtr<UMaterialInterface> ReticleMaterial;

	UPROPERTY(EditDefaultsOnly, Category="FPS|Weapon")
	TObjectPtr<UMaterialInterface> AmmoCounterMaterial;

	UPROPERTY()
	TObjectPtr<UMaterialInstanceDynamic> MatDynInst_Reticle;

	UPROPERTY()
	TObjectPtr<UMaterialInstanceDynamic> MatDynInst_AmmoCounter;
};
