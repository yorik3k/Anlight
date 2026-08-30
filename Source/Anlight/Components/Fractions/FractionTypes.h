#pragma once

#include "CoreMinimal.h"
#include "FractionTypes.generated.h"

UENUM(BlueprintType)
enum class EFraction : uint8
{
	None UMETA(DisplayName = "Неизвестные"),
	SCF UMETA(DisplayName = "Силы Особого Контроля"),
	Illegals UMETA(DisplayName = "Нелегалы")
};

USTRUCT(BlueprintType)
struct FFractionInfo
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FText DisplayName;
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	UTexture2D* Icon = nullptr;
};