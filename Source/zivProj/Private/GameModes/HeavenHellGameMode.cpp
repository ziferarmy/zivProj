

#include "GameModes/HeavenHellGameMode.h"

#include "Engine/TargetPoint.h"
#include "Kismet/GameplayStatics.h"
#include "Engine/World.h"
#include "TimerManager.h"
#include "HUD/CharacterOverlay.h"
#include "Enemy/Enemy.h"
#include "Portal/StagePortal.h"
#include "Items/Soul.h"
#include "Character/PlayerCharacter.h"
#include "Blueprint/UserWidget.h"
#include "GameFramework/PlayerController.h"
#include "HUD/CharacterHUD.h"



DEFINE_LOG_CATEGORY_STATIC(LogHeavenHellGM, Log, All);

AHeavenHellGameMode::AHeavenHellGameMode()
{
	PrimaryActorTick.bCanEverTick = false;
}

void AHeavenHellGameMode::BeginPlay()
{
	Super::BeginPlay();

	UE_LOG(LogHeavenHellGM, Warning, TEXT("GM BeginPlay START"));

	CacheArenaSpawnPoints();
	CacheHellSpawnPoints();
	CacheTravelPoints();
	ResetHellState();

	APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0);

	if (!PC)
	{
		UE_LOG(LogHeavenHellGM, Error, TEXT("PlayerController NOT FOUND"));
		return;
	}

	UE_LOG(LogHeavenHellGM, Warning, TEXT("PlayerController FOUND"));

	if (!StartMenuWidgetClass)
	{
		UE_LOG(LogHeavenHellGM, Error, TEXT("StartMenuWidgetClass is NULL"));
		return;
	}

	UE_LOG(LogHeavenHellGM, Warning, TEXT("Creating Start Menu"));

	StartMenuWidget = CreateWidget<UUserWidget>(PC, StartMenuWidgetClass);

	if (!StartMenuWidget)
	{
		UE_LOG(LogHeavenHellGM, Error, TEXT("StartMenuWidget FAILED to create"));
		return;
	}

	UE_LOG(LogHeavenHellGM, Warning, TEXT("StartMenuWidget CREATED"));

	StartMenuWidget->AddToViewport();

	UE_LOG(LogHeavenHellGM, Warning, TEXT("StartMenuWidget ADDED TO VIEWPORT"));

	PC->bShowMouseCursor = true;

	FInputModeUIOnly InputMode;
	InputMode.SetWidgetToFocus(StartMenuWidget->TakeWidget());
	InputMode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);

	PC->SetInputMode(InputMode);

	UE_LOG(LogHeavenHellGM, Warning, TEXT("Mouse Cursor ENABLED"));
}


void AHeavenHellGameMode::StartWave(int32 NewStage)
{
	CurrentStage = FMath::Max(1, NewStage);
	
	SpawnedEnemiesThisWave = 0;
	
	ApplyStageSettings(CurrentStage);

	CurrentStageSouls = 0;
	TargetStageSouls = CalculateTargetSoulsForStage(CurrentStage);

	bStageCompleted = false;
	bIsInHell = false;
	AliveArenaEnemies = 0;

	// כמה אויבים כוללים בגל הזה
	TotalEnemiesToSpawnThisWave = TargetStageSouls; 
	SpawnedEnemiesThisWave = 0;

	UE_LOG(
		LogHeavenHellGM,
		Warning,
		TEXT("StartWave - Stage: %d | TargetSouls: %d | DesiredAliveEnemies: %d | TotalEnemiesToSpawnThisWave: %d"),
		CurrentStage,
		TargetStageSouls,
		DesiredAliveEnemies,
		TotalEnemiesToSpawnThisWave
	);

	BP_OnStageStarted(CurrentStage, TargetStageSouls);

	TryMaintainArenaPopulation();
}

void AHeavenHellGameMode::AddStageSouls(int32 Souls)
{
	CurrentStageSouls += Souls;
	
	if (APlayerCharacter* PlayerCharacter = Cast<APlayerCharacter>(UGameplayStatics::GetPlayerCharacter(this, 0)))
	{
		PlayerCharacter->UpdateSoulsHUD(CurrentStageSouls);
	}
	
	if (CurrentStageSouls >= TargetStageSouls)
	{
		CurrentStageSouls = TargetStageSouls;
		bStageCompleted = true;

		UnlockStagePortal();
	}
}

