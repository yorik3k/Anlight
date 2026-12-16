// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Components/ProgressBar.h"
#include "AnlightHUDWidget.generated.h"



UCLASS()
class ANLIGHT_API UAnlightHUDWidget : public UUserWidget
{
	GENERATED_BODY()

protected:
	virtual void NativeConstruct() override;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UProgressBar> BarHealth_Head;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UProgressBar> BarHealth_Chest;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UProgressBar> BarHealth_LeftArm;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UProgressBar> BarHealth_RightArm;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UProgressBar> BarHealth_LeftLeg;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UProgressBar> BarHealth_RightLeg;
	
	
};



