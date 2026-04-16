// Enemy.cpp

#include "Enemy/Enemy.h"

#include "AIController.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/CharacterMovementComponent.h"

#include "Perception/PawnSensingComponent.h"
#include "Navigation/PathFollowingComponent.h"

#include "GameModes/HeavenHellGameMode.h"

#include "Components/AttributeComponent.h"
#include "HUD/HealthBarComponent.h"
#include "Items/Soul.h"
#include "Items/Weapons/Weapon.h"
#include "Items/PatrolPath.h"
#include "Kismet/GameplayStatics.h"
#include "GameModes/HeavenHellGameMode.h"

AEnemy::AEnemy()
{
	PrimaryActorTick.bCanEverTick = true;

	// Mesh collisions
	GetMesh()->SetCollisionObjectType(ECC_WorldDynamic);
	GetMesh()->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
	GetMesh()->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);
	GetMesh()->SetGenerateOverlapEvents(true);

	// Health bar widget
	HealthBarWidget = CreateDefaultSubobject<UHealthBarComponent>(TEXT("HealthBar"));
	HealthBarWidget->SetupAttachment(GetRootComponent());

	// Movement settings
	GetCharacterMovement()->bOrientRotationToMovement = true;
	bUseControllerRotationPitch = false;
	bUseControllerRotationYaw = false;
	bUseControllerRotationRoll = false;

	// Pawn sensing
	PawnSensing = CreateDefaultSubobject<UPawnSensingComponent>(TEXT("PawnSensing"));
	PawnSensing->SightRadius = 4000.f;
	PawnSensing->SetPeripheralVisionAngle(45.f);
}

void AEnemy::BeginPlay()
{
	Super::BeginPlay();

	if (PawnSensing)
	{
		PawnSensing->OnSeePawn.AddDynamic(this, &AEnemy::PawnSeen);
	}

	EnemyController = Cast<AAIController>(GetController());
	HideHealthBar();
	SpawnDefaultWeapon();
	Tags.Add(FName("Enemy"));
	
	FindPatrolPath();
	PatrolTarget = ChoosePatrolTarget();

	if (PatrolTarget)
	{
		StartPatrolling();
	}
	else
	{
		EnemyState = EEnemyState::EES_Patrolling; 
	}
	UE_LOG(LogTemp, Warning, TEXT("PatrolPoints: %d"), PatrolTargets.Num());
}

void AEnemy::FindPatrolPath()
{
	TArray<AActor*> FoundActors;
	PatrolTargets.Empty();

	UGameplayStatics::GetAllActorsOfClass(
		GetWorld(),
		APatrolPath::StaticClass(),
		FoundActors
	);

	const FName DesiredArea =
		(EnemyRealm == EEnemyRealm::EES_Hell) ? FName("Hell") : FName("Arena");

	for (AActor* Actor : FoundActors)
	{
		APatrolPath* Path = Cast<APatrolPath>(Actor);

		if (Path && Path->PatrolArea == DesiredArea)
		{
			PatrolTargets = Path->PatrolPoints;

			UE_LOG(LogTemp, Warning,
				TEXT("Enemy %s found %d patrol points for %s"),
				*GetName(),
				PatrolTargets.Num(),
				*DesiredArea.ToString());

			break;
		}
	}
}


void AEnemy::InitializeEnemy()
{
	EnemyController = Cast<AAIController>(GetController());
	HideHealthBar();

	// התחלת פטרול אם הוגדר יעד
	if (PatrolTarget)
	{
		StartPatrolling();
	}
	else
	{
		EnemyState = EEnemyState::EES_Patrolling;
	}

	SpawnDefaultWeapon();
}

void AEnemy::SpawnDefaultWeapon()
{
	UWorld* World = GetWorld();
	if (World && WeaponClass)
	{
		AWeapon* DefaultWeapon = World->SpawnActor<AWeapon>(WeaponClass);
		if (DefaultWeapon)
		{
			// שים לב: אצלך הפונקציה היא AttachToSocket עם Owner/Instigator
			DefaultWeapon->AttachToSocket(GetMesh(), FName("RightHandSocket"), this, this);
			EquippedWeapon = DefaultWeapon;
		}
	}
}