void AHeavenHellGameMode::NextStage()
{
	CurrentStage++;

	CurrentStageSouls = 0;

	// כל Stage נהיה קשה יותר
	TargetStageSouls += 5;
}

void AHeavenHellGameMode::NotifyArenaEnemyDied()
{
	if (bStageCompleted || bIsInHell)
	{
		return;
	}

	UE_LOG(LogHeavenHellGM, Warning, TEXT("Enemy died -> refill arena"));

	GetWorldTimerManager().SetTimer(
		ArenaRefillTimer,
		this,
		&AHeavenHellGameMode::TryMaintainArenaPopulation,
		0.4f,
		false
	);
}

void AHeavenHellGameMode::TryMaintainArenaPopulation()
{
	if (bStageCompleted || bIsInHell)
	{
		return;
	}

	if (!ArenaEnemyClass || ArenaSpawnPoints.Num() == 0)
	{
		return;
	}

	const int32 CurrentAlive = CountAliveArenaEnemies();
	AliveArenaEnemies = CurrentAlive;

	const int32 MissingEnemies = FMath::Max(0, DesiredAliveEnemies - CurrentAlive);

	UE_LOG(
		LogHeavenHellGM,
		Warning,
		TEXT("MaintainPopulation | Alive=%d | Desired=%d | Missing=%d"),
		CurrentAlive,
		DesiredAliveEnemies,
		MissingEnemies
	);

	if (MissingEnemies > 0)
	{
		SpawnArenaEnemies(MissingEnemies);
	}
}

int32 AHeavenHellGameMode::CalculateTargetSoulsForStage(int32 StageNumber) const
{
	const int32 SafeStage = FMath::Max(1, StageNumber);
	return BaseStageSoulTarget + ((SafeStage - 1) * SoulsIncreasePerStage);
}

void AHeavenHellGameMode::CacheArenaSpawnPoints()
{
	ArenaSpawnPoints.Empty();

	TArray<AActor*> FoundActors;
	UGameplayStatics::GetAllActorsOfClass(GetWorld(), ATargetPoint::StaticClass(), FoundActors);

	UE_LOG(LogHeavenHellGM, Warning, TEXT("CacheArenaSpawnPoints - Found TargetPoints total: %d"), FoundActors.Num());
	
	for (AActor* Actor : FoundActors)
	{
		ATargetPoint* TargetPoint = Cast<ATargetPoint>(Actor);
		if (!TargetPoint)
		{
			continue;
		}

		const bool bHasArenaSpawnTag = TargetPoint->ActorHasTag(FName("ArenaSpawn"));

		UE_LOG(
			LogHeavenHellGM,
			Warning,
			TEXT("TargetPoint: %s | Has ArenaSpawn Tag: %s"),
			*TargetPoint->GetName(),
			bHasArenaSpawnTag ? TEXT("YES") : TEXT("NO")
		);

		if (bHasArenaSpawnTag)
		{
			ArenaSpawnPoints.Add(TargetPoint);
		}
	}

UE_LOG(LogHeavenHellGM, Warning, TEXT("CacheArenaSpawnPoints - Final ArenaSpawnPoints count: %d"), ArenaSpawnPoints.Num());
}

int32 AHeavenHellGameMode::CountAliveArenaEnemies() const
{
	TArray<AActor*> FoundEnemies;
	UGameplayStatics::GetAllActorsOfClass(GetWorld(), AEnemy::StaticClass(), FoundEnemies);

	int32 AliveCount = 0;

	UE_LOG(LogHeavenHellGM, Warning, TEXT("CountAliveArenaEnemies - Found AEnemy total: %d"), FoundEnemies.Num());

	for (AActor* Actor : FoundEnemies)
	{
		if (!Actor)
		{
			continue;
		}

		const bool bManaged = Actor->ActorHasTag(FName("ArenaManagedEnemy"));
		const bool bDead = Actor->ActorHasTag(FName("Dead"));

		UE_LOG(
			LogHeavenHellGM,
			Warning,
			TEXT("Enemy: %s | Managed: %s | Dead: %s"),
			*Actor->GetName(),
			bManaged ? TEXT("YES") : TEXT("NO"),
			bDead ? TEXT("YES") : TEXT("NO")
		);

		if (!bManaged)
		{
			continue;
		}

		if (bDead)
		{
			continue;
		}

		AliveCount++;
	}

	UE_LOG(LogHeavenHellGM, Warning, TEXT("CountAliveArenaEnemies - Alive managed enemies: %d"), AliveCount);
	return AliveCount;
}

