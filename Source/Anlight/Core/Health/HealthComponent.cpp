// Fill out your copyright notice in the Description page of Project Settings.


#include "Core/Health/HealthComponent.h"

// пересборка частей тела с выносом в глобальную область видимости
const TArray<EBodyPart> AllParts = {
	EBodyPart::Head, EBodyPart::Chest,EBodyPart::LeftArm, EBodyPart::RightArm,
	EBodyPart::LeftLeg,EBodyPart::RightLeg
};

// Sets default values for this component's properties
UHealthComponent::UHealthComponent()
{
	PrimaryComponentTick.bCanEverTick = false;

	
}


// Called when the game starts
void UHealthComponent::BeginPlay()
{
	Super::BeginPlay();

	if(!CharacterConfig)
	{
		UE_LOG(LogTemp, Fatal, TEXT("HealthComponent: CharacterConfig не назначен"));
		return;
	}
	// range-based for
	for(const TPair<EBodyPart, float>& Pair:CharacterConfig->Health.MaxHealthByPart){

		// создаем экземпляр
		FBodyParts NewData;

		// заполняем его
		NewData.PartType = Pair.Key;
		NewData.CurrHealth = Pair.Value;
		NewData.MaxHealth = Pair.Value;

		BodyParts.Add(NewData.PartType, NewData);
	}
	// проверка BodyParts на заполненность
	if(BodyParts.IsEmpty())
	{
		UE_LOG(LogTemp, Fatal, TEXT("TMap<BodyParts> is empty!"));
		return;
	}

	for(TPair<EBodyPart, FBodyParts>& Pair:BodyParts)
	{

		Pair.Value.CurrHealth = FMath::Clamp(Pair.Value.CurrHealth, 0.0f, Pair.Value.MaxHealth);

	}

	OnHealthUpdated.Broadcast();



	
}

float UHealthComponent::GetHealth(EBodyPart Part) const
{
	const FBodyParts* FoundPart = BodyParts.Find(Part);

	if(!FoundPart)
	{
		if(GEngine)
		{
			GEngine->AddOnScreenDebugMessage(-1001, 5.0f, FColor::Red, 
				TEXT("HealthComponent::GetHealth : BodyPart not found!"));
		}
		return 0.0f;
	}

	return FoundPart->CurrHealth;
	
}

float UHealthComponent::GetMaxHealth(EBodyPart Part) const
{
	const FBodyParts* FoundPart = BodyParts.Find(Part);

	if(!FoundPart)
	{
		if(GEngine)
		{
			GEngine->AddOnScreenDebugMessage(-1002, 5.0f, FColor::Red, 
				TEXT("HealthComponent::GetMaxHealth : BodyPart not found!"));	
		}
		return 0.0f;
	}
	return FoundPart->MaxHealth;
}



