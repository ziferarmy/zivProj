// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Items/Item.h"
#include "Treasure.generated.h"

/**
 * 
 */
UCLASS()
class ZIVPROJ_API ATreasure : public AItem
{
	GENERATED_BODY()
public:
	FORCEINLINE int32 GetGold() const { return Gold; }
	
protected:
	virtual void Tick(float DeltaTime) override;
	virtual void BeginPlay() override;
	
	virtual void OnSphereOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult) override;
private:
	bool bFloating = false;
	FVector FloatStartLocation = FVector::ZeroVector;
	float FloatTime = 0.f;
	UPROPERTY(EditAnywhere, Category = "Treasure Properties")
	int32 Gold;
	
	UPROPERTY(EditAnywhere, Category ="Soul Properties")
	int32 ValSoul;
	
};
