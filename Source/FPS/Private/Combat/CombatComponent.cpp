// Copyright yes


#include "Combat/CombatComponent.h"

#include "TimerManager.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimMontage.h"
#include "Character/ShooterCharacter.h"
#include "Components/SkeletalMeshComponent.h"
#include "Data/WeaponData.h"
#include "Engine/Engine.h"
#include "FPS/FPS.h"
#include "GameFramework/GameStateBase.h"
#include "GameFramework/Pawn.h"
#include "Health/HealthComponent.h"
#include "Net/UnrealNetwork.h"
#include "PhysicalMaterials/PhysicalMaterial.h"
#include "Weapon/Weapon.h"


UCombatComponent::UCombatComponent()
{
	// Set this component to be initialized when the game starts, and to be ticked every frame.  You can turn these features
	// off to improve performance if you don't need them.
	PrimaryComponentTick.bCanEverTick = true;

	TraceLength = 20000;
	bTriggerPressed = false;
	bAiming = false;
	bHitPlayerLastFrame = false;
	CurrentWeaponIndex = 0;
	NextWeaponIndex = 0;
	bEquipRequested = false;
}

void UCombatComponent::TickComponent(float DeltaTime, ELevelTick TickType,
                                     FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	// 射线检测是否瞄准了敌人
	UpdateTargetingPlayerStatus();
}

// 射线检测是否瞄准了敌人
void UCombatComponent::UpdateTargetingPlayerStatus()
{
	APawn* Owner = Cast<APawn>(GetOwner());

	// 一定注意这个也会在其他客户端或者服务器上运行
	if (!IsValid(Owner) || !Owner->IsLocallyControlled())
		return;

	AController* PC = Owner->GetController();
	if (!IsValid(PC))
		return;

	// 获取了眼睛的位置和方向向量
	FVector EyesWorldLocation;
	FRotator EyesWorldRotation;
	PC->GetActorEyesViewPoint(EyesWorldLocation, EyesWorldRotation);
	FVector EyesWorldDirection = EyesWorldRotation.Vector();

	// 检测起始和终止距离
	FVector Start{EyesWorldLocation};
	FVector End{Start + EyesWorldDirection * TraceLength};

	// 检测的查询参数设置
	FCollisionQueryParams QueryParams;
	QueryParams.AddIgnoredActor(GetOwner());

	// 对于不同 碰撞分类标签 的响应
	FCollisionResponseParams ResponseParams;
	ResponseParams.CollisionResponse.SetAllChannels(ECR_Ignore);
	ResponseParams.CollisionResponse.SetResponse(ECC_Pawn, ECR_Block);
	ResponseParams.CollisionResponse.SetResponse(ECC_PhysicsBody, ECR_Block);
	ResponseParams.CollisionResponse.SetResponse(ECC_WorldStatic, ECR_Block);
	ResponseParams.CollisionResponse.SetResponse(ECC_WorldDynamic, ECR_Block);

	// 开始查询
	FHitResult HitResult;
	GetWorld()->LineTraceSingleByChannel(HitResult, Start, End, FPSTraceChannels::ECC_Weapon, QueryParams,
	                                     ResponseParams);

	// 检查此次是准心是否对准敌人，并检查和上一帧的情况，如果发生改动则广播
	AActor* HitActor = HitResult.GetActor();
	bool bHitPlayer = IsValid(HitActor) && HitActor->Implements<UPlayerInterface>();
	if (bHitPlayer != bHitPlayerLastFrame)
	{
		// 进行广播
		OnTargetingPlaterStatusChanged.Broadcast(bHitPlayer);
	}

	// 赋值当前结果
	bHitPlayerLastFrame = bHitPlayer;
}

// 设置 Replicated 规则
void UCombatComponent::GetLifetimeReplicatedProps(TArray<class FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(UCombatComponent, Inventory);
	DOREPLIFETIME(UCombatComponent, CurrentWeapon);
	DOREPLIFETIME_CONDITION(UCombatComponent, bAiming, COND_SkipOwner);
	DOREPLIFETIME_CONDITION(UCombatComponent, CurrentReservedAmmo, COND_OwnerOnly);
}