void AHeavenHellGameMode::SpawnArenaEnemies(int32 NumToSpawn)
{
	if (!ArenaEnemyClass || ArenaSpawnPoints.Num() == 0 || NumToSpawn <= 0)
	{
		return;
	}

	TArray<ATargetPoint*> AvailablePoints = ArenaSpawnPoints;

	for (int32 i = 0; i < AvailablePoints.Num(); i++)
	{
		const int32 SwapIndex = FMath::RandRange(i, AvailablePoints.Num() - 1);
		AvailablePoints.Swap(i, SwapIndex);
	}

	const int32 SpawnCount = FMath::Min(NumToSpawn, AvailablePoints.Num());

	for (int32 i = 0; i < SpawnCount; i++)
	{
		ATargetPoint* SpawnPoint = AvailablePoints[i];
		if (!SpawnPoint) continue;

		FActorSpawnParameters SpawnParams;
		SpawnParams.SpawnCollisionHandlingOverride =
			ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;

		AActor* SpawnedEnemy = GetWorld()->SpawnActor<AActor>(
			ArenaEnemyClass,
			SpawnPoint->GetActorLocation(),
			SpawnPoint->GetActorRotation(),
			SpawnParams
		);

		if (SpawnedEnemy)
		{
			SpawnedEnemy->Tags.AddUnique(FName("ArenaManagedEnemy"));
			SpawnedEnemiesThisWave++;

			UE_LOG(
				LogHeavenHellGM,
				Warning,
				TEXT("SpawnArenaEnemies | Spawned=%s | SpawnedEnemiesThisWave=%d / %d"),
				*SpawnedEnemy->GetName(),
				SpawnedEnemiesThisWave,
				TotalEnemiesToSpawnThisWave
			);

			BP_OnArenaEnemySpawned();
		}
	}
}

void AHeavenHellGameMode::RegisterStagePortal(AStagePortal* InStagePortal)
{
	if (!InStagePortal)
	{
		return;
	}

	StagePortalRef = InStagePortal;
}

void AHeavenHellGameMode::UnlockStagePortal()
{
	if (StagePortalRef)
	{
		StagePortalRef->SetPortalUnlocked(true);
		UE_LOG(LogTemp, Warning, TEXT("HeavenHellGameMode - Stage portal Open"));
	}
}

void AHeavenHellGameMode::CleanupArenaForStageTransition()
{
	TArray<AActor*> FoundEnemies;
	UGameplayStatics::GetAllActorsOfClass(GetWorld(), AEnemy::StaticClass(), FoundEnemies);

	for (AActor* Actor : FoundEnemies)
	{
		if (!Actor)
		{
			continue;
		}

		if (Actor->ActorHasTag(FName("ArenaManagedEnemy")))
		{
			Actor->Destroy();
		}
	}

	TArray<AActor*> FoundSouls;
	UGameplayStatics::GetAllActorsOfClass(GetWorld(), ASoul::StaticClass(), FoundSouls);

	for (AActor* Actor : FoundSouls)
	{
		if (Actor)
		{
			Actor->Destroy();
		}
	}
}

void AHeavenHellGameMode::ApplyStageSettings(int32 StageNumber)
{
	switch (StageNumber)
	{
	case 1:
		DesiredAliveEnemies = 5;
		break;

	case 2:
		DesiredAliveEnemies = 6;
		break;

	default:
		DesiredAliveEnemies = 7;
		break;
	}
}

