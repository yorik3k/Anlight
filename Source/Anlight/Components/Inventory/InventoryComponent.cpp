// логика инвентаря

#include "Components/Inventory/InventoryComponent.h"
#include "Components/Inventory/BackpackStorage.h"
#include "Components/Inventory/PlateCarrierStorage.h"

#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "Items/InventoryItemDefinition.h"
#include "World/Items/InventoryWorldItem.h"

UInventoryComponent::UInventoryComponent()
{
	// Инвентарь меняется только по вызову функций, поэтому Tick ему не нужен.
	PrimaryComponentTick.bCanEverTick = false;

	// Создаём базовый рюкзак: восемь колонок и шестнадцать строк.
	// Конкретный предмет всё ещё может занимать сразу несколько клеток.
	if (Containers.IsEmpty())
	{
		FContainerData Backpack;
		Backpack.ContainerId = FName(TEXT("Backpack"));
		Backpack.DisplayName = FText::FromString(TEXT("Рюкзак"));
		Backpack.Width = 8;
		Backpack.Height = 16;
		Containers.Add(Backpack);
	}
}

void UInventoryComponent::BeginPlay()
{
	Super::BeginPlay();
}

int32 UInventoryComponent::AddItem(const FName ItemId, const int32 Quantity,
	const int32 MaxStackSize, const TSubclassOf<AInventoryWorldItem> WorldItemClass,
	const int32 ItemWidth, const int32 ItemHeight)
{
	return AddItemInternal(ItemId, Quantity, MaxStackSize, WorldItemClass, nullptr, ItemWidth, ItemHeight);
}

int32 UInventoryComponent::AddItemDefinition(UInventoryItemDefinition* ItemDefinition, const int32 Quantity)
{
	if (!ItemDefinition || ItemDefinition->ItemId.IsNone())
	{
		return 0;
	}

	return AddItemInternal(
		ItemDefinition->ItemId,
		Quantity,
		(ItemDefinition->ItemCategory == EInventoryItemCategory::Weapon || ItemDefinition->ItemCategory == EInventoryItemCategory::Backpack ||
		 ItemDefinition->ItemCategory == EInventoryItemCategory::Plate || ItemDefinition->ItemCategory == EInventoryItemCategory::PlateCarrier)
			? 1
			: ItemDefinition->MaxStackSize,
		ItemDefinition->WorldItemClass,
		ItemDefinition,
		ItemDefinition->Width,
		ItemDefinition->Height);
}

