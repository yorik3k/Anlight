// настройки предмета

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "InventoryItemDefinition.generated.h"

class AInventoryWorldItem;
class USkeletalMesh;
class UStaticMesh;
class UTexture2D;

// Общая категория нужна для специальных слотов: оружие нельзя спутать
// с бинтом, едой или будущей бронёй.
UENUM(BlueprintType)
enum class EInventoryItemCategory : uint8
{
	Misc,
	Consumable,
	Weapon,
	Armor,
	Ammo
};

// Тип использования предмета — определяет, какая логика выполнится.
UENUM(BlueprintType)
enum class EItemUsageType : uint8
{
	None,
	PrimitiveMedkit,    // Аптечка (лечит случайную часть тела)
	TourniquetType,     // Жгут/турникет (останавливает кровотечение)
	PainkillerItem,     // Обезболивающее (снимает дебаффы, может давать отравление)
	Antidote,           // Антидот (снижает токсичность)
	Food,               // Еда (восстанавливает сытость)
	Water,              // Вода (утоляет жажду)
	Radioprotector,     // Радиопротектор (снижает накопление радиации)
	Radioreducer        // Декорпоратор (выводит накопленную радиацию)

};

UCLASS(BlueprintType)
class ANLIGHT_API UInventoryItemDefinition : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	// Уникальное имя конкретного предмета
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

	// ===== РАЗМЕРЫ В СЕТКЕ =====
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Inventory|Grid", meta = (ClampMin = "1"))
	int32 Width = 1;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Inventory|Grid", meta = (ClampMin = "1"))
	int32 Height = 1;

	// Blueprint предмета в мире
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "World")
	TSubclassOf<AInventoryWorldItem> WorldItemClass;

	// Модель предмета, когда он лежит на земле. Если поле пустое,
	// Blueprint предмета или тестовый куб продолжат работать как раньше.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "World")
	TObjectPtr<UStaticMesh> WorldMesh;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "World")
	FTransform WorldMeshTransform = FTransform::Identity;

	// Тип использования
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Item")
	EItemUsageType UsageType = EItemUsageType::None;

	// ===== ПАРАМЕТРЫ МЕДИЦИНЫ =====
	// Сила эффекта (лечение, остановка крови, снижение токсичности)
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Item|Medicine")
	float MedicinePower = 0.0f;

	// Сколько отравления даёт (для обезболивающих)
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Item|Medicine")
	float ToxicityAmount = 0.0f;

	// Длительность эффекта (сек) — для обезболивающих
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Item|Medicine")
	float Duration = 0.0f;

	// === параметры радиопротекторов и декорпоратора
	// процент защиты (0.5 = 50%)
	UPROPERTY(EditAnywhere,BlueprintReadOnly,Category = "Item | Radiation")
	float ProtectionPercent = 0.5f;
	// вывод радиации в секунду
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Item|Radiation")
	float ReductionPerSecond = 2.0f;

	// ===== ПАРАМЕТРЫ ЕДЫ =====
	// Сколько сытости восстанавливает
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Item|Food")
	float NutritionValue = 0.0f;

	// Сколько жажды утоляет
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Item|Food")
	float HydrationValue = 0.0f;

	// ===== ОРУЖИЕ =====
	// Эти поля можно менять в Data Asset без пересборки C++.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Item|Weapon")
	TObjectPtr<USkeletalMesh> EquippedWeaponMesh;

	// Положение модели относительно камеры персонажа.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Item|Weapon")
	FTransform EquippedWeaponTransform = FTransform::Identity;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Item|Weapon", meta = (ClampMin = "0.0"))
	float WeaponDamage = 35.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Item|Weapon", meta = (ClampMin = "1"))
	int32 MagazineSize = 30;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Item|Weapon", meta = (ClampMin = "1.0"))
	float RoundsPerMinute = 600.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Item|Weapon", meta = (ClampMin = "0.0"))
	float ReloadSeconds = 2.6f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Item|Weapon", meta = (ClampMin = "0.0"))
	float Recoil = 1.2f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Item|Weapon", meta = (ClampMin = "0.0"))
	float Spread = 1.5f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Item|Weapon")
	bool bAutomatic = true;
};
