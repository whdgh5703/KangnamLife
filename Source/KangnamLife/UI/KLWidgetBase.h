// Copyright KangnamLife Team. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "KLWidgetBase.generated.h"

class UBorder;
class UKLMenuButton;
class UTextBlock;

namespace KLStyle
{
	const FLinearColor Accent(1.0f, 0.78f, 0.2f);
	const FLinearColor Muted(0.6f, 0.6f, 0.6f);
}

/**
 *  Base for the widgets built entirely in C++. Builds its layout once in NativeOnInitialized
 *  and shares the text, panel and button helpers so every screen looks the same.
 */
UCLASS(Abstract)
class KANGNAMLIFE_API UKLWidgetBase : public UUserWidget
{
	GENERATED_BODY()

protected:

	virtual void NativeOnInitialized() override;

	/** Creates the widget tree. WidgetTree is valid and empty when this runs. */
	virtual void BuildLayout() {}

	UTextBlock* NewText(const FText& Text, int32 Size, const FLinearColor& Color = FLinearColor::White, bool bBold = false);
	UBorder* NewPanel(float Opacity, const FMargin& PanelPadding);

	/** Button with a dark label that reports Index through OnIndexClicked */
	UKLMenuButton* NewMenuButton(const FText& Label, int32 Index, int32 FontSize = 20);
};
