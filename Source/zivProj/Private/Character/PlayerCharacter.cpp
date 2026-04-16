#include "Character/PlayerCharacter.h"

#include "Camera/CameraComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Components/CapsuleComponent.h"

#include "Components/StaticMeshComponent.h"

#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "InputAction.h"
#include "InputMappingContext.h"
#include "TimerManager.h"

#include "Items/Item.h"
#include "Items/Weapons/Weapon.h"
#include "Components/AttributeComponent.h"
#include "Components/BoxComponent.h"

#include "Items/Soul.h"
//#include "Items/Treasure.h"

#include "GameFramework/PlayerController.h"
#include "Engine/LocalPlayer.h"
#include "HUD/CharacterHUD.h"
#include "HUD/CharacterOverlay.h"
#include "NiagaraComponent.h"

#include "GameModes/HeavenHellGameMode.h"
#include "Character/CharacterAnimInstance.h"
#include "Animation/AnimInstance.h"

APlayerCharacter::APlayerCharacter()
{
	PrimaryActorTick.bCanEverTick = true;
	GetCapsuleComponent()->InitCapsuleSize(42.f, 96.f);

	bUseControllerRotationPitch = false;
	bUseControllerRotationYaw = false;
	bUseControllerRotationRoll = false;

	GetCharacterMovement()->bOrientRotationToMovement = true;
	GetCharacterMovement()->RotationRate = FRotator(0.f, 500.f, 0.f);
	GetCharacterMovement()->JumpZVelocity = 700.f;
	GetCharacterMovement()->AirControl = 0.35f;
	GetCharacterMovement()->MaxWalkSpeed = 500.f;

	CameraBoom = CreateDefaultSubobject<USpringArmComponent>(TEXT("CameraBoom"));
	CameraBoom->SetupAttachment(RootComponent);
	CameraBoom->TargetArmLength = 320.f;
	CameraBoom->bUsePawnControlRotation = true;

	FollowCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("FollowCamera"));
	FollowCamera->SetupAttachment(CameraBoom, USpringArmComponent::SocketName);
	FollowCamera->bUsePawnControlRotation = false;
	
	GetMesh()->SetCollisionObjectType(ECollisionChannel::ECC_WorldDynamic);
	GetMesh()->SetCollisionResponseToAllChannels(ECollisionResponse::ECR_Ignore);
	GetMesh()->SetCollisionResponseToChannel(ECollisionChannel::ECC_Visibility, ECollisionResponse::ECR_Block);
	GetMesh()->SetCollisionResponseToChannel(ECollisionChannel::ECC_WorldDynamic, ECollisionResponse::ECR_Overlap);
	GetMesh()->SetGenerateOverlapEvents(true);

	
}

void APlayerCharacter::Tick(float DeltaTime)
{
	if (Attributes && CharacterOverlay)
	{
		Attributes->RegenStamina(DeltaTime);
		CharacterOverlay->SetStaminaBarPercent(Attributes->GetStaminaPercent());
	}
}

void APlayerCharacter::BeginPlay()
{
	Super::BeginPlay();

	if (APlayerController* PC = Cast<APlayerController>(GetController()))
	{
		if (ULocalPlayer* LP = PC->GetLocalPlayer())
		{
			if (UEnhancedInputLocalPlayerSubsystem* Subsystem = LP->GetSubsystem<UEnhancedInputLocalPlayerSubsystem>())
			{
				if (CharacterMappingContext)
				{
					Subsystem->AddMappingContext(CharacterMappingContext, 0);
				}
			}
		}
	}
	Tags.Add(FName("EngageableTarget"));
	
	InitializeCharacterOverlay();
	
	ActionState = EActionState::EAS_Unoccupied;
	if (ActionState == EActionState::EAS_Dead)
	{
		ResetPlayerForNewGame();
	}
}

void APlayerCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);

	UEnhancedInputComponent* EIC = Cast<UEnhancedInputComponent>(PlayerInputComponent);
	if (!EIC) return;

	if (MoveAction)  EIC->BindAction(MoveAction,  ETriggerEvent::Triggered, this, &APlayerCharacter::Move);
	
	if (DodgeAction) EIC->BindAction(DodgeAction, ETriggerEvent::Started, this, &APlayerCharacter::Dodge);
	
	if (LookAction)  EIC->BindAction(LookAction,  ETriggerEvent::Triggered, this, &APlayerCharacter::Look);

	if (JumpAction) EIC->BindAction(JumpAction, ETriggerEvent::Started,   this, &APlayerCharacter::StartJump);

	if (AttackAction) EIC->BindAction(AttackAction, ETriggerEvent::Started, this, &APlayerCharacter::Attack);

	// E / 0
	if (EquipAction) EIC->BindAction(EquipAction, ETriggerEvent::Started, this, &APlayerCharacter::PickupFromWorld);

	// Q
	if (DropAction) EIC->BindAction(DropAction, ETriggerEvent::Started, this, &APlayerCharacter::DropWeapon);

	// R / 2 / H
	if (ToggleBackHandAction) EIC->BindAction(ToggleBackHandAction, ETriggerEvent::Started, this, &APlayerCharacter::ToggleBackHandInput);
}

void APlayerCharacter::GetHit_Implementation(const FVector& ImpactPoint, AActor* Hitter)
{
	if (bHellTransitionProtected)
	{
		UE_LOG(LogTemp, Warning, TEXT("GetHit_Implementation IGNORED - Hell transition protection is active"));
		return;
	}

	Super::GetHit_Implementation(ImpactPoint, Hitter);
	SetWeaponCollisionEnabled(ECollisionEnabled::NoCollision);

	if (Attributes && Attributes->GetHealthPercent() > 0.f)
	{
		ActionState = EActionState::EAS_HitReaction;
		UE_LOG(LogTemp, Warning, TEXT("GetHit_Implementation - ActionState set to HitReaction"));
	}
}

void APlayerCharacter::HitReactEnd()
{
	ActionState = EActionState::EAS_Unoccupied;
}

float APlayerCharacter::TakeDamage(float DamageAmount, FDamageEvent const& DamageEvent, AController* EventInstigator, AActor* DamageCauser)
{
	if (bHellTransitionProtected)
	{
		UE_LOG(LogTemp, Warning, TEXT("TakeDamage IGNORED - Hell transition protection is active"));
		return 0.f;
	}

	HandleDamage(DamageAmount);
	SetHUDHealth();
	return DamageAmount;
}

/** Movement */
void APlayerCharacter::Move(const FInputActionValue& Value)
{
	if (ActionState != EActionState::EAS_Unoccupied)
	{
		return;
	}

	const FVector2D MovementVector = Value.Get<FVector2D>();
	if (!Controller)
	{
		return;
	}

	const FRotator Rotation = Controller->GetControlRotation();
	const FRotator YawRotation(0.f, Rotation.Yaw, 0.f);

	const FVector ForwardDirection = FRotationMatrix(YawRotation).GetUnitAxis(EAxis::X);
	const FVector RightDirection   = FRotationMatrix(YawRotation).GetUnitAxis(EAxis::Y);

	AddMovementInput(ForwardDirection, MovementVector.Y);
	AddMovementInput(RightDirection,   MovementVector.X);
}

void APlayerCharacter::Look(const FInputActionValue& Value)
{
	const FVector2D LookAxis = Value.Get<FVector2D>();
	AddControllerYawInput(LookAxis.X);
	AddControllerPitchInput(LookAxis.Y);
}

void APlayerCharacter::StartJump(const FInputActionValue& Value) { Jump(); }
void APlayerCharacter::StopJump(const FInputActionValue& Value)  { StopJumping(); }

/** Combat */
bool APlayerCharacter::CanAttack() const
{
	return ActionState == EActionState::EAS_Unoccupied
		&& CharacterState == ECharacterState::ECS_EquippedOneHandedWeapon
		&& EquippedWeapon != nullptr;
}

