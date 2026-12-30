// Copyright yes

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "Interfaces/PlayerInterface.h"
#include "ShooterTypes/ShooterTypes.h"
#include "ShooterCharacter.generated.h"

class URecoilComponent;
class UEliminationComponent;
class UHealthComponent;
class UInputAction;
class UCombatComponent;
class UCameraComponent;
class USpringArmComponent;


UCLASS()
class FPS_API AShooterCharacter : public ACharacter, public IPlayerInterface
{
	GENERATED_BODY()

public:
	AShooterCharacter();
	virtual void Tick(float DeltaTime) override;
	virtual void SetupPlayerInputComponent(class UInputComponent* PlayerInputComponent) override;
	virtual void PossessedBy(AController* NewController) override;


	/* PlayerInterface */
	virtual FName GetWeaponAttachPoint_Implementation(const FGameplayTag& WeaponType) const override;
	virtual USkeletalMeshComponent* GetMesh1P_Implementation() const override;
	virtual USkeletalMeshComponent* GetMesh3P_Implementation() const override;
	virtual AWeapon* GetCurrentWeapon_Implementation() override;
	virtual void Notify_CycleWeapon_Implementation() override;
	virtual void Notify_ReloadWeapon_Implementation() override;
	virtual void AddAmmo_Implementation(const FGameplayTag& WeaponType, int32 AmmoAmount) override;
	virtual bool DoDamage_Implementation(float DamageAmount, AActor* DamageInstigator) override;
	virtual bool IsAiming_Implementation() override;

	// Called when the game starts or when spawned
	virtual void BeginPlay() override;
	virtual void BeginDestroy() override;

	UFUNCTION(BlueprintCallable)
	FRotator GetFixedAimRotation() const;

	UPROPERTY(BlueprintReadOnly, Category="FPS|FABRIK")
	FTransform FABRIK_SocketTransform;

	UFUNCTION(BlueprintCallable)
	bool HasCurrentWeapon() const;

	/** Calculate Parameters */
	UPROPERTY(BlueprintReadOnly, Category="FPS|TurnInPlace")
	float AO_Yaw;

	UPROPERTY(BlueprintReadOnly, Category="FPS|Strafing")
	float MovementOffsetYaw;

	UPROPERTY(BlueprintReadOnly, Category="FPS|TurnInPlace")
	ETurningInPlace TurningStatus;

	UPROPERTY(BlueprintReadOnly, Category="FPS|Strafing")
	bool IsMoving;
	/** Calculate Parameters */

	/* Components */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="FPS|Combat")
	TObjectPtr<UCombatComponent> Combat;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="FPS|Health")
	TObjectPtr<UHealthComponent> Health;
	
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="FPS|Elimination")
	TObjectPtr<UEliminationComponent> Elimination;
	
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="FPS|Recoil")
	TObjectPtr<URecoilComponent> RecoilComponent;

	/* 死亡相关 */
	UFUNCTION()
	void OnDeathStart();
	
	UFUNCTION(BlueprintImplementableEvent)
	void DeathEffects();

	UPROPERTY(EditDefaultsOnly, Category="FPS|Respawn")
	float RespawnTime;
	
protected:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="FPS|Camera")
	TObjectPtr<UCameraComponent> FirstPersonCamera;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="FPS|Camera")
	float DefaultFieldOfView;

	UFUNCTION(BlueprintImplementableEvent)
	void OnAim(bool bIsAiming);
	
	/* Components */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly)
	TObjectPtr<USkeletalMeshComponent> Mesh1P;

private:
	/* Implementation Of Actions */
	void Input_CycleWeapon();
	void Input_ReloadWeapon();
	void Input_FireWeapon_Pressed();
	void Input_FireWeapon_Released();
	void Input_Aim_Pressed();
	void Input_Aim_Released();

	/* Calculate */
	void CalculateFABRIKSocketTransform();
	void CalculateTurnInPlaceParameters(float DeltaTime);
	void TurnInPlace(float DeltaTime);
	void CalculateIsMoving();
	FRotator StartingAimRotation;
	float InterpAO_Yaw;

	/* Components */
	UPROPERTY(VisibleAnywhere)
	TObjectPtr<USpringArmComponent> SpringArm;

	/* Actions */
	UPROPERTY(EditAnywhere, Category = "FPS|Input")
	TObjectPtr<UInputAction> CycleWeaponAction;
	UPROPERTY(EditAnywhere, Category = "FPS|Input")
	TObjectPtr<UInputAction> FireWeaponAction;
	UPROPERTY(EditAnywhere, Category = "FPS|Input")
	TObjectPtr<UInputAction> ReloadWeaponAction;
	UPROPERTY(EditAnywhere, Category = "FPS|Input")
	TObjectPtr<UInputAction> AimWeaponAction;

	/* Sockets */
	UPROPERTY(EditDefaultsOnly, Category="FPS|Socket")
	FCharacterBoneNames SocketNames;
	
	/* 死亡相关 */
	FTimerHandle DeathTimer;
	
	void DeathTimerFinished();
};