void AHeavenHellGameMode::HandleStagePortalUsed(APlayerCharacter* PlayerCharacter, ATargetPoint* DestinationPoint, AStagePortal* UsedPortal)
{
	if (!PlayerCharacter || !DestinationPoint)
	{
		return;
	}

	if (!bStageCompleted || bIsInHell)
	{
		UE_LOG(LogTemp, Warning, TEXT("HandleStagePortalUsed - Portal used too early or invalid state"));
		return;
	}

	if (UsedPortal)
	{
		UsedPortal->SetPortalUnlocked(false);
	}

	CleanupArenaForStageTransition();

	PlayerCharacter->SetActorLocation(DestinationPoint->GetActorLocation());
	PlayerCharacter->SetActorRotation(DestinationPoint->GetActorRotation());

	const int32 NextStage = CurrentStage + 1;
	StartWave(NextStage);
}

void AHeavenHellGameMode::ResetHellState()
{
	bIsInHell = false;
	HellCurrentSouls = 0;
	HellTargetSouls = 0;

	if (HellReturnPortalRef)
	{
		HellReturnPortalRef->SetPortalUnlocked(false);
	}
}

ATargetPoint* AHeavenHellGameMode::FindTargetPointByTag(const FName& TagName) const
{
	TArray<AActor*> FoundActors;
	UGameplayStatics::GetAllActorsOfClass(GetWorld(), ATargetPoint::StaticClass(), FoundActors);

	for (AActor* Actor : FoundActors)
	{
		ATargetPoint* TargetPoint = Cast<ATargetPoint>(Actor);
		if (!TargetPoint)
		{
			continue;
		}

		if (TargetPoint->ActorHasTag(TagName))
		{
			return TargetPoint;
		}
	}

	return nullptr;
}

void AHeavenHellGameMode::CacheHellSpawnPoints()
{
	HellSpawnPoints.Empty();

	TArray<AActor*> FoundActors;
	UGameplayStatics::GetAllActorsOfClass(GetWorld(), ATargetPoint::StaticClass(), FoundActors);

	for (AActor* Actor : FoundActors)
	{
		ATargetPoint* TargetPoint = Cast<ATargetPoint>(Actor);
		if (!TargetPoint)
		{
			continue;
		}

		if (TargetPoint->ActorHasTag(FName("HellSpawn")))
		{
			HellSpawnPoints.Add(TargetPoint);
		}
	}
	UE_LOG(LogTemp, Warning, TEXT("CacheHellSpawnPoints - Found HellSpawnPoints: %d"), HellSpawnPoints.Num());
}

void AHeavenHellGameMode::CacheTravelPoints()
{
	HellStartPoint = FindTargetPointByTag(FName("HellStart"));
	ArenaReturnPoint = FindTargetPointByTag(FName("ArenaReturn"));
}

void AHeavenHellGameMode::RegisterHellReturnPortal(AStagePortal* InPortal)
{
	if (!InPortal)
	{
		return;
	}

	HellReturnPortalRef = InPortal;
}

void AHeavenHellGameMode::AddHellSouls(int32 SoulAmount)
{
	if (!bIsInHell || SoulAmount <= 0)
	{
		return;
	}

	HellCurrentSouls += SoulAmount;

	if (HellCurrentSouls >= HellTargetSouls)
	{
		HellCurrentSouls = HellTargetSouls;
		UnlockHellReturnPortal();
	}
}

void AHeavenHellGameMode::UnlockHellReturnPortal()
{
	if (HellReturnPortalRef)
	{
		HellReturnPortalRef->SetPortalUnlocked(true);
		UE_LOG(LogTemp, Warning, TEXT("HeavenHellGameMode - Hell return portal unlocked"));
	}
	else
	{
		UE_LOG(LogTemp, Error, TEXT("UnlockHellReturnPortal - HellReturnPortalRef is NULL"));
	}
}

