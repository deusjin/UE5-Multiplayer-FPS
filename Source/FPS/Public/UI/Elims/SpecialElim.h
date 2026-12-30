// Copyright yes

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "SpecialElim.generated.h"

class UImage;
class UTextBlock;
/**
 * 
 */
UCLASS()
class FPS_API USpecialElim : public UUserWidget
{
	GENERATED_BODY()

public:
	UPROPERTY(meta=(BindWidget))
	TObjectPtr<UTextBlock> Text_ElimText;

	UPROPERTY(meta=(BindWidget))
	TObjectPtr<UImage> Image_ElimType; 

	void InitializeWidget(const FText& ElimMessage, UTexture2D* ElimTexture);
	
	UFUNCTION(BlueprintCallable)
	static void CenterWidget(UUserWidget* UserWidget, float VerticalRatio = 0.5f);
private:
};
