// компонент инвентаря

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Components/Inventory/InventoryTypes.h"
#include "InventoryComponent.generated.h"

class AInventoryWorldItem;
class UInventoryItemDefinition;

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnInventoryChanged);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnInventoryEquipmentChanged);

// Компонент инвентаря. Хранит предметы в сетке (EFT-стиль).
UCLASS(ClassGroup = (Inventory), meta = (BlueprintSpawnableComponent))
class ANLIGHT_API UInventoryComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UInventoryComponent();

	// Контейнеры инвентаря (рюкзак, карманы и т.д.)
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Inventory")
	TArray<FContainerData> Containers;

	// Вызывается при любом изменении инвентаря
	UPROPERTY(BlueprintAssignable, Category = "Inventory")
	FOnInventoryChanged OnInventoryChanged;

	// Вызывается, когда изменился один из двух оружейных слотов.
	UPROPERTY(BlueprintAssignable, Category = "Inventory|Equipment")
	FOnInventoryEquipmentChanged OnEquipmentChanged;

	// Добавляет предмет по отдельным параметрам
	UFUNCTION(BlueprintCallable, Category = "Inventory")
	int32 AddItem(FName ItemId, int32 Quantity = 1, int32 MaxStackSize = 99,
		TSubclassOf<AInventoryWorldItem> WorldItemClass = nullptr,
		int32 ItemWidth = 1, int32 ItemHeight = 1);

	// Основной способ добавления: все настройки из Data Asset
	UFUNCTION(BlueprintCallable, Category = "Inventory")
	int32 AddItemDefinition(UInventoryItemDefinition* ItemDefinition, int32 Quantity = 1);

	// Удаляет предметы из стаков
	UFUNCTION(BlueprintCallable, Category = "Inventory")
	int32 RemoveItem(FName ItemId, int32 Quantity = 1);

	// Сколько всего предметов данного типа
	UFUNCTION(BlueprintPure, Category = "Inventory")
	int32 GetItemCount(FName ItemId) const;
	// Общий вес всех предметов в граммах
	UFUNCTION(BlueprintPure, Category = "Inventory")
	int32 GetTotalWeightGrams() const;
	// Contents only for a grid; equipped weight includes the worn bag AND its contents.
	UFUNCTION(BlueprintPure, Category = "Inventory")
	int32 GetStorageWeightGrams(EInventoryStorage Storage) const;
	UFUNCTION(BlueprintPure, Category = "Inventory|Equipment")
	int32 GetEquippedWeightGrams() const;



	// Проверка: можно ли разместить предмет в указанной позиции
	UFUNCTION(BlueprintPure, Category = "Inventory")
	bool CanPlaceItem(const FInventoryItemStack& Item, int32 ContainerIndex, int32 PosX, int32 PosY) const;

	// Ищет первое свободное место для предмета
	UFUNCTION(BlueprintPure, Category = "Inventory")
	bool FindFreeSpace(const FInventoryItemStack& Item, int32& OutContainerIndex, int32& OutPosX, int32& OutPosY) const;

	// Перемещает предмет на новую позицию
	UFUNCTION(BlueprintCallable, Category = "Inventory")
	bool MoveItem(int32 StackIndex, int32 NewContainerIndex, int32 NewPosX, int32 NewPosY);

	// Перекладывает выбранный стак из рюкзака в оружейный слот.
	// Функция принимает только предметы с категорией Weapon.
	UFUNCTION(BlueprintCallable, Category = "Inventory|Equipment")
	bool EquipWeapon(int32 StackIndex, EWeaponEquipmentSlot Slot);
	bool EquipWeaponFromStorage(EInventoryStorage Storage, int32 StackIndex, EWeaponEquipmentSlot Slot);

	// Возвращает оружие из слота в первое свободное место рюкзака.
	UFUNCTION(BlueprintCallable, Category = "Inventory|Equipment")
	bool UnequipWeapon(EWeaponEquipmentSlot Slot);

	UFUNCTION(BlueprintPure, Category = "Inventory|Equipment")
	FInventoryItemStack GetEquippedWeapon(EWeaponEquipmentSlot Slot) const;

	UFUNCTION(BlueprintPure, Category = "Inventory|Equipment")
	bool HasEquippedWeapon(EWeaponEquipmentSlot Slot) const;

	UFUNCTION(BlueprintCallable, Category = "Inventory|Armor")
	bool EquipPlateCarrier(EInventoryStorage Storage, int32 StackIndex);
	UFUNCTION(BlueprintCallable, Category = "Inventory|Armor")
	bool UnequipPlateCarrier();
	UFUNCTION(BlueprintCallable, Category = "Inventory|Armor")
	bool InsertPlate(EInventoryStorage Storage, int32 StackIndex);
	UFUNCTION(BlueprintCallable, Category = "Inventory|Armor")
	bool RemovePlate();
	UFUNCTION(BlueprintPure, Category = "Inventory|Armor")
	FInventoryItemStack GetEquippedPlateCarrier() const { return EquippedPlateCarrier; }
	UFUNCTION(BlueprintPure, Category = "Inventory|Armor")
	bool HasEquippedPlateCarrier() const { return EquippedPlateCarrier.IsValid(); }
	// Applies wear to the installed plate and returns post-armor torso damage.
	float ApplyTorsoArmor(float IncomingDamage);

	UFUNCTION(BlueprintCallable, Category = "Inventory|Backpack")
	bool EquipBackpack(int32 StackIndex);

	UFUNCTION(BlueprintCallable, Category = "Inventory|Backpack")
	bool UnequipBackpack();

	UFUNCTION(BlueprintPure, Category = "Inventory|Backpack")
	FInventoryItemStack GetEquippedBackpack() const { return EquippedBackpack; }

	UFUNCTION(BlueprintPure, Category = "Inventory|Backpack")
	bool HasEquippedBackpack() const;

	UFUNCTION(BlueprintPure, Category = "Inventory|Backpack")
	FContainerData GetStorageGrid(EInventoryStorage Storage) const;

	UFUNCTION(BlueprintPure, Category = "Inventory|Backpack")
	TArray<FInventoryItemStack> GetStorageItems(EInventoryStorage Storage) const { return GetItemsInStorage(Storage); }

	// Whole-stack transfer. Failure leaves BOTH containers unchanged.
	// Negative coordinates request automatic placement (and merging of ordinary stacks).
	UFUNCTION(BlueprintCallable, Category = "Inventory|Backpack")
	bool TransferItem(EInventoryStorage From, int32 StackIndex, EInventoryStorage To, int32 X = -1, int32 Y = -1, int32 Rotation = -1);

	UFUNCTION(BlueprintCallable, Category = "Inventory")
	bool DropStack(EInventoryStorage Storage, int32 StackIndex, int32 Quantity = 1, float ForwardDistance = 150.0f);

	UFUNCTION(BlueprintCallable, Category = "Inventory")
	bool RemoveFromStack(EInventoryStorage Storage, int32 StackIndex, int32 Quantity = 1);

	// World pickup hands over the original instance instead of creating a fresh bag.
	int32 AddItemStack(const FInventoryItemStack& Stack);
	const TArray<FInventoryItemStack>& GetItemsInStorage(EInventoryStorage Storage) const;
	static int32 GetStackWeightGrams(const FInventoryItemStack& Stack);

	// Копия всех стаков для Blueprint
	UFUNCTION(BlueprintPure, Category = "Inventory")
	TArray<FInventoryItemStack> GetItemStacks() const
	{
		return ItemStacks;
	}

	// Создаёт предмет перед персонажем
	UFUNCTION(BlueprintCallable, Category = "Inventory")
	bool DropItem(FName ItemId, int32 Quantity = 1, float ForwardDistance = 150.0f);

	// Константная ссылка на стаки (для C++)
	const TArray<FInventoryItemStack>& GetItems() const
	{
		return ItemStacks;
	}