/* ===================== 装弹 ===================== */
void UCombatComponent::Initiate_ReloadWeapon()
{
	// 状态检查
	if (!IsValid(CurrentWeapon) || CurrentWeapon->WeaponStatus != WeaponStatus::Idle)
		return;

	if (CurrentWeapon->Ammo >= CurrentWeapon->MagCapacity || CurrentReservedAmmo <= 0)
		return;

	Local_ReloadWeapon();
	Server_ReloadWeapon();
}

// 本地玩家发起 或者 其他客户端被多播发起
void UCombatComponent::Local_ReloadWeapon()
{
	if (!IsValid(CurrentWeapon))
		return;

	// 更改状态
	CurrentWeapon->WeaponStatus = WeaponStatus::Reloading;
	
	
	APawn* Pawn = Cast<APawn>(GetOwner());
	bool bIsLocallyControlled = Pawn->IsLocallyControlled();

	if (bIsLocallyControlled)
		OnReloadStarted.Broadcast();
	
	// 播放装弹蒙太奇，注意 枪 和 人物 都有动画
	TObjectPtr<UAnimMontage> ReloadMontage = bIsLocallyControlled
		                                         ? WeaponData->FirstPersonMontages.FindChecked(
			                                         CurrentWeapon->WeaponType).ReloadMontage
		                                         : WeaponData->ThirdPersonMontages.FindChecked(
			                                         CurrentWeapon->WeaponType).ReloadMontage;

	USkeletalMeshComponent* SkeletalMeshComponent = bIsLocallyControlled
		                                                ? IPlayerInterface::Execute_GetMesh1P(GetOwner())
		                                                : IPlayerInterface::Execute_GetMesh3P(GetOwner());

	UAnimInstance* AnimInstance = SkeletalMeshComponent->GetAnimInstance();

	if (IsValid(ReloadMontage) && IsValid(AnimInstance))
		AnimInstance->Montage_Play(ReloadMontage);

	UAnimInstance* WeaponAnimInstance = bIsLocallyControlled
		                                    ? CurrentWeapon->GetMesh1P()->GetAnimInstance()
		                                    : CurrentWeapon->GetMesh3P()->GetAnimInstance();

	TObjectPtr<UAnimMontage> WeaponAnimMontage = WeaponData->WeaponMontages.FindChecked(CurrentWeapon->WeaponType).
	                                                         ReloadMontage;

	if (IsValid(WeaponAnimInstance) && IsValid(WeaponAnimMontage))
		WeaponAnimInstance->Montage_Play(WeaponAnimMontage);
}

void UCombatComponent::Server_ReloadWeapon_Implementation()
{
	APawn* Pawn = Cast<APawn>(GetOwner());
	bool bIsLocallyControlled = Pawn->IsLocallyControlled();

	// 跳过已在本地检查过的服务器端, 并进行 权威状态检查
	if (!bIsLocallyControlled)
	{
		if (!IsValid(CurrentWeapon) || CurrentWeapon->WeaponStatus != WeaponStatus::Idle)
			return;

		if (CurrentWeapon->Ammo >= CurrentWeapon->MagCapacity || CurrentReservedAmmo <= 0)
			return;
	}

	// 多播动画
	Multicast_Reload(false);
}

void UCombatComponent::Multicast_Reload_Implementation(bool bPlayForOwner)
{
	APawn* Pawn = Cast<APawn>(GetOwner());
	
	if (Pawn->IsLocallyControlled() && !bPlayForOwner)
		return;

	// 播放动画
	Local_ReloadWeapon();
}

