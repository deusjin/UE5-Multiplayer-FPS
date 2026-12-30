// Copyright yes


#include "Elimination/EliminationComponent.h"

#include "Engine/World.h"
#include "Game/ShooterGameStateBase.h"
#include "Kismet/GameplayStatics.h"
#include "Player/ShooterPlayerState.h"
#include "ShooterTypes/ShooterTypes.h"


UEliminationComponent::UEliminationComponent()
{
	PrimaryComponentTick.bCanEverTick = false;

	LastElimTime = 0.0;
	SequenceElimsCount = 0;
	SequenceTimeInterval = 3.0;
	ElimsNeededForStreak = 5;
	Streaks = 0;
}

/* ===================== 单次射击回调函数 ===================== */
void UEliminationComponent::OnRoundReported(AActor* Attacker, AActor* Victim, bool bHit, bool bHeadShot, bool bLethal)
{
	AShooterPlayerState* AttackerPlayerState = AShooterPlayerState::GetPlayerStateFromActor(Attacker);
	if (!IsValid(AttackerPlayerState))
		return;

	ProcessHitOrMiss(bHit, AttackerPlayerState);

	if (!bHit)
		return;

	AShooterPlayerState* VictimPlayerState = AShooterPlayerState::GetPlayerStateFromActor(Victim);
	if (!IsValid(VictimPlayerState))
		return;

	if (bLethal)
		ProcessElimination(bHeadShot, AttackerPlayerState, VictimPlayerState);
}


/* ===================== 命中与否 ===================== */
void UEliminationComponent::ProcessHitOrMiss(bool bHit, AShooterPlayerState* AttackerPlayerState)
{
	if (bHit)
	{
		AttackerPlayerState->AddHit();
	}
	else
	{
		AttackerPlayerState->AddMiss();
	}
}

/* ===================== 处理淘汰下的所有情况 ===================== */
void UEliminationComponent::ProcessElimination(bool bHeadShot, AShooterPlayerState* AttackerPlayerState,
                                               AShooterPlayerState* VictimPlayerState)
{
	AttackerPlayerState->AddScoredElim();
	VictimPlayerState->AddDefeat();

	ESpecialElimType SpecialElimType = ESpecialElimType::None;

	ProcessHeadShot(bHeadShot, SpecialElimType, AttackerPlayerState);
	ProcessSequentialEliminations(SpecialElimType, AttackerPlayerState);
	ProcessStreakAndRevenge(SpecialElimType, AttackerPlayerState, VictimPlayerState);

	AShooterGameStateBase* ShooterGameStateBase = Cast<AShooterGameStateBase>(
		UGameplayStatics::GetGameState(GetWorld()));
	if (IsValid(ShooterGameStateBase))
	{
		HandleFirstBlood(ShooterGameStateBase, SpecialElimType, AttackerPlayerState);
		UpdateLeaderStatus(ShooterGameStateBase, SpecialElimType, AttackerPlayerState, VictimPlayerState);
	}

	if (HasSpecialElimTypes(SpecialElimType))
	{
		AttackerPlayerState->Client_SpecialElim(SpecialElimType, SequenceElimsCount, Streaks,
		                                        AttackerPlayerState->GetScoredElim());
	}
	else
	{
		AttackerPlayerState->Client_NormalElim(AttackerPlayerState->GetScoredElim());
	}
}


/* ===================== 爆头 ===================== */
void UEliminationComponent::ProcessHeadShot(bool bHeadShot, ::ESpecialElimType& OutElimType,
                                            AShooterPlayerState* AttackerPS)
{
	if (bHeadShot)
	{
		OutElimType |= ESpecialElimType::HeadShot;
		AttackerPS->AddHeadShotElim();
	}
}

