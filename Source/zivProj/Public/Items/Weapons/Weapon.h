// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Items/Item.h"
#include "Weapon.generated.h"

class UBoxComponent;

UCLASS()
class ZIVPROJ_API AWeapon : public AItem
{
	GENERATED_BODY()

public:
	AWeapon();
	// מצמיד את הנשק לסוקט (יד/גב) ומכבה פיזיקה
	void AttachToSocket(USceneComponent* InParent, const FName& InSocketName,AActor* NewOwner, APawn* NewInstigator);

	// “זריקה” פיזיקלית רגילה
	void Drop();

	// “זריקה” לריחוף (ללא כבידה)
	void DropToFloat();
	
	TArray<AActor*> IgnoreActors;
protected:
	virtual void BeginPlay() override;
	
	virtual void Tick(float DeltaTime) override;
	
	UPROPERTY(VisibleAnywhere, Category = "Weapon Properties")
	UBoxComponent* WeaponBox;
	
	UFUNCTION()
	void OnBoxOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Weapon Properties")
	bool bShowBoxDebug = false;
private:
	bool bFloating = false;
	FVector FloatStartLocation = FVector::ZeroVector;
	float FloatTime = 0.f;
	
	UPROPERTY(VisibleAnywhere)
	USceneComponent* BoxTraceStart;

	UPROPERTY(VisibleAnywhere)
	USceneComponent* BoxTraceEnd;
	
	UPROPERTY(EditAnywhere, Category = "Weapon Properties")
	float Damage = 20.f;
	
public:
	FORCEINLINE UBoxComponent* GetWeaponBox() const { return WeaponBox; }
};

