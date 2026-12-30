// Copyright yes

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerState.h"
#include "Data/SpecialElimData.h"
#include "ShooterTypes/ShooterTypes.h"
#include "ShooterPlayerState.generated.h"

class USpecialElim;
class USpecialElimData;
/**
 * 
 */

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FScoreChanged, int32, NewScore);


UCLASS()
class FPS_API AShooterPlayerState : public APlayerState
{
	GENERATED_BODY()

public:
	AShooterPlayerState();

	/* 基础战绩 */
	void AddScoredElim();
	void AddDefeat();
	void AddHit();
	void AddMiss();

	int32 GetScoredElim() const;

	/* 连杀与特殊淘汰 */
	void AddHeadShotElim();
	void AddRevengeElim();
	void AddDethroneElims();
	void AddShowStopperElim();
	void AddSequentialElim(int32 SequenceCount);
	void UpdateHighestStreak(int32 StreakCount);
	void SetStreak(bool bIsStreak);

	bool IsOnStreak() const;
	void SetLastAttacker(AShooterPlayerState* AttackerPS);
	AShooterPlayerState* GetLastAttacker() const;

	/* 一血与胜负 */
	void GotFirstBlood();
	void IsNowWinner();

	static AShooterPlayerState* GetPlayerStateFromActor(AActor* Actor);

	UFUNCTION(Client, Reliable)
	void Client_LostTheLead();

	UFUNCTION(Client, Reliable)
	void Client_SpecialElim(const ESpecialElimType& SpecialElim, int32 SequentialElimCount, int32 StreakCount,
	                        int32 ElimScore);

	UFUNCTION(Client, Reliable)
	void Client_NormalElim(int32 ElimScore);

	
	/* 每个特殊淘汰对应的资产 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="FPS|SpecialElims")
	TObjectPtr<USpecialElimData> SpecialElimData;
	
	UPROPERTY(EditDefaultsOnly, Category="FPS|SpecialElims")
	TSubclassOf<USpecialElim> SpecialElimUserWidgetClass;

	/* 委托 */
	UPROPERTY(BlueprintAssignable)
	FScoreChanged OnScoreChanged;
	
private:
	/* 基础战绩 */
	int32 ScoredElims;
	int32 Defeats;
	int32 Hits;
	int32 Misses;

	/* 连杀与特殊淘汰 */
	bool bOnStreak;
	int32 HighestStreak;
	TMap<int32, int32> SequentialElims;
	int32 HeadShotElims;
	int32 RevengeElims;
	int32 DethroneElims;
	int32 ShowStopperElims;

	TWeakObjectPtr<AShooterPlayerState> LastAttacker;
	
	TArray<ESpecialElimType> DecodeElimBitmask(const ESpecialElimType& ElimTypeBitmask) const;

	TQueue<FSpecialElimInfo> SpecialElimQueue;
	
	bool bIsProcessingQueue;
	
	UPROPERTY(EditDefaultsOnly, Category="FPS|SpecialElims")
	float  ElimDisplayTime;
	
	void ProcessingNextSpecialElim();
	
	void ShowSpecialElim(const FSpecialElimInfo& SpecialElimInfo);
	
	/* 一血与胜负 */
	bool bFirstBlood;
	bool bWinner;
};