void UCombatComponent::Notify_ReloadWeapon()
{
	if (!IsValid(CurrentWeapon))
		return;

	ENetMode NetMode = GetNetMode();
	// 修改权威数据
	if (NetMode == NM_ListenServer || NetMode == NM_DedicatedServer || NetMode == NM_Standalone)
	{
		if (CurrentReservedAmmo > 0 && CurrentWeapon->Ammo < CurrentWeapon->MagCapacity)
		{
			const int32 AmmoToFill{FMath::Min(CurrentWeapon->MagCapacity - CurrentWeapon->Ammo, CurrentReservedAmmo)};

			CurrentWeapon->Ammo += AmmoToFill;
			ReservedAmmo[CurrentWeapon->WeaponType] -= AmmoToFill;
			CurrentReservedAmmo = ReservedAmmo[CurrentWeapon->WeaponType];

			// 调用 RPC修改对应客户端数据
			Client_ReloadWeapon(CurrentWeapon->Ammo, CurrentReservedAmmo);
		}
	}

	// 修改武器状态
	CurrentWeapon->WeaponStatus = WeaponStatus::Idle;

	// 输入缓冲
	if (bTriggerPressed && CurrentWeapon->Ammo > 0 && CurrentWeapon->FireType == EFireType::Auto)
		Local_FireWeapon();
}

void UCombatComponent::Client_ReloadWeapon_Implementation(int32 NewWeaponAmmo, int32 NewCarriedAmmo)
{
	if (!IsValid(CurrentWeapon))
		return;

	CurrentWeapon->Ammo = NewWeaponAmmo;
	CurrentReservedAmmo = NewCarriedAmmo;

	UpdateWeaponWidget();
	OnCurrentReserveAmmoChanged.Broadcast(CurrentReservedAmmo, CurrentWeapon->Ammo);
}

void UCombatComponent::AddAmmo(const FGameplayTag& WeaponType, int32 AmmoAmount)
{
	if (!IsValid(CurrentWeapon) || !GetOwner()->HasAuthority())
		return;

	if (!ReservedAmmo.Contains(WeaponType))
	{
		ReservedAmmo.Add(WeaponType, AmmoAmount);
	}
	else
	{
		int NewReserveAmmo = ReservedAmmo.FindChecked(WeaponType) + AmmoAmount;
		ReservedAmmo[WeaponType] = NewReserveAmmo;
	}

	if (CurrentWeapon->WeaponType.MatchesTagExact(WeaponType))
	{
		CurrentReservedAmmo = ReservedAmmo[WeaponType];

		bool bIsLocallyControlled = Cast<APawn>(GetOwner())->IsLocallyControlled();

		if (CurrentWeapon->Ammo == 0 && CurrentReservedAmmo > 0 && CurrentWeapon->WeaponStatus == WeaponStatus::Idle)
			Multicast_Reload(true);

		if (bIsLocallyControlled)
		{
			UpdateWeaponWidget();
			OnCurrentReserveAmmoChanged.Broadcast(CurrentReservedAmmo, CurrentWeapon->Ammo);
		}
	}
}

/* ===================== 切枪 ===================== */
void UCombatComponent::Initiate_CycleWeapon()
{
	if (!IsValid(CurrentWeapon) || CurrentWeapon->WeaponStatus != WeaponStatus::Idle || Inventory.Num() < 2)
		return;

	// 0. 找出下一把枪的下标
	NextWeaponIndex = (CurrentWeaponIndex + 1) % Inventory.Num();

	// 1. 先播放本地换枪动画并发送RPC
	if (CurrentWeapon->WeaponStatus == WeaponStatus::Idle)
		LocalCycleWeapon(NextWeaponIndex);
}

