// Copyright yes

#include "Recoil/RecoilComponent.h"

#include "Interfaces/PlayerInterface.h"
#include "Weapon/Weapon.h"


URecoilComponent::URecoilComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

void URecoilComponent::BeginPlay()
{
	Super::BeginPlay();
}

/* ===================== 后坐力产生 ===================== */
void URecoilComponent::OnRecoilGenerated(const FRecoilSettings& CurrentRecoilSettings)
{
	RecoilSettings = CurrentRecoilSettings;

	const double CurrentTime = GetWorld()->GetTimeSeconds();

	// 后坐力序号，上次开火时间，是否开镜
	if (CurrentTime - LastShootingTime < RecoilSettings.BurstResetTime || ShotIndex == INDEX_NONE)
		ShotIndex++;
	else
		ShotIndex = 0;

	LastShootingTime = CurrentTime;
	bAiming = IPlayerInterface::Execute_IsAiming(GetOwner());

	// 对于此发子弹, 更新相应后坐力直接相关变量
	SetCurrentShotVariables();
}

void URecoilComponent::SetCurrentShotVariables()
{
	CurrentADSMultiplier = bAiming ? RecoilSettings.ADSMultiplier : 1;
	CF_VerticalRecoilMultiplier = IsValid(RecoilSettings.CF_VerticalRecoil)
		                              ? RecoilSettings.CF_VerticalRecoil->GetFloatValue(ShotIndex)
		                              : 1.0f;
	CF_HorizontalRecoilMultiplier = IsValid(RecoilSettings.CF_HorizontalRecoil)
		                                ? RecoilSettings.CF_HorizontalRecoil->GetFloatValue(ShotIndex)
		                                : 1.0f;

	FVector2D CurrentShotRecoil{0, 0};
	CurrentShotRecoil.Y = FMath::Clamp(
		RecoilSettings.VerticalRecoil * CurrentADSMultiplier * CF_VerticalRecoilMultiplier,
		-RecoilSettings.MaxVerticalRecoil,
		RecoilSettings.MaxVerticalRecoil);

	CurrentShotRecoil.X = FMath::Clamp(
		RecoilSettings.HorizontalRecoil * CurrentADSMultiplier * CF_HorizontalRecoilMultiplier,
		-RecoilSettings.MaxHorizontalRecoil, RecoilSettings.MaxHorizontalRecoil);

	// 添加到所有待施加后坐力容器中
	FActiveRecoil ActiveRecoil;
	ActiveRecoil.Duration = FMath::Max(RecoilSettings.KickDuration, 0.001);
	ActiveRecoil.TotalRecoil = CurrentShotRecoil;

	ActiveRecoils.Add(ActiveRecoil);
}

float URecoilComponent::CalculateSignedStep(float OriginVal, float RemainingVal) const
{
	return FMath::Sign(RemainingVal) * FMath::Min(FMath::Abs(OriginVal), FMath::Abs(RemainingVal));
}


FVector2D URecoilComponent::CalculateCurrentRecoils(float DeltaTime)
{
	FVector2D DeltaPendingRecoil{0, 0};

	int i{ActiveRecoils.Num() - 1};
	while (i >= 0)
	{
		FActiveRecoil& ActiveRecoil = ActiveRecoils[i];

		float ConsumePercentage = FMath::Min(DeltaTime, ActiveRecoil.Duration - ActiveRecoil.ElapsedTime) / ActiveRecoil
			.Duration;
		DeltaPendingRecoil += ActiveRecoil.TotalRecoil * ConsumePercentage;
		ActiveRecoil.ElapsedTime += FMath::Min(DeltaTime, ActiveRecoil.Duration - ActiveRecoil.ElapsedTime);

		if (ActiveRecoils[i].ElapsedTime >= ActiveRecoils[i].Duration)
			ActiveRecoils.RemoveAtSwap(i);

		--i;
	}

	return DeltaPendingRecoil;
}

FVector2D URecoilComponent::ConsumeRecoil(float DeltaTime)
{
	// 计算并更新相应变量
	FVector2D DeltaPendingRecoil = CalculateCurrentRecoils(DeltaTime);

	// 将施加的后坐力存下来，以待恢复
	RemainingRecoveryRecoil += DeltaPendingRecoil;

	return DeltaPendingRecoil;
}


bool URecoilComponent::HasAccumulatedRecoil() const
{
	return !ActiveRecoils.IsEmpty();
}


/* ===================== 恢复后坐力 ===================== */
bool URecoilComponent::CanRecoveryRecoil() const
{
	double TimeSeconds = GetWorld()->GetTimeSeconds();
	return !RemainingRecoveryRecoil.IsZero() && ((TimeSeconds - LastShootingTime) >= RecoilSettings.RecoveryDelay);
}

FVector2D URecoilComponent::RecoverRecoil(float DeltaTime)
{
	const float DeltaRecoveryRecoil = RecoilSettings.RecoverySpeed * DeltaTime;

	double X = CalculateSignedStep(DeltaRecoveryRecoil, RemainingRecoveryRecoil.X);
	double Y = CalculateSignedStep(DeltaRecoveryRecoil, RemainingRecoveryRecoil.Y);

	RemainingRecoveryRecoil.X -= X;
	RemainingRecoveryRecoil.Y -= Y;

	return {X, Y};
}

/* ===================== 处理玩家手动压枪对待恢复量的抵消 ===================== */
void URecoilComponent::ApplyRecoilCompensation(FVector2D ManualCompensation)
{
	if (RemainingRecoveryRecoil.X * ManualCompensation.X < 0)
		RemainingRecoveryRecoil.X -= CalculateSignedStep(ManualCompensation.X, RemainingRecoveryRecoil.X);

	if (RemainingRecoveryRecoil.Y * ManualCompensation.Y < 0)
		RemainingRecoveryRecoil.Y -= CalculateSignedStep(ManualCompensation.Y, RemainingRecoveryRecoil.Y);
}


/* ===================== 生命周期相关 ===================== */
void URecoilComponent::ResetRecoil()
{
	ResetBurst();
	LastShootingTime = 0.0f;

	ActiveRecoils.Empty();
	RemainingRecoveryRecoil = {0, 0};
}

void URecoilComponent::ResetBurst()
{
	ShotIndex = INDEX_NONE;
}

void URecoilComponent::OnWeaponChanged(AWeapon* Weapon, FReticleParams ReticleParams, int32 RoundInReserve)
{
	ResetRecoil();
}

void URecoilComponent::OnReloadStarted()
{
	ResetBurst();
}

void URecoilComponent::OnDeathStart()
{
	ResetRecoil();
}
