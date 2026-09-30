#if WITH_DEV_AUTOMATION_TESTS

#include "Components/Inventory/InventoryComponent.h"
#include "Components/Inventory/PlateCarrierStorage.h"
#include "Components/Health/HealthComponent.h"
#include "Components/SceneComponent.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Items/InventoryItemDefinition.h"
#include "Misc/AutomationTest.h"
#include "Misc/ScopeExit.h"
#include "World/Items/InventoryWorldItem.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FArmorPlateInventoryTest, "Anlight.Inventory.Armor.PlateLifecycle",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FArmorPlateInventoryTest::RunTest(const FString& Parameters)
{
	auto* Inventory = NewObject<UInventoryComponent>();
	auto* Carrier = LoadObject<UInventoryItemDefinition>(nullptr,
		TEXT("/Game/AnlightContent/Items/Armor/DA_PlateCarrier_Test.DA_PlateCarrier_Test"));
	auto* Steel = LoadObject<UInventoryItemDefinition>(nullptr,
		TEXT("/Game/AnlightContent/Items/Armor/DA_Plate_Steel.DA_Plate_Steel"));
	auto* Ceramic = LoadObject<UInventoryItemDefinition>(nullptr,
		TEXT("/Game/AnlightContent/Items/Armor/DA_Plate_Ceramic.DA_Plate_Ceramic"));
	auto* Composite = LoadObject<UInventoryItemDefinition>(nullptr,
		TEXT("/Game/AnlightContent/Items/Armor/DA_Plate_Composite.DA_Plate_Composite"));
	if (!TestNotNull(TEXT("Carrier DA"), Carrier) || !TestNotNull(TEXT("Steel DA"), Steel) ||
		!TestNotNull(TEXT("Ceramic DA"), Ceramic) || !TestNotNull(TEXT("Composite DA"), Composite)) return false;
	TestEqual(TEXT("Steel durability"), Steel->GetPlateMaxDurability(), 10000);
	TestEqual(TEXT("Ceramic durability"), Ceramic->GetPlateMaxDurability(), 2000);
	TestEqual(TEXT("Composite durability"), Composite->GetPlateMaxDurability(), 5000);
	if (!TestNotNull(TEXT("Material balance table"), Steel->PlateProps.MaterialBalance.Get()) ||
		!TestNotNull(TEXT("Class balance table"), Steel->PlateProps.ClassBalance.Get())) return false;
	TestNotNull(TEXT("Steel balance row"), Steel->PlateProps.MaterialBalance->FindRow<FPlateMaterialBalanceRow>(TEXT("Steel"), TEXT("Armor test")));
	TestNotNull(TEXT("BR3 balance row"), Steel->PlateProps.ClassBalance->FindRow<FPlateClassBalanceRow>(TEXT("BR3"), TEXT("Armor test")));
	TestTrue(TEXT("BR3 multiplier from DT"), FMath::IsNearlyEqual(Steel->GetPlateDamageMultiplier(), 0.7f));
	UInventoryItemDefinition* Probe = NewObject<UInventoryItemDefinition>();
	Probe->ItemCategory = EInventoryItemCategory::Plate;
	Probe->PlateProps = Steel->PlateProps;
	for (int32 ClassIndex = 0; ClassIndex < 6; ++ClassIndex)
	{
		Probe->PlateProps.ProtectionClass = static_cast<EArmorProtectionClass>(ClassIndex);
		const float Actual = Probe->GetPlateDamageMultiplier();
		TestTrue(FString::Printf(TEXT("BR%d follows balance table: got %.3f"), ClassIndex + 1, Actual),
			FMath::IsNearlyEqual(Actual, 0.9f - 0.1f * ClassIndex, 0.0001f));
	}
	Probe->PlateProps.DamageMultiplierOverride = 0.25f;
	TestTrue(TEXT("Custom plate protection override"), FMath::IsNearlyEqual(Probe->GetPlateDamageMultiplier(), 0.25f));
	Probe->PlateProps.Material = EArmorPlateMaterial::Ceramic;
	TestEqual(TEXT("Changing material updates durability"), Probe->GetPlateMaxDurability(), 2000);

	TestEqual(TEXT("Add carrier"), Inventory->AddItemDefinition(Carrier), 1);
	TestEqual(TEXT("Add two separate steel plates"), Inventory->AddItemDefinition(Steel, 2), 2);
	TestEqual(TEXT("Carrier and loose plates weight"), Inventory->GetTotalWeightGrams(), 13000);
	TestTrue(TEXT("Equip carrier"), Inventory->EquipPlateCarrier(EInventoryStorage::Base, 0));
	TestEqual(TEXT("Empty carrier does not protect"), Inventory->ApplyTorsoArmor(10.0f), 10.0f);
	TestEqual(TEXT("Carrier weight while worn"), Inventory->GetTotalWeightGrams(), 13000);
	TestTrue(TEXT("Insert steel plate"), Inventory->InsertPlate(EInventoryStorage::Base, 0));
	TestEqual(TEXT("Installed plate and worn carrier weight"), Inventory->GetTotalWeightGrams(), 13000);
	TestTrue(TEXT("BR3 protects torso"), FMath::IsNearlyEqual(Inventory->ApplyTorsoArmor(10.0f), 7.0f));
	const FInventoryItemStack Worn = Inventory->GetEquippedPlateCarrier();
	if (!TestNotNull(TEXT("Worn carrier storage"), Worn.PlateCarrierStorage.Get())) return false;
	TestEqual(TEXT("Wear stays on this plate instance"), Worn.PlateCarrierStorage->Plate.PlateDurability, 9000);
	TestEqual(TEXT("Other copy keeps full durability"), Inventory->GetItems()[0].PlateDurability, 10000);
	TestTrue(TEXT("Plate copies have distinct IDs"),
		Worn.PlateCarrierStorage->Plate.InstanceId != Inventory->GetItems()[0].InstanceId);
	Inventory->ApplyTorsoArmor(90.0f);
	TestEqual(TEXT("Broken plate remains installed"), Worn.PlateCarrierStorage->Plate.PlateDurability, 0);
	TestEqual(TEXT("Broken plate stops protecting"), Inventory->ApplyTorsoArmor(10.0f), 10.0f);
	TestEqual(TEXT("Broken plate still weighs"), Inventory->GetTotalWeightGrams(), 13000);
	TestTrue(TEXT("Remove broken plate"), Inventory->RemovePlate());
	TestEqual(TEXT("Removed plate retains zero durability"), Inventory->GetItems()[1].PlateDurability, 0);
	TestTrue(TEXT("Unequip carrier"), Inventory->UnequipPlateCarrier());
	TestEqual(TEXT("Unworn items still weigh"), Inventory->GetTotalWeightGrams(), 13000);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FArmorCarrierWorldTest, "Anlight.Inventory.Armor.CarrierWorldRoundTrip",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FArmorCarrierWorldTest::RunTest(const FString& Parameters)
{
	const UWorld::InitializationValues InitValues = UWorld::InitializationValues()
		.AllowAudioPlayback(false).CreatePhysicsScene(true).EnableTraceCollision(true)
		.CreateNavigation(false).CreateAISystem(false);
	UWorld* World = UWorld::CreateWorld(EWorldType::Game, false, NAME_None, nullptr,
		true, ERHIFeatureLevel::Num, &InitValues);
	if (!TestNotNull(TEXT("Armor test world"), World)) return false;
	ON_SCOPE_EXIT { World->DestroyWorld(false); };
	AActor* Owner = World->SpawnActor<AActor>();
	if (!TestNotNull(TEXT("Inventory owner"), Owner)) return false;
	USceneComponent* Root = NewObject<USceneComponent>(Owner);
	Owner->SetRootComponent(Root);
	Root->RegisterComponent();
	Owner->SetActorLocation(FVector(2000, 1000, 200));
	UInventoryComponent* Inventory = NewObject<UInventoryComponent>(Owner);
	Inventory->RegisterComponent();
	UInventoryItemDefinition* Carrier = LoadObject<UInventoryItemDefinition>(nullptr,
		TEXT("/Game/AnlightContent/Items/Armor/DA_PlateCarrier_Test.DA_PlateCarrier_Test"));
	UInventoryItemDefinition* Steel = LoadObject<UInventoryItemDefinition>(nullptr,
		TEXT("/Game/AnlightContent/Items/Armor/DA_Plate_Steel.DA_Plate_Steel"));
	if (!TestNotNull(TEXT("Carrier definition"), Carrier) || !TestNotNull(TEXT("Plate definition"), Steel)) return false;
	TestEqual(TEXT("Add carrier"), Inventory->AddItemDefinition(Carrier), 1);
	TestEqual(TEXT("Add plate"), Inventory->AddItemDefinition(Steel), 1);
	TestTrue(TEXT("Equip carrier"), Inventory->EquipPlateCarrier(EInventoryStorage::Base, 0));
	TestTrue(TEXT("Insert plate"), Inventory->InsertPlate(EInventoryStorage::Base, 0));
	Inventory->ApplyTorsoArmor(10.0f);
	TestTrue(TEXT("Unequip loaded carrier"), Inventory->UnequipPlateCarrier());
	TestTrue(TEXT("Drop loaded carrier"), Inventory->DropStack(EInventoryStorage::Base, 0));
	AInventoryWorldItem* Dropped = nullptr;
	for (TActorIterator<AInventoryWorldItem> It(World); It; ++It) Dropped = *It;
	if (!TestNotNull(TEXT("Dropped carrier actor"), Dropped)) return false;
	if (!TestNotNull(TEXT("Dropped carrier storage"), Dropped->ItemStack.PlateCarrierStorage.Get())) return false;
	TestEqual(TEXT("Dropped plate keeps wear"), Dropped->ItemStack.PlateCarrierStorage->Plate.PlateDurability, 9000);
	TestEqual(TEXT("Pickup carrier"), Dropped->PickUp(Inventory), 1);
	TestEqual(TEXT("Picked up carrier and plate weight"), Inventory->GetTotalWeightGrams(), 8000);
	TestTrue(TEXT("Re-equip carrier"), Inventory->EquipPlateCarrier(EInventoryStorage::Base, 0));
	const FInventoryItemStack Reequipped = Inventory->GetEquippedPlateCarrier();
	if (!TestNotNull(TEXT("Re-equipped carrier storage"), Reequipped.PlateCarrierStorage.Get())) return false;
	TestEqual(TEXT("Picked up plate keeps wear"), Reequipped.PlateCarrierStorage->Plate.PlateDurability, 9000);
	UHealthComponent* Health = NewObject<UHealthComponent>(Owner);
	Health->RegisterComponent();
	Health->InitializeHealth();
	const FAnlightDamageEvent Hit;
	TestTrue(TEXT("Chest health damage is reduced"),
		FMath::IsNearlyEqual(Health->ApplyDamageToPart(EBodyPart::Chest, 10.0f, Hit), 7.0f));
	TestEqual(TEXT("Chest hit wears plate"), Reequipped.PlateCarrierStorage->Plate.PlateDurability, 8000);
	TestTrue(TEXT("Arm health damage is not reduced"),
		FMath::IsNearlyEqual(Health->ApplyDamageToPart(EBodyPart::LeftArm, 10.0f, Hit), 10.0f));
	TestEqual(TEXT("Arm hit does not wear plate"), Reequipped.PlateCarrierStorage->Plate.PlateDurability, 8000);
	return true;
}

#endif