void UCombatComponent::LocalCycleWeapon(int32 InNextWeaponIndex)
{
	// 检查
	if (Inventory.Num() < 2 || !IsValid(CurrentWeapon) || !Inventory.IsValidIndex(InNextWeaponIndex))
		return;
	AWeapon* NextWeapon = Inventory[InNextWeaponIndex];
	if (!IsValid(NextWeapon))
		return;

	APawn* Pawn = Cast<APawn>(GetOwner());
	bool bIsLocallyControlled = Pawn->IsLocallyControlled();

	// 根据本地还是非本地决定播放的动画
	TObjectPtr<UAnimMontage> EquipAnimMontage = bIsLocallyControlled
		                                            ? WeaponData->FirstPersonMontages.
		                                                          FindChecked(NextWeapon->WeaponType).EquipMontage
		                                            : WeaponData->ThirdPersonMontages.FindChecked(
			                                            NextWeapon->WeaponType).EquipMontage;

	// 根据本地还是非本地决定播放动画的骨骼
	USkeletalMeshComponent* SkeletalMeshComponent = bIsLocallyControlled
		                                                ? IPlayerInterface::Execute_GetMesh1P(Pawn)
		                                                : IPlayerInterface::Execute_GetMesh3P(Pawn);
	if (IsValid(EquipAnimMontage) && IsValid(SkeletalMeshComponent))
	{
		SkeletalMeshComponent->GetAnimInstance()->Montage_Play(EquipAnimMontage);
	}

	// 本地玩家发起服务器RPC
	if (bIsLocallyControlled)
	{
		// 修改武器状态
		CurrentWeapon->WeaponStatus = WeaponStatus::Cycling;
		NextWeapon->WeaponStatus = WeaponStatus::Cycling;

		UAnimInstance* AnimInstance = IPlayerInterface::Execute_GetMesh1P(Pawn)->GetAnimInstance();
		if (IsValid(AnimInstance))
			AnimInstance->OnMontageBlendingOut.AddDynamic(this, &ThisClass::BlendOut_CycleWeapon);

		Server_CyclingWeapon(InNextWeaponIndex);
	}
}

void UCombatComponent::Server_CyclingWeapon_Implementation(int32 InNextWeaponIndex)
{
	// 1. 检查合法性
	if (Inventory.Num() < 2 || !IsValid(CurrentWeapon) || !Inventory.IsValidIndex(InNextWeaponIndex))
		return;

	AWeapon* NextWeapon = Inventory[InNextWeaponIndex];
	if (!IsValid(NextWeapon))
		return;

	// 2. 多播
	Multicast_StartCyclingWeapon(InNextWeaponIndex);
}

void UCombatComponent::Multicast_StartCyclingWeapon_Implementation(int32 InNextWeaponIndex)
{
	APawn* Pawn = Cast<APawn>(GetOwner());
	bool bIsLocallyControlled = Pawn->IsLocallyControlled();

	// 1. 如果是本机客户端或专用服务器
	if (bIsLocallyControlled || GetNetMode() == NM_DedicatedServer)
		return;

	// 2. 如果非本机或专用则播放动画
	LocalCycleWeapon(InNextWeaponIndex);
}

void UCombatComponent::EquipWeapon(AWeapon* NewWeapon)
{
	if (GetOwnerRole() == ROLE_Authority)
	{
		SetCurrentWeapon(CurrentWeapon, NewWeapon);
	}
	else
		Server_EquipWeapon(NewWeapon);
}

void UCombatComponent::Server_EquipWeapon_Implementation(AWeapon* NewWeapon)
{
	EquipWeapon(NewWeapon);
}

void UCombatComponent::SetCurrentWeapon(AWeapon* LastWeapon, AWeapon* NewWeapon)
{
	APawn* Pawn = Cast<APawn>(GetOwner());
	if (!IsValid(Pawn) || !IsValid(NewWeapon))
		return;

	const bool bIsLocallyControlled = Pawn->IsLocallyControlled();

	// 当前的正常就先拆掉
	if (IsValid(LastWeapon))
	{
		LastWeapon->DetachFromOwner();
		LastWeapon->WeaponStatus = WeaponStatus::UnEquipped;
	}

	// 服务器切换新武器
	if (GetOwnerRole() == ROLE_Authority)
	{
		CurrentWeapon = NewWeapon;
		CurrentReservedAmmo = ReservedAmmo.FindChecked(CurrentWeapon->WeaponType);

		if (!bIsLocallyControlled)
			NewWeapon->WeaponStatus = WeaponStatus::Idle;
	}


	// 切换为新武器
	NewWeapon->AttachToOwningPawn();

	// 本地的 Replicated 已到
	if (bIsLocallyControlled)
	{
		// 广播 “武器更换” 以更新 UI
		OnWeaponChanged.Broadcast(CurrentWeapon, CurrentWeapon->ReticleParams, CurrentReservedAmmo);
		// 广播 “更新widgets” 以更新 UI
		UpdateWeaponWidget();
		TryFinishedLocalCycle();
	}
}

