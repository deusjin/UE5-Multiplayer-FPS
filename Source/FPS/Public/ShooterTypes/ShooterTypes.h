#pragma once

#include "ShooterTypes.generated.h"

UENUM(BlueprintType)
enum class ETurningInPlace: uint8
{
	Left UMETA(DisplayName="TurningLeft"),
	Right UMETA(DisplayName="TurningRight"),
	NotTurning UMETA(DisplayName="NotTurning")
};

USTRUCT()
struct FCharacterBoneNames
{
	GENERATED_BODY()

	UPROPERTY(EditDefaultsOnly)
	FName RightHandBone;
};


// 用于准心的变化的参数
USTRUCT(BlueprintType)
struct FReticleParams
{
	GENERATED_BODY()

	// 每次开火的施加的影响力
	UPROPERTY(BlueprintReadWrite, EditAnywhere)
	float ShapeCutFactor_RoundFired = 0.0f;

	UPROPERTY(BlueprintReadWrite, EditAnywhere)
	float ScaleFactor_RoundFired = 0.0f;

	// 开火后准心的恢复速度
	UPROPERTY(BlueprintReadWrite, EditAnywhere)
	float RoundFiredInterpSpeed = 20.0f;

	// ‘瞄准’ 以及 ‘非瞄准’ 的基础参数影响力
	UPROPERTY(BlueprintReadWrite, EditAnywhere)
	float ShapeCutFactor_Aiming = 0.0f;

	UPROPERTY(BlueprintReadWrite, EditAnywhere)
	float ShapeCutFactor_NotAiming = 0.0f;

	UPROPERTY(BlueprintReadWrite, EditAnywhere)
	float ScaleFactor_Aiming = 0.0f;

	UPROPERTY(BlueprintReadWrite, EditAnywhere)
	float ScaleFactor_NotAiming = 0.0f;

	// ‘瞄准’ 和 ‘非瞄准’状态的切换速度
	UPROPERTY(BlueprintReadWrite, EditAnywhere)
	float AimingInterpSpeed = 15.0f;


	// ‘瞄中人’ 状态的影响力
	UPROPERTY(BlueprintReadWrite, EditAnywhere)
	float TargetingPlayerScaleOffset = 0.0f;

	// ‘瞄中人’ 状态的影响力
	UPROPERTY(BlueprintReadWrite, EditAnywhere)
	float TargetingPlayerShapeOffset = 0.0f;

	// 开火后准心的恢复速度
	UPROPERTY(BlueprintReadWrite, EditAnywhere)
	float TargetingPlayerInterpSpeed = 10.0f;
};

UENUM(meta=(BitFlags))
enum class ESpecialElimType : uint16
{
	None = 0,
	HeadShot       = 1 << 0,
	Sequential     = 1 << 1,
	Streak         = 1 << 2,
	Revenge        = 1 << 3,
	Dethrone       = 1 << 4,
	Showstopper    = 1 << 5,
	FirstBlood     = 1 << 6,
	GainedTheLead  = 1 << 7,
	TiedTheLeader  = 1 << 8,
	LostTheLead    = 1 << 9
};

ENUM_CLASS_FLAGS(ESpecialElimType)
