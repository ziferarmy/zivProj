// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "CharacterHUD.generated.h"

class UCharacterOverlay;

UCLASS()
class ZIVPROJ_API ACharacterHUD : public AHUD
{
	GENERATED_BODY()
public:
	
	FORCEINLINE UCharacterOverlay* GetCharacterOverlay() const { return CharacterOverlay; }
	
	UPROPERTY()
	UCharacterOverlay* CharacterOverlay;
	
protected:
	virtual void BeginPlay() override;
	
private:
	UPROPERTY(EditDefaultsOnly, Category = Character)
	TSubclassOf<UCharacterOverlay> CharacterOverlayClass;

	
};
