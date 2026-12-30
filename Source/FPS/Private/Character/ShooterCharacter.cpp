// Copyright yes


#include "Character/ShooterCharacter.h"

#include "EnhancedInputComponent.h"
#include "TimerManager.h"
#include "Camera/CameraComponent.h"
#include "Combat/CombatComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Data/WeaponData.h"
#include "Elimination/EliminationComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "Health/HealthComponent.h"
#include "Kismet/KismetMathLibrary.h"
#include "Player/ShooterPlayerController.h"
#include "FPS/FPS.h"
#include "Game/ShooterGameModeBase.h"
#include "GameFramework/GameModeBase.h"
#include "Kismet/GameplayStatics.h"
#include "Recoil/RecoilComponent.h"


// Sets default values
AShooterCharacter::AShooterCharacter()
{
	// Set this character to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
	PrimaryActorTick.bCanEverTick = true;

	GetCharacterMovement()->MovementState.bCanCrouch = true;

	SpringArm = CreateDefaultSubobject<USpringArmComponent>("SpringArm");
	SpringArm->SetupAttachment(GetRootComponent());
	SpringArm->TargetArmLength = 0.f;
	SpringArm->bEnableCameraLag = true;
	SpringArm->CameraLagSpeed = 15.f;
	SpringArm->bUsePawnControlRotation = true;

	FirstPersonCamera = CreateDefaultSubobject<UCameraComponent>("FirstPersonCamera");
	FirstPersonCamera->SetupAttachment(SpringArm);
	FirstPersonCamera->bUsePawnControlRotation = false;
	DefaultFieldOfView = 90.f;

	Mesh1P = CreateDefaultSubobject<USkeletalMeshComponent>("Mesh1P");
	Mesh1P->SetupAttachment(FirstPersonCamera);
	Mesh1P->bOnlyOwnerSee = true;
	Mesh1P->bOwnerNoSee = false;
	Mesh1P->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::OnlyTickPoseWhenRendered;
	Mesh1P->PrimaryComponentTick.TickGroup = TG_PrePhysics;

	GetMesh()->bOnlyOwnerSee = false;
	GetMesh()->bOwnerNoSee = true;
	GetMesh()->bReceivesDecals = false;

	Combat = CreateDefaultSubobject<UCombatComponent>("Combat");
	Combat->SetIsReplicated(true);

	TurningStatus = ETurningInPlace::NotTurning;

	Health = CreateDefaultSubobject<UHealthComponent>("Health");
	Health->SetIsReplicated(true);
	
	RespawnTime = 3.0f;
	
	Elimination = CreateDefaultSubobject<UEliminationComponent>("Elimination");
	Elimination->SetIsReplicated(false);
	
	RecoilComponent = CreateDefaultSubobject<URecoilComponent>("RecoilComponent");
	RecoilComponent->SetIsReplicated(false);
}

// Called when the game starts or when spawned
void AShooterCharacter::BeginPlay()
{
	Super::BeginPlay();

	FirstPersonCamera->SetFieldOfView(DefaultFieldOfView);

	StartingAimRotation = FRotator(0.f, GetBaseAimRotation().Yaw, 0.f);

	if (IsValid(Health))
	{
		Health->OnDeathStart.AddDynamic(this, &ThisClass::OnDeathStart);
	}
	
	if (IsValid(Elimination) && IsValid(Combat) && HasAuthority())
	{
		Combat->OnRoundReported.AddDynamic(Elimination, &UEliminationComponent::OnRoundReported);
	}
	
	if (IsValid(RecoilComponent) && IsValid(Combat) && IsValid(Health))
	{
		Combat->OnRecoilGenerated.AddUniqueDynamic(RecoilComponent, &URecoilComponent::OnRecoilGenerated);
		Combat->OnReloadStarted.AddUniqueDynamic(RecoilComponent, &URecoilComponent::OnReloadStarted);
		Combat->OnWeaponChanged.AddUniqueDynamic(RecoilComponent, &URecoilComponent::OnWeaponChanged);
		Health->OnDeathStart.AddUniqueDynamic(RecoilComponent, &URecoilComponent::OnDeathStart);
	}
}

void AShooterCharacter::BeginDestroy()
{
	Super::BeginDestroy();
	if (IsValid(Combat)) Combat->DestroyInventory();
}


// Called every frame
void AShooterCharacter::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	CalculateFABRIKSocketTransform();
	CalculateTurnInPlaceParameters(DeltaTime);
	CalculateIsMoving();
}

