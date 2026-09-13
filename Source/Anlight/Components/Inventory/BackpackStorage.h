#pragma once

#include "CoreMinimal.h"
#include "Components/Inventory/InventoryTypes.h"
#include "BackpackStorage.generated.h"

// Runtime state travels WITH the item. Never store this on a shared Data Asset.
// Backpacks cannot contain other backpacks, so this object graph is acyclic.
UCLASS(BlueprintType, DefaultToInstanced, EditInlineNew)
class ANLIGHT_API UBackpackStorage : public UObject
{
	GENERATED_BODY()

public:
	static void InitializeInstance(FInventoryItemStack& Stack);

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Backpack")
	FContainerData Grid;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Backpack")
	TArray<FInventoryItemStack> Items;
};