int32 UInventoryComponent::AddItemInternal(const FName ItemId, const int32 Quantity,
	const int32 MaxStackSize, const TSubclassOf<AInventoryWorldItem> WorldItemClass,
	UInventoryItemDefinition* ItemDefinition, const int32 ItemWidth, const int32 ItemHeight, const int32 Rotation)
{
	if (ItemId.IsNone() || Quantity <= 0)
	{
		return 0;
	}

	const int32 SafeMaxStackSize = FMath::Max(1, MaxStackSize);
	const int32 SafeWidth = FMath::Max(1, ItemWidth);
	const int32 SafeHeight = FMath::Max(1, ItemHeight);
	int32 Remaining = Quantity;

	// Сначала заполняем уже существующие неполные стаки этого предмета.
	for (FInventoryItemStack& Stack : ItemStacks)
	{
		if (Stack.ItemId != ItemId || Stack.Quantity >= Stack.MaxStackSize || Stack.BackpackStorage ||
			(ItemDefinition && (ItemDefinition->ItemCategory == EInventoryItemCategory::Backpack ||
			 ItemDefinition->ItemCategory == EInventoryItemCategory::Plate || ItemDefinition->ItemCategory == EInventoryItemCategory::PlateCarrier)))
		{
			continue;
		}

		const int32 AddedToStack = FMath::Min(Remaining, Stack.MaxStackSize - Stack.Quantity);
		Stack.Quantity += AddedToStack;
		Remaining -= AddedToStack;

		// Дополняем данные, если старый стак был создан без них
		if (!Stack.WorldItemClass && WorldItemClass)
		{
			Stack.WorldItemClass = WorldItemClass;
		}
		if (!Stack.Definition && ItemDefinition)
		{
			Stack.Definition = ItemDefinition;
		}

		if (Remaining == 0)
		{
			break;
		}
	}

	// Остаток раскладываем по новым стакам
	while (Remaining > 0)
	{
		FInventoryItemStack NewStack;
		NewStack.ItemId = ItemId;
		NewStack.MaxStackSize = SafeMaxStackSize;
		NewStack.Quantity = FMath::Min(Remaining, SafeMaxStackSize);
		NewStack.WorldItemClass = WorldItemClass;
		NewStack.Definition = ItemDefinition;
		NewStack.Width = SafeWidth;
		NewStack.Height = SafeHeight;
		NewStack.RotationQuarterTurns = Rotation;
		UBackpackStorage::InitializeInstance(NewStack);
		UPlateCarrierStorage::InitializeInstance(NewStack);

		// Ищем свободное место в сетке
		int32 ContainerIdx, PosX, PosY;
		if (!FindFreeSpace(NewStack, ContainerIdx, PosX, PosY))
		{
			// Нет места — прекращаем добавление
			break;
		}

		NewStack.ContainerIndex = ContainerIdx;
		NewStack.PositionX = PosX;
		NewStack.PositionY = PosY;

		ItemStacks.Add(NewStack);
		Remaining -= NewStack.Quantity;
	}

	// Pickups prefer the base inventory, then available space in the worn bag.
	if (Remaining > 0 && HasEquippedBackpack() &&
		(!ItemDefinition || (ItemDefinition->ItemCategory != EInventoryItemCategory::Backpack && ItemDefinition->ItemCategory != EInventoryItemCategory::PlateCarrier)))
	{
		FInventoryItemStack Prototype;
		Prototype.ItemId = ItemId;
		Prototype.Definition = ItemDefinition;
		Prototype.WorldItemClass = WorldItemClass;
		Prototype.MaxStackSize = SafeMaxStackSize;
		Prototype.Width = SafeWidth;
		Prototype.Height = SafeHeight;
		Prototype.RotationQuarterTurns = Rotation;
		UPlateCarrierStorage::InitializeInstance(Prototype);
		Remaining -= AddToEquippedBackpack(Prototype, Remaining);
	}
	const int32 Added = Quantity - Remaining;
	if (Added > 0)
	{
		// Интерфейс подписан на это событие и сам обновит сетку.
		OnInventoryChanged.Broadcast();
	}

	return Added;
}

int32 UInventoryComponent::RemoveItem(const FName ItemId, const int32 Quantity)
{
	if (ItemId.IsNone() || Quantity <= 0)
	{
		return 0;
	}

	int32 Remaining = Quantity;
	// Идём с конца, чтобы удаление пустого стака не сбивало индексы.
	for (int32 Index = ItemStacks.Num() - 1; Index >= 0 && Remaining > 0; --Index)
	{
		FInventoryItemStack& Stack = ItemStacks[Index];
		if (Stack.ItemId != ItemId || Stack.BackpackStorage || Stack.PlateCarrierStorage ||
			Stack.PlateDurability >= 0)
		{
			continue;
		}

		const int32 RemovedFromStack = FMath::Min(Remaining, Stack.Quantity);
		Stack.Quantity -= RemovedFromStack;
		Remaining -= RemovedFromStack;

		if (Stack.Quantity == 0)
		{
			ItemStacks.RemoveAt(Index);
		}
	}

	const int32 Removed = Quantity - Remaining;
	if (Removed > 0)
	{
		OnInventoryChanged.Broadcast();
	}

	return Removed;
}

int32 UInventoryComponent::GetItemCount(const FName ItemId) const
{
	int32 Total = 0;
	for (const FInventoryItemStack& Stack : ItemStacks)
	{
		if (Stack.ItemId == ItemId)
		{
			Total += Stack.Quantity;
		}
	}

	return Total;
}

