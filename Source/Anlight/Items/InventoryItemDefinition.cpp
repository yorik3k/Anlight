#include "Items/InventoryItemDefinition.h"

int32 UInventoryItemDefinition::GetPlateMaxDurability() const
{
	if (ItemCategory != EInventoryItemCategory::Plate) return 0;
	const FName RowName(*StaticEnum<EArmorPlateMaterial>()->GetNameStringByValue(static_cast<int64>(PlateProps.Material)));
	if (PlateProps.MaterialBalance)
	{
		if (const auto* Row = PlateProps.MaterialBalance->FindRow<FPlateMaterialBalanceRow>(RowName, TEXT("Plate material"), false))
			return FMath::Max(1, Row->MaxDurability);
	}
	switch (PlateProps.Material)
	{
	case EArmorPlateMaterial::Ceramic: return 2000;
	case EArmorPlateMaterial::Composite: return 5000;
	default: return 10000;
	}
}

float UInventoryItemDefinition::GetPlateDamageMultiplier() const
{
	if (ItemCategory != EInventoryItemCategory::Plate) return 1.0f;
	if (PlateProps.DamageMultiplierOverride >= 0.0f)
		return FMath::Clamp(PlateProps.DamageMultiplierOverride, 0.0f, 1.0f);
	const FName RowName(*StaticEnum<EArmorProtectionClass>()->GetNameStringByValue(static_cast<int64>(PlateProps.ProtectionClass)));
	if (PlateProps.ClassBalance)
	{
		if (const auto* Row = PlateProps.ClassBalance->FindRow<FPlateClassBalanceRow>(RowName, TEXT("Plate class"), false))
			return FMath::Clamp(Row->DamageMultiplier, 0.0f, 1.0f);
	}
	return FMath::Clamp(0.9f - 0.1f * static_cast<int32>(PlateProps.ProtectionClass), 0.0f, 1.0f);
}