void UCombatComponent::Notify_CycleWeapon()
{
	if (!IsValid(CurrentWeapon))
		return;

	if (Inventory.IsValidIndex(NextWeaponIndex) && IsValid(Inventory[NextWeaponIndex]))
	{
		bEquipRequested = true;
		EquipWeapon(Inventory[NextWeaponIndex]);
	}
}

void UCombatComponent::BlendOut_CycleWeapon(UAnimMontage* Montage, bool Interrupted)
{
	if (!IsValid(WeaponData) || !Inventory.IsValidIndex(NextWeaponIndex) || !IsValid(Inventory[NextWeaponIndex]))
		return;

	// 检查此次弹出是否是 切枪 动画
	FMontageData* MontageData = WeaponData->FirstPersonMontages.Find(Inventory[NextWeaponIndex]->WeaponType);
	if (!MontageData || MontageData->EquipMontage != Montage)
		return;


	UAnimInstance* AnimInstance = IPlayerInterface::Execute_GetMesh1P(GetOwner())->GetAnimInstance();
	if (IsValid(AnimInstance))
		AnimInstance->OnMontageBlendingOut.RemoveDynamic(this, &ThisClass::BlendOut_CycleWeapon);

	// 还没请求换枪就已经被打断，则恢复枪的状态
	if (!bEquipRequested)
	{
		CurrentWeapon->WeaponStatus = WeaponStatus::Idle;
		if (Inventory.IsValidIndex(NextWeaponIndex) && IsValid(Inventory[NextWeaponIndex]))
			Inventory[NextWeaponIndex]->WeaponStatus = WeaponStatus::Idle;

		return;
	}

	TryFinishedLocalCycle();
}

void UCombatComponent::TryFinishedLocalCycle()
{
	// 如果武器回调未到则返回
	if (!IsValid(CurrentWeapon) || !Inventory.IsValidIndex(NextWeaponIndex) || CurrentWeapon != Inventory[
		NextWeaponIndex] || !bEquipRequested)
		return;


	// 如果动画未淡出则返回
	UAnimInstance* AnimInstance = IPlayerInterface::Execute_GetMesh1P(GetOwner())->GetAnimInstance();
	if (!IsValid(AnimInstance) || AnimInstance->OnMontageBlendingOut.IsAlreadyBound(
		this, &ThisClass::BlendOut_CycleWeapon))
		return;

	// 同时满足条件则进行状态的更改、输入缓冲以及 换弹
	CurrentWeapon->WeaponStatus = WeaponStatus::Idle;
	bEquipRequested = false;
	CurrentWeaponIndex = NextWeaponIndex;

	if (bTriggerPressed && CurrentWeapon->FireType == EFireType::Auto && CurrentWeapon->Ammo > 0)
		Local_FireWeapon();
	else if (CurrentWeapon->Ammo == 0 && CurrentReservedAmmo > 0)
		Initiate_ReloadWeapon();
}


/* ===================== 开火 ===================== */
void UCombatComponent::Initiate_FireWeapon_Pressed()
{
	if (!IsValid(CurrentWeapon))
		return;

	bTriggerPressed = true;
	if (CurrentWeapon->Ammo > 0 && CurrentWeapon->WeaponStatus == WeaponStatus::Idle)
		Local_FireWeapon();

	// 加入 Ammo 为空时的情景（动画等）	
}

void UCombatComponent::Initiate_FireWeapon_Released()
{
	bTriggerPressed = false;
}