bool UInventoryComponent::CanPlaceItem(const FInventoryItemStack& Item,
	const int32 ContainerIndex, const int32 PosX, const int32 PosY) const
{
	return CanPlaceItemInternal(Item, ContainerIndex, PosX, PosY, INDEX_NONE);
}

bool UInventoryComponent::CanPlaceItemInternal(const FInventoryItemStack& Item,
	const int32 ContainerIndex, const int32 PosX, const int32 PosY,
	const int32 IgnoreStackIndex) const
{
	// Проверяем, что контейнер существует
	if (!Containers.IsValidIndex(ContainerIndex))
	{
		return false;
	}

	const FContainerData& Container = Containers[ContainerIndex];

	// Проверяем границы: позиция не отрицательная и предмет не выходит за пределы
	if (PosX < 0 || PosY < 0 ||
		PosX + Item.Width > Container.Width ||
		PosY + Item.Height > Container.Height)
	{
		return false;
	}

	// Проверяем пересечение с другими предметами
	for (int32 OtherIndex = 0; OtherIndex < ItemStacks.Num(); ++OtherIndex)
	{
		if (OtherIndex == IgnoreStackIndex)
		{
			continue;
		}

		const FInventoryItemStack& Other = ItemStacks[OtherIndex];
		// Пропускаем предметы из других контейнеров или неразмещённые
		if (Other.ContainerIndex != ContainerIndex ||
			Other.PositionX < 0 || Other.PositionY < 0)
		{
			continue;
		}

		// Проверяем пересечение прямоугольников
		// Если хотя бы одно условие истинно — прямоугольники НЕ пересекаются
		const bool bNoOverlap =
			PosX + Item.Width <= Other.PositionX ||      // Новый левее существующего
			Other.PositionX + Other.Width <= PosX ||      // Новый правее существующего
			PosY + Item.Height <= Other.PositionY ||      // Новый выше существующего
			Other.PositionY + Other.Height <= PosY;       // Новый ниже существующего

		if (!bNoOverlap)
		{
			// Прямоугольники пересекаются — место занято
			return false;
		}
	}

	return true;
}

bool UInventoryComponent::FindFreeSpace(const FInventoryItemStack& Item,
	int32& OutContainerIndex, int32& OutPosX, int32& OutPosY) const
{
	// Перебираем все контейнеры
	for (int32 ContainerIdx = 0; ContainerIdx < Containers.Num(); ++ContainerIdx)
	{
		const FContainerData& Container = Containers[ContainerIdx];

		// Перебираем все возможные позиции
		// От 0 до (Container.Height - Item.Height) — чтобы предмет не выходил за границы
		for (int32 Y = 0; Y <= Container.Height - Item.Height; ++Y)
		{
			for (int32 X = 0; X <= Container.Width - Item.Width; ++X)
			{
				if (CanPlaceItem(Item, ContainerIdx, X, Y))
				{
					OutContainerIndex = ContainerIdx;
					OutPosX = X;
					OutPosY = Y;
					return true;
				}
			}
		}
	}

	return false;
}

bool UInventoryComponent::MoveItem(const int32 StackIndex,
	const int32 NewContainerIndex, const int32 NewPosX, const int32 NewPosY)
{
	if (!ItemStacks.IsValidIndex(StackIndex))
	{
		return false;
	}

	FInventoryItemStack& Item = ItemStacks[StackIndex];

	// Проверяем, можно ли разместить в новой позиции
	if (!CanPlaceItemInternal(Item, NewContainerIndex, NewPosX, NewPosY, StackIndex))
	{
		return false;
	}

	// Перемещаем
	Item.ContainerIndex = NewContainerIndex;
	Item.PositionX = NewPosX;
	Item.PositionY = NewPosY;

	OnInventoryChanged.Broadcast();
	return true;
}

FInventoryItemStack* UInventoryComponent::GetEquipmentSlot(const EWeaponEquipmentSlot Slot)
{
	switch (Slot)
	{
	case EWeaponEquipmentSlot::Sling:
		return &SlingWeapon;
	case EWeaponEquipmentSlot::Secondary:
		return &SecondaryWeapon;
	default:
		return nullptr;
	}
}

