// Copyright yes


#include "UI/Elims/ScoreWidget.h"

#include "Components/TextBlock.h"
#include "Player/ShooterPlayerController.h"
#include "Player/ShooterPlayerState.h"

void UScoreWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();

	AShooterPlayerState* ShooterPlayerState = GetPlayerState();
	if (IsValid(ShooterPlayerState))
	{
		// 订阅 SPS 的淘汰订阅
		ShooterPlayerState->OnScoreChanged.AddUniqueDynamic(this, &ThisClass::OnScoreChange);
		OnScoreChange(ShooterPlayerState->GetScoredElim());
	}
	else
	{
		AShooterPlayerController* SPC = Cast<AShooterPlayerController>(GetOwningPlayer());
		// 订阅 PC 的 PS 的初始化订阅
		if (IsValid(SPC))
			SPC->OnPlayerStateReplicated.AddUniqueDynamic(this, &ThisClass::OnPlayerStateReplicated);
	}
}

AShooterPlayerState* UScoreWidget::GetPlayerState()
{
	AShooterPlayerController* SPC = Cast<AShooterPlayerController>(GetOwningPlayer());

	return IsValid(SPC) ? SPC->GetPlayerState<AShooterPlayerState>() : nullptr;
}

void UScoreWidget::OnScoreChange(int32 NewScore)
{
	if (IsValid(Text_Score))
		Text_Score->SetText(FText::AsNumber(NewScore));
}

void UScoreWidget::OnPlayerStateReplicated()
{
	AShooterPlayerState* ShooterPlayerState = GetPlayerState();
	if (IsValid(ShooterPlayerState))
	{
		// 订阅 SPS 的淘汰订阅
		ShooterPlayerState->OnScoreChanged.AddUniqueDynamic(this, &ThisClass::OnScoreChange);
		OnScoreChange(ShooterPlayerState->GetScoredElim());
	}

	AShooterPlayerController* SPC = Cast<AShooterPlayerController>(GetOwningPlayer());
	if (IsValid(SPC))
	{
		SPC->OnPlayerStateReplicated.RemoveDynamic(this, &ThisClass::OnPlayerStateReplicated);
	}
}
