// Copyright KangnamLife Team. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Components/Button.h"
#include "KLMenuButton.generated.h"

DECLARE_MULTICAST_DELEGATE_OneParam(FKLMenuButtonClicked, int32);

/**
 *  Button that reports its index when clicked, for lists built at runtime.
 */
UCLASS()
class KANGNAMLIFE_API UKLMenuButton : public UButton
{
	GENERATED_BODY()

public:

	/** Sets the index and starts listening for clicks. Call once after constructing the button. */
	void InitIndex(int32 InIndex);

	FKLMenuButtonClicked OnIndexClicked;

private:

	UFUNCTION()
	void HandleClicked();

	int32 Index = INDEX_NONE;
};
