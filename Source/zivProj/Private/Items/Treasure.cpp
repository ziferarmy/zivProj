// Fill out your copyright notice in the Description page of Project Settings.


#include "Items/Treasure.h"
#include "Interfaces/PickUpInterpace.h"

void ATreasure::BeginPlay()
{
	Super::BeginPlay();
	bFloating = true;
	FloatStartLocation = GetActorLocation();
	FloatTime = 0.f;
}
	/*  I LOVE U BOO <3  - (avraham)  */
void ATreasure::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (!bFloating) return;

	FloatTime += DeltaTime;

	FVector NewLoc = FloatStartLocation;
	NewLoc.Z += FMath::Sin(FloatTime * 2.f) * 20.f;
	SetActorLocation(NewLoc);

	AddActorWorldRotation(FRotator(0.f, 60.f * DeltaTime, 0.f));
}

void ATreasure::OnSphereOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	IPickUpInterpace* PickupInterface = Cast<IPickUpInterpace>(OtherActor);
	if (PickupInterface)
	{
		PickupInterface->AddGold(this);
		SpawnPickupSound();
		Destroy();
	}
}
