#include "Components/Inventory/PlateCarrierStorage.h"
#include "Items/InventoryItemDefinition.h"

void UPlateCarrierStorage::InitializeInstance(FInventoryItemStack& Stack)
{
	if (!Stack.Definition) return;
	const auto Category = Stack.Definition->ItemCategory;
	if (Category != EInventoryItemCategory::Plate && Category != EInventoryItemCategory::PlateCarrier) return;
	Stack.Quantity = Stack.MaxStackSize = 1;
	if (!Stack.InstanceId.IsValid()) Stack.InstanceId = FGuid::NewGuid();
	if (Category == EInventoryItemCategory::Plate && Stack.PlateDurability < 0)
		Stack.PlateDurability = Stack.Definition->GetPlateMaxDurability();
	if (Category == EInventoryItemCategory::PlateCarrier && !Stack.PlateCarrierStorage)
		Stack.PlateCarrierStorage = NewObject<UPlateCarrierStorage>();
}
