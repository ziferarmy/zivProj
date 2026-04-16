// Fill out your copyright notice in the Description page of Project Settings.


#include "HUD/CharacterOverlay.h"
#include "Components/ProgressBar.h"
#include "Components/TextBlock.h"


void UCharacterOverlay::SetHealthBarPercent(float Percent)
{
	if (HealthProgressBar)
	{
		HealthProgressBar->SetPercent(Percent);
	}
}

void UCharacterOverlay::SetStaminaBarPercent(float Percent)
{
	if (StaminaProgressBar)
	{
		StaminaProgressBar->SetPercent(Percent);
	}
}
/*
void UCharacterOverlay::SetGold(int32 Gold)
{
	if (GoldText)
	{
		const FString String = FString::Printf(TEXT("%d"), Gold);
		const FText Text = FText::FromString(String);
		GoldText->SetText(Text);
	}
}
*/
void UCharacterOverlay::SetSouls(int32 Souls)
{
	if (SoulsText)
	{
		const FString String = FString::Printf(TEXT("%d"), Souls);
		SoulsText->SetText(FText::FromString(String));
	}
}

void UCharacterOverlay::SetWave(int32 Stage)
{
	if(StageText)
	{
		FString String = FString::Printf(TEXT("Wave %d"), Stage);
		StageText->SetText(FText::FromString(String));
	}
}

void UCharacterOverlay::SetArenaSouls(int32 Current, int32 Target)
{
	if(ArenaText)
	{
		FString String = FString::Printf(TEXT("Arena %d / %d"), Current, Target);
		ArenaText->SetText(FText::FromString(String));
	}
}

void UCharacterOverlay::SetHellSouls(int32 Current, int32 Target)
{
	if(HellText)
	{
		FString String = FString::Printf(TEXT("Hell %d / %d"), Current, Target);
		HellText->SetText(FText::FromString(String));
	}
}