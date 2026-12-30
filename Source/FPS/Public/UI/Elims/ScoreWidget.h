// Copyright yes

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"


#include "ScoreWidget.generated.h"

class UImage;
class AShooterPlayerState;
class UTextBlock;

/**
 * 
 */
UCLASS()
class FPS_API UScoreWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	void NativeOnInitialized() override;

private:
	UPROPERTY(meta=(BindWidget))
	TObjectPtr<UTextBlock> Text_Score;

	UPROPERTY(meta=(BindWidget))
	TObjectPtr<UImage> Image_Icon;
	
	AShooterPlayerState* GetPlayerState();
	
	UFUNCTION()
	void OnScoreChange(int32 NewScore);
	
	UFUNCTION()
	void OnPlayerStateReplicated();
};
