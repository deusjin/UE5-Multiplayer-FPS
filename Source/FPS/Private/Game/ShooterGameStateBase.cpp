// Copyright yes


#include "Game/ShooterGameStateBase.h"

#include "Player/ShooterPlayerState.h"

AShooterGameStateBase::AShooterGameStateBase()
{
	bHasFirstBlood = false;
	HighestScore = 0;
}

bool AShooterGameStateBase::HasFirstBloodBeenHad() const
{
	return bHasFirstBlood;
}

void AShooterGameStateBase::UpdateLeader()
{
	// 获取所有玩家状态列表
	TArray<APlayerState*> PlayerStatesArray{PlayerArray};
	// 排序
	PlayerStatesArray.Sort([](APlayerState& PS1, APlayerState& PS2)
	{
		AShooterPlayerState* ShooterPS1 = Cast<AShooterPlayerState>(&PS1);
		AShooterPlayerState* ShooterPS2 = Cast<AShooterPlayerState>(&PS2);

		return (IsValid(ShooterPS1) ? ShooterPS1->GetScoredElim() : 0)
			> (IsValid(ShooterPS2) ? ShooterPS2->GetScoredElim() : 0);
	});


	// 清空Leaders 以及最高分，将最高分全部放进 Leaders，并更新最高分
	Leaders.Empty();
	HighestScore = 0;
	for (APlayerState* PlayerState : PlayerStatesArray)
	{
		AShooterPlayerState* ShooterPlayerState = Cast<AShooterPlayerState>(PlayerState);
		if (!IsValid(ShooterPlayerState))
			continue;

		if (Leaders.Num() == 0)
		{
			Leaders.Add(ShooterPlayerState);
			HighestScore = ShooterPlayerState->GetScoredElim();
		}
		else if (ShooterPlayerState->GetScoredElim() == HighestScore)
		{
			Leaders.Add(ShooterPlayerState);
		}
		else
		{
			break;
		}
	}

	bHasFirstBlood = true;
}

AShooterPlayerState* AShooterGameStateBase::GetSoleLeader() const
{
	if (Leaders.Num() == 1)
		return Leaders[0].Get();

	return nullptr;
}

bool AShooterGameStateBase::IsTiedForTheLead(AShooterPlayerState* PlayerState) const
{
	return Leaders.Find(PlayerState) >= 0 && Leaders.Num() > 1;
}

const TArray<TWeakObjectPtr<AShooterPlayerState>>& AShooterGameStateBase::GetLeaders() const
{
	return Leaders;
}