void APlayerCharacter::Attack(const FInputActionValue& Value)
{
	if (!CanAttack())
	{
		UE_LOG(
			LogTemp,
			Warning,
			TEXT("Attack BLOCKED | ActionState=%d | CharacterState=%d | EquippedWeapon=%s"),
			(int32)ActionState,
			(int32)CharacterState,
			EquippedWeapon ? TEXT("YES") : TEXT("NO")
		);
		return;
	}

	ActionState = EActionState::EAS_Attacking;
	PlayAttackMontage();
}

// נקרא מ-AnimNotify_AttackEnd
void APlayerCharacter::AttackEnd()
{
	ActionState = EActionState::EAS_Unoccupied;
}

/** Pickup from world (E/0) */
void APlayerCharacter::PickupFromWorld(const FInputActionValue& Value)
{
	if (ActionState != EActionState::EAS_Unoccupied) return;

	AWeapon* WorldWeapon = Cast<AWeapon>(OverlappingItem);
	if (!WorldWeapon) return;

	// אם היה לך נשק - משחרר אותו לריחוף (אפשר גם Drop רגיל)
	if (EquippedWeapon && EquippedWeapon != WorldWeapon)
	{
		EquippedWeapon->DropToFloat();
	}
	EquippedWeapon = WorldWeapon;

	// מצמיד ליד מיד (מינימלי). אם תרצה מונטאז' הרמה - תעשה ActionState=Equipping ו-Notify.
	EquippedWeapon->AttachToSocket(GetMesh(), FName("RightHandSocket"), this, this);

	OverlappingItem = nullptr;
	CharacterState = ECharacterState::ECS_EquippedOneHandedWeapon;
}

/** Drop to world (Q) */
void APlayerCharacter::DropWeapon(const FInputActionValue& Value)
{
	if (ActionState != EActionState::EAS_Unoccupied) return;
	if (!EquippedWeapon) return;

	EquippedWeapon->DropToFloat();
	EquippedWeapon = nullptr;

	CharacterState = ECharacterState::ECS_NoWeapon;
}

/** Toggle back/hand (R/2/H) */
bool APlayerCharacter::CanToggleBackHand() const
{
	return ActionState == EActionState::EAS_Unoccupied
		&& EquippedWeapon != nullptr
		&& (CharacterState == ECharacterState::ECS_EquippedOneHandedWeapon || CharacterState == ECharacterState::ECS_Unequipped);
}

void APlayerCharacter::ToggleBackHandInput(const FInputActionValue& Value)
{
	if (!CanToggleBackHand()) return;
	ToggleBackHand();
}

void APlayerCharacter::ToggleBackHand()
{
	// נעילה כדי שלא תוכל לתקוף/להתחיל Toggle נוסף לפני שה-Notify מסיים
	ActionState = EActionState::EAS_EquippingWeapon;

	// אם הנשק ביד -> UnEquip (יעבור לגב ב-Disarm Notify)
	if (CharacterState == ECharacterState::ECS_EquippedOneHandedWeapon)
	{
		PlayEquipMontage(FName("UnEquip"));
	}
	// אם הנשק בגב -> Equip (יעבור ליד ב-Arm Notify)
	else if (CharacterState == ECharacterState::ECS_Unequipped)
	{
		PlayEquipMontage(FName("Equip"));
	}
}

void APlayerCharacter::PlayEquipMontage(const FName& SectionName)
{
	UAnimInstance* AnimInstance = GetMesh()->GetAnimInstance();
	if (!AnimInstance || !EquipMontage) return;

	const int32 Idx = EquipMontage->GetSectionIndex(SectionName);
	UE_LOG(LogTemp, Warning, TEXT("PlayEquipMontage Section=%s Index=%d"), *SectionName.ToString(), Idx);

	AnimInstance->Montage_Play(EquipMontage);
	AnimInstance->Montage_JumpToSection(SectionName, EquipMontage);
}

// נקרא מ-AnimNotify_Disarm (יד->גב)
void APlayerCharacter::Disarm()
{
	if (!EquippedWeapon) return;

	EquippedWeapon->AttachToSocket(GetMesh(), FName("BackSocket"), this, this);
	CharacterState = ECharacterState::ECS_Unequipped;
}

