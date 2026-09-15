#if WITH_DEV_AUTOMATION_TESTS
#include "Components/Inventory/InventoryComponent.h"
#include "Components/Inventory/BackpackStorage.h"
#include "Components/SceneComponent.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Items/InventoryItemDefinition.h"
#include "Misc/AutomationTest.h"
#include "Misc/ScopeExit.h"
#include "World/Items/InventoryWorldItem.h"

namespace BackpackTests
{
	constexpr auto Base = EInventoryStorage::Base;
	constexpr auto Bag = EInventoryStorage::Backpack;
	UInventoryItemDefinition* MakeBag(int32 Columns = 4, int32 Rows = 6)
	{
		auto* Def = NewObject<UInventoryItemDefinition>();
		Def->ItemId = TEXT("IdenticalBerkut");
		Def->ItemCategory = EInventoryItemCategory::Backpack;
		Def->Width = Def->Height = 2;
		Def->BackpackColumns = Columns;
		Def->BackpackRows = Rows;
		Def->MaxStackSize = 99; // Must still create separate indivisible instances.
		Def->WeightGrams = 1000;
		return Def;
	}
	UInventoryItemDefinition* MakeItem()
	{
		auto* Def = NewObject<UInventoryItemDefinition>();
		Def->ItemId = TEXT("BagBandage");
		Def->MaxStackSize = 5;
		Def->WeightGrams = 100;
		return Def;
	}
	int32 Find(UInventoryComponent* Inv, FGuid Id)
	{
		return Inv->GetItems().IndexOfByPredicate([Id](const auto& Item) { return Item.InstanceId == Id; });
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBackpackInstancesTest, "Anlight.Inventory.BackpackInstancesAndSwap",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FBackpackInstancesTest::RunTest(const FString&)
{
	using namespace BackpackTests;
	auto* Inv = NewObject<UInventoryComponent>();
	auto* Def = MakeBag();
	TestEqual(TEXT("Two identical bags added"), Inv->AddItemDefinition(Def, 2), 2);
	if (!TestEqual(TEXT("Not stacked"), Inv->GetItems().Num(), 2)) return false;
	const auto First = Inv->GetItems()[0];
	const auto Second = Inv->GetItems()[1];
	TestTrue(TEXT("Different stable identities"), First.InstanceId != Second.InstanceId);
	TestTrue(TEXT("Separate mutable objects"), First.BackpackStorage != Second.BackpackStorage);
	TestEqual(TEXT("Bag stack limit forced to one"), First.MaxStackSize, 1);
	TestTrue(TEXT("Equip first"), Inv->EquipBackpack(0));
	Inv->AddItemDefinition(MakeItem(), 3);
	TestTrue(TEXT("Transfer chosen stack"), Inv->TransferItem(Base, 1, Bag, 2, 4));
	TestEqual(TEXT("First bag owns contents"), First.BackpackStorage->Items.Num(), 1);
	TestEqual(TEXT("Identical second stays empty"), Second.BackpackStorage->Items.Num(), 0);
	TestEqual(TEXT("Full carried weight includes equipped bag and contents"), Inv->GetTotalWeightGrams(), 2300);
	TestTrue(TEXT("Swap to empty identical bag"), Inv->EquipBackpack(0));
	TestEqual(TEXT("Newly equipped bag is empty"), Inv->GetItemsInStorage(Bag).Num(), 0);
	TestEqual(TEXT("Stowed old bag remains filled"), First.BackpackStorage->Items[0].Quantity, 3);
	TestTrue(TEXT("Swap back to original"), Inv->EquipBackpack(Find(Inv, First.InstanceId)));
	TestEqual(TEXT("Original grid position retained"), Inv->GetItemsInStorage(Bag)[0].PositionY, 4);
	TestTrue(TEXT("Consume selected stored item"), Inv->RemoveFromStack(Bag, 0, 1));
	TestEqual(TEXT("Consumed from this bag"), First.BackpackStorage->Items[0].Quantity, 2);
	TestEqual(TEXT("Other copy still empty"), Second.BackpackStorage->Items.Num(), 0);
	TestFalse(TEXT("Bags cannot go inside another bag"), Inv->TransferItem(Base, 0, Bag));
	TestTrue(TEXT("Unequip full bag"), Inv->UnequipBackpack());
	TestFalse(TEXT("Separate inventory hidden when unequipped"), Inv->HasEquippedBackpack());
	TestEqual(TEXT("Contents survive unequip"), First.BackpackStorage->Items[0].Quantity, 2);
	TestEqual(TEXT("No double-count after unequip"), Inv->GetTotalWeightGrams(), 2200);
	TestFalse(TEXT("Legacy ItemId drop refuses ambiguous identical bags"), Inv->DropItem(Def->ItemId, 1));
	TestEqual(TEXT("Generic remove cannot erase loaded containers"), Inv->RemoveItem(Def->ItemId, 1), 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBackpackTransactionsTest, "Anlight.Inventory.BackpackCapacityAndTransactions",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FBackpackTransactionsTest::RunTest(const FString&)
{
	using namespace BackpackTests;
	auto* Inv = NewObject<UInventoryComponent>();
	Inv->AddItemDefinition(MakeBag(2, 2));
	Inv->EquipBackpack(0);
	auto* Def = MakeItem();
	Inv->AddItemDefinition(Def, 21);
	for (int32 I = 0; I < 4; ++I) TestTrue(TEXT("Four stacks fill four cells"), Inv->TransferItem(Base, 0, Bag));
	TestFalse(TEXT("Fixed capacity refuses overflow"), Inv->TransferItem(Base, 0, Bag));
	TestEqual(TEXT("Failed source quantity unchanged"), Inv->GetItems()[0].Quantity, 1);
	TestEqual(TEXT("Failed destination unchanged"), Inv->GetItemsInStorage(Bag).Num(), 4);
	TestFalse(TEXT("No overlap"), Inv->TransferItem(Bag, 0, Bag, 1, 0));
	TestFalse(TEXT("No out-of-bounds"), Inv->TransferItem(Bag, 0, Bag, 2, 0));
	TestTrue(TEXT("Own position allowed"), Inv->TransferItem(Bag, 0, Bag, 0, 0));
	TestTrue(TEXT("Remove one in selected stack"), Inv->RemoveFromStack(Bag, 0, 1));
	TestTrue(TEXT("Merge without needing a free cell"), Inv->TransferItem(Base, 0, Bag));
	TestEqual(TEXT("Merge quantity"), Inv->GetItemsInStorage(Bag)[0].Quantity, 5);
	Inv->RemoveFromStack(Bag, 0, 1);
	Inv->AddItemDefinition(Def, 2);
	TestFalse(TEXT("Partial merge rolls back when remainder cannot fit"), Inv->TransferItem(Base, 0, Bag));
	TestEqual(TEXT("Partial merge source unchanged"), Inv->GetItems()[0].Quantity, 2);
	TestEqual(TEXT("Partial merge target unchanged"), Inv->GetItemsInStorage(Bag)[0].Quantity, 4);
	Inv->Containers[0].Width = Inv->Containers[0].Height = 1;
	const auto Equipped = Inv->GetEquippedBackpack();
	TestFalse(TEXT("Cannot unequip without room for bag exterior"), Inv->UnequipBackpack());
	TestTrue(TEXT("Failed unequip keeps same instance"), Inv->GetEquippedBackpack().InstanceId == Equipped.InstanceId);
	TestEqual(TEXT("Failed unequip retains contents"), Inv->GetItemsInStorage(Bag).Num(), 4);
	// Automatic pickup overflow uses only the currently worn bag, not stowed copies.
	auto* Overflow = NewObject<UInventoryComponent>();
	Overflow->AddItemDefinition(MakeBag(1, 1));
	Overflow->EquipBackpack(0);
	Overflow->Containers[0].Width = Overflow->Containers[0].Height = 1;
	TestEqual(TEXT("Pickup overflows into worn bag"), Overflow->AddItemDefinition(Def, 7), 7);
	TestEqual(TEXT("Base filled first"), Overflow->GetItems()[0].Quantity, 5);
	TestEqual(TEXT("Remainder in worn bag"), Overflow->GetItemsInStorage(Bag)[0].Quantity, 2);
	TestEqual(TEXT("Partial pickup accepts only available space"), Overflow->AddItemDefinition(Def, 8), 3);
	TestEqual(TEXT("No overflow beyond bag stack limit"), Overflow->GetItemsInStorage(Bag)[0].Quantity, 5);
	TestEqual(TEXT("Backpack cannot auto-nest on pickup"), Overflow->AddItemDefinition(MakeBag()), 0);
	// A replacement must be transactional when the removed bag cannot fit.
	auto* Swap = NewObject<UInventoryComponent>();
	Swap->Containers[0].Width = Swap->Containers[0].Height = 2;
	Swap->AddItemDefinition(MakeBag());
	Swap->EquipBackpack(0);
	const auto Original = Swap->GetEquippedBackpack();
	auto* Small = MakeBag();
	Small->Width = Small->Height = 1;
	Swap->AddItemDefinition(Small);
	auto* Tile = MakeItem();
	Tile->MaxStackSize = 1;
	Swap->AddItemDefinition(Tile, 3);
	TestFalse(TEXT("Failed replacement does not lose either bag"), Swap->EquipBackpack(0));
	TestTrue(TEXT("Same bag still equipped after failure"), Swap->GetEquippedBackpack().InstanceId == Original.InstanceId);
	TestEqual(TEXT("Replacement and three tiles still in base"), Swap->GetItems().Num(), 4);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBackpackWorldTest, "Anlight.Inventory.BackpackWorldRoundTrip",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FBackpackWorldTest::RunTest(const FString&)
{
	using namespace BackpackTests;
	const auto Init = UWorld::InitializationValues().AllowAudioPlayback(false).CreatePhysicsScene(true)
		.EnableTraceCollision(true).CreateNavigation(false).CreateAISystem(false);
	auto* World = UWorld::CreateWorld(EWorldType::Game, false, NAME_None, nullptr, true, ERHIFeatureLevel::Num, &Init);
	if (!TestNotNull(TEXT("World"), World)) return false;
	ON_SCOPE_EXIT { World->DestroyWorld(false); };
	auto* Owner = World->SpawnActor<AActor>();
	auto* Root = NewObject<USceneComponent>(Owner);
	Owner->SetRootComponent(Root);
	Root->RegisterComponent();
	Owner->SetActorLocation(FVector(3000, 4000, 300));
	auto* Inv = NewObject<UInventoryComponent>(Owner);
	Inv->RegisterComponent();
	Inv->AddItemDefinition(MakeBag(), 2);
	const auto Full = Inv->GetItems()[0];
	const auto Empty = Inv->GetItems()[1];
	Inv->EquipBackpack(0);
	Inv->AddItemDefinition(MakeItem(), 4);
	Inv->TransferItem(Base, 1, Bag, 1, 2);
	Inv->UnequipBackpack();
	TestTrue(TEXT("Drop exact filled bag, not first matching ItemId"), Inv->DropStack(Base, Find(Inv, Full.InstanceId), 1));
	AInventoryWorldItem* Pickup = nullptr;
	for (TActorIterator<AInventoryWorldItem> It(World); It; ++It) Pickup = *It;
	if (!TestNotNull(TEXT("Pickup created"), Pickup)) return false;
	TestTrue(TEXT("World identity unchanged"), Pickup->ItemStack.InstanceId == Full.InstanceId);
	TestTrue(TEXT("Original storage transported"), Pickup->ItemStack.BackpackStorage == Full.BackpackStorage);
	TestTrue(TEXT("Other identical bag remained with owner"), Inv->GetItems()[0].InstanceId == Empty.InstanceId);
	TestEqual(TEXT("Dropped bag removed from carried weight"), Inv->GetTotalWeightGrams(), 1000);
	auto* Receiver = NewObject<UInventoryComponent>(Owner);
	Receiver->Containers[0].Width = Receiver->Containers[0].Height = 1;
	TestEqual(TEXT("Failed pickup leaves full bag in world"), Pickup->PickUp(Receiver), 0);
	TestEqual(TEXT("Failed pickup preserves contents"), Pickup->ItemStack.BackpackStorage->Items[0].Quantity, 4);
	Receiver->Containers[0].Width = 8;
	Receiver->Containers[0].Height = 16;
	TestEqual(TEXT("Another inventory picks up entire bag"), Pickup->PickUp(Receiver), 1);
	TestEqual(TEXT("Dead actor cannot be picked up twice"), Pickup->PickUp(Receiver), 0);
	TestTrue(TEXT("Receiver keeps original ID"), Receiver->GetItems()[0].InstanceId == Full.InstanceId);
	TestTrue(TEXT("Receiver equips bag"), Receiver->EquipBackpack(0));
	TestEqual(TEXT("Contents retained after world transfer"), Receiver->GetItemsInStorage(Bag)[0].Quantity, 4);
	TestEqual(TEXT("Grid coordinates retained"), Receiver->GetItemsInStorage(Bag)[0].PositionY, 2);
	TestEqual(TEXT("Receiver weight includes contents"), Receiver->GetTotalWeightGrams(), 1400);
	TestEqual(TEXT("Remaining copy still empty"), Empty.BackpackStorage->Items.Num(), 0);
	return true;
}
#endif
