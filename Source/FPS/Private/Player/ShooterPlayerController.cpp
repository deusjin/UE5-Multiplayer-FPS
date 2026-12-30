// Copyright yes


#include "Player/ShooterPlayerController.h"

#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "Engine/LocalPlayer.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Health/HealthComponent.h"
#include "Recoil/RecoilComponent.h"

AShooterPlayerController::AShooterPlayerController()
{
	bReplicates = true;
}


void AShooterPlayerController::BeginPlay()
{
	Super::BeginPlay();

	if (!GetLocalPlayer())
		return;

	OnPossessedPawnChanged.AddDynamic(this, &ThisClass::OnControlledPawnChanged);
	OnControlledPawnChanged(nullptr, GetPawn());
}

void AShooterPlayerController::SetShooterInputEnabled(bool bEnabled)
{
	UEnhancedInputLocalPlayerSubsystem* Subsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(
		GetLocalPlayer());

	if (!IsValid(Subsystem) || !ShooterIMC)
		return;

	if (bEnabled)
		Subsystem->AddMappingContext(ShooterIMC, 0);
	else
		Subsystem->RemoveMappingContext(ShooterIMC);
}

void AShooterPlayerController::OnControlledPawnChanged(APawn* PreviousPawn, APawn* NewPawn)
{
	UHealthComponent* HealthComponent = UHealthComponent::FindHealthComponent(NewPawn);
	if (IsValid(HealthComponent) && HealthComponent->IsAlive())
		SetShooterInputEnabled(true);
}


void AShooterPlayerController::SetupInputComponent()
{
	Super::SetupInputComponent();

	UEnhancedInputComponent* ShooterInputComponent = CastChecked<UEnhancedInputComponent>(InputComponent);
	ShooterInputComponent->BindAction(MoveAction, ETriggerEvent::Triggered, this, &ThisClass::Input_Move);
	ShooterInputComponent->BindAction(LookAction, ETriggerEvent::Triggered, this, &ThisClass::Input_Look);
	ShooterInputComponent->BindAction(JumpAction, ETriggerEvent::Started, this, &ThisClass::Input_Jump);
	ShooterInputComponent->BindAction(CrouchAction, ETriggerEvent::Started, this, &ThisClass::Input_Crouch);
}

void AShooterPlayerController::OnRep_PlayerState()
{
	Super::OnRep_PlayerState();

	OnPlayerStateReplicated.Broadcast();
}


void AShooterPlayerController::Input_Crouch()
{
	if (!IsValid(GetCharacter())) return;

	UCharacterMovementComponent* CMC{GetCharacter()->GetCharacterMovement()};
	if (!IsValid(CMC)) return;

	CMC->bWantsToCrouch = !CMC->bWantsToCrouch;
}

void AShooterPlayerController::Input_Jump()
{
	if (!IsValid(GetCharacter())) return;

	UCharacterMovementComponent* CMC{GetCharacter()->GetCharacterMovement()};
	if (!IsValid(CMC)) return;

	if (CMC->bWantsToCrouch)
	{
		CMC->bWantsToCrouch = false;
	}
	else
	{
		GetCharacter()->Jump();
	}
}

void AShooterPlayerController::Input_Move(const FInputActionValue& InputActionValue)
{
	const FVector2D InputAxisVector{InputActionValue.Get<FVector2D>()};
	const FRotator Rotation{GetControlRotation()};
	const FRotator YawRotation(0.f, Rotation.Yaw, 0.f);

	const FVector ForwardDirection = FRotationMatrix(YawRotation).GetUnitAxis(EAxis::X);
	const FVector RightDirection = FRotationMatrix(YawRotation).GetUnitAxis(EAxis::Y);

	APawn* ControlledPawn = GetPawn();
	if (!IsValid(ControlledPawn)) return;

	ControlledPawn->AddMovementInput(ForwardDirection, InputAxisVector.Y);
	ControlledPawn->AddMovementInput(RightDirection, InputAxisVector.X);
}

void AShooterPlayerController::Input_Look(const FInputActionValue& InputActionValue)
{
	const FVector2D InputAxisVector{InputActionValue.Get<FVector2D>()};

	AddYawInput(InputAxisVector.X);
	AddPitchInput(InputAxisVector.Y);
}

/* ===================== 后坐力 ===================== */
void AShooterPlayerController::UpdateRotation(float DeltaTime)
{
	APawn* ControlledPawn = GetPawn();
	if (!IsValid(ControlledPawn))
	{
		Super::UpdateRotation(DeltaTime);
		return;
	}

	URecoilComponent* RecoilComponent = ControlledPawn->FindComponentByClass<URecoilComponent>();

	FRotator OriginRotationInput{RotationInput};
	if (IsValid(RecoilComponent))
	{
		bool bIsAppliedRecoil{false};
		// 后坐力施加
		if (RecoilComponent->HasAccumulatedRecoil())
		{
			// 扣除即将施加的后坐力影响
			const FVector2D ConsumedRecoil2D = RecoilComponent->ConsumeRecoil(DeltaTime);

			// 添加后坐力影响
			RotationInput.Yaw += ConsumedRecoil2D.X;
			RotationInput.Pitch += ConsumedRecoil2D.Y;
			
			bIsAppliedRecoil = true;
		}

		// 处理玩家手动压枪对待恢复量的抵消
		RecoilComponent->ApplyRecoilCompensation({OriginRotationInput.Yaw, OriginRotationInput.Pitch});
		
		// 恢复后坐力
		if (RecoilComponent->CanRecoveryRecoil() && !bIsAppliedRecoil)
		{
			const FVector2D RecoveryRecoil = RecoilComponent->RecoverRecoil(DeltaTime);

			RotationInput.Yaw -= RecoveryRecoil.X;
			RotationInput.Pitch -= RecoveryRecoil.Y;
		}
	}


	Super::UpdateRotation(DeltaTime);
}