// נקרא מ-AnimNotify_Arm (גב->יד)
void APlayerCharacter::Arm()
{
	if (!EquippedWeapon) return;

	EquippedWeapon->AttachToSocket(GetMesh(), FName("RightHandSocket"), this, this);
	CharacterState = ECharacterState::ECS_EquippedOneHandedWeapon;
}

// נקרא מ-AnimNotify_FinishEquipping (בסוף המונטאז')
void APlayerCharacter::FinishEquipping()
{
	ActionState = EActionState::EAS_Unoccupied;
}

void APlayerCharacter::InitializeCharacterOverlay()
{
	APlayerController* PlayerController = Cast<APlayerController>(GetController());
	if (PlayerController)
	{
		ACharacterHUD* CharacterHUD = Cast<ACharacterHUD>(PlayerController->GetHUD());
		if (CharacterHUD)
		{
			CharacterOverlay = CharacterHUD->GetCharacterOverlay();
			if (CharacterOverlay && Attributes)
			{
				CharacterOverlay->SetHealthBarPercent(Attributes->GetHealthPercent());
				CharacterOverlay->SetStaminaBarPercent(Attributes->GetStaminaPercent());
				//CharacterOverlay->SetGold(0);
				CharacterOverlay->SetSouls(0);
			}
		}
	}
}

void APlayerCharacter::SetHUDHealth()
{
	if (!CharacterOverlay)
	{
		InitializeCharacterOverlay();
	}
	
	if (CharacterOverlay && Attributes)
	{
		CharacterOverlay->SetHealthBarPercent(Attributes->GetHealthPercent());
	}
}
bool APlayerCharacter::IsUnoccupied()
{
	return ActionState == EActionState::EAS_Unoccupied;
}

void APlayerCharacter::Die()
{
	if (AHeavenHellGameMode* HeavenHellGameMode = GetWorld()->GetAuthGameMode<AHeavenHellGameMode>())
	{
		if (HeavenHellGameMode->HandlePlayerDeath(this))
		{
			return;
		}
	}
	if (ActionState == EActionState::EAS_Dead) return;
	
	ActionState = EActionState::EAS_Dead;

	Tags.AddUnique(FName("Dead"));
	Tags.Remove(FName("EngageableTarget"));

	SetWeaponCollisionEnabled(ECollisionEnabled::NoCollision);

	DisableCapsule();
	DisableMeshCollision();

	if (GetCharacterMovement())
	{
		GetCharacterMovement()->StopMovementImmediately();
		GetCharacterMovement()->DisableMovement();
	}

	if (APlayerController* PC = Cast<APlayerController>(GetController()))
	{
		PC->SetIgnoreMoveInput(true);
		PC->SetIgnoreLookInput(true);
	}
}

void APlayerCharacter::SetOverlappingItem(AItem* Item)
{
	OverlappingItem = Item;
}

