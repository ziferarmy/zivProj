#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "Blueprint/UserWidget.h"
#include "Character/CharacterTypes.h"
#include "HeavenHellGameMode.generated.h"

class ATargetPoint;
class AActor;
class AStagePortal;
class APlayerCharacter;

USTRUCT(BlueprintType)
struct FEnemySpawnRule
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Spawn")
	TSubclassOf<class AEnemy> EnemyClass;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Spawn")
	EEnemyRealm Realm = EEnemyRealm::EES_Arena;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Spawn")
	int32 MinStage = 1;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Spawn")
	int32 MaxStage = 999;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Spawn")
	int32 MinWave = 1;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Spawn")
	int32 MaxWave = 999;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Spawn")
	int32 MaxAliveFromThisRule = 1;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Spawn")
	bool bStartInCombat = false;
};

UCLASS()
class ZIVPROJ_API AHeavenHellGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	AHeavenHellGameMode();

protected:
	virtual void BeginPlay() override;

public:
	/** =========================
	 *  Stage / Arena
	 *  ========================= */
	UFUNCTION(BlueprintCallable, Category = "Stage")
	void StartWave(int32 NewStage);

	UFUNCTION(BlueprintCallable, Category = "Stage")
	void AddStageSouls(int32 SoulAmount);

	UFUNCTION(BlueprintCallable, Category = "Arena")
	void NotifyArenaEnemyDied();

	UFUNCTION(BlueprintCallable, Category = "Arena")
	void TryMaintainArenaPopulation();
	
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Runtime")
	int32 SpawnedEnemiesThisWave = 0;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Runtime")
	int32 TotalEnemiesToSpawnThisWave = 0;
	
	UPROPERTY()
	TArray<AEnemy*> ArenaEnemies;
	/** =========================
	 *  Hell
	 *  ========================= */
	UFUNCTION(BlueprintCallable, Category = "Hell")
	void TryMaintainHellPopulation();

	UFUNCTION(BlueprintCallable, Category = "Hell")
	void NotifyHellEnemyDied();

	UFUNCTION(BlueprintCallable, Category = "Hell")
	void HandleHellReturnPortalUsed(APlayerCharacter* PlayerCharacter, ATargetPoint* DestinationPoint, AStagePortal* UsedPortal);
	
	UFUNCTION(BlueprintCallable, Category = "Hell")
	void AddHellSouls(int32 SoulAmount);

	UFUNCTION(BlueprintCallable, Category = "Hell")
	void RegisterHellReturnPortal(AStagePortal* InPortal);
	
	UFUNCTION(BlueprintPure, Category = "Hell")
	int32 GetHellCurrentSouls() const { return HellCurrentSouls; }

	UFUNCTION(BlueprintPure, Category = "Hell")
	int32 GetHellTargetSouls() const { return HellTargetSouls; }

	UFUNCTION(BlueprintPure, Category = "Hell")
	ATargetPoint* GetHellStartPoint() const { return HellStartPoint; }

	UFUNCTION(BlueprintPure, Category = "Hell")
	ATargetPoint* GetArenaReturnPoint() const { return ArenaReturnPoint; }

	UFUNCTION(BlueprintCallable, Category = "Hell")
	bool HandlePlayerDeath(APlayerCharacter* PlayerCharacter);
	
	/** =========================
	 *  Portal / Transition
	 *  ========================= */
	UFUNCTION(BlueprintCallable, Category = "Portal")
	void RegisterStagePortal(AStagePortal* InStagePortal);

	UFUNCTION(BlueprintCallable, Category = "Portal")
	void HandleStagePortalUsed(APlayerCharacter* PlayerCharacter, ATargetPoint* DestinationPoint, AStagePortal* UsedPortal);

	/** =========================
	 *  Getters
	 *  ========================= */
	UFUNCTION(BlueprintPure, Category = "Stage")
	int32 GetCurrentStage() const { return CurrentStage; }

	UFUNCTION(BlueprintPure, Category = "Stage")
	int32 GetCurrentStageSouls() const { return CurrentStageSouls; }

	UFUNCTION(BlueprintPure, Category = "Stage")
	int32 GetTargetStageSouls() const { return TargetStageSouls; }

	UFUNCTION(BlueprintPure, Category = "Stage")
	bool IsStageCompleted() const { return bStageCompleted; }

	UFUNCTION(BlueprintPure, Category = "Arena")
	int32 GetAliveArenaEnemies() const { return AliveArenaEnemies; }

	UFUNCTION(BlueprintPure, Category = "Hell")
	bool IsInHell() const { return bIsInHell; }
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Spawn Rules")
	TArray<FEnemySpawnRule> EnemySpawnRules;
	
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Runtime")
	int32 CurrentWave = 1;
	int32 TargetWaveSouls;
	int32 CurrentWaveSouls;
