// Copyright yes


#include "Health/HealthComponent.h"

#include "GameFramework/Controller.h"
#include "GameFramework/Pawn.h"
#include "Net/UnrealNetwork.h"


UHealthComponent::UHealthComponent()
{
	PrimaryComponentTick.bStartWithTickEnabled = false;
	PrimaryComponentTick.bCanEverTick = false;
	SetIsReplicatedByDefault(true);

	DeathState = EDeathState::NotDead;
	MaxHealth = 100.0f;
	CurrentHealth = 100.0f;
}


float UHealthComponent::GetHealthNormalized_Implementation()
{
	return MaxHealth > 0 ? CurrentHealth / MaxHealth : 0;
}

 bool UHealthComponent::IsAlive() const
{
	return DeathState == EDeathState::NotDead;
}

void UHealthComponent::BeginPlay()
{
	Super::BeginPlay();
}

void UHealthComponent::GetLifetimeReplicatedProps(TArray<class FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(UHealthComponent, DeathState);
	DOREPLIFETIME_CONDITION(UHealthComponent, CurrentHealth, COND_OwnerOnly);
	DOREPLIFETIME_CONDITION(UHealthComponent, MaxHealth, COND_OwnerOnly);
}

/* ===================== 修改生命值相关 ===================== */

// return if dead after changed the health
bool UHealthComponent::ChangeCurrentHealth(float Damage, AActor* Instigator)
{
	if (GetOwnerRole() < ROLE_Authority)
		return false;

	float OldHealth = CurrentHealth;
	CurrentHealth = FMath::Clamp(CurrentHealth - Damage, 0, MaxHealth);

	APawn* Pawn = Cast<APawn>(GetOwner());
	if (IsValid(Pawn) && Pawn->IsLocallyControlled())
		OnHealthChanged.Broadcast(this, OldHealth, CurrentHealth, Instigator);

	if (CurrentHealth <= 0)
	{
		StartDeath();
		return true;
	}

	return false;
}

void UHealthComponent::ChangeMaxHealth(float Heal, AActor* Instigator)
{
	if (GetOwnerRole() < ROLE_Authority)
		return;

	float OldMaxHealth = MaxHealth;
	MaxHealth += Heal;

	APawn* Pawn = Cast<APawn>(GetOwner());
	if (IsValid(Pawn) && Pawn->IsLocallyControlled())
		OnMaxHealthChanged.Broadcast(this, OldMaxHealth, MaxHealth, Instigator);
}

/* ===================== 死亡状态相关 ===================== */
void UHealthComponent::StartDeath()
{
	if (DeathState != EDeathState::NotDead || GetOwnerRole() < ROLE_Authority)
		return;
	
	DeathState = EDeathState::DeathStarted;
	
	OnDeathStart.Broadcast();

	GetOwner()->ForceNetUpdate();
}


/* ===================== 回调函数 ===================== */

void UHealthComponent::OnRep_DeathState(EDeathState OldDeathState)
{
	if (DeathState == OldDeathState)
		return;
	
	if (DeathState == EDeathState::DeathStarted)
	{
		// 
		OnDeathStart.Broadcast();
		// set Controller's Move, Character's collision and detection
	}
}

void UHealthComponent::OnRep_CurrentHealth(float OldHealth)
{
	// broadcast ui
	OnHealthChanged.Broadcast(this, OldHealth, CurrentHealth, nullptr);
}

void UHealthComponent::OnRep_MaxHealth(float OldMaxHealth)
{
	// broadcast ui
	OnMaxHealthChanged.Broadcast(this, OldMaxHealth, MaxHealth, nullptr);
}