void APlayerCharacter::AddSouls(ASoul* Soul)
{
	if (!Soul)
	{
		return;
	}

	const int32 SoulValue = Soul->GetSouls();

	// להוסיף לסטטיסטיקות של השחקן
	if (Attributes)
	{
		Attributes->AddSouls(SoulValue);
	}

	AHeavenHellGameMode* HeavenHellGameMode = GetWorld()->GetAuthGameMode<AHeavenHellGameMode>();

	if (HeavenHellGameMode)
	{
		// =====================
		// HELL
		// =====================
		if (HeavenHellGameMode->IsInHell())
		{
			HeavenHellGameMode->AddHellSouls(SoulValue);

			if (!CharacterOverlay)
			{
				InitializeCharacterOverlay();
			}

			if (CharacterOverlay)
			{
				CharacterOverlay->SetHellSouls(
					HeavenHellGameMode->GetHellCurrentSouls(),
					HeavenHellGameMode->GetHellTargetSouls()
				);
				
				CharacterOverlay->SetWave(HeavenHellGameMode->GetCurrentStage());	
			}

			UE_LOG(
				LogTemp,
				Warning,
				TEXT("AddSouls - HELL | Added=%d | HellCurrent=%d / %d"),
				SoulValue,
				HeavenHellGameMode->GetHellCurrentSouls(),
				HeavenHellGameMode->GetHellTargetSouls()
			);
		}

		// =====================
		// ARENA
		// =====================
		else
		{
			HeavenHellGameMode->AddStageSouls(SoulValue);

			if (!CharacterOverlay)
			{
				InitializeCharacterOverlay();
			}

			if (CharacterOverlay)
			{
				CharacterOverlay->SetArenaSouls(
					HeavenHellGameMode->GetCurrentStageSouls(),
					HeavenHellGameMode->GetTargetStageSouls()
				);
			}

			UE_LOG(
				LogTemp,
				Warning,
				TEXT("AddSouls - ARENA | Added=%d | CurrentStage=%d / %d"),
				SoulValue,
				HeavenHellGameMode->GetCurrentStageSouls(),
				HeavenHellGameMode->GetTargetStageSouls()
			);
		}
	}

	// fallback אם אין GameMode
	else
	{
		if (!CharacterOverlay)
		{
			InitializeCharacterOverlay();
		}

		if (CharacterOverlay && Attributes)
		{
			CharacterOverlay->SetSouls(Attributes->GetSouls());
		}
	}
}

/*
void APlayerCharacter::AddGold(ATreasure* Treasure)
{
	if (Attributes && CharacterOverlay)
	{
		Attributes->AddGold(Treasure->GetGold());
		CharacterOverlay->SetGold(Attributes->GetGold());
	}
}
*/

void APlayerCharacter::UpdateWaveHUD(int32 Wave)
{
	APlayerController* PC = Cast<APlayerController>(GetController());

	if (!PC) return;

	ACharacterHUD* HUD = Cast<ACharacterHUD>(PC->GetHUD());

	if (!HUD) return;

	if (HUD->CharacterOverlay)
	{
		HUD->CharacterOverlay->SetWave(Wave);
	}
}

void APlayerCharacter::Dodge(const FInputActionValue& Value)
{
	if (IsOccupied() || !HasEnoughStamina()) return;

	ActionState = EActionState::EAS_Dodge;

	if (Attributes)
	{
		Attributes->UseStamina(Attributes->GetDodgeCost());
	}

	if (!CharacterOverlay)
	{
		InitializeCharacterOverlay();
	}
	
	PlayDodgeMontage();
	
	if (CharacterOverlay && Attributes)
	{
		CharacterOverlay->SetStaminaBarPercent(Attributes->GetStaminaPercent());
	}
}


void APlayerCharacter::DodgeEnd()
{
	Super::DodgeEnd();

	ActionState = EActionState::EAS_Unoccupied;
}

bool APlayerCharacter::HasEnoughStamina()
{
	return Attributes && Attributes->GetStamina() > Attributes->GetDodgeCost();
}

bool APlayerCharacter::IsOccupied()
{
	return ActionState != EActionState::EAS_Unoccupied;
}

void APlayerCharacter::UpdateSoulsHUD(int32 NewSoulValue)
{
	if (!CharacterOverlay)
	{
		InitializeCharacterOverlay();
	}

	if (CharacterOverlay)
	{
		CharacterOverlay->SetSouls(NewSoulValue);
	}
}

void APlayerCharacter::ResetPlayerForNewGame()
{
	ActionState = EActionState::EAS_Unoccupied;

	bIsDead = false;

	GetCharacterMovement()->SetMovementMode(MOVE_Walking);

	if (APlayerController* PC = Cast<APlayerController>(GetController()))
	{
		PC->SetIgnoreMoveInput(false);
		PC->SetIgnoreLookInput(false);

		FInputModeGameOnly InputMode;
		PC->SetInputMode(InputMode);

		PC->SetShowMouseCursor(false);
	}
}

