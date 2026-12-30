// Copyright yes


#include "Game/ShooterGameModeBase.h"

#include "GameFramework/PlayerStart.h"
#include "Kismet/GameplayStatics.h"


void AShooterGameModeBase::RequestRespawn(AActor* OldCharacter, AController* Controller)
{
	if (!IsValid(OldCharacter) || !IsValid(Controller))
		return;
	
	OldCharacter->Destroy();
	
	TArray<AActor*> PlayerStarts;	
	UGameplayStatics::GetAllActorsOfClass(this, APlayerStart::StaticClass(), PlayerStarts);
	ensure(PlayerStarts.Num() > 0);
	int32 Selection = FMath::RandRange(0, PlayerStarts.Num() - 1);
	
	RestartPlayerAtPlayerStart(Controller, PlayerStarts[Selection]);
}
