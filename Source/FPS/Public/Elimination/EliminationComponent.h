// Copyright yes

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "EliminationComponent.generated.h"


class AShooterGameStateBase;
class AShooterPlayerState;
enum class ESpecialElimType : uint16;

UCLASS(ClassGroup=(Custom), meta=(BlueprintSpawnableComponent))
class FPS_API UEliminationComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UEliminationComponent();

	UFUNCTION()
	void OnRoundReported(AActor* Attacker, AActor* Victim, bool bHit, bool bHeadShot, bool bLethal);

private:
	void ProcessHitOrMiss(bool bHit, AShooterPlayerState* Attacker);
	void ProcessElimination(bool bHeadShot, AShooterPlayerState* AttackerPlayerState,
	                        AShooterPlayerState* VictimPlayerState);
	void ProcessHeadShot(bool bHeadShot, ESpecialElimType& OutElimType, AShooterPlayerState* AttackerPS);
	void ProcessSequentialEliminations(ESpecialElimType& OutElimType, AShooterPlayerState* AttackerPS);
	void ProcessStreakAndRevenge(ESpecialElimType& OutElimType, AShooterPlayerState* AttackerPS,
	                             AShooterPlayerState* VictimPlayerState);
	void HandleFirstBlood(AShooterGameStateBase* ShooterGameStateBase, ESpecialElimType& OutElimType,
	                      AShooterPlayerState* AttackerPS);

	void UpdateLeaderStatus(AShooterGameStateBase* GameStateBase, ESpecialElimType& OutElimType,
	                        AShooterPlayerState* AttackerPS, AShooterPlayerState* VictimPS);
	
	bool HasSpecialElimTypes(const ESpecialElimType& SpecialElim) const;

	UPROPERTY(EditDefaultsOnly, Category="FPS|Elimination")
	double SequenceTimeInterval;

	double LastElimTime;
	int32 SequenceElimsCount;

	UPROPERTY(EditDefaultsOnly, Category="FPS|Elimination")
	int32 ElimsNeededForStreak;

	int32 Streaks;
};
