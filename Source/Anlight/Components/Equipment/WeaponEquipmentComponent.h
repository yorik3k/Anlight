// показ экипированного оружия в руках

#pragma once

#include "CoreMinimal.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/Inventory/InventoryTypes.h"
#include "WeaponEquipmentComponent.generated.h"

class UInventoryComponent;

// Компонент не отвечает за стрельбу. На первом этапе он только берёт оружие
// из двух слотов инвентаря и показывает выбранную модель перед камерой.
UCLASS(ClassGroup = (Inventory), meta = (BlueprintSpawnableComponent))
class ANLIGHT_API UWeaponEquipmentComponent : public USkeletalMeshComponent
{
	GENERATED_BODY()

public:
	UWeaponEquipmentComponent();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Weapon")
	EWeaponEquipmentSlot ActiveSlot = EWeaponEquipmentSlot::None;

	UFUNCTION(BlueprintCallable, Category = "Weapon")
	void InitializeInventory(UInventoryComponent* InInventory);

	// Повторное нажатие той же клавиши убирает оружие из рук.
	UFUNCTION(BlueprintCallable, Category = "Weapon")
	bool ToggleWeaponSlot(EWeaponEquipmentSlot Slot);

	UFUNCTION(BlueprintCallable, Category = "Weapon")
	void HolsterWeapon();

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	UFUNCTION()
	void HandleEquipmentChanged();

	void RefreshWeaponMesh();

	UPROPERTY()
	TObjectPtr<UInventoryComponent> Inventory;
};
