// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "CharacterOverlay.generated.h"

/**
 * 
 */
UCLASS()
class ZIVPROJ_API UCharacterOverlay : public UUserWidget
{
	GENERATED_BODY()
public:

	void SetHealthBarPercent(float Percent);
	void SetStaminaBarPercent(float Percent);
	// void SetGold(int32 Gold);
	void SetSouls(int32 Souls);
	void SetWave(int32 Stage);
	void SetArenaSouls(int32 Current, int32 Target);
	void SetHellSouls(int32 Current, int32 Target);
	
private:
	UPROPERTY(meta = (BindWidget))
	class UProgressBar* HealthProgressBar;

	UPROPERTY(meta = (BindWidget))
	class UProgressBar* StaminaProgressBar;
/*
	UPROPERTY(meta = (BindWidget))
	class UTextBlock* GoldText;
*/
	UPROPERTY(meta = (BindWidget))
	class UTextBlock* SoulsText;
	
	UPROPERTY(meta = (BindWidget))
	class UTextBlock* StageText;

	UPROPERTY(meta = (BindWidget))
	class UTextBlock* ArenaText;

	UPROPERTY(meta = (BindWidget))
	class UTextBlock* HellText;
};
