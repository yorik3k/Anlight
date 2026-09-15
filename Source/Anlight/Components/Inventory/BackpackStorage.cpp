#include "Components/Inventory/BackpackStorage.h"
#include "Items/InventoryItemDefinition.h"

void UBackpackStorage::InitializeInstance(FInventoryItemStack& Stack)
{
	if (!Stack.InstanceId.IsValid())
	{
		Stack.InstanceId = FGuid::NewGuid();
	}
	if (Stack.Definition && Stack.Definition->ItemCategory == EInventoryItemCategory::Backpack)
	{
		Stack.Quantity = Stack.MaxStackSize = 1;
		if (!Stack.BackpackStorage)
		{
			// A neutral outer allows the instance to outlive a destroyed pickup actor.
			// Its current owner keeps it alive through the stack's UPROPERTY.
			Stack.BackpackStorage = NewObject<UBackpackStorage>();
			Stack.BackpackStorage->Grid.ContainerId = TEXT("EquippedBackpack");
			Stack.BackpackStorage->Grid.DisplayName = Stack.Definition->DisplayName;
			Stack.BackpackStorage->Grid.Width = FMath::Clamp(Stack.Definition->BackpackColumns, 1, 16);
			Stack.BackpackStorage->Grid.Height = FMath::Clamp(Stack.Definition->BackpackRows, 1, 32);
		}
	}
}