void AEnemy::Destroyed()
{
	Super::Destroyed();

	if (EquippedWeapon)
	{
		EquippedWeapon->Destroy();
		EquippedWeapon = nullptr;
	}
}

void AEnemy::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (IsDead()) return;

	if (CombatTarget && !CombatTarget->ActorHasTag(FName("Dead")))
	{
		CheckCombatTarget();
	}
	else
	{
		CheckPatrolTarget();
	}
}

/** =========================
 *  Hit / Damage
 *  ========================= */
void AEnemy::GetHit_Implementation(const FVector& ImpactPoint, AActor* Hitter)
{
	Super::GetHit_Implementation(ImpactPoint, Hitter);

	if (IsDead()) return;

	if (APawn* HitterPawn = Cast<APawn>(Hitter))
	{
		CombatTarget = HitterPawn;
	}

	ShowHealthBar();
	ClearPatrolTimer();
	ClearAttackTimer();

	if (EnemyController)
	{
		EnemyController->StopMovement();
	}

	SetWeaponCollisionEnabled(ECollisionEnabled::NoCollision);
	StopAttackMontage();

	EnemyState = EEnemyState::EES_NoState;
	CheckCombatTarget();
}

float AEnemy::TakeDamage(float DamageAmount, FDamageEvent const& DamageEvent, AController* EventInstigator, AActor* DamageCauser)
{
	if (IsDead() || bDeathHandled)
	{
		return 0.f;
	}
	HandleDamage(DamageAmount);

	if (IsDead()) return DamageAmount;

	APawn* InstigatorPawn = nullptr;

	// עדיפות 1: דרך ה-EventInstigator
	if (EventInstigator)
	{
		InstigatorPawn = EventInstigator->GetPawn();
	}

	// גיבוי: אם אין EventInstigator, קח את הבעלים של מי שגרם לנזק (למשל חרב)
	if (!InstigatorPawn && DamageCauser)
	{
		InstigatorPawn = Cast<APawn>(DamageCauser->GetOwner());
	}

	if (InstigatorPawn)
	{
		CombatTarget = InstigatorPawn;

		ShowHealthBar();
		ClearPatrolTimer();
		ClearAttackTimer();

		if (EnemyController)
		{
			EnemyController->StopMovement();
		}

		EnemyState = EEnemyState::EES_NoState;
		CheckCombatTarget();
	}

	return DamageAmount;
}

/** =========================
 *  Death
 *  ========================= */
void AEnemy::Die()
{
	if (bDeathHandled)
	{
		return;
	}
	bDeathHandled = true;

	Super::Die();
	EnemyState = EEnemyState::EES_Dead;

	ClearAttackTimer();
	ClearPatrolTimer();

	HideHealthBar();
	DisableCapsule();
	SetLifeSpan(8.f);

	GetCharacterMovement()->bOrientRotationToMovement = false;
	SetWeaponCollisionEnabled(ECollisionEnabled::NoCollision);
	SpawnSoul();

	if (AHeavenHellGameMode* HeavenHellGameMode = GetWorld()->GetAuthGameMode<AHeavenHellGameMode>())
	{
		if (EnemyRealm == EEnemyRealm::EES_Hell)
		{
			HeavenHellGameMode->NotifyHellEnemyDied();
		}
		else
		{
			HeavenHellGameMode->NotifyArenaEnemyDied();
		}
	}
}

void AEnemy::SpawnSoul()
{
	UWorld* World = GetWorld();
	if (World && SoulClass && Attributes)
	{
		ASoul* SpawnedSoul = World->SpawnActor<ASoul>(SoulClass, GetActorLocation(), GetActorRotation());
		if (SpawnedSoul)
		{
			SpawnedSoul->SetSouls(Attributes->GetSouls());
		}
	}
}

/** =========================
 *  Patrol
 *  ========================= */
