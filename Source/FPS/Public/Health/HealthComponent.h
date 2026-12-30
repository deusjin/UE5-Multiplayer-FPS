// Copyright yes

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "GameFramework/Actor.h"
#include "HealthComponent.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_FourParams(FHealthChanged, UHealthComponent*, HealthComponent, float, OldVal, float,
                                              NewVal, AActor*, Instigator);

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FDeathStart);

UENUM(BlueprintType)
enum class EDeathState:uint8
{
	NotDead,
	DeathStarted,
	DeathFinished
};

UCLASS(ClassGroup=(Custom), meta=(BlueprintSpawnableComponent))
class FPS_API UHealthComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UHealthComponent();

	bool ChangeCurrentHealth(float Damage, AActor* Instigator);

	void ChangeMaxHealth(float Heal, AActor* Instigator);

	UFUNCTION(BlueprintPure, Category="FPS|Health")
	static UHealthComponent* FindHealthComponent(const AActor* Owner)
	{
		return Owner ? Owner->FindComponentByClass<UHealthComponent>() : nullptr;
	};

	UFUNCTION(BlueprintPure, BlueprintNativeEvent, Category="FPS|Health")
	float GetHealthNormalized();

	bool IsAlive() const;

	/* Delegates */
	UPROPERTY(BlueprintAssignable)
	FDeathStart OnDeathStart;

protected:
	virtual void BeginPlay() override;
	virtual void GetLifetimeReplicatedProps(TArray<class FLifetimeProperty>& OutLifetimeProps) const override;

private:
	UFUNCTION()
	void OnRep_DeathState(EDeathState OldDeathState);

	UFUNCTION()
	void OnRep_CurrentHealth(float OldHealth);

	UFUNCTION()
	void OnRep_MaxHealth(float OldMaxHealth);

	UPROPERTY(ReplicatedUsing=OnRep_DeathState)
	EDeathState DeathState;

	UPROPERTY(EditDefaultsOnly, ReplicatedUsing=OnRep_CurrentHealth)
	float CurrentHealth;

	UPROPERTY(EditDefaultsOnly, ReplicatedUsing=OnRep_MaxHealth)
	float MaxHealth;

	/* Delegates */
	UPROPERTY(BlueprintAssignable)
	FHealthChanged OnHealthChanged;

	UPROPERTY(BlueprintAssignable)
	FHealthChanged OnMaxHealthChanged;


	void StartDeath();
};
