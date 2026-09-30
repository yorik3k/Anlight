#include "Components/Inventory/InventoryComponent.h"
#include "Components/Inventory/BackpackStorage.h"
#include "Components/Inventory/PlateCarrierStorage.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "Items/InventoryItemDefinition.h"
#include "World/Items/InventoryWorldItem.h"

namespace BackpackInventory
{
	bool IsBackpack(const FInventoryItemStack& Item)
	{
		return Item.Definition && Item.Definition->ItemCategory == EInventoryItemCategory::Backpack;
	}

	bool Fits(const TArray<FInventoryItemStack>& Items, const FContainerData& Grid,
		const FInventoryItemStack& Item, int32 X, int32 Y, int32 Ignore = INDEX_NONE)
	{
		if (!Item.IsValid() || Item.Width < 1 || Item.Height < 1 || X < 0 || Y < 0 ||
			X + Item.Width > Grid.Width || Y + Item.Height > Grid.Height)
		{
			return false;
		}
		for (int32 I = 0; I < Items.Num(); ++I)
		{
			const auto& Other = Items[I];
			if (I == Ignore || Other.ContainerIndex != 0) continue;
			if (X < Other.PositionX + Other.Width && Other.PositionX < X + Item.Width &&
				Y < Other.PositionY + Other.Height && Other.PositionY < Y + Item.Height) return false;
		}
		return true;
	}

	// Work on a proposed array; callers commit only after complete success.
	bool Insert(TArray<FInventoryItemStack>& Items, const FContainerData& Grid,
		FInventoryItemStack Item, int32 X = -1, int32 Y = -1)
	{
		if (X < 0 && Y < 0)
		{
			if (!IsBackpack(Item) && !Item.PlateCarrierStorage && Item.PlateDurability < 0)
			{
				for (auto& Other : Items)
				{
					if (Other.ItemId != Item.ItemId || Other.Definition != Item.Definition ||
						Other.BackpackStorage || Other.MaxStackSize != Item.MaxStackSize) continue;
					const int32 Added = FMath::Min(Item.Quantity, FMath::Max(0, Other.MaxStackSize - Other.Quantity));
					Other.Quantity += Added;
					Item.Quantity -= Added;
					if (Item.Quantity == 0) return true;
				}
			}
			for (Y = 0; Y <= Grid.Height - Item.Height; ++Y)
			{
				for (X = 0; X <= Grid.Width - Item.Width; ++X)
				{
					if (Fits(Items, Grid, Item, X, Y))
					{
						Item.ContainerIndex = 0;
						Item.PositionX = X;
						Item.PositionY = Y;
						Items.Add(Item);
						return true;
					}
				}
			}
			return false;
		}
		if (!Fits(Items, Grid, Item, X, Y)) return false;
		Item.ContainerIndex = 0;
		Item.PositionX = X;
		Item.PositionY = Y;
		Items.Add(Item);
		return true;
	}
}

bool UInventoryComponent::HasEquippedBackpack() const
{
	return EquippedBackpack.IsValid() && EquippedBackpack.BackpackStorage != nullptr;
}

FContainerData UInventoryComponent::GetStorageGrid(EInventoryStorage Storage) const
{
	if (Storage == EInventoryStorage::Backpack && HasEquippedBackpack())
		return EquippedBackpack.BackpackStorage->Grid;
	if (Storage == EInventoryStorage::Base && !Containers.IsEmpty()) return Containers[0];
	FContainerData Empty;
	Empty.Width = Empty.Height = 0;
	return Empty;
}

const TArray<FInventoryItemStack>& UInventoryComponent::GetItemsInStorage(EInventoryStorage Storage) const
{
	if (Storage == EInventoryStorage::Base) return ItemStacks;
	if (HasEquippedBackpack()) return EquippedBackpack.BackpackStorage->Items;
	static const TArray<FInventoryItemStack> Empty;
	return Empty;
}

TArray<FInventoryItemStack>* UInventoryComponent::GetMutableItems(EInventoryStorage Storage)
{
	if (Storage == EInventoryStorage::Base) return &ItemStacks;
	return HasEquippedBackpack() ? &EquippedBackpack.BackpackStorage->Items : nullptr;
}

bool UInventoryComponent::EquipBackpack(int32 StackIndex)
{
	if (!ItemStacks.IsValidIndex(StackIndex)) return false;
	FInventoryItemStack Candidate = ItemStacks[StackIndex];
	if (!Candidate.IsValid() || !BackpackInventory::IsBackpack(Candidate) || Candidate.Quantity != 1) return false;
	UBackpackStorage::InitializeInstance(Candidate);
	TArray<FInventoryItemStack> Proposed = ItemStacks;
	Proposed.RemoveAt(StackIndex);
	if (HasEquippedBackpack() && !BackpackInventory::Insert(Proposed, GetStorageGrid(EInventoryStorage::Base), EquippedBackpack))
		return false;
	Candidate.ContainerIndex = Candidate.PositionX = Candidate.PositionY = INDEX_NONE;
	ItemStacks = MoveTemp(Proposed);
	EquippedBackpack = Candidate;
	OnInventoryChanged.Broadcast();
	OnEquipmentChanged.Broadcast();
	return true;
}