void AEnemy::CheckPatrolTarget()
{
	if (!PatrolTarget) return;

	if (InTargetRange(PatrolTarget, PatrolRadius))
	{
		PatrolTarget = ChoosePatrolTarget();
		const float WaitTime = FMath::RandRange(PatrolWaitMin, PatrolWaitMax);
		GetWorldTimerManager().SetTimer(PatrolTimer, this, &AEnemy::PatrolTimerFinished, WaitTime);
	}
}

void AEnemy::PatrolTimerFinished()
{
	if (EnemyState != EEnemyState::EES_Patrolling) return;
	MoveToTarget(PatrolTarget, PatrolAcceptanceRadius);
}

void AEnemy::ClearPatrolTimer()
{
	GetWorldTimerManager().ClearTimer(PatrolTimer);
}

AActor* AEnemy::ChoosePatrolTarget()
{
	TArray<AActor*> ValidTargets;
	for (AActor* Target : PatrolTargets)
	{
		if (Target && Target != PatrolTarget)
		{
			ValidTargets.AddUnique(Target);
		}
	}

	if (ValidTargets.Num() > 0)
	{
		const int32 Idx = FMath::RandRange(0, ValidTargets.Num() - 1);
		return ValidTargets[Idx];
	}

	return PatrolTarget; // אם אין – נשאר עם אותו יעד
}

void AEnemy::StartPatrolling()
{
	EnemyState = EEnemyState::EES_Patrolling;
	GetCharacterMovement()->MaxWalkSpeed = PatrollingSpeed;
	MoveToTarget(PatrolTarget, PatrolAcceptanceRadius);
}

/** =========================
 *  Combat / Chase / Attack
 *  ========================= */
void AEnemy::CheckCombatTarget()
{
	// אם אין יעד – תחזור לפטרול
	if (!CombatTarget || CombatTarget->ActorHasTag(FName("Dead")))
	{
		ClearAttackTimer();
		LoseInterest();

		if (!IsEngaged())
		{
			StartPatrolling();
		}
		return;
	}

	// יצא מרדיוס קומבט – מאבד עניין
	if (IsOutsideCombatRadius())
	{
		ClearAttackTimer();
		LoseInterest();
		if (!IsEngaged())
		{
			StartPatrolling();
		}
		return;
	}

	// מחוץ לרדיוס תקיפה – צריך לרדוף
	if (IsOutsideAttackRadius())
	{
		ClearAttackTimer();

		// אם ה-AI "נעצר" למרות שהוא ב-Chasing, נוציא MoveTo מחדש
		const bool bNotMoving =
			!EnemyController ||
			EnemyController->GetMoveStatus() != EPathFollowingStatus::Moving;

		if (!IsEngaged() && (!IsChasing() || bNotMoving))
		{
			ChaseTarget();
		}
		return;
	}

	// בתוך רדיוס תקיפה – אם אפשר, תתחיל טיימר התקפה
	if (CanAttack())
	{
		StartAttackTimer();
	}
}

void AEnemy::ChaseTarget()
{
	if (!CombatTarget) return;

	EnemyState = EEnemyState::EES_Chasing;
	GetCharacterMovement()->MaxWalkSpeed = ChasingSpeed;
	MoveToTarget(CombatTarget, ChaseAcceptanceRadius);
}

void AEnemy::LoseInterest()
{
	CombatTarget = nullptr;
	HideHealthBar();
}

bool AEnemy::CanAttack()
{
	const bool bCanAttack =
		IsInsideAttackRadius() &&
		!IsAttacking() &&
		!IsEngaged() &&
		!IsDead();

	return bCanAttack;
}

void AEnemy::StartAttackTimer()
{
	EnemyState = EEnemyState::EES_Attacking;

	const float AttackTime = FMath::RandRange(AttackMin, AttackMax);
	GetWorldTimerManager().SetTimer(AttackTimer, this, &AEnemy::Attack, AttackTime);
}

void AEnemy::ClearAttackTimer()
{
	GetWorldTimerManager().ClearTimer(AttackTimer);
}

