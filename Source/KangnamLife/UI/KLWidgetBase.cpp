// Copyright KangnamLife Team. All Rights Reserved.

#include "UI/KLWidgetBase.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/TextBlock.h"
#include "Styling/CoreStyle.h"
#include "UI/KLMenuButton.h"

void UKLWidgetBase::NativeOnInitialized()
{
	Super::NativeOnInitialized();

	if (WidgetTree && !WidgetTree->RootWidget)
	{
		BuildLayout();
	}
}

UTextBlock* UKLWidgetBase::NewText(const FText& Text, int32 Size, const FLinearColor& Color, bool bBold)
{
	UTextBlock* Block = WidgetTree->ConstructWidget<UTextBlock>();
	Block->SetText(Text);
	Block->SetFont(FCoreStyle::GetDefaultFontStyle(bBold ? "Bold" : "Regular", Size));
	Block->SetColorAndOpacity(FSlateColor(Color));
	Block->SetShadowOffset(FVector2D(1.0f, 1.0f));
	Block->SetShadowColorAndOpacity(FLinearColor(0.0f, 0.0f, 0.0f, 0.6f));
	return Block;
}

UBorder* UKLWidgetBase::NewPanel(float Opacity, const FMargin& PanelPadding)
{
	UBorder* Panel = WidgetTree->ConstructWidget<UBorder>();
	Panel->SetBrushColor(FLinearColor(0.02f, 0.03f, 0.06f, Opacity));
	Panel->SetPadding(PanelPadding);
	return Panel;
}

UKLMenuButton* UKLWidgetBase::NewMenuButton(const FText& Label, int32 Index, int32 FontSize)
{
	UKLMenuButton* Button = WidgetTree->ConstructWidget<UKLMenuButton>();
	UTextBlock* Text = NewText(Label, FontSize, FLinearColor::Black, true);
	Text->SetShadowOffset(FVector2D::ZeroVector);
	Button->SetContent(Text);
	Button->InitIndex(Index);
	return Button;
}