protected:
	virtual void BeginPlay() override;

private:
	// Общая внутренняя функция для добавления
	int32 AddItemInternal(FName ItemId, int32 Quantity, int32 MaxStackSize,
		TSubclassOf<AInventoryWorldItem> WorldItemClass, UInventoryItemDefinition* ItemDefinition,
		int32 ItemWidth = 1, int32 ItemHeight = 1, int32 Rotation = 0);

	// Внутренняя проверка умеет не учитывать перемещаемый стак.
	bool CanPlaceItemInternal(const FInventoryItemStack& Item, int32 ContainerIndex,
		int32 PosX, int32 PosY, int32 IgnoreStackIndex) const;

	FInventoryItemStack* GetEquipmentSlot(EWeaponEquipmentSlot Slot);
	const FInventoryItemStack* GetEquipmentSlot(EWeaponEquipmentSlot Slot) const;
	TArray<FInventoryItemStack>* GetMutableItems(EInventoryStorage Storage);
	bool SpawnDroppedStack(const FInventoryItemStack& Stack, float ForwardDistance);
	int32 AddToEquippedBackpack(const FInventoryItemStack& Prototype, int32 Quantity);

	// Все предметы в инвентаре
	UPROPERTY(VisibleAnywhere, Category = "Inventory", meta = (AllowPrivateAccess = "true"))
	TArray<FInventoryItemStack> ItemStacks;

	UPROPERTY(VisibleAnywhere, Category = "Inventory|Equipment", meta = (AllowPrivateAccess = "true"))
	FInventoryItemStack SlingWeapon;

	UPROPERTY(VisibleAnywhere, Category = "Inventory|Equipment", meta = (AllowPrivateAccess = "true"))
	FInventoryItemStack SecondaryWeapon;

	UPROPERTY(VisibleAnywhere, Category = "Inventory|Equipment", meta = (AllowPrivateAccess = "true"))
	FInventoryItemStack EquippedBackpack;

	UPROPERTY(VisibleAnywhere, Category = "Inventory|Equipment", meta = (AllowPrivateAccess = "true"))
	FInventoryItemStack EquippedPlateCarrier;
};
