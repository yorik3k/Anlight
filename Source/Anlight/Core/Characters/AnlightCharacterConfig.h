
// HEADER FOR DATA ASSET FOR CHARACTER
#pragma once

#include "CoreMinimal.h"
#include "Core/Health/BodyPartTypes.h"

#include "AnlightCharacterConfig.generated.h"

// HEALTH CONFIG CATEGORY
USTRUCT(BlueprintType)
struct FHealthConfig
{
    GENERATED_BODY()

    UPROPERTY(EditDefaultsOnly) 
    TMap <EBodyPart, float> MaxHealthByPart;
    UPROPERTY(EditDefaultsOnly)
    // порог ХП для начала кровотечения
    float BleedThreshold = 0.0f;
};
// STAMINA CONFIG CATEGORY
USTRUCT(BlueprintType)
struct FStaminaConfig
{
    GENERATED_BODY()
};

// CLASS
UCLASS(BlueprintType)
class ANLIGHT_API UAnlightCharacterConfig : public UPrimaryDataAsset
{
    GENERATED_BODY()

public:
    UPROPERTY(EditDefaultsOnly, Category = "Health")
    FHealthConfig Health;
    
};