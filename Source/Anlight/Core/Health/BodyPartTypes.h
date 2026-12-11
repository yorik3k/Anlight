#pragma once
#include "CoreMinimal.h"
#include "BodyPartTypes.generated.h"

// Enum (Body parts)
UENUM(BlueprintType)
enum class EBodyPart : uint8
{
    Head,
    Chest,
    LeftArm,
    RightArm,
    LeftLeg,
    RightLeg
};

// Strurc for body parts
USTRUCT(BlueprintType)
struct FBodyParts
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadWrite)
    EBodyPart PartType;

    UPROPERTY(EditAnywhere, BlueprintReadWrite)
    float CurrHealth;
    
    UPROPERTY(EditAnywhere, BlueprintReadWrite)
    float MaxHealth;

};