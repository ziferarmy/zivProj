// Fill out your copyright notice in the Description page of Project Settings.


#include "Items/Weapons/Weapon.h"
#include "Components/StaticMeshComponent.h"
#include "Components/BoxComponent.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Components/SphereComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Interfaces/HitInterface.h"
#include "NiagaraComponent.h"

AWeapon::AWeapon()
{
	WeaponBox = CreateDefaultSubobject<UBoxComponent>(TEXT("Weapon Box"));
	WeaponBox->SetupAttachment(GetRootComponent());
	WeaponBox->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	WeaponBox->SetCollisionResponseToAllChannels(ECR_Ignore);
	WeaponBox->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);
	BoxTraceStart = CreateDefaultSubobject<USceneComponent>(TEXT("Box Trace Start"));
	BoxTraceStart->SetupAttachment(GetRootComponent());

	BoxTraceEnd = CreateDefaultSubobject<USceneComponent>(TEXT("Box Trace End"));
	BoxTraceEnd->SetupAttachment(GetRootComponent());
}

void AWeapon::BeginPlay()
{
	Super::BeginPlay();

	WeaponBox->OnComponentBeginOverlap.AddDynamic(this, &AWeapon::OnBoxOverlap);
}

void AWeapon::AttachToSocket(USceneComponent* InParent, const FName& InSocketName,AActor* NewOwner, APawn* NewInstigator)
{
	SetOwner(NewOwner);
 	SetInstigator(NewInstigator); 
	bFloating = false;

	if (!InParent) return;
	if (!GetRootComponent()) return; // Root = ItemMesh ב-AItem
	
	// כיבוי פיזיקה/כבידה/קוליז'ן על ה-Mesh (Root)
	if (UPrimitiveComponent* Prim = Cast<UPrimitiveComponent>(GetRootComponent()))
	{
		Prim->SetSimulatePhysics(false);
		Prim->SetEnableGravity(false);
		Prim->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	}
	// חשוב: לכבות גם Pickup Sphere של ה-Item
	
	if (ItemEffect)
	{
		ItemEffect->Deactivate();
	}
	
	// מצמידים את ה-ACTOR לסוקט
	AttachToComponent(InParent,
		FAttachmentTransformRules::SnapToTargetNotIncludingScale,
		InSocketName);
}

void AWeapon::Drop()
{
	if (!GetRootComponent()) return;

	DetachFromActor(FDetachmentTransformRules::KeepWorldTransform);
	
	if (UPrimitiveComponent* Prim = Cast<UPrimitiveComponent>(GetRootComponent()))
	{
		Prim->SetCollisionProfileName(TEXT("PhysicsActor"));
		Prim->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
		Prim->SetEnableGravity(true);
		Prim->SetSimulatePhysics(true);
		Prim->WakeAllRigidBodies();
	}
}

void AWeapon::DropToFloat()
{
	if (!GetRootComponent()) return;

	DetachFromActor(FDetachmentTransformRules::KeepWorldTransform);

	if (UPrimitiveComponent* Prim = Cast<UPrimitiveComponent>(GetRootComponent()))
	{
		Prim->SetSimulatePhysics(false);
		Prim->SetEnableGravity(false);
		Prim->SetCollisionEnabled(ECollisionEnabled::QueryOnly); // נשאר Overlap כדי להרים
	}

	bFloating = true;
	FloatStartLocation = GetActorLocation();
	FloatTime = 0.f;
}

void AWeapon::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (!bFloating) return;

	FloatTime += DeltaTime;

	FVector NewLoc = FloatStartLocation;
	NewLoc.Z += FMath::Sin(FloatTime * 2.f) * 20.f;
	SetActorLocation(NewLoc);

	AddActorWorldRotation(FRotator(0.f, 60.f * DeltaTime, 0.f));
}

void AWeapon::OnBoxOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
						   UPrimitiveComponent* OtherComp, int32 OtherBodyIndex,
						   bool bFromSweep, const FHitResult& SweepResult)
{
	if (!OtherActor || OtherActor == this) return;

	AActor* MyOwner = GetOwner();
	if (OtherActor == MyOwner) return;

	// אויב לא פוגע באויב
	if (MyOwner && MyOwner->ActorHasTag(TEXT("Enemy")) && OtherActor->ActorHasTag(TEXT("Enemy")))
	{
		return;
	}

	// לא לפגוע פעמיים באותו Actor באותו חלון פגיעה
	if (IgnoreActors.Contains(OtherActor)) return;

	// ApplyDamage
	AController* InstigatorController = nullptr;
	if (APawn* MyInstigator = GetInstigator())
	{
		InstigatorController = MyInstigator->GetController();
	}

	UGameplayStatics::ApplyDamage(
		OtherActor,
		Damage,
		InstigatorController,
		this,
		UDamageType::StaticClass()
	);

	// HitReact דרך Interface
	if (OtherActor->GetClass()->ImplementsInterface(UHitInterface::StaticClass()))
	{
		FVector ImpactPoint = OtherActor->GetActorLocation();

		if (bFromSweep)
		{
			ImpactPoint = FVector(SweepResult.ImpactPoint); // המרה מ-FVector_NetQuantize ל-FVector
		}

		IHitInterface::Execute_GetHit(OtherActor, ImpactPoint, MyOwner);
	}

	IgnoreActors.AddUnique(OtherActor);
}