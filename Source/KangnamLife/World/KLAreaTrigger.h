// Copyright KangnamLife Team. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "KLAreaTrigger.generated.h"

class UBoxComponent;

/**
 *  Invisible box that reports an EnterArea objective when the player walks in.
 *  Used for building entrances (campus tour), the lecture room and the gate at the end.
 */
UCLASS()
class KANGNAMLIFE_API AKLAreaTrigger : public AActor
{
	GENERATED_BODY()

public:

	AKLAreaTrigger();

	FName GetAreaId() const { return AreaId; }

protected:

	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components")
	TObjectPtr<UBoxComponent> Box;

	/** Must match an EnterArea or VisitAll target id in the quest data, e.g. Visit_Library */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Area")
	FName AreaId;

	/** Name used in the direction marker */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Area")
	FText DisplayName;

private:

	UFUNCTION()
	void OnBoxBeginOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);

	/** Reports the area again if the player is already standing in it when a new step starts */
	void OnStepChanged();

	void ReportFor(AActor* Actor);

	FDelegateHandle StepChangedHandle;
};