void AShooterCharacter::CalculateTurnInPlaceParameters(float DeltaTime)
{
	const FVector Velocity = GetVelocity();
	float Speed = Velocity.Size2D();
	bool bIsInAir = GetCharacterMovement()->IsFalling();

	if (Speed == 0 && !bIsInAir)
	{
		FRotator CurrentAimRotation(0.f, GetBaseAimRotation().Yaw, 0.f);
		FRotator DeltaRotator = UKismetMathLibrary::NormalizedDeltaRotator(CurrentAimRotation, StartingAimRotation);
		AO_Yaw = DeltaRotator.Yaw;

		if (TurningStatus == ETurningInPlace::NotTurning) InterpAO_Yaw = AO_Yaw;
		TurnInPlace(DeltaTime);
	}

	if (Speed > 0.f || bIsInAir)
	{
		StartingAimRotation = FRotator(0.f, GetBaseAimRotation().Yaw, 0.f);
		AO_Yaw = 0.f;

		FRotator AimRotation = GetBaseAimRotation();
		FRotator MovementRotation = UKismetMathLibrary::MakeRotFromX(GetVelocity());
		MovementOffsetYaw = UKismetMathLibrary::NormalizedDeltaRotator(MovementRotation, AimRotation).Yaw;
		TurningStatus = ETurningInPlace::NotTurning;
	}

	AO_Yaw *= -1.f;
}

void AShooterCharacter::TurnInPlace(float DeltaTime)
{
	if (AO_Yaw > 90.f) TurningStatus = ETurningInPlace::Right;
	else if (AO_Yaw < -90.f) TurningStatus = ETurningInPlace::Left;

	if (TurningStatus != ETurningInPlace::NotTurning)
	{
		InterpAO_Yaw = FMath::FInterpTo(InterpAO_Yaw, 0.f, DeltaTime, 4.f);
		AO_Yaw = InterpAO_Yaw;

		if (FMath::Abs(AO_Yaw) < 5.f)
		{
			TurningStatus = ETurningInPlace::NotTurning;
			StartingAimRotation = FRotator(0.f, GetBaseAimRotation().Yaw, 0.f);
		}
	}
}

void AShooterCharacter::CalculateIsMoving()
{
	IsMoving = !FMath::IsNearlyZero(GetVelocity().Size2D());
}




// Called to bind functionality to input
void AShooterCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);

	UEnhancedInputComponent* ShooterInputComponent = CastChecked<UEnhancedInputComponent>(PlayerInputComponent);

	ShooterInputComponent->BindAction(CycleWeaponAction, ETriggerEvent::Started, this, &ThisClass::Input_CycleWeapon);
	ShooterInputComponent->BindAction(FireWeaponAction, ETriggerEvent::Started, this,
	                                  &ThisClass::Input_FireWeapon_Pressed);
	ShooterInputComponent->BindAction(FireWeaponAction, ETriggerEvent::Completed, this,
	                                  &ThisClass::Input_FireWeapon_Released);
	ShooterInputComponent->BindAction(AimWeaponAction, ETriggerEvent::Started, this, &ThisClass::Input_Aim_Pressed);
	ShooterInputComponent->BindAction(AimWeaponAction, ETriggerEvent::Completed, this, &ThisClass::Input_Aim_Released);
	ShooterInputComponent->BindAction(ReloadWeaponAction, ETriggerEvent::Started, this, &ThisClass::Input_ReloadWeapon);
}

void AShooterCharacter::PossessedBy(AController* NewController)
{
	Super::PossessedBy(NewController);
	if (IsValid(Combat))
	{
		Combat->SpawnInventory();
	}
}


/* ===================== PlayerInterface ===================== */
FName AShooterCharacter::GetWeaponAttachPoint_Implementation(const FGameplayTag& WeaponType) const
{
	checkf(Combat->WeaponData, TEXT("No Weapon Data Asset - Please fill out BP_ShooterCharacter"));
	return Combat->WeaponData->GripPoints.FindChecked(WeaponType);
}

USkeletalMeshComponent* AShooterCharacter::GetMesh1P_Implementation() const
{
	return Mesh1P;
}

USkeletalMeshComponent* AShooterCharacter::GetMesh3P_Implementation() const
{
	return GetMesh();
}

AWeapon* AShooterCharacter::GetCurrentWeapon_Implementation()
{
	return Combat->GetCurrent_Weapon();
}