bool AHeavenHellGameMode::HandlePlayerDeath(APlayerCharacter* PlayerCharacter)
{
	if (!PlayerCharacter)
	{
		UE_LOG(LogTemp, Error, TEXT("HandlePlayerDeath - PlayerCharacter is NULL"));
		return false;
	}

	// אם השחקן כבר בגיהנום ומת שם - לא מצילים אותו
	if (bIsInHell)
	{
		UE_LOG(LogTemp, Warning, TEXT("HandlePlayerDeath - Player died in Hell -> GAME OVER"));

		APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0);

		if (PC && GameOverWidgetClass)
		{
			GameOverWidget = CreateWidget<UUserWidget>(PC, GameOverWidgetClass);

			if (GameOverWidget)
			{
				GameOverWidget->AddToViewport();

				PC->SetShowMouseCursor(true);

				FInputModeUIOnly InputMode;
				InputMode.SetWidgetToFocus(GameOverWidget->TakeWidget());
				PC->SetInputMode(InputMode);
			}
		}

		return true;
	}

	// אם השלב כבר הושלם, לא שולחים לגיהנום
	if (bStageCompleted)
	{
		UE_LOG(LogTemp, Warning, TEXT("HandlePlayerDeath - Stage already completed, not sending to Hell"));
		return false;
	}

	const int32 MissingSouls = FMath::Max(0, TargetStageSouls - CurrentStageSouls);

	// אם משום מה לא חסר כלום - אין מה לעשות
	if (MissingSouls <= 0)
	{
		UE_LOG(LogTemp, Warning, TEXT("HandlePlayerDeath - MissingSouls <= 0, not sending to Hell"));
		return false;
	}

	if (!HellStartPoint)
	{
		UE_LOG(LogTemp, Error, TEXT("HandlePlayerDeath - HellStartPoint is NULL"));
		return false;
	}

	bIsInHell = true;
	HellCurrentSouls = 0;
	HellTargetSouls = MissingSouls;

	UE_LOG(
		LogTemp,
		Warning,
		TEXT("HandlePlayerDeath - Sending player to Hell | CurrentStageSouls: %d | TargetStageSouls: %d | HellTargetSouls: %d"),
		CurrentStageSouls,
		TargetStageSouls,
		HellTargetSouls
	);

	// ליתר ביטחון - סוגרים פורטלים
	if (StagePortalRef)
	{
		StagePortalRef->SetPortalUnlocked(false);
	}

	if (HellReturnPortalRef)
	{
		HellReturnPortalRef->SetPortalUnlocked(false);
	}

	// מנקים את זירת הארנה
	CleanupArenaForStageTransition();

	// מעבירים את השחקן לגיהנום ומחזירים לו חיים
	PlayerCharacter->PrepareForHellTransition(HellStartPoint->GetActorLocation(),HellStartPoint->GetActorRotation());
	
	// מפעילים מיד את גלי הגיהנום
	TryMaintainHellPopulation();

	UE_LOG(LogTemp, Warning, TEXT("HandlePlayerDeath - Hell wave started"));
	
	return true;
}


void AHeavenHellGameMode::CleanupHellForReturn()
{
	TArray<AActor*> FoundEnemies;
	UGameplayStatics::GetAllActorsOfClass(GetWorld(), AEnemy::StaticClass(), FoundEnemies);

	for (AActor* Actor : FoundEnemies)
	{
		if (!Actor)
		{
			continue;
		}

		if (Actor->ActorHasTag(FName("HellManagedEnemy")))
		{
			Actor->Destroy();
		}
	}

	TArray<AActor*> FoundSouls;
	UGameplayStatics::GetAllActorsOfClass(GetWorld(), ASoul::StaticClass(), FoundSouls);

	for (AActor* Actor : FoundSouls)
	{
		if (Actor)
		{
			Actor->Destroy();
		}
	}
}

void AHeavenHellGameMode::HandleHellReturnPortalUsed(APlayerCharacter* PlayerCharacter, ATargetPoint* DestinationPoint, AStagePortal* UsedPortal)
{
	if (!PlayerCharacter)
	{
		UE_LOG(LogTemp, Error, TEXT("HandleHellReturnPortalUsed - PlayerCharacter is NULL"));
		return;
	}

	if (!DestinationPoint)
	{
		UE_LOG(LogTemp, Error, TEXT("HandleHellReturnPortalUsed - DestinationPoint is NULL"));
		return;
	}

	if (!bIsInHell)
	{
		UE_LOG(LogTemp, Warning, TEXT("HandleHellReturnPortalUsed - Not currently in Hell"));
		return;
	}

	if (HellCurrentSouls < HellTargetSouls)
	{
		UE_LOG(LogTemp, Warning, TEXT("HandleHellReturnPortalUsed - Hell objective not completed yet"));
		return;
	}

	if (UsedPortal)
	{
		UsedPortal->SetPortalUnlocked(false);
	}

	CleanupHellForReturn();

	PlayerCharacter->PrepareForHellTransition(DestinationPoint->GetActorLocation(),DestinationPoint->GetActorRotation());

	bIsInHell = false;
	HellCurrentSouls = 0;
	HellTargetSouls = 0;

	PlayerCharacter->UpdateSoulsHUD(CurrentStageSouls);

	UE_LOG(
		LogTemp,
		Warning,
		TEXT("HandleHellReturnPortalUsed - Returned to Arena | CurrentStage=%d | CurrentStageSouls=%d / %d"),
		CurrentStage,
		CurrentStageSouls,
		TargetStageSouls
	);

	TryMaintainArenaPopulation();
}

