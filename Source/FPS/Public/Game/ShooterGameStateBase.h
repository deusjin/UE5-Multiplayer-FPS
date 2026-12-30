// Copyright yes

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameStateBase.h"
#include "ShooterGameStateBase.generated.h"

class AShooterPlayerState;
/**
 * 
 */
UCLASS()
class FPS_API AShooterGameStateBase : public AGameStateBase
{
	GENERATED_BODY()

public:
	AShooterGameStateBase();
	
	bool HasFirstBloodBeenHad() const;
	void UpdateLeader();
	AShooterPlayerState* GetSoleLeader() const;
	bool IsTiedForTheLead(AShooterPlayerState* PlayerState) const;
	const TArray<TWeakObjectPtr<AShooterPlayerState>>& GetLeaders() const;
	
private:
	bool bHasFirstBlood;
	
	UPROPERTY()
	TArray<TWeakObjectPtr<AShooterPlayerState>> Leaders;
	
	int32 HighestScore;
};