bool AShooterCharacter::IsAiming_Implementation()
{
	return IsValid(Combat) ? Combat->bAiming : false;
}

/* ===================== 动画通知 ===================== */
void AShooterCharacter::Notify_CycleWeapon_Implementation()
{
	if (IsValid(Combat))
		Combat->Notify_CycleWeapon();
}

void AShooterCharacter::Notify_ReloadWeapon_Implementation()
{
	Combat->Notify_ReloadWeapon();
}

void AShooterCharacter::AddAmmo_Implementation(const FGameplayTag& WeaponType, int32 AmmoAmount)
{
	Combat->AddAmmo(WeaponType, AmmoAmount);
}

/* ===================== 伤害相关 ===================== */
bool AShooterCharacter::DoDamage_Implementation(float DamageAmount, AActor* DamageInstigator)
{
	return Combat->DoDamage(DamageAmount, DamageInstigator);
}




/* ===================== 死亡相关 ===================== */
void AShooterCharacter::OnDeathStart()
{
	if (this->HasAuthority())
	{
		Combat->DestroyInventory();
		
		GetWorld()->GetTimerManager().SetTimer(DeathTimer,this, &ThisClass::DeathTimerFinished, RespawnTime);
	}
	
	Combat->StopFiringOnDeath();
	if (auto* PC{Cast<AShooterPlayerController>(GetController())}; IsValid(PC) && PC->GetPawn() == this)
		PC->SetShooterInputEnabled(false);
	
	if (GetNetMode() != NM_DedicatedServer)
		DeathEffects();

	GetCharacterMovement()->DisableMovement();

	GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Pawn, ECR_Ignore);
	GetCapsuleComponent()->SetCollisionResponseToChannel(FPSTraceChannels::ECC_Weapon, ECR_Ignore);
	GetMesh()->SetCollisionResponseToChannel(FPSTraceChannels::ECC_Weapon, ECR_Ignore);
}


FRotator AShooterCharacter::GetFixedAimRotation() const
{
	FRotator BaseRotation{GetBaseAimRotation()};

	if (BaseRotation.Pitch >= 270 && BaseRotation.Pitch <= 360 && !IsLocallyControlled()) BaseRotation.Pitch -= 360;

	return BaseRotation;
}

bool AShooterCharacter::HasCurrentWeapon() const
{
	return IsValid(Combat) && IsValid(Combat->GetCurrent_Weapon());
}

void AShooterCharacter::DeathTimerFinished()
{
	AShooterGameModeBase* ShooterGameModeBase = Cast<AShooterGameModeBase>(UGameplayStatics::GetGameMode(this));
	if (IsValid(ShooterGameModeBase))
	{
		ShooterGameModeBase->RequestRespawn(this, GetController());
	}
}



void AShooterCharacter::Input_CycleWeapon()
{
	Combat->Initiate_CycleWeapon();
}

void AShooterCharacter::Input_ReloadWeapon()
{
	Combat->Initiate_ReloadWeapon();
}

void AShooterCharacter::Input_FireWeapon_Pressed()
{
	Combat->Initiate_FireWeapon_Pressed();
}

void AShooterCharacter::Input_FireWeapon_Released()
{
	Combat->Initiate_FireWeapon_Released();
}

void AShooterCharacter::Input_Aim_Pressed()
{
	Combat->Initiate_Aim_Pressed();
	OnAim(true);
}

void AShooterCharacter::Input_Aim_Released()
{
	Combat->Initiate_Aim_Released();
	OnAim(false);
}

void AShooterCharacter::CalculateFABRIKSocketTransform()
{
	if (IsValid(Combat) && IsValid(Combat->GetCurrent_Weapon()) && IsValid(Combat->GetCurrent_Weapon()->GetMesh3P()))
	{
		FABRIK_SocketTransform = Combat->GetCurrent_Weapon()->GetMesh3P()->GetSocketTransform(
			Combat->GetCurrent_Weapon()->FABRIK_SocketName,
			RTS_World);

		FVector OutLocation;
		FRotator OutRotation;

		GetMesh()->TransformToBoneSpace(
			SocketNames.RightHandBone,
			FABRIK_SocketTransform.GetLocation(),
			FABRIK_SocketTransform.GetRotation().Rotator(),
			OutLocation,
			OutRotation);

		FABRIK_SocketTransform.SetLocation(OutLocation);
		FABRIK_SocketTransform.SetRotation(OutRotation.Quaternion());
	}
}
