#if WITH_DEV_AUTOMATION_TESTS

#include "Components/Inventory/InventoryComponent.h"
#include "Components/BoxComponent.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Items/InventoryItemDefinition.h"
#include "Misc/AutomationTest.h"
#include "Misc/ScopeExit.h"
#include "World/Items/InventoryWorldItem.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FInventoryWorldDropTest,
	"Anlight.Inventory.WorldDropAndPickup",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FInventoryWorldDropTest::RunTest(const FString& Parameters)
{
	// Проверяем реальный путь «рюкзак → объект мира → рюкзак» в пустом мире.
	// Координаты далеко от нуля специально ловят прежний перенос модели к (0, 0, 0).
	const UWorld::InitializationValues InitValues = UWorld::InitializationValues()
		.AllowAudioPlayback(false)
		.CreatePhysicsScene(true)
		.EnableTraceCollision(true)
		.CreateNavigation(false)
		.CreateAISystem(false);
	UWorld* World = UWorld::CreateWorld(EWorldType::Game, false, NAME_None, nullptr,
		true, ERHIFeatureLevel::Num, &InitValues);
	if (!TestNotNull(TEXT("Создан тестовый мир"), World))
	{
		return false;
	}
	ON_SCOPE_EXIT { World->DestroyWorld(false); };

	AActor* Owner = World->SpawnActor<AActor>();
	if (!TestNotNull(TEXT("Создан владелец рюкзака"), Owner))
	{
		return false;
	}
	USceneComponent* OwnerRoot = NewObject<USceneComponent>(Owner);
	Owner->SetRootComponent(OwnerRoot);
	OwnerRoot->RegisterComponent();
	Owner->SetActorLocationAndRotation(FVector(10000.0f, -9000.0f, 200.0f), FRotator(0.0f, 90.0f, 0.0f));
	UInventoryComponent* Inventory = NewObject<UInventoryComponent>(Owner);
	Inventory->RegisterComponent();

	UInventoryItemDefinition* Definition = NewObject<UInventoryItemDefinition>();
	Definition->ItemId = TEXT("WorldDropProbe");
	Definition->MaxStackSize = 5;
	Definition->WorldMesh = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	Definition->WorldMeshTransform = FTransform(FRotator(0.0f, 30.0f, 0.0f),
		FVector(3.0f, -2.0f, 5.0f), FVector(0.12f, 0.16f, 0.20f));
	if (!TestNotNull(TEXT("Загружена модель предмета"), Definition->WorldMesh.Get()))
	{
		return false;
	}

	TestEqual(TEXT("Два предмета добавлены в рюкзак"), Inventory->AddItemDefinition(Definition, 2), 2);
	TestFalse(TEXT("Нельзя выбросить больше, чем есть"), Inventory->DropItem(Definition->ItemId, 3, 150.0f));
	TestEqual(TEXT("После отказа предметы остаются в рюкзаке"), Inventory->GetItemCount(Definition->ItemId), 2);
	if (!TestTrue(TEXT("Предметы выброшены"), Inventory->DropItem(Definition->ItemId, 2, 150.0f)))
	{
		return false;
	}

	AInventoryWorldItem* DroppedItem = nullptr;
	int32 DroppedCount = 0;
	for (TActorIterator<AInventoryWorldItem> It(World); It; ++It)
	{
		DroppedItem = *It;
		++DroppedCount;
	}
	TestEqual(TEXT("Создан ровно один объект со всем стаком"), DroppedCount, 1);
	if (!TestNotNull(TEXT("Выброшенный предмет существует"), DroppedItem))
	{
		return false;
	}

	const FVector ExpectedLocation = Owner->GetActorLocation()
		+ Owner->GetActorForwardVector() * 150.0f + FVector(0.0f, 0.0f, 50.0f);
	TestTrue(TEXT("Предмет появился перед владельцем, не в начале карты"),
		DroppedItem->GetActorLocation().Equals(ExpectedLocation, 0.1f));
	TestEqual(TEXT("На объекте назначена модель из Data Asset"),
		DroppedItem->ItemMesh->GetStaticMesh().Get(), Definition->WorldMesh.Get());
	TestTrue(TEXT("Смещение, поворот и размер модели остаются локальными"),
		DroppedItem->ItemMesh->GetRelativeTransform().Equals(Definition->WorldMeshTransform));
	TestTrue(TEXT("Физика включена на корневой коллизии"), DroppedItem->ItemCollision->IsSimulatingPhysics());
	TestEqual(TEXT("Коллизия блокирует пол"),
		DroppedItem->ItemCollision->GetCollisionResponseToChannel(ECC_WorldStatic), ECR_Block);
	TestEqual(TEXT("В мировом стаке сохранено количество"), DroppedItem->ItemStack.Quantity, 2);
	TestEqual(TEXT("После успешного выбрасывания рюкзак пуст"), Inventory->GetItemCount(Definition->ItemId), 0);

	// Повторный Construction / инициализация тоже не должны сдвигать сам Actor.
	DroppedItem->InitializeItemDefinition(Definition, 2);
	TestTrue(TEXT("Повторная инициализация не меняет координаты предмета"),
		DroppedItem->GetActorLocation().Equals(ExpectedLocation, 0.1f));

	FHitResult Hit;
	World->LineTraceSingleByChannel(Hit, ExpectedLocation + FVector(0.0f, 0.0f, 100.0f),
		ExpectedLocation - FVector(0.0f, 0.0f, 100.0f), ECC_Visibility);
	TestEqual(TEXT("Наведение видит предмет для подбора"), Hit.GetActor(), static_cast<AActor*>(DroppedItem));
	TestEqual(TEXT("Весь стак можно подобрать обратно"), DroppedItem->PickUp(Inventory), 2);
	TestEqual(TEXT("После подбора снова два предмета в рюкзаке"), Inventory->GetItemCount(Definition->ItemId), 2);
	TestTrue(TEXT("Пустой объект мира удалён после подбора"), DroppedItem->IsActorBeingDestroyed());
	return true;
}

#endif