/* ===================== 瞬时连杀 ===================== */
void UEliminationComponent::ProcessSequentialEliminations(ESpecialElimType& OutElimType,
                                                          AShooterPlayerState* AttackerPS)
{
	const double CurrentTime = GetWorld()->GetTimeSeconds();
	if (CurrentTime - LastElimTime <= SequenceTimeInterval)
	{
		// 连杀
		++SequenceElimsCount;
	}
	else
	{
		// 连杀终止	
		SequenceElimsCount = 1;
	}

	if (SequenceElimsCount > 1)
	{
		OutElimType |= ESpecialElimType::Sequential;
		AttackerPS->AddSequentialElim(SequenceElimsCount);
	}

	LastElimTime = CurrentTime;
}

/* ===================== 单命连杀,复仇 ===================== */
void UEliminationComponent::ProcessStreakAndRevenge(ESpecialElimType& OutElimType, AShooterPlayerState* AttackerPS,
                                                    AShooterPlayerState* VictimPS)
{
	++Streaks;
	if (Streaks >= ElimsNeededForStreak)
	{
		OutElimType |= ESpecialElimType::Streak;
		AttackerPS->SetStreak(true);
		AttackerPS->UpdateHighestStreak(Streaks);
	}
	if (VictimPS->IsOnStreak())
	{
		VictimPS->SetStreak(false);
		AttackerPS->AddShowStopperElim();
		OutElimType |= ESpecialElimType::Showstopper;
	}


	if (AttackerPS->GetLastAttacker() == VictimPS)
	{
		AttackerPS->SetLastAttacker(nullptr);
		AttackerPS->AddRevengeElim();
		OutElimType |= ESpecialElimType::Revenge;
	}
	VictimPS->SetLastAttacker(AttackerPS);
}


/* ===================== First Blood ===================== */

void UEliminationComponent::HandleFirstBlood(AShooterGameStateBase* ShooterGameStateBase, ESpecialElimType& OutElimType,
                                             AShooterPlayerState* AttackerPS)
{
	if (!ShooterGameStateBase->HasFirstBloodBeenHad())
	{
		OutElimType |= ESpecialElimType::FirstBlood;
		AttackerPS->GotFirstBlood();
	}
}

/* ===================== Leader ===================== */
void UEliminationComponent::UpdateLeaderStatus(AShooterGameStateBase* GameStateBase, ESpecialElimType& OutElimType,
                                               AShooterPlayerState* AttackerPS, AShooterPlayerState* VictimPS)
{
	AShooterPlayerState* OldSoleLeader = GameStateBase->GetSoleLeader();
	const TArray<TWeakObjectPtr<AShooterPlayerState>> OldLeaders = GameStateBase->GetLeaders();

	GameStateBase->UpdateLeader();
	AShooterPlayerState* NewSoleLeader = GameStateBase->GetSoleLeader();
	const TArray<TWeakObjectPtr<AShooterPlayerState>>& NewLeaders = GameStateBase->GetLeaders();


	// Dethrone & DethroneElims
	if (OldLeaders.Contains(VictimPS) && !NewLeaders.Contains(VictimPS))
	{
		OutElimType |= ESpecialElimType::Dethrone;
		AttackerPS->AddDethroneElims();
	}

	// GainedTheLead 原来不是，现在成为唯一第一
	if (AttackerPS != OldSoleLeader && AttackerPS == NewSoleLeader)
	{
		OutElimType |= ESpecialElimType::GainedTheLead;
	}

	// Tied The Leader 从不在最高分名单里，变成在名单里
	if (!OldLeaders.Contains(AttackerPS) && NewLeaders.Contains(AttackerPS) && NewLeaders.Num() > 1)
	{
		OutElimType |= ESpecialElimType::TiedTheLeader;
	}

	// Lost the Lead 
	for (const TWeakObjectPtr<AShooterPlayerState>& OldLeader : OldLeaders)
	{
		if (OldLeader.Get() && !NewLeaders.Contains(OldLeader))
		{
			OldLeader->Client_LostTheLead();
		}
	}
}

bool UEliminationComponent::HasSpecialElimTypes(const ESpecialElimType& SpecialElim) const
{
	return SpecialElim != ESpecialElimType::None;
}