int32 AHeavenHellGameMode::CountAliveHellEnemies() const
{
	TArray<AActor*> FoundEnemies;
	UGameplayStatics::GetAllActorsOfClass(GetWorld(), AEnemy::StaticClass(), FoundEnemies);

	int32 AliveCount = 0;

	for (AActor* Actor : FoundEnemies)
	{
		if (!Actor)
		{
			continue;
		}

		if (!Actor->ActorHasTag(FName("HellManagedEnemy")))
		{
			continue;
		}

		if (Actor->ActorHasTag(FName("Dead")))
		{
			continue;
		}

		AliveCount++;
	}

	return AliveCount;
}

void AHeavenHellGameMode::SpawnHellEnemies(int32 NumToSpawn)
{
	if (HellSpawnPoints.Num() == 0 || NumToSpawn <= 0)
	{
		UE_LOG(LogTemp, Warning, TEXT("SpawnHellEnemies - no spawn points or invalid count"));
		return;
	}

	TArray<FEnemySpawnRule> AllowedRules = GetAllowedRules(EEnemyRealm::EES_Hell);
	if (AllowedRules.Num() == 0)
	{
		UE_LOG(LogTemp, Warning, TEXT("SpawnHellEnemies - no allowed hell rules for Stage=%d Wave=%d"),
			CurrentStage, CurrentWave);
		return;
	}

	for (int32 i = 0; i < NumToSpawn; i++)
	{
		const FEnemySpawnRule& Rule = AllowedRules[i % AllowedRules.Num()];
		ATargetPoint* SpawnPoint = HellSpawnPoints[i % HellSpawnPoints.Num()];

		if (!SpawnPoint) continue;

		SpawnEnemyFromRule(
			Rule,
			SpawnPoint->GetActorLocation(),
			SpawnPoint->GetActorRotation()
		);
	}
}

void AHeavenHellGameMode::TryMaintainHellPopulation()
{
	UE_LOG(
		LogTemp,
		Warning,
		TEXT("TryMaintainHellPopulation - bIsInHell=%s | HellEnemyClass=%s | HellSpawnPoints=%d"),
		bIsInHell ? TEXT("true") : TEXT("false"),
		HellEnemyClass ? TEXT("VALID") : TEXT("NULL"),
		HellSpawnPoints.Num()
	);
	if (!bIsInHell)
	{
		return;
	}

	if (!HellEnemyClass || HellSpawnPoints.Num() == 0)
	{
		UE_LOG(LogTemp, Warning, TEXT("TryMaintainHellPopulation - Missing Hell setup"));
		return;
	}

	// אם יעד הגיהנום כבר הושלם - לא מזמנים עוד
	if (HellCurrentSouls >= HellTargetSouls)
	{
		return;
	}

	const int32 CurrentAlive = CountAliveHellEnemies();
	const int32 MissingEnemies = FMath::Max(0, HellDesiredAliveEnemies - CurrentAlive);

	UE_LOG(
		LogTemp,
		Warning,
		TEXT("TryMaintainHellPopulation - CurrentAlive=%d | Desired=%d | Missing=%d"),
		CurrentAlive,
		HellDesiredAliveEnemies,
		MissingEnemies
	);

	if (MissingEnemies > 0)
	{
		SpawnHellEnemies(MissingEnemies);
	}
}

