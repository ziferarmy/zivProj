// Enemy.h

#pragma once

#include "CoreMinimal.h"
#include "Character/BaseCharacter.h"
#include "Character/CharacterTypes.h"
#include "Enemy.generated.h"

class AAIController;
class UHealthBarComponent;
class UPawnSensingComponent;
class AWeapon;

UCLASS()
class ZIVPROJ_API AEnemy : public ABaseCharacter
{
	GENERATED_BODY()

public:
	AEnemy();

	virtual void Tick(float DeltaTime) override;
	virtual void BeginPlay() override;
	virtual void Destroyed() override;
	void FindPatrolPath();
	// Hit interface (מגיע דרך ABaseCharacter -> IHitInterface)
	virtual void GetHit_Implementation(const FVector& ImpactPoint, AActor* Hitter) override;

	// Damage
	virtual float TakeDamage(
		float DamageAmount,
		struct FDamageEvent const& DamageEvent,
		class AController* EventInstigator,
		AActor* DamageCauser) override;
	
	UFUNCTION(BlueprintCallable)
	void ActivateArenaEnemy(APawn* PlayerPawn);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Spawn")
	EEnemyRealm EnemyRealm = EEnemyRealm::EES_Arena;
	
protected:
	// Combat overrides
	virtual void Attack() override;
	virtual bool CanAttack() override;
	virtual void AttackEnd() override;
	virtual void Die() override;
	void SpawnSoul();

	virtual void HandleDamage(float DamageAmount) override;
	
	
private:
	/** =========================
	 *  AI / State
	 *  ========================= */
	UPROPERTY(BlueprintReadOnly, meta=(AllowPrivateAccess="true"))
	EEnemyState EnemyState = EEnemyState::EES_Patrolling;

	UPROPERTY()
	AAIController* EnemyController = nullptr;

	/** =========================
	 *  Patrol
	 *  ========================= */
	UPROPERTY(EditInstanceOnly, Category="AI Navigation")
	AActor* PatrolTarget = nullptr;

	UPROPERTY(EditInstanceOnly, Category="AI Navigation")
	TArray<AActor*> PatrolTargets;

	UPROPERTY(EditAnywhere, Category="AI Navigation")
	double PatrolRadius = 200.0;

	UPROPERTY(EditAnywhere, Category="AI Navigation")
	float PatrolWaitMin = 3.f;

	UPROPERTY(EditAnywhere, Category="AI Navigation")
	float PatrolWaitMax = 4.f;

	UPROPERTY(EditAnywhere, Category="AI Navigation")
	float PatrolAcceptanceRadius = 75.f;

	FTimerHandle PatrolTimer;
	void PatrolTimerFinished();
	void ClearPatrolTimer();

	void CheckPatrolTarget();
	AActor* ChoosePatrolTarget();

	/** =========================
	 *  Combat / Chase
	 *  ========================= */
	UPROPERTY(EditAnywhere, Category="Combat")
	double CombatRadius = 1000.0;

	UPROPERTY(EditAnywhere, Category="Combat")
	double AttackRadius = 200.0;

	// בופר קטן כדי שלא יהיה “ריקוד” בין ריצה להתקפה
	UPROPERTY(EditAnywhere, Category="Combat")
	double AttackRadiusBuffer = 50.0;

	UPROPERTY(EditAnywhere, Category="Combat")
	float PatrollingSpeed = 125.f;

	UPROPERTY(EditAnywhere, Category="Combat")
	float ChasingSpeed = 300.f;
	
	UPROPERTY(EditAnywhere, Category="Combat")
	float AcceptanceRadius = 50.f;

	UPROPERTY(EditAnywhere, Category="AI Navigation")
	float ChaseAcceptanceRadius = 10.f;

	void CheckCombatTarget();

	bool InTargetRange(AActor* Target, double Radius) const;

	bool IsOutsideCombatRadius() const;
	bool IsOutsideAttackRadius() const;
	bool IsInsideAttackRadius() const;

	bool IsChasing() const;
	bool IsAttacking() const;
	bool IsEngaged() const;
	bool IsDead() const;

	void LoseInterest();
	void StartPatrolling();
	void ChaseTarget();

	/** =========================
	 *  Attack Timer
	 *  ========================= */
	UPROPERTY(EditAnywhere, Category="Combat")
	float AttackMin = 0.5f;

	UPROPERTY(EditAnywhere, Category="Combat")
	float AttackMax = 1.f;

	FTimerHandle AttackTimer;
	void StartAttackTimer();
	void ClearAttackTimer();

	/** =========================
	 *  Sensing
	 *  ========================= */
	UPROPERTY(VisibleAnywhere, Category="AI")
	UPawnSensingComponent* PawnSensing;

	UFUNCTION()
	void PawnSeen(APawn* SeenPawn);

	/** =========================
	 *  UI / Health
	 *  ========================= */
	UPROPERTY(VisibleAnywhere)
	UHealthBarComponent* HealthBarWidget;

	void ShowHealthBar();
	void HideHealthBar();

	/** =========================
	 *  Weapon
	 *  ========================= */
	UPROPERTY(EditAnywhere, Category="Combat")
	TSubclassOf<AWeapon> WeaponClass;

	void SpawnDefaultWeapon();

	/** =========================
	 *  Movement helper
	 *  ========================= */
	void InitializeEnemy();
	void MoveToTarget(AActor* Target, float InAcceptanceRadius);

	/** =========================
	 *  Montage helper
	 *  ========================= */
	void StopAttackMontage();
	
	
	UPROPERTY(EditAnywhere, Category = Combat)
	TSubclassOf<class ASoul> SoulClass;
	
	bool bDeathHandled = false;
};