const FInventoryItemStack* UInventoryComponent::GetEquipmentSlot(const EWeaponEquipmentSlot Slot) const
{
	switch (Slot)
	{
	case EWeaponEquipmentSlot::Sling:
		return &SlingWeapon;
	case EWeaponEquipmentSlot::Secondary:
		return &SecondaryWeapon;
	default:
		return nullptr;
	}
}

bool UInventoryComponent::EquipWeapon(const int32 StackIndex, const EWeaponEquipmentSlot Slot)
{
	FInventoryItemStack* EquipmentSlot = GetEquipmentSlot(Slot);
	if (!EquipmentSlot || !ItemStacks.IsValidIndex(StackIndex))
	{
		return false;
	}

	const FInventoryItemStack SelectedWeapon = ItemStacks[StackIndex];
	if (!SelectedWeapon.IsValid() || !SelectedWeapon.Definition ||
		SelectedWeapon.Definition->ItemCategory != EInventoryItemCategory::Weapon)
	{
		return false;
	}

	// Оружие всегда занимает отдельный стак. Так один автомат не сможет
	// случайно превратиться в несколько автоматов внутри оружейного слота.
	if (SelectedWeapon.Quantity != 1)
	{
		return false;
	}

	// Сначала освобождаем место выбранного оружия. Если в слоте уже было
	// другое оружие, именно в освободившийся рюкзак его можно вернуть.
	ItemStacks.RemoveAt(StackIndex);
	const FInventoryItemStack PreviousWeapon = *EquipmentSlot;
	if (PreviousWeapon.IsValid())
	{
		int32 ContainerIndex = INDEX_NONE;
		int32 PosX = INDEX_NONE;
		int32 PosY = INDEX_NONE;
		if (!FindFreeSpace(PreviousWeapon, ContainerIndex, PosX, PosY))
		{
			// Возвращаем всё как было, если старое оружие не помещается.
			ItemStacks.Insert(SelectedWeapon, StackIndex);
			return false;
		}

		FInventoryItemStack ReturnedWeapon = PreviousWeapon;
		ReturnedWeapon.ContainerIndex = ContainerIndex;
		ReturnedWeapon.PositionX = PosX;
		ReturnedWeapon.PositionY = PosY;
		ItemStacks.Add(ReturnedWeapon);
	}

	*EquipmentSlot = SelectedWeapon;
	EquipmentSlot->ContainerIndex = INDEX_NONE;
	EquipmentSlot->PositionX = INDEX_NONE;
	EquipmentSlot->PositionY = INDEX_NONE;

	OnInventoryChanged.Broadcast();
	OnEquipmentChanged.Broadcast();
	return true;
}

bool UInventoryComponent::UnequipWeapon(const EWeaponEquipmentSlot Slot)
{
	FInventoryItemStack* EquipmentSlot = GetEquipmentSlot(Slot);
	if (!EquipmentSlot || !EquipmentSlot->IsValid())
	{
		return false;
	}

	int32 ContainerIndex = INDEX_NONE;
	int32 PosX = INDEX_NONE;
	int32 PosY = INDEX_NONE;
	if (!FindFreeSpace(*EquipmentSlot, ContainerIndex, PosX, PosY))
	{
		return false;
	}

	FInventoryItemStack ReturnedWeapon = *EquipmentSlot;
	ReturnedWeapon.ContainerIndex = ContainerIndex;
	ReturnedWeapon.PositionX = PosX;
	ReturnedWeapon.PositionY = PosY;
	ItemStacks.Add(ReturnedWeapon);
	*EquipmentSlot = FInventoryItemStack();

	OnInventoryChanged.Broadcast();
	OnEquipmentChanged.Broadcast();
	return true;
}

FInventoryItemStack UInventoryComponent::GetEquippedWeapon(const EWeaponEquipmentSlot Slot) const
{
	if (const FInventoryItemStack* EquipmentSlot = GetEquipmentSlot(Slot))
	{
		return *EquipmentSlot;
	}

	return FInventoryItemStack();
}

