// логика показа экипированного оружия

#include "Components/Equipment/WeaponEquipmentComponent.h"

#include "Components/Inventory/InventoryComponent.h"
#include "Items/InventoryItemDefinition.h"

UWeaponEquipmentComponent::UWeaponEquipmentComponent()
{
	PrimaryComponentTick.bCanEverTick = false;

	SetCollisionEnabled(ECollisionEnabled::NoCollision);
	SetGenerateOverlapEvents(false);
	SetCastShadow(false);
	SetHiddenInGame(true);
}

void UWeaponEquipmentComponent::BeginPlay()
{
	Super::BeginPlay();

	// Это запасной вариант для Blueprint: если персонаж не передал компонент
	// явно, находим его на том же владельце.
	if (!Inventory && GetOwner())
	{
		InitializeInventory(GetOwner()->FindComponentByClass<UInventoryComponent>());
	}
}

void UWeaponEquipmentComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (Inventory)
	{
		Inventory->OnEquipmentChanged.RemoveDynamic(this, &UWeaponEquipmentComponent::HandleEquipmentChanged);
	}

	Super::EndPlay(EndPlayReason);
}

void UWeaponEquipmentComponent::InitializeInventory(UInventoryComponent* InInventory)
{
	if (Inventory)
	{
		Inventory->OnEquipmentChanged.RemoveDynamic(this, &UWeaponEquipmentComponent::HandleEquipmentChanged);
	}

	Inventory = InInventory;
	if (Inventory)
	{
		Inventory->OnEquipmentChanged.AddUniqueDynamic(this, &UWeaponEquipmentComponent::HandleEquipmentChanged);
	}

	RefreshWeaponMesh();
}

bool UWeaponEquipmentComponent::ToggleWeaponSlot(const EWeaponEquipmentSlot Slot)
{
	if (!Inventory || Slot == EWeaponEquipmentSlot::None)
	{
		return false;
	}

	if (ActiveSlot == Slot)
	{
		HolsterWeapon();
		return true;
	}

	if (!Inventory->HasEquippedWeapon(Slot))
	{
		return false;
	}

	ActiveSlot = Slot;
	RefreshWeaponMesh();
	return true;
}

void UWeaponEquipmentComponent::HolsterWeapon()
{
	ActiveSlot = EWeaponEquipmentSlot::None;
	RefreshWeaponMesh();
}

void UWeaponEquipmentComponent::HandleEquipmentChanged()
{
	if (ActiveSlot != EWeaponEquipmentSlot::None &&
		(!Inventory || !Inventory->HasEquippedWeapon(ActiveSlot)))
	{
		ActiveSlot = EWeaponEquipmentSlot::None;
	}

	RefreshWeaponMesh();
}

void UWeaponEquipmentComponent::RefreshWeaponMesh()
{
	if (!Inventory || ActiveSlot == EWeaponEquipmentSlot::None)
	{
		SetHiddenInGame(true);
		return;
	}

	const FInventoryItemStack Weapon = Inventory->GetEquippedWeapon(ActiveSlot);
	// Стало:
	if (!Weapon.IsValid() || !Weapon.Definition || !Weapon.Definition->WeaponProps.EquippedWeaponMesh)

		SetSkeletalMeshAsset(Weapon.Definition->WeaponProps.EquippedWeaponMesh);
	SetRelativeTransform(Weapon.Definition->WeaponProps.EquippedWeaponTransform);
	SetHiddenInGame(false);
}
