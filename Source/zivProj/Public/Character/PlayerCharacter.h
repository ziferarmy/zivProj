#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "InputActionValue.h"
#include "CharacterTypes.h"
#include "Interfaces/HitInterface.h"
#include "Interfaces/PickUpInterpace.h"
#include "BaseCharacter.h"
#include "PlayerCharacter.generated.h"

class USpringArmComponent;
class UCameraComponent;
class UInputMappingContext;
class UInputAction;
class AItem;
class ASoul;
class ATreasure;
class AWeapon;
class UAnimMontage;
class UCharacterOverlay;

UCLASS()
class ZIVPROJ_API APlayerCharacter : public ABaseCharacter, public IPickUpInterpace
{
	GENERATED_BODY()

public:
	APlayerCharacter();
	virtual void GetHit_Implementation(const FVector& ImpactPoint, AActor* Hitter) override;
	virtual float TakeDamage(float DamageAmount, FDamageEvent const& DamageEvent, AController* EventInstigator, AActor* DamageCauser) override;
	virtual void SetOverlappingItem(AItem* Item) override;
	virtual void AddSouls(ASoul* Soul) override;
	void UpdateWaveHUD(int32 Wave);
	//virtual void AddGold(ATreasure* Treasure) override;
	
	virtual void Tick(float DeltaTime) override;
	
	UFUNCTION(BlueprintCallable)
	void UpdateSoulsHUD(int32 NewSoulValue);
	
	UFUNCTION(BlueprintCallable)
	void PrepareForHellTransition(const FVector& NewLocation, const FRotator& NewRotation);
	
	UFUNCTION(BlueprintCallable)
	void ResetPlayerForNewGame();
	
protected:
	bool bIsDead = false;
	bool HasEnoughStamina();
	bool IsOccupied();
	
	virtual void BeginPlay() override;
	virtual void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) override;
	
	UFUNCTION(BlueprintCallable)
	void HitReactEnd();

	/** Components */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components")
	USpringArmComponent* CameraBoom;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components")
	UCameraComponent* FollowCamera;

	/** Enhanced Input */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Input")
	UInputMappingContext* CharacterMappingContext;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Input")
	UInputAction* MoveAction;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Input")
	UInputAction* LookAction;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Input")
	UInputAction* JumpAction;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Input")
	UInputAction* AttackAction;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Input")
	UInputAction* DodgeAction;
	
	// E / 0 - הרמה מהעולם
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Input")
	UInputAction* EquipAction;

	// Q - זריקה לעולם
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Input")
	UInputAction* DropAction;

	// R/2/H - Toggle גב/יד (לשניהם אתה יכול לחבר אותו IA)
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Input")
	UInputAction* ToggleBackHandAction;

	/** Montages */

	UPROPERTY(EditDefaultsOnly, Category="Montages")
	UAnimMontage* EquipMontage;

	/** World overlap */
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category="Weapon")
	AItem* OverlappingItem = nullptr;

	

	/** States */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="State", meta=(AllowPrivateAccess="true"))
	ECharacterState CharacterState = ECharacterState::ECS_NoWeapon;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="State", meta=(AllowPrivateAccess="true"))
	EActionState ActionState = EActionState::EAS_Unoccupied;

	/** Input handlers */
	void Move(const FInputActionValue& Value);
	void Look(const FInputActionValue& Value);
	void StartJump(const FInputActionValue& Value);
	void StopJump(const FInputActionValue& Value);
	void Dodge(const FInputActionValue& Value);
	virtual void DodgeEnd() override;
	void Attack(const FInputActionValue& Value);
	virtual void AttackEnd() override;
	// E/0
	void PickupFromWorld(const FInputActionValue& Value);

	// Q
	void DropWeapon(const FInputActionValue& Value);

	// R/2/H
	void ToggleBackHandInput(const FInputActionValue& Value);

	/** Core logic */
	void ToggleBackHand();            // רק מנגן Montage ומגדיר ActionState=Equipping
	void PlayEquipMontage(const FName& SectionName);
	
	UFUNCTION(BlueprintCallable)
	virtual bool CanAttack() const;	
	bool CanToggleBackHand() const;

	/** AnimNotifies (נקראים מה-AnimBP) */

	UFUNCTION(BlueprintCallable)
	void Arm();                       // AnimNotify_Arm (גב->יד)

	UFUNCTION(BlueprintCallable)
	void Disarm();                    // AnimNotify_Disarm (יד->גב)

	UFUNCTION(BlueprintCallable)
	void FinishEquipping();           // AnimNotify_FinishEquipping
	
	virtual void Die() override;
	
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "State", meta = (AllowPrivateAccess = "true"))
	bool bHellTransitionProtected = false;

	FTimerHandle HellTransitionProtectionTimer;

	UFUNCTION()
	void EndHellTransitionProtection();
	
private:
	void InitializeCharacterOverlay();
	bool IsUnoccupied();
	void SetHUDHealth();
	UPROPERTY()
	UCharacterOverlay* CharacterOverlay;
	
public:
	FORCEINLINE ECharacterState GetCharacterState() const { return CharacterState; }
	FORCEINLINE EActionState GetActionState() const { return ActionState; }
};