bool UInventoryComponent::UnequipBackpack()
{
	if (!HasEquippedBackpack()) return false;
	TArray<FInventoryItemStack> Proposed = ItemStacks;
	if (!BackpackInventory::Insert(Proposed, GetStorageGrid(EInventoryStorage::Base), EquippedBackpack)) return false;
	ItemStacks = MoveTemp(Proposed);
	EquippedBackpack = FInventoryItemStack();
	OnInventoryChanged.Broadcast();
	OnEquipmentChanged.Broadcast();
	return true;
}

bool UInventoryComponent::EquipWeaponFromStorage(EInventoryStorage Storage, int32 StackIndex, EWeaponEquipmentSlot Slot)
{
	if (Storage == EInventoryStorage::Base) return EquipWeapon(StackIndex, Slot);
	auto* Items = GetMutableItems(Storage);
	auto* Equipment = GetEquipmentSlot(Slot);
	if (!Items || !Equipment || !Items->IsValidIndex(StackIndex)) return false;
	auto Candidate = (*Items)[StackIndex];
	if (!Candidate.Definition || Candidate.Definition->ItemCategory != EInventoryItemCategory::Weapon || Candidate.Quantity != 1) return false;
	auto Proposed = *Items;
	Proposed.RemoveAt(StackIndex);
	if (Equipment->IsValid() && !BackpackInventory::Insert(Proposed, GetStorageGrid(Storage), *Equipment)) return false;
	Candidate.ContainerIndex = Candidate.PositionX = Candidate.PositionY = INDEX_NONE;
	*Items = MoveTemp(Proposed);
	*Equipment = Candidate;
	OnInventoryChanged.Broadcast();
	OnEquipmentChanged.Broadcast();
	return true;
}

bool UInventoryComponent::TransferItem(EInventoryStorage From, int32 StackIndex, EInventoryStorage To, int32 X, int32 Y, int32 Rotation)
{
	if (Rotation < -1 || Rotation > 3) return false;
	auto* Source = GetMutableItems(From);
	auto* Destination = GetMutableItems(To);
	if (!Source || !Destination || !Source->IsValidIndex(StackIndex)) return false;
	FInventoryItemStack Item = (*Source)[StackIndex];
	if (Rotation >= 0) Item.SetRotation(Rotation);
	if (To == EInventoryStorage::Backpack && (BackpackInventory::IsBackpack(Item) || Item.BackpackStorage)) return false;
	if (Source == Destination)
	{
		const bool bFits = From == EInventoryStorage::Base
			? CanPlaceItemInternal(Item, 0, X, Y, StackIndex)
			: BackpackInventory::Fits(*Source, GetStorageGrid(To), Item, X, Y, StackIndex);
		if (!bFits) return false;
		Item.ContainerIndex = 0;
		Item.PositionX = X;
		Item.PositionY = Y;
		(*Source)[StackIndex] = Item;
	}
	else
	{
		TArray<FInventoryItemStack> Proposed = *Destination;
		if (!BackpackInventory::Insert(Proposed, GetStorageGrid(To), Item, X, Y)) return false;
		*Destination = MoveTemp(Proposed);
		Source->RemoveAt(StackIndex);
	}
	OnInventoryChanged.Broadcast();
	return true;
}

int32 UInventoryComponent::AddItemStack(const FInventoryItemStack& Stack)
{
	if (!Stack.IsValid()) return 0;
	if (!BackpackInventory::IsBackpack(Stack) && (!Stack.Definition ||
		(Stack.Definition->ItemCategory != EInventoryItemCategory::Plate && Stack.Definition->ItemCategory != EInventoryItemCategory::PlateCarrier)))
	{
		return AddItemInternal(Stack.ItemId, Stack.Quantity, Stack.MaxStackSize, Stack.WorldItemClass,
			Stack.Definition, Stack.Width, Stack.Height, Stack.RotationQuarterTurns);
	}
	// Backpacks are indivisible, never merge and never create a new identity on pickup.
	if (Stack.Quantity != 1) return 0;
	if (Stack.InstanceId.IsValid())
	{
		if (EquippedBackpack.InstanceId == Stack.InstanceId) return 0;
		for (const auto& Other : ItemStacks) if (Other.InstanceId == Stack.InstanceId) return 0;
	}
	FInventoryItemStack Item = Stack;
	UBackpackStorage::InitializeInstance(Item);
	UPlateCarrierStorage::InitializeInstance(Item);
	int32 Container, X, Y;
	if (!FindFreeSpace(Item, Container, X, Y)) return 0;
	Item.ContainerIndex = Container;
	Item.PositionX = X;
	Item.PositionY = Y;
	ItemStacks.Add(Item);
	OnInventoryChanged.Broadcast();
	return 1;
}

