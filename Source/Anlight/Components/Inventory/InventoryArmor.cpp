#include "Components/Inventory/InventoryComponent.h"
#include "Components/Inventory/PlateCarrierStorage.h"
#include "Items/InventoryItemDefinition.h"

namespace
{
	bool IsCategory(const FInventoryItemStack& Stack, EInventoryItemCategory Category)
	{
		return Stack.IsValid() && Stack.Definition && Stack.Definition->ItemCategory == Category && Stack.Quantity == 1;
	}

	void MarkEquipped(FInventoryItemStack& Stack)
	{
		Stack.ContainerIndex = Stack.PositionX = Stack.PositionY = INDEX_NONE;
	}
}

bool UInventoryComponent::EquipPlateCarrier(EInventoryStorage Storage, int32 StackIndex)
{
	if (HasEquippedPlateCarrier()) return false;
	TArray<FInventoryItemStack>* Items = GetMutableItems(Storage);
	if (!Items || !Items->IsValidIndex(StackIndex) ||
		!IsCategory((*Items)[StackIndex], EInventoryItemCategory::PlateCarrier)) return false;
	FInventoryItemStack Carrier = (*Items)[StackIndex];
	UPlateCarrierStorage::InitializeInstance(Carrier);
	Items->RemoveAt(StackIndex);
	MarkEquipped(Carrier);
	EquippedPlateCarrier = Carrier;
	OnInventoryChanged.Broadcast();
	OnEquipmentChanged.Broadcast();
	return true;
}

bool UInventoryComponent::UnequipPlateCarrier()
{
	if (!HasEquippedPlateCarrier()) return false;
	int32 Container, X, Y;
	if (!FindFreeSpace(EquippedPlateCarrier, Container, X, Y)) return false;
	FInventoryItemStack Carrier = EquippedPlateCarrier;
	Carrier.ContainerIndex = Container;
	Carrier.PositionX = X;
	Carrier.PositionY = Y;
	ItemStacks.Add(Carrier);
	EquippedPlateCarrier = FInventoryItemStack();
	OnInventoryChanged.Broadcast();
	OnEquipmentChanged.Broadcast();
	return true;
}

bool UInventoryComponent::InsertPlate(EInventoryStorage Storage, int32 StackIndex)
{
	if (!HasEquippedPlateCarrier()) return false;
	UPlateCarrierStorage::InitializeInstance(EquippedPlateCarrier);
	UPlateCarrierStorage* Holder = EquippedPlateCarrier.PlateCarrierStorage;
	TArray<FInventoryItemStack>* Items = GetMutableItems(Storage);
	if (!Holder || Holder->HasPlate() || !Items || !Items->IsValidIndex(StackIndex) ||
		!IsCategory((*Items)[StackIndex], EInventoryItemCategory::Plate)) return false;
	FInventoryItemStack Plate = (*Items)[StackIndex];
	UPlateCarrierStorage::InitializeInstance(Plate);
	Items->RemoveAt(StackIndex);
	MarkEquipped(Plate);
	Holder->Plate = Plate;
	Holder->MaxPlateDurability = Plate.Definition->GetPlateMaxDurability();
	OnInventoryChanged.Broadcast();
	OnEquipmentChanged.Broadcast();
	return true;
}

bool UInventoryComponent::RemovePlate()
{
	if (!HasEquippedPlateCarrier() || !EquippedPlateCarrier.PlateCarrierStorage ||
		!EquippedPlateCarrier.PlateCarrierStorage->HasPlate()) return false;
	UPlateCarrierStorage* Holder = EquippedPlateCarrier.PlateCarrierStorage;
	int32 Container, X, Y;
	if (!FindFreeSpace(Holder->Plate, Container, X, Y)) return false;
	FInventoryItemStack Plate = Holder->Plate;
	Plate.ContainerIndex = Container;
	Plate.PositionX = X;
	Plate.PositionY = Y;
	ItemStacks.Add(Plate);
	Holder->Plate = FInventoryItemStack();
	Holder->MaxPlateDurability = 0;
	OnInventoryChanged.Broadcast();
	OnEquipmentChanged.Broadcast();
	return true;
}

float UInventoryComponent::ApplyTorsoArmor(float IncomingDamage)
{
	if (IncomingDamage <= 0.0f || !HasEquippedPlateCarrier()) return IncomingDamage;
	UPlateCarrierStorage* Holder = EquippedPlateCarrier.PlateCarrierStorage;
	if (!Holder || !Holder->HasPlate() || Holder->Plate.PlateDurability <= 0 || !Holder->Plate.Definition)
		return IncomingDamage;
	const float Multiplier = Holder->Plate.Definition->GetPlateDamageMultiplier();
	// 100 wear units per incoming damage point; exact material lifetime is data driven.
	const int32 Wear = FMath::Max(1, FMath::CeilToInt(IncomingDamage * 100.0f));
	Holder->Plate.PlateDurability = FMath::Max(0, Holder->Plate.PlateDurability - Wear);
	OnInventoryChanged.Broadcast();
	return IncomingDamage * Multiplier;
}