bool UInventoryComponent::HasEquippedWeapon(const EWeaponEquipmentSlot Slot) const
{
	const FInventoryItemStack* EquipmentSlot = GetEquipmentSlot(Slot);
	return EquipmentSlot && EquipmentSlot->IsValid();
}

bool UInventoryComponent::DropItem(const FName ItemId, const int32 Quantity, const float ForwardDistance)
{
	// An ItemId cannot distinguish physical containers or worn plates. Legacy callers may drop
	// a single unambiguous instance only; UI uses DropStack for the exact selection.
	for (int32 Index = 0; Index < ItemStacks.Num(); ++Index)
	{
		if (ItemStacks[Index].ItemId == ItemId && (ItemStacks[Index].BackpackStorage ||
			ItemStacks[Index].PlateCarrierStorage || ItemStacks[Index].PlateDurability >= 0))
		{
			return Quantity == 1 && GetItemCount(ItemId) == 1 &&
				DropStack(EInventoryStorage::Base, Index, 1, ForwardDistance);
		}
	}
	// Сначала убеждаемся, что предметы есть и что владелец находится в игровом мире.
	if (Quantity <= 0 || GetItemCount(ItemId) < Quantity || !GetOwner() || !GetWorld())
	{
		return false;
	}

	// Берём класс мира и Data Asset из первого подходящего стака.
	TSubclassOf<AInventoryWorldItem> DropClass = AInventoryWorldItem::StaticClass();
	UInventoryItemDefinition* Definition = nullptr;
	int32 MaxStackSize = Quantity;
	for (const FInventoryItemStack& Stack : ItemStacks)
	{
		if (Stack.ItemId == ItemId)
		{
			MaxStackSize = Stack.MaxStackSize;
			if (Stack.WorldItemClass)
			{
				DropClass = Stack.WorldItemClass;
			}
			Definition = Stack.Definition;
			break;
		}
	}

	const FVector SpawnLocation = GetOwner()->GetActorLocation()
		+ GetOwner()->GetActorForwardVector() * ForwardDistance
		+ FVector(0.0f, 0.0f, 50.0f);
	const FTransform SpawnTransform(GetOwner()->GetActorRotation(), SpawnLocation);

	// Deferred Spawn позволяет записать данные предмета до запуска Construction Script.
	AInventoryWorldItem* DroppedItem = GetWorld()->SpawnActorDeferred<AInventoryWorldItem>(
		DropClass,
		SpawnTransform,
		GetOwner(),
		Cast<APawn>(GetOwner()),
		ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn);

	if (!DroppedItem)
	{
		return false;
	}

	if (Definition)
	{
		DroppedItem->InitializeItemDefinition(Definition, Quantity);
	}
	else
	{
		DroppedItem->InitializeItem(ItemId, Quantity, MaxStackSize);
	}
	DroppedItem->FinishSpawning(SpawnTransform);
	// Blueprint может отменить создание в Construction Script. В таком случае
	// предмет остаётся в рюкзаке, а не исчезает без объекта на карте.
	if (!IsValid(DroppedItem) || DroppedItem->IsActorBeingDestroyed())
	{
		return false;
	}
	DroppedItem->SetDroppedPhysicsEnabled(true);

	// Удаляем предмет из рюкзака только после успешного создания объекта.
	return RemoveItem(ItemId, Quantity) == Quantity;
}
int32 UInventoryComponent::GetTotalWeightGrams() const
{
	// The backpack's contents belong to the equipped item, not to the base grid.
	return GetStorageWeightGrams(EInventoryStorage::Base) + GetEquippedWeightGrams();
}

int32 UInventoryComponent::GetStorageWeightGrams(EInventoryStorage Storage) const
{
	int32 Weight = 0;
	for (const auto& Stack : GetItemsInStorage(Storage)) Weight += GetStackWeightGrams(Stack);
	return Weight;
}

int32 UInventoryComponent::GetEquippedWeightGrams() const
{
	return GetStackWeightGrams(EquippedBackpack) + GetStackWeightGrams(SlingWeapon) +
		GetStackWeightGrams(SecondaryWeapon) + GetStackWeightGrams(EquippedPlateCarrier);
}
