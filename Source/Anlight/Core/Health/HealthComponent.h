// HealthComponent.h

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Engine/Engine.h"
#include "Core/Health/BodyPartTypes.h"
#include "Core/Characters/AnlightCharacterConfig.h"

#include "HealthComponent.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnHealthUpdated);

UCLASS( ClassGroup=(Custom), meta=(BlueprintSpawnableComponent) )
class ANLIGHT_API UHealthComponent : public UActorComponent
{
	GENERATED_BODY()

public:	
	// Sets default values for this component's properties
	UHealthComponent();

	// Return Curr Health
	float GetHealth(EBodyPart Part) const;
	// Return Max Health
	float GetMaxHealth(EBodyPart Part) const;


protected:
	// Called when the game starts
	virtual void BeginPlay() override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Health")
	TMap<EBodyPart, FBodyParts> BodyParts;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Health")
	TObjectPtr<UAnlightCharacterConfig> CharacterConfig;

	UPROPERTY(BlueprintAssignable, Category = "Health")
	FOnHealthUpdated OnHealthUpdated;

public:	
	
		
};
