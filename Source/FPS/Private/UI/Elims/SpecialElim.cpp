// Copyright yes


#include "UI/Elims/SpecialElim.h"

#include "Blueprint/WidgetLayoutLibrary.h"
#include "Components/Image.h"
#include "Components/TextBlock.h"

void USpecialElim::InitializeWidget(const FText& ElimMessage, UTexture2D* ElimTexture)
{
	if (IsValid(Text_ElimText))
	{
		Text_ElimText->SetText(ElimMessage);
	}

	if (IsValid(Image_ElimType))
	{
		Image_ElimType->SetBrushFromTexture(ElimTexture);
	}
}

void USpecialElim::CenterWidget(UUserWidget* UserWidget, float VerticalRatio)
{
	if (!IsValid(UserWidget))
		return;

	FVector2D ViewportSize = UWidgetLayoutLibrary::GetViewportSize(UserWidget);
	FVector2D CenterPosition {ViewportSize.X / 2, ViewportSize.Y * VerticalRatio};
	
	UserWidget->SetPositionInViewport(CenterPosition, true);
	UserWidget->SetAlignmentInViewport(FVector2D(0.5f, 0.5f));
}
