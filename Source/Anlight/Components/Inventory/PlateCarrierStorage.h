#pragma once

#include "CoreMinimal.h"
#include "Components/Inventory/InventoryTypes.h"
#include "PlateCarrierStorage.generated.h"

// One carrier owns one physical plate. Neither state belongs to the shared DA.
UCLASS(BlueprintType, DefaultToInstanced, EditInlineNew)
class ANLIGHT_API UPlateCarrierStorage : public UObject
{
	GENERATED_BODY()

public:
	static void InitializeInstance(FInventoryItemStack& Stack);

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Armor")
	FInventoryItemStack Plate;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Armor")
	int32 MaxPlateDurability = 0;

	bool HasPlate() const { return Plate.IsValid(); }
	float GetPlateDurabilityPercent() const
	{
		return HasPlate() && MaxPlateDurability > 0
			? 100.0f * FMath::Clamp(Plate.PlateDurability, 0, MaxPlateDurability) / MaxPlateDurability : 0.0f;
	}
};