protected:
	/** =========================
	 *  Stage setup
	 *  ========================= */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Stage")
	int32 StartingStage = 1;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Stage")
	int32 BaseStageSoulTarget = 5;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Stage")
	int32 SoulsIncreasePerStage = 5;

	/** =========================
	 *  Arena setup
	 *  ========================= */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Arena")
	int32 DesiredAliveEnemies = 5;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Arena")
	TSubclassOf<AActor> ArenaEnemyClass;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Arena")
	TArray<ATargetPoint*> ArenaSpawnPoints;

	/** =========================
	 *  Hell setup
	 *  ========================= */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Hell")
	int32 HellDesiredAliveEnemies = 5;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Hell")
	TSubclassOf<AActor> HellEnemyClass;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Hell")
	TArray<ATargetPoint*> HellSpawnPoints;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Hell")
	TObjectPtr<ATargetPoint> HellStartPoint;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Hell")
	TObjectPtr<ATargetPoint> ArenaReturnPoint;

	/** =========================
	 *  Runtime - Stage
	 *  ========================= */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Runtime")
	int32 CurrentStage = 1;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Runtime")
	int32 CurrentStageSouls = 0;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Runtime")
	int32 TargetStageSouls = 5;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Runtime")
	bool bStageCompleted = false;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Runtime")
	int32 AliveArenaEnemies = 0;
	
	void NextStage();
	/** =========================
	 *  Runtime - Hell
	 *  ========================= */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Runtime")
	bool bIsInHell = false;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Runtime")
	int32 HellCurrentSouls = 0;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Runtime")
	int32 HellTargetSouls = 0;
	
	// Game Over UI
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="UI")
	TSubclassOf<UUserWidget> GameOverWidgetClass;

	UPROPERTY()
	UUserWidget* GameOverWidget;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "UI")
	TSubclassOf<class UUserWidget> StartMenuWidgetClass;

	UUserWidget* StartMenuWidget;
	
	UFUNCTION(BlueprintCallable)
	void StartGame();
	bool IsRuleAllowed(const FEnemySpawnRule& Rule, EEnemyRealm RealmToSpawn) const;
	TArray<FEnemySpawnRule> GetAllowedRules(EEnemyRealm RealmToSpawn) const;
	void SpawnEnemyFromRule(const FEnemySpawnRule& Rule, const FVector& SpawnLocation, const FRotator& SpawnRotation);

	/** =========================
	 *  Portal refs
	 *  ========================= */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Portal", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<AStagePortal> StagePortalRef;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Portal", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<AStagePortal> HellReturnPortalRef;

	/** =========================
	 *  Blueprint hooks
	 *  ========================= */
	UFUNCTION(BlueprintImplementableEvent, Category = "GameMode Events")
	void BP_OnStageStarted(int32 StageNumber, int32 SoulTarget);

	UFUNCTION(BlueprintImplementableEvent, Category = "GameMode Events")
	void BP_OnStageCompleted(int32 StageNumber);

	UFUNCTION(BlueprintImplementableEvent, Category = "GameMode Events")
	void BP_OnArenaEnemySpawned();
	
	FTimerHandle HellRefillTimer;
private:
	/** Stage helpers */
	int32 CalculateTargetSoulsForStage(int32 StageNumber) const;
	void ApplyStageSettings(int32 StageNumber);

	/** Arena helpers */
	void CacheArenaSpawnPoints();
	int32 CountAliveArenaEnemies() const;
	void SpawnArenaEnemies(int32 NumToSpawn);
	void CleanupArenaForStageTransition();

	/** Hell helpers */
	void ResetHellState();
	void CacheHellSpawnPoints();
	void CacheTravelPoints();
	ATargetPoint* FindTargetPointByTag(const FName& TagName) const;
	void UnlockHellReturnPortal();

	/** Stage portal helpers */
	void UnlockStagePortal();

private:
	FTimerHandle ArenaRefillTimer;
	void CleanupHellForReturn();
	int32 CountAliveHellEnemies() const;
	void SpawnHellEnemies(int32 NumToSpawn);
};