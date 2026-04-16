#include "Portal/StagePortal.h"

#include "Components/BoxComponent.h"
#include "Components/SceneComponent.h"
#include "Engine/TargetPoint.h"

#include "Character/PlayerCharacter.h"
#include "GameModes/HeavenHellGameMode.h"

AStagePortal::AStagePortal()
{
	PrimaryActorTick.bCanEverTick = false;

	SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
	SetRootComponent(SceneRoot);

	TriggerBox = CreateDefaultSubobject<UBoxComponent>(TEXT("TriggerBox"));
	TriggerBox->SetupAttachment(SceneRoot);
	TriggerBox->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	TriggerBox->SetCollisionResponseToAllChannels(ECR_Ignore);
	TriggerBox->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);
}

void AStagePortal::BeginPlay()
{
	Super::BeginPlay();

	if (TriggerBox)
	{
		TriggerBox->OnComponentBeginOverlap.AddDynamic(this, &AStagePortal::OnTriggerBeginOverlap);
	}

	UE_LOG(
		LogTemp,
		Warning,
		TEXT("StagePortal BeginPlay - %s | HellReturn=%s"),
		*GetName(),
		bIsHellReturnPortal ? TEXT("true") : TEXT("false")
	);

	if (AHeavenHellGameMode* HeavenHellGameMode = GetWorld()->GetAuthGameMode<AHeavenHellGameMode>())
	{
		if (bIsHellReturnPortal)
		{
			HeavenHellGameMode->RegisterHellReturnPortal(this);
			UE_LOG(LogTemp, Warning, TEXT("StagePortal BeginPlay - Registered as HellReturnPortal: %s"), *GetName());
		}
		else
		{
			HeavenHellGameMode->RegisterStagePortal(this);
			UE_LOG(LogTemp, Warning, TEXT("StagePortal BeginPlay - Registered as StagePortal: %s"), *GetName());
		}
	}
	else
	{
		UE_LOG(LogTemp, Error, TEXT("StagePortal BeginPlay - GameMode not found"));
	}

	BP_OnPortalLockChanged(bPortalUnlocked);
}

void AStagePortal::SetPortalUnlocked(bool bNewUnlocked)
{
	bPortalUnlocked = bNewUnlocked;

	if (!bPortalUnlocked)
	{
		bPortalAlreadyUsed = false;
	}

	BP_OnPortalLockChanged(bPortalUnlocked);
}

void AStagePortal::OnTriggerBeginOverlap(
	UPrimitiveComponent* OverlappedComponent,
	AActor* OtherActor,
	UPrimitiveComponent* OtherComp,
	int32 OtherBodyIndex,
	bool bFromSweep,
	const FHitResult& SweepResult
)
{
	APlayerCharacter* PlayerCharacter = Cast<APlayerCharacter>(OtherActor);
	if (!PlayerCharacter)
	{
		UE_LOG(LogTemp, Warning, TEXT("StagePortal - Overlap actor is not player"));
		return;
	}

	if (!bPortalUnlocked)
	{
		UE_LOG(LogTemp, Warning, TEXT("StagePortal - Portal is locked"));
		return;
	}

	if (bLockAfterUse && bPortalAlreadyUsed)
	{
		UE_LOG(LogTemp, Warning, TEXT("StagePortal - Portal already used"));
		return;
	}

	if (!DestinationPoint)
	{
		UE_LOG(LogTemp, Error, TEXT("StagePortal - DestinationPoint is NULL"));
		return;
	}

	AHeavenHellGameMode* HeavenHellGameMode = GetWorld()->GetAuthGameMode<AHeavenHellGameMode>();
	if (!HeavenHellGameMode)
	{
		UE_LOG(LogTemp, Error, TEXT("StagePortal - GameMode not found"));
		return;
	}

	UE_LOG(
		LogTemp,
		Warning,
		TEXT("StagePortal - Activated | Name=%s | HellReturn=%s | Destination=%s"),
		*GetName(),
		bIsHellReturnPortal ? TEXT("true") : TEXT("false"),
		*DestinationPoint->GetName()
	);

	if (bLockAfterUse)
	{
		bPortalAlreadyUsed = true;
	}

	if (bIsHellReturnPortal)
	{
		HeavenHellGameMode->HandleHellReturnPortalUsed(PlayerCharacter, DestinationPoint, this);
	}
	else
	{
		HeavenHellGameMode->HandleStagePortalUsed(PlayerCharacter, DestinationPoint, this);
	}
}