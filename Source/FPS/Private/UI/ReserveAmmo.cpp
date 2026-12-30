// Copyright yes


#include "UI/ReserveAmmo.h"

#include "Character/ShooterCharacter.h"
#include "Combat/CombatComponent.h"
#include "Components/Image.h"
#include "Components/TextBlock.h"
#include "Materials/MaterialInterface.h"

void UReserveAmmo::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	// 透明度设置
	Image_WeaponIcon->SetRenderOpacity(0.0f);
	Text_Ammo->SetRenderOpacity(0.0f);

	// 订阅 OnPossessedPawnChanged 委托，并初始化
	GetOwningPlayer()->OnPossessedPawnChanged.AddDynamic(this, &ThisClass::OnPossessedPawnChanged);
	AShooterCharacter* SC = Cast<AShooterCharacter>(GetOwningPlayer()->GetPawn());
	if (!IsValid(SC))
		return;
	OnPossessedPawnChanged(nullptr, SC);
}

void UReserveAmmo::OnPossessedPawnChanged(APawn* OldPawn, APawn* NewPawn)
{
	// 1.移除旧的委托
	UCombatComponent* OldCombatComponent = UCombatComponent::FindCombatComponent(OldPawn);
	if (IsValid(OldCombatComponent))
	{
		OldCombatComponent->OnWeaponChanged.RemoveDynamic(this, &ThisClass::OnWeaponChanged);
		OldCombatComponent->OnRoundFired.RemoveDynamic(this, &ThisClass::OnRoundFired);
		OldCombatComponent->OnCurrentReserveAmmoChanged.RemoveDynamic(this, &ThisClass::OnCurrentReserveAmmoChanged);
	}

	// 2. 添加新的订阅
	UCombatComponent* NewCombatComponent = UCombatComponent::FindCombatComponent(NewPawn);
	if (IsValid(NewCombatComponent))
	{
		NewCombatComponent->OnWeaponChanged.AddDynamic(this, &ThisClass::OnWeaponChanged);
		AWeapon* Weapon = IPlayerInterface::Execute_GetCurrentWeapon(CastChecked<AShooterCharacter>(NewPawn));
		if (IsValid(Weapon))
			OnWeaponChanged(Weapon, {}, NewCombatComponent->CurrentReservedAmmo);

		NewCombatComponent->OnRoundFired.AddDynamic(this, &ThisClass::OnRoundFired);
		
		NewCombatComponent->OnCurrentReserveAmmoChanged.AddDynamic(this, &ThisClass::OnCurrentReserveAmmoChanged);
		if (IsValid(Weapon))
			OnCurrentReserveAmmoChanged(NewCombatComponent->CurrentReservedAmmo, Weapon->Ammo);
		
		// 透明度设置为 1
		Image_WeaponIcon->SetRenderOpacity(1.0f);
		Text_Ammo->SetRenderOpacity(1.0f);
	}
}

void UReserveAmmo::OnWeaponChanged(AWeapon* Weapon, FReticleParams, int32 RoundInReserve)
{
	if (IsValid(Weapon))
	{
		OnCurrentReserveAmmoChanged(RoundInReserve, Weapon->Ammo);
		if (IsValid(Weapon->WeaponIcon))
		{
			Image_WeaponIcon->SetBrushFromMaterial(Weapon->WeaponIcon);
		}
	}
	
}

void UReserveAmmo::OnRoundFired(int32 RoundCurrent, int32 RoundMax, int32 RoundInReserve)
{
	if (IsValid(Text_Ammo))
	{
		FText AmmoText {FText::Format(NSLOCTEXT("AmmoText", "AmmoKey", "{0}/{1}"), RoundCurrent, RoundInReserve)};
		Text_Ammo->SetText(AmmoText);
	}
}

void UReserveAmmo::OnCurrentReserveAmmoChanged(int32 RoundInReserve, int32 RoundInWeapon)
{
	if (IsValid(Text_Ammo))
	{
		FText AmmoText {FText::Format(NSLOCTEXT("AmmoText", "AmmoKey", "{0}/{1}"), RoundInWeapon, RoundInReserve)};
		Text_Ammo->SetText(AmmoText);
	}

}