void APlayerCharacter::PrepareForHellTransition(const FVector& NewLocation, const FRotator& NewRotation)
{
	UE_LOG(
		LogTemp,
		Warning,
		TEXT("PrepareForHellTransition - BEFORE | ActionState=%d | CharacterState=%d | EquippedWeapon=%s"),
		(int32)ActionState,
		(int32)CharacterState,
		EquippedWeapon ? TEXT("YES") : TEXT("NO")
	);

	// הגנת מעבר - כדי שלא תחטוף מכה מיידית על הספאון
	bHellTransitionProtected = true;
	SetCanBeDamaged(false);

	// טלפורט
	SetActorLocation(NewLocation);
	SetActorRotation(NewRotation);

	// להחזיר תגים של שחקן חי
	Tags.Remove(FName("Dead"));
	Tags.AddUnique(FName("EngageableTarget"));

	// להחזיר state של משחק רגיל
	ActionState = EActionState::EAS_Unoccupied;

	// אם יש נשק מצויד - נשאיר Equipped, אחרת NoWeapon
	CharacterState = EquippedWeapon ? ECharacterState::ECS_EquippedOneHandedWeapon : ECharacterState::ECS_NoWeapon;

	// לעצור montages
	if (UAnimInstance* AnimInstance = GetMesh() ? GetMesh()->GetAnimInstance() : nullptr)
	{
		AnimInstance->StopAllMontages(0.1f);
	}

	// collisions
	SetActorEnableCollision(true);
	GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
	GetMesh()->SetCollisionEnabled(ECollisionEnabled::QueryOnly);

	// movement
	if (GetCharacterMovement())
	{
		GetCharacterMovement()->StopMovementImmediately();
		GetCharacterMovement()->SetMovementMode(EMovementMode::MOVE_Walking);
		GetCharacterMovement()->Velocity = FVector::ZeroVector;
		GetCharacterMovement()->Activate(true);
		GetCharacterMovement()->SetComponentTickEnabled(true);
		GetCharacterMovement()->bOrientRotationToMovement = true;
	}

	// input
	if (APlayerController* PC = Cast<APlayerController>(GetController()))
	{
		PC->SetIgnoreMoveInput(false);
		PC->SetIgnoreLookInput(false);

		UE_LOG(
			LogTemp,
			Warning,
			TEXT("PrepareForHellTransition - Controller OK | MoveIgnored=%s | LookIgnored=%s"),
			PC->IsMoveInputIgnored() ? TEXT("true") : TEXT("false"),
			PC->IsLookInputIgnored() ? TEXT("true") : TEXT("false")
		);
	}
	else
	{
		UE_LOG(LogTemp, Error, TEXT("PrepareForHellTransition - PlayerController is NULL"));
	}

	// חיים וסטמינה
	if (Attributes)
	{
		Attributes->RestoreHealthToMax();
		Attributes->RestoreStaminaToMax();
	}

	// לא להשאיר collision של נשק
	SetWeaponCollisionEnabled(ECollisionEnabled::NoCollision);

	// HUD
	SetHUDHealth();
	UpdateSoulsHUD(0);

	// שחרור הגנה אחרי רגע קצר
	GetWorldTimerManager().ClearTimer(HellTransitionProtectionTimer);
	GetWorldTimerManager().SetTimer(
		HellTransitionProtectionTimer,
		this,
		&APlayerCharacter::EndHellTransitionProtection,
		0.7f,
		false
	);

	UE_LOG(
		LogTemp,
		Warning,
		TEXT("PrepareForHellTransition - AFTER | ActionState=%d | CharacterState=%d | MovementMode=%d | Location=%s"),
		(int32)ActionState,
		(int32)CharacterState,
		GetCharacterMovement() ? (int32)GetCharacterMovement()->MovementMode : -1,
		*GetActorLocation().ToString()
	);
}

void APlayerCharacter::EndHellTransitionProtection()
{
	bHellTransitionProtected = false;
	SetCanBeDamaged(true);

	// אם נשארת בטעות ב-HitReaction, תשחרר חזרה
	if (ActionState == EActionState::EAS_HitReaction)
	{
		ActionState = EActionState::EAS_Unoccupied;
	}

	UE_LOG(LogTemp, Warning, TEXT("EndHellTransitionProtection - Protection OFF"));
}