int32 UInventoryComponent::AddToEquippedBackpack(const FInventoryItemStack& Prototype, int32 Quantity)
{
	if (!HasEquippedBackpack() || BackpackInventory::IsBackpack(Prototype) || Prototype.PlateCarrierStorage) return 0;
	auto& Items = EquippedBackpack.BackpackStorage->Items;
	int32 Remaining = Quantity;
	for (auto& Item : Items)
	{
		if (Item.ItemId != Prototype.ItemId || Item.Definition != Prototype.Definition || Item.MaxStackSize != Prototype.MaxStackSize ||
			Item.PlateDurability >= 0 || Prototype.PlateDurability >= 0) continue;
		const int32 Added = FMath::Min(Remaining, FMath::Max(0, Item.MaxStackSize - Item.Quantity));
		Item.Quantity += Added;
		Remaining -= Added;
	}
	while (Remaining > 0)
	{
		auto Item = Prototype;
		Item.Quantity = FMath::Min(Remaining, Prototype.MaxStackSize);
		if (Item.PlateDurability >= 0) Item.InstanceId = FGuid::NewGuid();
		UBackpackStorage::InitializeInstance(Item);
		UPlateCarrierStorage::InitializeInstance(Item);
		if (!BackpackInventory::Insert(Items, GetStorageGrid(EInventoryStorage::Backpack), Item)) break;
		Remaining -= Item.Quantity;
	}
	return Quantity - Remaining;
}

bool UInventoryComponent::RemoveFromStack(EInventoryStorage Storage, int32 StackIndex, int32 Quantity)
{
	auto* Items = GetMutableItems(Storage);
	if (!Items || !Items->IsValidIndex(StackIndex) || Quantity < 1 || Quantity > (*Items)[StackIndex].Quantity) return false;
	// Generic consumption must never silently destroy a container and its contents.
	if (BackpackInventory::IsBackpack((*Items)[StackIndex]) || (*Items)[StackIndex].PlateCarrierStorage ||
		(*Items)[StackIndex].PlateDurability >= 0) return false;
	(*Items)[StackIndex].Quantity -= Quantity;
	if ((*Items)[StackIndex].Quantity == 0) Items->RemoveAt(StackIndex);
	OnInventoryChanged.Broadcast();
	return true;
}

bool UInventoryComponent::SpawnDroppedStack(const FInventoryItemStack& Stack, float ForwardDistance)
{
	if (!GetOwner() || !GetWorld() || !Stack.IsValid()) return false;
	const FTransform Transform(GetOwner()->GetActorRotation(), GetOwner()->GetActorLocation()
		+ GetOwner()->GetActorForwardVector() * ForwardDistance + FVector(0, 0, 50));
	TSubclassOf<AInventoryWorldItem> DropClass = Stack.WorldItemClass;
	if (!DropClass) DropClass = AInventoryWorldItem::StaticClass();
	auto* Dropped = GetWorld()->SpawnActorDeferred<AInventoryWorldItem>(DropClass, Transform,
		GetOwner(), Cast<APawn>(GetOwner()), ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn);
	if (!Dropped) return false;
	Dropped->InitializeItemStack(Stack);
	Dropped->FinishSpawning(Transform);
	if (!IsValid(Dropped) || Dropped->IsActorBeingDestroyed()) return false;
	Dropped->SetDroppedPhysicsEnabled(true);
	return true;
}

bool UInventoryComponent::DropStack(EInventoryStorage Storage, int32 StackIndex, int32 Quantity, float ForwardDistance)
{
	auto* Items = GetMutableItems(Storage);
	if (!Items || !Items->IsValidIndex(StackIndex) || Quantity < 1 || Quantity > (*Items)[StackIndex].Quantity) return false;
	FInventoryItemStack Payload = (*Items)[StackIndex];
	Payload.Quantity = Quantity;
	if (Quantity != (*Items)[StackIndex].Quantity) Payload.InstanceId = FGuid::NewGuid();
	if (!SpawnDroppedStack(Payload, ForwardDistance)) return false;
	(*Items)[StackIndex].Quantity -= Quantity;
	if ((*Items)[StackIndex].Quantity == 0) Items->RemoveAt(StackIndex);
	OnInventoryChanged.Broadcast();
	return true;
}

int32 UInventoryComponent::GetStackWeightGrams(const FInventoryItemStack& Stack)
{
	if (!Stack.IsValid()) return 0;
	int32 Weight = (Stack.Definition ? Stack.Definition->WeightGrams : 500) * Stack.Quantity;
	if (Stack.BackpackStorage)
	{
		// No recursion: nested backpacks are prohibited.
		for (const auto& Item : Stack.BackpackStorage->Items)
			Weight += GetStackWeightGrams(Item);
	}
	if (Stack.PlateCarrierStorage && Stack.PlateCarrierStorage->HasPlate())
		Weight += GetStackWeightGrams(Stack.PlateCarrierStorage->Plate);
	return Weight;
}