void UCombatComponent::Local_FireWeapon()
{
	ensure(IsValid(WeaponData) && IsValid(CurrentWeapon));

	AShooterCharacter* SC = Cast<AShooterCharacter>(GetOwner());
	// 后坐力
	if (IsValid(SC) && IsValid(CurrentWeapon) && SC->IsLocallyControlled())
	{
		OnRecoilGenerated.Broadcast(CurrentWeapon->RecoilSettings);
	}

	// 开火动画
	TObjectPtr<UAnimMontage> FireMontage = WeaponData->FirstPersonMontages.FindChecked(CurrentWeapon->WeaponType).
	                                                   FireMontage;
	USkeletalMeshComponent* Mesh1P = IPlayerInterface::Execute_GetMesh1P(SC);
	if (IsValid(Mesh1P) && IsValid(FireMontage))
	{
		Mesh1P->GetAnimInstance()->Montage_Play((FireMontage));
	}

	// 碰撞检测
	FHitResult Hit;
	CurrentWeapon->WeaponTrace(Hit, TraceLength);

	EPhysicalSurface ImpactSurfaceType = Hit.PhysMaterial.IsValid(false)
		                                     ? Hit.PhysMaterial->SurfaceType.GetValue()
		                                     : SurfaceType1;

	// 武器开火特效和子弹
	CurrentWeapon->Local_Fire(Hit.ImpactPoint, Hit.ImpactNormal, ImpactSurfaceType, true);

	// 武器状态
	CurrentWeapon->WeaponStatus = WeaponStatus::Firing;

	// 连发
	GetWorld()->GetTimerManager().SetTimer(FireTimer, this, &ThisClass::FireTimerFinished, CurrentWeapon->FireTime);

	// ServerRPC
	Server_FireWeapon(Hit);

	// 广播开火事件，以更新 UI 的 子弹数量 和 准心
	OnRoundFired.Broadcast(CurrentWeapon->Ammo, CurrentWeapon->MagCapacity, CurrentReservedAmmo);
}

void UCombatComponent::Server_FireWeapon_Implementation(const FHitResult& Hit)
{
	UHealthComponent* HealthComponent = UHealthComponent::FindHealthComponent(GetOwner());
	if (!IsValid(HealthComponent) || !HealthComponent->IsAlive())
		return;

	bool bIsLocallyControlled = Cast<APawn>(GetOwner())->IsLocallyControlled();


	if (!IsValid(CurrentWeapon) || (CurrentWeapon->Ammo <= 0 && !bIsLocallyControlled)) // 兼有放行服务器本地玩家功能
		return;


	if (!bIsLocallyControlled)
		CurrentWeapon->AuthFire();

	const bool bHit = IsValid(Hit.GetActor()) && Hit.GetActor()->Implements<UPlayerInterface>();
	const bool bHeadShot = Hit.BoneName == "head";
	bool bLethal{false};
	if (bHit)
		bLethal = IPlayerInterface::Execute_DoDamage(Hit.GetActor(), CurrentWeapon->DamageAmount, GetOwner());

	OnRoundReported.Broadcast(GetOwner(), Hit.GetActor(), bHit, bHeadShot, bLethal); // 广播此次射击情况

	Multicast_FireWeapon(Hit, CurrentWeapon->Ammo);
}

void UCombatComponent::FireTimerFinished()
{
	if (!IsValid(CurrentWeapon) || CurrentWeapon->WeaponStatus != WeaponStatus::Firing)
		return;

	if (CurrentWeapon->WeaponStatus == WeaponStatus::Firing)
		CurrentWeapon->WeaponStatus = WeaponStatus::Idle;

	if (bTriggerPressed && CurrentWeapon->FireType == EFireType::Auto && CurrentWeapon->Ammo > 0)
		Local_FireWeapon();
	else if (CurrentWeapon->Ammo == 0 && CurrentReservedAmmo > 0)
		Initiate_ReloadWeapon();
}