void AHeavenHellGameMode::NotifyHellEnemyDied()
{
	if (!bIsInHell)
	{
		return;
	}

	GetWorldTimerManager().ClearTimer(HellRefillTimer);
	GetWorldTimerManager().SetTimer(
		HellRefillTimer,
		this,
		&AHeavenHellGameMode::TryMaintainHellPopulation,
		0.08f,
		false
	);
}


void AHeavenHellGameMode::StartGame()
{
	UE_LOG(LogHeavenHellGM, Warning, TEXT("StartGame FUNCTION CALLED"));
	APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0);

	if (!PC)
	{
		UE_LOG(LogHeavenHellGM, Error, TEXT("StartGame - PlayerController NULL"));
		return;
	}
		

	if (StartMenuWidget)
	{
		UE_LOG(LogHeavenHellGM, Warning, TEXT("Removing Start Menu"));
		
		StartMenuWidget->RemoveFromParent();
		StartMenuWidget = nullptr;
	}
	else
	{
		UE_LOG(LogHeavenHellGM, Warning, TEXT("StartMenuWidget already NULL"));
	}

	PC->SetShowMouseCursor(false);

	FInputModeGameOnly InputMode;
	PC->SetInputMode(InputMode);
	UE_LOG(LogHeavenHellGM, Warning, TEXT("InputMode GAME ONLY"));

	StartWave(StartingStage);

	UE_LOG(LogHeavenHellGM, Warning, TEXT("StartWave CALLED"));
}

bool AHeavenHellGameMode::IsRuleAllowed(const FEnemySpawnRule& Rule, EEnemyRealm RealmToSpawn) const
{
	if (!Rule.EnemyClass)
	{
		return false;
	}

	if (Rule.Realm != RealmToSpawn)
	{
		return false;
	}

	if (CurrentStage < Rule.MinStage || CurrentStage > Rule.MaxStage)
	{
		return false;
	}

	if (CurrentWave < Rule.MinWave || CurrentWave > Rule.MaxWave)
	{
		return false;
	}

	// ספירת אויבים חיים מאותו קלאס
	TArray<AActor*> FoundActors;
	UGameplayStatics::GetAllActorsOfClass(GetWorld(), Rule.EnemyClass, FoundActors);

	int32 AliveCount = 0;
	for (AActor* Actor : FoundActors)
	{
		if (!Actor) continue;
		if (Actor->ActorHasTag(FName("Dead"))) continue;
		AliveCount++;
	}

	return AliveCount < Rule.MaxAliveFromThisRule;
}


TArray<FEnemySpawnRule> AHeavenHellGameMode::GetAllowedRules(EEnemyRealm RealmToSpawn) const
{
	TArray<FEnemySpawnRule> AllowedRules;

	for (const FEnemySpawnRule& Rule : EnemySpawnRules)
	{
		if (IsRuleAllowed(Rule, RealmToSpawn))
		{
			AllowedRules.Add(Rule);
		}
	}

	return AllowedRules;
}

void AHeavenHellGameMode::SpawnEnemyFromRule(
	const FEnemySpawnRule& Rule,
	const FVector& SpawnLocation,
	const FRotator& SpawnRotation)
{
	if (!Rule.EnemyClass) return;

	FActorSpawnParameters SpawnParams;
	SpawnParams.SpawnCollisionHandlingOverride =
		ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;

	AEnemy* SpawnedEnemy = GetWorld()->SpawnActor<AEnemy>(
		Rule.EnemyClass,
		SpawnLocation,
		SpawnRotation,
		SpawnParams
	);

	if (!SpawnedEnemy) return;

	SpawnedEnemy->EnemyRealm = Rule.Realm;

	if (Rule.Realm == EEnemyRealm::EES_Arena)
	{
		SpawnedEnemy->Tags.AddUnique(FName("ArenaManagedEnemy"));

		if (Rule.bStartInCombat)
		{
			if (APawn* PlayerPawn = UGameplayStatics::GetPlayerPawn(this, 0))
			{
				SpawnedEnemy->ActivateArenaEnemy(PlayerPawn);
			}
		}
	}
	else
	{
		SpawnedEnemy->Tags.AddUnique(FName("HellManagedEnemy"));
	}
}