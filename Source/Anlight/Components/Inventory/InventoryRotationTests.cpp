#if WITH_DEV_AUTOMATION_TESTS
#include "Components/Inventory/InventoryComponent.h"
#include "Components/Inventory/BackpackStorage.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Items/InventoryItemDefinition.h"
#include "Misc/AutomationTest.h"
#include "Misc/ScopeExit.h"
#include "World/Items/InventoryWorldItem.h"

namespace RotationTests
{
	constexpr auto Base = EInventoryStorage::Base;
	constexpr auto Bag = EInventoryStorage::Backpack;
	UInventoryItemDefinition* Item(FName Id, int32 Width, int32 Height, int32 Weight)
	{
		auto* Def = NewObject<UInventoryItemDefinition>();
		Def->ItemId = Id;
		Def->Width = Width;
		Def->Height = Height;
		Def->WeightGrams = Weight;
		Def->MaxStackSize = 1;
		return Def;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FInventoryRotationTest, "Anlight.Inventory.RotationTransactions",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FInventoryRotationTest::RunTest(const FString&)
{
	using namespace RotationTests;
	auto* Inv = NewObject<UInventoryComponent>();
	Inv->Containers[0].Width = Inv->Containers[0].Height = 4;
	Inv->AddItemDefinition(Item(TEXT("LongItem"), 1, 3, 400));
	Inv->AddItemDefinition(Item(TEXT("Blocker"), 1, 1, 100));
	const auto Original = Inv->GetItems()[0];
	TestFalse(TEXT("Rotation rejected on occupied cells"), Inv->TransferItem(Base, 0, Base, 0, 0, 1));
	TestEqual(TEXT("Failure preserves width"), Inv->GetItems()[0].Width, 1);
	TestEqual(TEXT("Failure preserves orientation"), Inv->GetItems()[0].RotationQuarterTurns, 0);
	TestFalse(TEXT("Rotated footprint outside bounds"), Inv->TransferItem(Base, 0, Base, 2, 3, 1));
	TestTrue(TEXT("Rotated footprint fits bottom row"), Inv->TransferItem(Base, 0, Base, 1, 3, 1));
	TestEqual(TEXT("New width"), Inv->GetItems()[0].Width, 3);
	TestEqual(TEXT("New height"), Inv->GetItems()[0].Height, 1);
	TestFalse(TEXT("Rotating in place at edge cannot grow outside"), Inv->TransferItem(Base, 0, Base, 1, 3, 2));
	TestTrue(TEXT("180 degrees"), Inv->TransferItem(Base, 0, Base, 2, 0, 2));
	TestTrue(TEXT("270 degrees"), Inv->TransferItem(Base, 0, Base, 1, 3, 3));
	TestTrue(TEXT("360 degrees"), Inv->TransferItem(Base, 0, Base, 0, 0, 0));
	TestTrue(TEXT("Physical identity unchanged"), Inv->GetItems()[0].InstanceId == Original.InstanceId);
	TestEqual(TEXT("Weight unchanged by all turns"), Inv->GetTotalWeightGrams(), 500);
	TestFalse(TEXT("Invalid rotation rejected"), Inv->TransferItem(Base, 0, Base, 0, 0, 4));

	auto* BagDef = Item(TEXT("RotationBag"), 1, 1, 1000);
	BagDef->ItemCategory = EInventoryItemCategory::Backpack;
	BagDef->BackpackColumns = 3;
	BagDef->BackpackRows = 1;
	Inv->AddItemDefinition(BagDef);
	TestTrue(TEXT("Equip narrow backpack"), Inv->EquipBackpack(2));
	TestFalse(TEXT("Vertical item does not fit one-row bag"), Inv->TransferItem(Base, 0, Bag, 0, 0));
	TestTrue(TEXT("Rotate while transferring between grids"), Inv->TransferItem(Base, 0, Bag, 0, 0, 1));
	TestEqual(TEXT("Rotation retained inside bag"), Inv->GetItemsInStorage(Bag)[0].RotationQuarterTurns, 1);
	TestEqual(TEXT("Carried weight unchanged across grids"), Inv->GetTotalWeightGrams(), 1500);
	TestTrue(TEXT("Unequip filled bag"), Inv->UnequipBackpack());
	TestTrue(TEXT("Equip same filled bag"), Inv->EquipBackpack(1));
	TestEqual(TEXT("Stored rotation survives equip cycle"), Inv->GetItemsInStorage(Bag)[0].RotationQuarterTurns, 1);
	TestTrue(TEXT("Rotate back while returning to base"), Inv->TransferItem(Bag, 0, Base, 3, 0, 0));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FInventoryCarriedWeightTest, "Anlight.Inventory.CarriedWeightAcrossEquipment",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FInventoryCarriedWeightTest::RunTest(const FString&)
{
	using namespace RotationTests;
	auto* Inv = NewObject<UInventoryComponent>();
	auto* Backpack = Item(TEXT("WeightBag"), 2, 2, 1200);
	Backpack->ItemCategory = EInventoryItemCategory::Backpack;
	auto* Gun = Item(TEXT("WeightRifle"), 3, 1, 3600);
	Gun->ItemCategory = EInventoryItemCategory::Weapon;
	Inv->AddItemDefinition(Backpack);
	Inv->AddItemDefinition(Gun, 2);
	Inv->AddItemDefinition(Item(TEXT("WeightFood"), 1, 1, 500), 2);
	const int32 Total = 9400;
	TestEqual(TEXT("Initial weight"), Inv->GetTotalWeightGrams(), Total);
	Inv->EquipBackpack(0);
	TestEqual(TEXT("Equipping bag preserves carried weight"), Inv->GetTotalWeightGrams(), Total);
	Inv->TransferItem(Base, 2, Bag);
	Inv->TransferItem(Base, 2, Bag);
	TestEqual(TEXT("Contents-only bag weight"), Inv->GetStorageWeightGrams(Bag), 1000);
	TestEqual(TEXT("Bag weight includes its own weight and cargo"), Inv->GetEquippedWeightGrams(), 2200);
	TestEqual(TEXT("Transferring cargo preserves total"), Inv->GetTotalWeightGrams(), Total);
	Inv->EquipWeapon(0, EWeaponEquipmentSlot::Sling);
	Inv->TransferItem(Base, 0, Bag);
	Inv->EquipWeaponFromStorage(Bag, 2, EWeaponEquipmentSlot::Secondary);
	TestEqual(TEXT("Empty base grid"), Inv->GetStorageWeightGrams(Base), 0);
	TestEqual(TEXT("Two equipped guns plus worn filled bag"), Inv->GetEquippedWeightGrams(), Total);
	TestEqual(TEXT("All weight remains when base grid empty"), Inv->GetTotalWeightGrams(), Total);
	Inv->UnequipWeapon(EWeaponEquipmentSlot::Sling);
	Inv->UnequipBackpack();
	TestEqual(TEXT("No double count after unequipping"), Inv->GetTotalWeightGrams(), Total);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FInventoryRotationDropTest, "Anlight.Inventory.RotationWorldRoundTrip",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FInventoryRotationDropTest::RunTest(const FString&)
{
	using namespace RotationTests;
	const auto Init = UWorld::InitializationValues().AllowAudioPlayback(false).CreatePhysicsScene(true).CreateNavigation(false).CreateAISystem(false);
	auto* World = UWorld::CreateWorld(EWorldType::Game, false, NAME_None, nullptr, true, ERHIFeatureLevel::Num, &Init);
	if (!TestNotNull(TEXT("World"), World)) return false;
	ON_SCOPE_EXIT { World->DestroyWorld(false); };
	auto* Owner = World->SpawnActor<AActor>();
	auto* Inv = NewObject<UInventoryComponent>(Owner);
	Inv->RegisterComponent();
	Inv->AddItemDefinition(Item(TEXT("RotatedPickup"), 1, 3, 400));
	Inv->TransferItem(Base, 0, Base, 0, 0, 3);
	TestTrue(TEXT("Drop rotated item"), Inv->DropStack(Base, 0));
	AInventoryWorldItem* Pickup = nullptr;
	for (TActorIterator<AInventoryWorldItem> It(World); It; ++It) Pickup = *It;
	if (!TestNotNull(TEXT("Dropped actor"), Pickup)) return false;
	auto* Receiver = NewObject<UInventoryComponent>(Owner);
	Receiver->Containers[0].Width = 3;
	Receiver->Containers[0].Height = 1;
	TestEqual(TEXT("Rotated item fits receiving narrow grid"), Pickup->PickUp(Receiver), 1);
	if (!Receiver->GetItems().IsEmpty())
	{
		TestEqual(TEXT("Orientation survives construction and pickup"), Receiver->GetItems()[0].RotationQuarterTurns, 3);
		TestEqual(TEXT("Footprint survives pickup"), Receiver->GetItems()[0].Width, 3);
	}
	return true;
}
#endif
