// данные инвентаря

#pragma once

#include "CoreMinimal.h"
#include "InventoryTypes.generated.h"

class AInventoryWorldItem;
class UInventoryItemDefinition;
class UBackpackStorage;
class UPlateCarrierStorage;

UENUM(BlueprintType)
enum class EInventoryStorage : uint8
{
	Base,
	Backpack
};

// Два оружейных места, которые уже нарисованы в WBP_Inventory.
// None нужен, когда персонаж убрал оружие из рук.
UENUM(BlueprintType)
enum class EWeaponEquipmentSlot : uint8
{
	None,
	Sling,
	Secondary
};

// Один занятый слот инвентаря. Например: пять бинтов в одном стаке.
USTRUCT(BlueprintType)
struct ANLIGHT_API FInventoryItemStack
{
	GENERATED_BODY()

	// Stable identity of this stack/physical backpack, NOT its shared ItemId.
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Inventory")
	FGuid InstanceId;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Instanced, Category = "Inventory|Backpack")
	TObjectPtr<UBackpackStorage> BackpackStorage;

	// Per-instance carrier contents, preserved when equipped, moved or dropped.
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Instanced, Category = "Inventory|Armor")
	TObjectPtr<UPlateCarrierStorage> PlateCarrierStorage;

	// -1 means a new plate; an initialized plate keeps this value when moved.
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Inventory|Armor")
	int32 PlateDurability = -1;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Inventory")
	FName ItemId = NAME_None;

	// Сколько предметов сейчас лежит в этом стаке.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Inventory", meta = (ClampMin = "1"))
	int32 Quantity = 1;

	// Больше этого количества в один стак положить нельзя.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Inventory", meta = (ClampMin = "1"))
	int32 MaxStackSize = 1;

	// Какой объект появится в мире при выбрасывании предмета.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Inventory")
	TSubclassOf<AInventoryWorldItem> WorldItemClass;

	// Data Asset с названием, описанием, иконкой и остальными настройками.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Inventory")
	TObjectPtr<UInventoryItemDefinition> Definition;

	// ===== СЕТКА =====

	// размер предмета в клетках
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Inventory|Grid", meta = (ClampMin = "1"))
	int32 Width = 1;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Inventory|Grid", meta = (ClampMin = "1"))
	int32 Height = 1;

	// Clockwise quarter turns; Width/Height already describe the rotated footprint.
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Inventory|Grid")
	int32 RotationQuarterTurns = 0;

	void SetRotation(int32 Turns)
	{
		Turns = ((Turns % 4) + 4) % 4;
		if ((Turns & 1) != (RotationQuarterTurns & 1)) Swap(Width, Height);
		RotationQuarterTurns = Turns;
	}

	// Позиция левого верхнего угла в сетке.
	// -1 = предмет не размещён, например уже лежит в оружейном слоте.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Inventory|Grid")
	int32 PositionX = -1;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Inventory|Grid")
	int32 PositionY = -1;

	// В каком контейнере лежит (0 = рюкзак, 1 = карманы и т.д.).
	// У экипированного предмета здесь стоит -1.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Inventory|Grid")
	int32 ContainerIndex = 0;

	bool IsValid() const
	{
		// Пустое имя, нулевое количество или неправильный размер стака означают,
		// что такую запись нельзя показывать или подбирать.
		return !ItemId.IsNone() && Quantity > 0 && MaxStackSize > 0;
	}
};

USTRUCT(BlueprintType)
struct ANLIGHT_API FContainerData
{
	GENERATED_BODY()

	// Внутреннее имя контейнера: Backpack, Pockets и так далее.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Container")
	FName ContainerId = NAME_None;

	// Название, которое увидит игрок.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Container")
	FText DisplayName;

	// Базовый рюкзак имеет восемь колонок и шестнадцать строк.
	// Эти значения описывают вместимость, а не размер клетки на экране.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Container", meta = (ClampMin = "1"))
	int32 Width = 8;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Container", meta = (ClampMin = "1"))
	int32 Height = 16;

	// Какие типы предметов можно класть (пусто = всё).
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Container")
	TArray<FName> AllowedItemTypes;
};
