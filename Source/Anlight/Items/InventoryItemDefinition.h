// настройки предмета

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "InventoryItemDefinition.generated.h"

class AInventoryWorldItem;
class USkeletalMesh;
class UStaticMesh;
class UTexture2D;

UENUM(BlueprintType)
enum class EInventoryItemCategory : uint8
{
	Misc,
	Consumable,
	Weapon,
	Armor,
	Ammo,
	Backpack
};

UENUM(BlueprintType)
enum class EItemUsageType : uint8
{
	None,
	PrimitiveMedkit,
	TourniquetType,
	PainkillerItem,
	Antidote,
	Food,
	Water,
	Radioprotector,
	Radioreducer
};
// food type enum
UENUM(BlueprintType)
enum class EFoodType : uint8
{
	None,
	Canned,
	Bakery,
	MeatFish,
	Vegetables,
	SweetsSnacks
};

USTRUCT(BlueprintType)
struct FMedicineProperties
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Medicine")
	float MedicinePower = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Medicine")
	float ToxicityAmount = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Medicine")
	float Duration = 0.0f;

	// Для антидота — скорость вывода токсинов в секунду
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Medicine")
	float ToxinReductionRate = 0.0f;
};

USTRUCT(BlueprintType)
struct FRadiationProperties
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Radiation")
	float ProtectionPercent = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Radiation")
	float ReductionPerSecond = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Radiation")
	float Duration = 0.0f;  
};

USTRUCT(BlueprintType)
struct FFoodProperties
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Food")
	float NutritionValue = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Food")
	float HydrationValue = 0.0f;

	// food type
	UPROPERTY(EditAnywhere,BlueprintReadOnly, Category = "Food")
	EFoodType FoodType = EFoodType::None;

};

USTRUCT(BlueprintType)
struct FWeaponProperties
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Weapon")
	TObjectPtr<USkeletalMesh> EquippedWeaponMesh;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Weapon")
	FTransform EquippedWeaponTransform = FTransform::Identity;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Weapon")
	float WeaponDamage = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Weapon")
	int32 MagazineSize = 1;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Weapon")
	float RoundsPerMinute = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Weapon")
	float ReloadSeconds = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Weapon")
	float Recoil = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Weapon")
	float Spread = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Weapon")
	bool bAutomatic = false;
};

UCLASS(BlueprintType)
class ANLIGHT_API UInventoryItemDefinition : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Item")
	FName ItemId = NAME_None;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Item")
	FText DisplayName;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Item", meta = (MultiLine = "true"))
	FText Description;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Item")
	TObjectPtr<UTexture2D> InventoryIcon;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Item")
	FLinearColor InventoryColor = FLinearColor(0.32f, 0.39f, 0.17f, 1.0f);

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Item")
	EInventoryItemCategory ItemCategory = EInventoryItemCategory::Misc;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Inventory", meta = (ClampMin = "1"))
	int32 MaxStackSize = 1;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Inventory|Grid", meta = (ClampMin = "1"))
	int32 Width = 1;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Inventory|Grid", meta = (ClampMin = "1"))
	int32 Height = 1;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Inventory|Grid", meta = (ClampMin = "0"))
	int32 WeightGrams = 500;

	// Capacity of ONE backpack instance, independent of its exterior footprint.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Item|Backpack", meta = (ClampMin = "1", ClampMax = "16", EditCondition = "ItemCategory == EInventoryItemCategory::Backpack"))
	int32 BackpackColumns = 4;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Item|Backpack", meta = (ClampMin = "1", ClampMax = "32", EditCondition = "ItemCategory == EInventoryItemCategory::Backpack"))
	int32 BackpackRows = 6;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "World")
	TSubclassOf<AInventoryWorldItem> WorldItemClass;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "World")
	TObjectPtr<UStaticMesh> WorldMesh;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "World")
	FTransform WorldMeshTransform = FTransform::Identity;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Item")
	EItemUsageType UsageType = EItemUsageType::None;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Item|Medicine",
		meta = (EditCondition = "UsageType == EItemUsageType::PrimitiveMedkit || UsageType == EItemUsageType::TourniquetType || UsageType == EItemUsageType::PainkillerItem || UsageType == EItemUsageType::Antidote"))
	FMedicineProperties MedicineProps;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Item|Radiation",
		meta = (EditCondition = "UsageType == EItemUsageType::Radioprotector || UsageType == EItemUsageType::Radioreducer"))
	FRadiationProperties RadiationProps;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Item|Food",
		meta = (EditCondition = "UsageType == EItemUsageType::Food || UsageType == EItemUsageType::Water"))
	FFoodProperties FoodProps;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Item|Weapon",
		meta = (EditCondition = "ItemCategory == EInventoryItemCategory::Weapon"))
	FWeaponProperties WeaponProps;
};