void AEnemy::Attack()
{
	Super::Attack();
	if (CombatTarget == nullptr) return;

	EnemyState = EEnemyState::EES_Engaged;
	PlayAttackMontage();
}

void AEnemy::AttackEnd()
{
	// הכי חשוב: לא להישאר "Chasing" בלי להוציא MoveTo חדש.
	EnemyState = EEnemyState::EES_NoState;
	CheckCombatTarget();
}

/** =========================
 *  Helpers
 *  ========================= */
bool AEnemy::InTargetRange(AActor* Target, double Radius) const
{
	if (!Target) return false;
	return FVector::Dist(Target->GetActorLocation(), GetActorLocation()) <= Radius;
}

bool AEnemy::IsOutsideCombatRadius() const
{
	return !InTargetRange(CombatTarget, CombatRadius);
}

bool AEnemy::IsOutsideAttackRadius() const
{
	
	return !InTargetRange(CombatTarget, AttackRadius);
}

bool AEnemy::IsInsideAttackRadius() const
{
	return InTargetRange(CombatTarget, AttackRadius);
}

bool AEnemy::IsChasing() const
{
	return EnemyState == EEnemyState::EES_Chasing;
}

bool AEnemy::IsAttacking() const
{
	return EnemyState == EEnemyState::EES_Attacking;
}

bool AEnemy::IsEngaged() const
{
	return EnemyState == EEnemyState::EES_Engaged;
}

bool AEnemy::IsDead() const
{
	return EnemyState == EEnemyState::EES_Dead;
}

void AEnemy::MoveToTarget(AActor* Target, float InAcceptanceRadius)
{
	if (!EnemyController || !Target) return;

	FAIMoveRequest MoveRequest;
	MoveRequest.SetGoalActor(Target);
	MoveRequest.SetAcceptanceRadius(AcceptanceRadius);

	EnemyController->MoveTo(MoveRequest);
}

void AEnemy::ShowHealthBar()
{
	if (HealthBarWidget) HealthBarWidget->SetVisibility(true);
}

void AEnemy::HideHealthBar()
{
	if (HealthBarWidget) HealthBarWidget->SetVisibility(false);
}

void AEnemy::PawnSeen(APawn* SeenPawn)
{
	const bool bShouldChase =
	SeenPawn &&
	!SeenPawn->ActorHasTag(FName("Dead")) &&
	EnemyState != EEnemyState::EES_Dead &&
	EnemyState != EEnemyState::EES_Chasing &&
	EnemyState < EEnemyState::EES_Attacking &&
	SeenPawn->ActorHasTag(FName("EngageableTarget"));

	if (bShouldChase)
	{
		CombatTarget = SeenPawn;
		ClearPatrolTimer();
		EnemyState = EEnemyState::EES_NoState;
		CheckCombatTarget();
	}
}

void AEnemy::HandleDamage(float DamageAmount)
{
	Super::HandleDamage(DamageAmount);

	if (Attributes && HealthBarWidget)
	{
		HealthBarWidget->SetHealthPercent(Attributes->GetHealthPercent());
	}

	// אם מת עכשיו – תמות
	if (!IsAlive())
	{
		Die();
	}
}

void AEnemy::StopAttackMontage()
{
	UAnimInstance* AnimInstance = GetMesh() ? GetMesh()->GetAnimInstance() : nullptr;
	if (!AnimInstance || !AttackMontage) return;

	// עצירה רכה (0.1) כדי שלא "יקפוץ"
	AnimInstance->Montage_Stop(0.1f, AttackMontage);
}

//for GameMode the enemy in combat pose
void AEnemy::ActivateArenaEnemy(APawn* PlayerPawn)
{
	if (!PlayerPawn || IsDead())
	{
		return;
	}

	if (!PlayerPawn->ActorHasTag(FName("EngageableTarget")))
	{
		return;
	}

	EnemyController = Cast<AAIController>(GetController());

	CombatTarget = PlayerPawn;

	ClearPatrolTimer();
	ClearAttackTimer();

	EnemyState = EEnemyState::EES_NoState;
	CheckCombatTarget();
}