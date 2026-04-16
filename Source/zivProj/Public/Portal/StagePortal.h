#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "StagePortal.generated.h"

class UBoxComponent;
class USceneComponent;
class ATargetPoint;
class APlayerCharacter;

UCLASS()
class ZIVPROJ_API AStagePortal : public AActor
{
	GENERATED_BODY()

public:
	AStagePortal();

	virtual void BeginPlay() override;

	UFUNCTION(BlueprintCallable, Category = "Portal")
	void SetPortalUnlocked(bool bNewUnlocked);

	UFUNCTION(BlueprintPure, Category = "Portal")
	bool IsPortalUnlocked() const { return bPortalUnlocked; }

	UFUNCTION(BlueprintPure, Category = "Portal")
	ATargetPoint* GetDestinationPoint() const { return DestinationPoint; }

protected:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Portal")
	TObjectPtr<USceneComponent> SceneRoot;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Portal")
	TObjectPtr<UBoxComponent> TriggerBox;

	// חוקי כאן כי זה Actor שנמצא במפה, לא GameMode asset
	UPROPERTY(EditInstanceOnly, BlueprintReadOnly, Category = "Portal")
	TObjectPtr<ATargetPoint> DestinationPoint;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Portal")
	bool bPortalUnlocked = false;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Portal")
	bool bLockAfterUse = true;
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Portal")
	bool bIsHellReturnPortal = false;
	
	UFUNCTION()
	void OnTriggerBeginOverlap(
		UPrimitiveComponent* OverlappedComponent,
		AActor* OtherActor,
		UPrimitiveComponent* OtherComp,
		int32 OtherBodyIndex,
		bool bFromSweep,
		const FHitResult& SweepResult
	);

	UFUNCTION(BlueprintImplementableEvent, Category = "Portal")
	void BP_OnPortalLockChanged(bool bIsUnlocked);

private:
	bool bPortalAlreadyUsed = false;
};