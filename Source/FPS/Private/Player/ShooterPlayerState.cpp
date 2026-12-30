// Copyright yes


#include "Player/ShooterPlayerState.h"

#include "TimerManager.h"
#include "GameFramework/Pawn.h"
#include "Data/SpecialElimData.h"
#include "UI/Elims/SpecialElim.h"

AShooterPlayerState::AShooterPlayerState()
{
	SetNetUpdateFrequency(100.f);

	ScoredElims = 0;
	Defeats = 0;
	Hits = 0;
	Misses = 0;

	bOnStreak = false;
	HighestStreak = 0;
	HeadShotElims = 0;
	RevengeElims = 0;
	DethroneElims = 0;
	ShowStopperElims = 0;

	bFirstBlood = false;
	bWinner = false;
	bIsProcessingQueue = false;
	ElimDisplayTime = 0.5f;
}

/* ===================== 基础战绩 ===================== */
void AShooterPlayerState::AddScoredElim()
{
	++ScoredElims;
}

void AShooterPlayerState::AddDefeat()
{
	++Defeats;
}

void AShooterPlayerState::AddHit()
{
	++Hits;
}

void AShooterPlayerState::AddMiss()
{
	++Misses;
}

int32 AShooterPlayerState::GetScoredElim() const
{
	return ScoredElims;
}


/* ===================== 连杀与特殊淘汰 ===================== */
void AShooterPlayerState::AddHeadShotElim()
{
	++HeadShotElims;
}

void AShooterPlayerState::AddRevengeElim()
{
	++RevengeElims;
}

void AShooterPlayerState::AddDethroneElims()
{
	++DethroneElims;
}

void AShooterPlayerState::AddShowStopperElim()
{
	++ShowStopperElims;
}

void AShooterPlayerState::AddSequentialElim(int32 SequenceCount)
{
	++SequentialElims.FindOrAdd(SequenceCount);

	if (int32* PreviousCount = SequentialElims.Find(SequenceCount - 1))
		--(*PreviousCount);
}

void AShooterPlayerState::UpdateHighestStreak(int32 StreakCount)
{
	if (StreakCount > HighestStreak)
		HighestStreak = StreakCount;
}

void AShooterPlayerState::SetStreak(bool bIsStreak)
{
	bOnStreak = bIsStreak;
}

bool AShooterPlayerState::IsOnStreak() const
{
	return bOnStreak;
}

void AShooterPlayerState::SetLastAttacker(AShooterPlayerState* AttackerPS)
{
	LastAttacker = AttackerPS;
}

AShooterPlayerState* AShooterPlayerState::GetLastAttacker() const
{
	return LastAttacker.Get();
}


/* ===================== 一血与胜负 ===================== */
void AShooterPlayerState::GotFirstBlood()
{
	bFirstBlood = true;
}

void AShooterPlayerState::IsNowWinner()
{
	bWinner = true;
}

AShooterPlayerState* AShooterPlayerState::GetPlayerStateFromActor(AActor* Actor)
{
	APawn* Pawn = Cast<APawn>(Actor);
	if (IsValid(Pawn))
	{
		return Pawn->GetPlayerState<AShooterPlayerState>();
	}

	return nullptr;
}


void AShooterPlayerState::Client_SpecialElim_Implementation(const ESpecialElimType& SpecialElim,
                                                            int32 SequentialElimCount, int32 StreakCount,
                                                            int32 ElimScore)
{
	OnScoreChanged.Broadcast(ElimScore);
	
	TArray<ESpecialElimType> SpecialElims = DecodeElimBitmask(SpecialElim);

	for (const ESpecialElimType& ElimType  : SpecialElims)
	{
		FSpecialElimInfo SpecialElimInfo = SpecialElimData->SpecialElimInfos.FindChecked(ElimType);

		if (ElimType  == ESpecialElimType::Sequential)
		{
			SpecialElimInfo.SequentialElimCount = SequentialElimCount;
		}

		if (ElimType  == ESpecialElimType::Streak)
		{
			SpecialElimInfo.StreakCount = StreakCount;
		}

		SpecialElimInfo.SpecialElim = ElimType ;

		SpecialElimQueue.Enqueue(SpecialElimInfo);
	}
	
	if (!bIsProcessingQueue)
	{
		ProcessingNextSpecialElim();
	}
}

