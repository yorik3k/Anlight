#if WITH_DEV_AUTOMATION_TESTS

#include "Components/Inventory/InventoryComponent.h"

#include "Items/InventoryItemDefinition.h"
#include "Misc/AutomationTest.h"

namespace InventoryTests
{
	UInventoryItemDefinition* MakeItem(
		const TCHAR* ItemId,
		const int32 MaxStack,
		const int32 Width = 1,
		const int32 Height = 1,
		const EInventoryItemCategory Category = EInventoryItemCategory::Consumable)
	{
		UInventoryItemDefinition* Item = NewObject<UInventoryItemDefinition>();
		Item->ItemId = FName(ItemId);
		Item->MaxStackSize = MaxStack;
		Item->Width = Width;
		Item->Height = Height;
		Item->ItemCategory = Category;
		return Item;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FInventoryStackingTest,
	"Anlight.Inventory.StackingAndRemoval",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FInventoryStackingTest::RunTest(const FString& Parameters)
{
	UInventoryComponent* Inventory = NewObject<UInventoryComponent>();
	UInventoryItemDefinition* Bandage = InventoryTests::MakeItem(TEXT("TestBandage"), 5);

	TestEqual(TEXT("Семь бинтов добавились"), Inventory->AddItemDefinition(Bandage, 7), 7);
	TestEqual(TEXT("Созданы два стака"), Inventory->GetItems().Num(), 2);
	TestEqual(TEXT("Общее количество равно семи"), Inventory->GetItemCount(Bandage->ItemId), 7);

	TestEqual(TEXT("Удалены шесть бинтов"), Inventory->RemoveItem(Bandage->ItemId, 6), 6);
	TestEqual(TEXT("Остался один бинт"), Inventory->GetItemCount(Bandage->ItemId), 1);
	TestEqual(TEXT("Пустой стак удалён"), Inventory->GetItems().Num(), 1);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FInventoryGridMoveTest,
	"Anlight.Inventory.GridMovement",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FInventoryGridMoveTest::RunTest(const FString& Parameters)
{
	UInventoryComponent* Inventory = NewObject<UInventoryComponent>();
	UInventoryItemDefinition* First = InventoryTests::MakeItem(TEXT("GridFirst"), 1);
	UInventoryItemDefinition* Second = InventoryTests::MakeItem(TEXT("GridSecond"), 1);
	Inventory->AddItemDefinition(First, 1);
	Inventory->AddItemDefinition(Second, 1);

	TestTrue(TEXT("Предмет можно оставить на своём месте"), Inventory->MoveItem(0, 0, 0, 0));
	TestFalse(TEXT("Нельзя положить предмет поверх соседнего"), Inventory->MoveItem(0, 0, 1, 0));
	TestTrue(TEXT("Можно передвинуть предмет в свободную клетку"), Inventory->MoveItem(0, 0, 2, 0));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FInventoryGridDimensionsAndBoundsTest,
	"Anlight.Inventory.GridDimensionsAndBounds",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FInventoryGridDimensionsAndBoundsTest::RunTest(const FString& Parameters)
{
	UInventoryComponent* Inventory = NewObject<UInventoryComponent>();

	TestEqual(TEXT("Создан один базовый контейнер"), Inventory->Containers.Num(), 1);
	if (Inventory->Containers.IsEmpty())
	{
		// Без контейнера следующие проверки не имеют смысла, но тест завершится
		// понятной ошибкой выше вместо обращения к несуществующему элементу.
		return false;
	}

	const FContainerData& Backpack = Inventory->Containers[0];
	TestEqual(TEXT("Ширина рюкзака равна восьми клеткам"), Backpack.Width, 8);
	TestEqual(TEXT("Высота рюкзака равна шестнадцати клеткам"), Backpack.Height, 16);

	FInventoryItemStack OneCell;
	OneCell.ItemId = FName(TEXT("BoundsProbe"));
	OneCell.Width = 1;
	OneCell.Height = 1;

	// Координаты начинаются с нуля, поэтому последняя допустимая клетка — (7, 15).
	TestTrue(TEXT("Последняя клетка находится внутри рюкзака"),
		Inventory->CanPlaceItem(OneCell, 0, 7, 15));
	TestFalse(TEXT("Нельзя выйти за правую границу рюкзака"),
		Inventory->CanPlaceItem(OneCell, 0, 8, 15));
	TestFalse(TEXT("Нельзя выйти за нижнюю границу рюкзака"),
		Inventory->CanPlaceItem(OneCell, 0, 7, 16));
	TestFalse(TEXT("Нельзя использовать отрицательную координату"),
		Inventory->CanPlaceItem(OneCell, 0, -1, 0));

	// В 8x16 ровно 128 клеток. Запрос на 129 предметов должен принять только
	// те 128, для которых действительно найдено свободное место.
	UInventoryItemDefinition* UnitItem = InventoryTests::MakeItem(TEXT("CapacityUnit"), 1);
	TestEqual(TEXT("В полный рюкзак помещаются ровно 128 предметов 1x1"),
		Inventory->AddItemDefinition(UnitItem, 129), 128);
	TestEqual(TEXT("Каждая клетка занята отдельным стаком"), Inventory->GetItems().Num(), 128);
	TestEqual(TEXT("Лишний предмет не добавляется в заполненный рюкзак"),
		Inventory->AddItemDefinition(UnitItem, 1), 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FInventoryWeaponSlotsTest,
	"Anlight.Inventory.WeaponSlots",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FInventoryWeaponSlotsTest::RunTest(const FString& Parameters)
{
	UInventoryComponent* Inventory = NewObject<UInventoryComponent>();
	UInventoryItemDefinition* Weapon = InventoryTests::MakeItem(
		TEXT("TestWeapon"), 10, 3, 2, EInventoryItemCategory::Weapon);
	UInventoryItemDefinition* Food = InventoryTests::MakeItem(TEXT("TestFood"), 5);

	Inventory->AddItemDefinition(Weapon, 1);
	TestEqual(TEXT("Оружие принудительно хранится по одному"), Inventory->GetItems()[0].MaxStackSize, 1);
	TestTrue(TEXT("Оружие принято в первый слот"),
		Inventory->EquipWeapon(0, EWeaponEquipmentSlot::Sling));
	TestTrue(TEXT("Первый слот занят"), Inventory->HasEquippedWeapon(EWeaponEquipmentSlot::Sling));
	TestEqual(TEXT("Оружие исчезло из сетки"), Inventory->GetItemCount(Weapon->ItemId), 0);

	TestTrue(TEXT("Оружие вернулось в рюкзак"),
		Inventory->UnequipWeapon(EWeaponEquipmentSlot::Sling));
	TestEqual(TEXT("В рюкзаке снова одно оружие"), Inventory->GetItemCount(Weapon->ItemId), 1);

	Inventory->AddItemDefinition(Food, 1);
	TestFalse(TEXT("Обычный предмет не принимается оружейным слотом"),
		Inventory->EquipWeapon(1, EWeaponEquipmentSlot::Secondary));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FInventoryWeaponSwapTest,
	"Anlight.Inventory.WeaponSwap",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FInventoryWeaponSwapTest::RunTest(const FString& Parameters)
{
	UInventoryComponent* Inventory = NewObject<UInventoryComponent>();
	UInventoryItemDefinition* FirstWeapon = InventoryTests::MakeItem(
		TEXT("FirstWeapon"), 1, 3, 2, EInventoryItemCategory::Weapon);
	UInventoryItemDefinition* SecondWeapon = InventoryTests::MakeItem(
		TEXT("SecondWeapon"), 1, 3, 2, EInventoryItemCategory::Weapon);

	Inventory->AddItemDefinition(FirstWeapon, 1);
	Inventory->AddItemDefinition(SecondWeapon, 1);
	TestTrue(TEXT("Первое оружие экипировано"),
		Inventory->EquipWeapon(0, EWeaponEquipmentSlot::Sling));
	TestTrue(TEXT("Второе оружие заменило первое"),
		Inventory->EquipWeapon(0, EWeaponEquipmentSlot::Sling));
	TestEqual(TEXT("В слоте лежит второе оружие"),
		Inventory->GetEquippedWeapon(EWeaponEquipmentSlot::Sling).ItemId,
		SecondWeapon->ItemId);
	TestEqual(TEXT("Первое оружие безопасно вернулось в рюкзак"),
		Inventory->GetItemCount(FirstWeapon->ItemId), 1);
	return true;
}

#endif