void UCombatComponent::Multicast_FireWeapon_Implementation(const FHitResult& Hit, int32 AuthAmmon)
{
	APawn* OwningPawn = CastChecked<APawn>(GetOwner());

	// 多播就先看是自己的还是别人，然后再在三种情况下区分
	//1、广播的是自己的，那目的就是 Rep_fire 这总同步服务器数据的操作
	if (OwningPawn->IsLocallyControlled())
	{
		// 1.1 自己是专用服务器那就跳过，因为本地就做过了没必要
		// 1.2 自己是监听服务器就跳过，因为本地就做过了没必要

		// 1.3 自己是客户后端就确认并校正预测弹药

		const int32 AmmoBeforeCorrection = CurrentWeapon->Ammo;
		if (GetNetMode() == NM_Client)
			CurrentWeapon->Rep_Fire(AuthAmmon);

		// 1.4 如果弹药确实经过了修正，就广播 修改 UI 的弹药数量
		if (AmmoBeforeCorrection != CurrentWeapon->Ammo)
		{
			OnAmmoCounterChanged.Broadcast(CurrentWeapon->GetAmmoCounterDynamicMaterialInstance(), CurrentWeapon->Ammo,
			                               CurrentWeapon->MagCapacity);
			OnCurrentReserveAmmoChanged.Broadcast(CurrentReservedAmmo, CurrentWeapon->Ammo);
		}
	}
	// 2、广播是别人的，目的是播放特效
	else
	{
		// 2.1 自己是专用服务器就跳过，播放不了特效
		if (GetNetMode() == NM_DedicatedServer)
			return;
		// 2.2 自己是监听服务器就播放
		// 2.3 自己是客户端就播放
		EPhysicalSurface ImpactSurfaceType = Hit.PhysMaterial.IsValid(false)
			                                     ? Hit.PhysMaterial->SurfaceType.GetValue()
			                                     : SurfaceType1;
		CurrentWeapon->Local_Fire(Hit.ImpactPoint, Hit.ImpactNormal, ImpactSurfaceType, false);
		IPlayerInterface::Execute_GetMesh3P(OwningPawn)->GetAnimInstance()->Montage_Play(
			WeaponData->ThirdPersonMontages.FindChecked(CurrentWeapon->WeaponType).FireMontage);
	}
}


/* ===================== 瞄准 ===================== */
void UCombatComponent::Initiate_Aim_Pressed()
{
	Local_Aim(true);
	Server_Aim(true);

	// 广播 ‘瞄准中’ 
	OnAimingStatusChanged.Broadcast(true);
}

void UCombatComponent::Initiate_Aim_Released()
{
	Local_Aim(false);
	Server_Aim(false);

	// 广播 ‘非瞄准’
	OnAimingStatusChanged.Broadcast(false);
}

void UCombatComponent::Local_Aim(bool bPressed)
{
	bAiming = bPressed;
}

void UCombatComponent::Server_Aim_Implementation(bool bPressed)
{
	Local_Aim(bPressed);
}

/* ===================== 伤害相关 ===================== */
bool UCombatComponent::DoDamage(float DamageAmount, AActor* DamageInstigator)
{
	// 首先这是只有服务器能调用的
	if (GetOwnerRole() < ROLE_Authority)
		return false;
	// 更改health
	UHealthComponent* HealthComponent = UHealthComponent::FindHealthComponent(GetOwner());

	bool bLethal{false};
	if (IsValid(HealthComponent))
		bLethal = HealthComponent->ChangeCurrentHealth(DamageAmount, DamageInstigator);

	if (bLethal) // 致命就不播放 montage 了
		return true;

	// multicast 受击蒙太奇,
	const int32 MontageSelection = FMath::RandRange(0, HitReacts.Num() - 1);
	Multicast_HitReact(MontageSelection);

	return false;
}

void UCombatComponent::Multicast_HitReact_Implementation(int32 MontageSelection)
{
	APawn* Pawn = Cast<APawn>(GetOwner());
	bool bIsLocallyControlled = Pawn->IsLocallyControlled();
	if (GetNetMode() != NM_DedicatedServer && !bIsLocallyControlled && HitReacts.IsValidIndex(MontageSelection))
	{
		USkeletalMeshComponent* Mesh3P = IPlayerInterface::Execute_GetMesh3P(Pawn);
		if (!IsValid(Mesh3P))
			return;

		UAnimInstance* AnimInstance = Mesh3P->GetAnimInstance();
		if (!IsValid(AnimInstance))
			return;


		AnimInstance->Montage_Play(HitReacts[MontageSelection]);
	}
}

/* ===================== 死亡状态处理 ===================== */
void UCombatComponent::StopFiringOnDeath()
{
	Initiate_FireWeapon_Released();
	GetWorld()->GetTimerManager().ClearTimer(FireTimer);
}