TArray<ESpecialElimType> AShooterPlayerState::DecodeElimBitmask(const ESpecialElimType& ElimTypeBitmask) const
{
	TArray<ESpecialElimType> Result;
	const uint16 Bitmask = static_cast<uint16>(ElimTypeBitmask);

	uint16 ComparedBit{1};
	for (int i = 0; i < 16; ++i)
	{
		if (ComparedBit & Bitmask)
		{
			Result.Add(static_cast<ESpecialElimType>(ComparedBit));
		}

		ComparedBit <<= 1;
	}

	return Result;
}

void AShooterPlayerState::ProcessingNextSpecialElim()
{
	FSpecialElimInfo SpecialElimInfo;
	if (SpecialElimQueue.Dequeue(SpecialElimInfo))
	{
		bIsProcessingQueue = true;
		ShowSpecialElim(SpecialElimInfo);

		FTimerHandle TimerHandle;
		GetWorldTimerManager().SetTimer(TimerHandle, this, &ThisClass::ProcessingNextSpecialElim, ElimDisplayTime,
		                                false);
	}
	else
		bIsProcessingQueue = false;
}

void AShooterPlayerState::ShowSpecialElim(const FSpecialElimInfo& SpecialElimInfo)
{
	FText ElimMessageText = SpecialElimInfo.ElimMessage;
	if (SpecialElimInfo.SpecialElim == ESpecialElimType::Sequential)
	{
		if (SpecialElimInfo.SequentialElimCount == 2)
			ElimMessageText = FText::FromString("Double Elim!");
		else if (SpecialElimInfo.SequentialElimCount == 3)
			ElimMessageText = FText::FromString("Triple Elim!");
		else if (SpecialElimInfo.SequentialElimCount == 4)
			ElimMessageText = FText::FromString("Quadra Elim!");
		else
			ElimMessageText = FText::FromString(
				FString::Printf(TEXT("Rampage: x%d!"), SpecialElimInfo.SequentialElimCount));
	}
	else if (SpecialElimInfo.SpecialElim == ESpecialElimType::Streak)
		ElimMessageText = FText::FromString(
			FString::Printf(TEXT("Streak: x%d!"), SpecialElimInfo.StreakCount));

	if (IsValid(SpecialElimUserWidgetClass))
	{
		USpecialElim* SpecialElimUserWidget = CreateWidget<USpecialElim>(
			GetPlayerController(), SpecialElimUserWidgetClass);

		if (IsValid(SpecialElimUserWidget))
		{
			SpecialElimUserWidget->InitializeWidget(ElimMessageText, SpecialElimInfo.ElimIcon);
			SpecialElimUserWidget->AddToViewport();
		}
	}
}

void AShooterPlayerState::Client_NormalElim_Implementation(int32 ElimScore)
{
	OnScoreChanged.Broadcast(ElimScore);
}

void AShooterPlayerState::Client_LostTheLead_Implementation()
{
	if (!ensure(IsValid(SpecialElimData)))
		return;

	if (IsValid(SpecialElimUserWidgetClass))
	{
		USpecialElim* SpecialElimUserWidget = CreateWidget<USpecialElim>(
			GetPlayerController(), SpecialElimUserWidgetClass);

		if (IsValid(SpecialElimUserWidget))
		{
			const FSpecialElimInfo& SpecialElimInfo = SpecialElimData->SpecialElimInfos.FindChecked(
				ESpecialElimType::LostTheLead);

			SpecialElimUserWidget->InitializeWidget(SpecialElimInfo.ElimMessage, SpecialElimInfo.ElimIcon);
			SpecialElimUserWidget->AddToViewport();
		}
	}
}
