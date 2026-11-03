// Copyright KangnamLife Team. All Rights Reserved.

#include "UI/KLMenuButton.h"

void UKLMenuButton::InitIndex(int32 InIndex)
{
	Index = InIndex;
	OnClicked.AddUniqueDynamic(this, &UKLMenuButton::HandleClicked);
}

void UKLMenuButton::HandleClicked()
{
	OnIndexClicked.Broadcast(Index);
}