/* ===================== others ===================== */
// 服务器装备指定武器
void UCombatComponent::Equip(AWeapon* Weapon)
{
	if (GetOwnerRole() < ROLE_Authority) return;

	CurrentWeapon = Weapon;
	CurrentWeapon->AttachToOwningPawn();

	APawn* Owner = Cast<APawn>(GetOwner());

	CurrentReservedAmmo = ReservedAmmo.FindChecked(CurrentWeapon->WeaponType);


	// ListenServer 的玩家（非 AI玩家）进行 BroadCast
	if (IsValid(Owner))
	{
		APlayerController* PC = Cast<APlayerController>(Owner->GetController());

		if (IsValid(PC) && PC->IsLocalPlayerController())
		{
			// 更新 UI控件所需的 当前武器相关固定参数
			OnWeaponChanged.Broadcast(CurrentWeapon, CurrentWeapon->ReticleParams, CurrentReservedAmmo);
			// 更新 准星 和 枪内弹药计数器 UI
			UpdateWeaponWidget();
			// 更新当前武器的备用弹药 UI
			OnCurrentReserveAmmoChanged.Broadcast(CurrentReservedAmmo, CurrentWeapon->Ammo);
		}
	}
}

// 服务器初始化库存
AWeapon* UCombatComponent::SpawnWeapon(TSubclassOf<AWeapon> WeaponClass) const
{
	AActor* OwningActor = GetOwner();
	if (!IsValid(OwningActor)) return nullptr;
	if (OwningActor->GetLocalRole() < ROLE_Authority) return nullptr;

	FActorSpawnParameters SpawnInfo;
	SpawnInfo.Instigator = Cast<APawn>(OwningActor);
	SpawnInfo.Owner = OwningActor;
	SpawnInfo.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

	return GetWorld()->SpawnActor<AWeapon>(WeaponClass, SpawnInfo);
}

// 服务器初始化武器库存
void UCombatComponent::SpawnInventory()
{
	if (GetOwnerRole() < ROLE_Authority) return;

	for (TSubclassOf<AWeapon>& WeaponClass : DefaultWeaponClasses)
	{
		AWeapon* NewWeapon = SpawnWeapon(WeaponClass);
		Inventory.AddUnique(NewWeapon);
		ReservedAmmo.Add(NewWeapon->WeaponType, NewWeapon->StartingCarriedAmmo);
	}

	if (Inventory.Num() > 0)
	{
		Equip(Inventory[0]);
		CurrentWeaponIndex = 0;
	}
}

void UCombatComponent::DestroyInventory()
{
	for (AWeapon* Weapon : Inventory)
	{
		if (IsValid(Weapon))
		{
			Weapon->Destroy();
			ReservedAmmo.Remove(Weapon->WeaponType);
		}
	}
}

AWeapon* UCombatComponent::GetCurrent_Weapon() const
{
	return CurrentWeapon;
}


/* ===================== UI ===================== */
void UCombatComponent::UpdateWeaponWidget() const
{
	if (!IsValid(CurrentWeapon))
		return;
	OnReticleChanged.Broadcast(CurrentWeapon->GetReticleDynamicMaterialInstance());
	OnAmmoCounterChanged.Broadcast(CurrentWeapon->GetAmmoCounterDynamicMaterialInstance(), CurrentWeapon->Ammo,
	                               CurrentWeapon->MagCapacity);
}


/* ===================== Replicated 函数 ===================== */
void UCombatComponent::OnRep_CurrentWeapon(AWeapon* LastWeapon)
{
	if (!IsValid(CurrentWeapon)) return;

	// 将当前模型切换为当前武器模型 并更新当前武器索引
	SetCurrentWeapon(LastWeapon, CurrentWeapon);
}

void UCombatComponent::OnRep_CurrentReserveAmmo()
{
	if (!IsValid(CurrentWeapon))
		return;

	// 广播当前俩弹药 给 UI
	OnCurrentReserveAmmoChanged.Broadcast(CurrentReservedAmmo, CurrentWeapon->Ammo);
}
