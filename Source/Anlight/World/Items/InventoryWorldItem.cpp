// логика предмета в игровом мире

#include "World/Items/InventoryWorldItem.h"

#include "Components/Inventory/InventoryComponent.h"
#include "Components/Inventory/BackpackStorage.h"
#include "Components/Inventory/PlateCarrierStorage.h"
#include "Components/BoxComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Items/InventoryItemDefinition.h"
#include "UObject/ConstructorHelpers.h"

AInventoryWorldItem::AInventoryWorldItem()
{
	// Предмет не выполняет постоянную логику, поэтому Tick ему не нужен.
	PrimaryActorTick.bCanEverTick = false;

	ItemCollision = CreateDefaultSubobject<UBoxComponent>(TEXT("ItemCollision"));
	SetRootComponent(ItemCollision);
	ItemCollision->InitBoxExtent(FVector(12.5f));
	ItemCollision->SetCollisionProfileName(TEXT("PhysicsActor"));
	ItemCollision->SetCollisionResponseToChannel(ECC_Pawn, ECR_Ignore);
	ItemCollision->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
	ItemCollision->SetSimulatePhysics(false);

	// Модель не должна быть корнем: её локальное смещение из Data Asset
	// иначе меняет координаты самого предмета и переносит его к началу карты.
	ItemMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("ItemMesh"));
	ItemMesh->SetupAttachment(ItemCollision);
	ItemMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	ItemMesh->SetSimulatePhysics(false);
	ItemMesh->SetRelativeScale3D(FVector(0.25f));

	// Куб нужен как безопасная временная модель, пока художник не назначил свою.
	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeMesh(TEXT("/Engine/BasicShapes/Cube.Cube"));
	if (CubeMesh.Succeeded())
	{
		ItemMesh->SetStaticMesh(CubeMesh.Object);
	}
}

void AInventoryWorldItem::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);

	if (ItemDefinition)
	{
		// Обновляем стак после изменения Data Asset или свойств объекта в редакторе.
		InitializeItemDefinition(ItemDefinition, FMath::Max(1, ItemStack.Quantity));
	}
	UpdateItemCollision();
}

void AInventoryWorldItem::SetDroppedPhysicsEnabled(const bool bEnabled)
{
	UpdateItemCollision();
	ItemCollision->SetSimulatePhysics(bEnabled);
}

void AInventoryWorldItem::UpdateItemCollision()
{
	// Физика живёт на корневой коробке, а не на визуальной модели.
	// Так предмет не проваливается через пол из-за отсутствующей mesh-коллизии.
	ItemMesh->SetSimulatePhysics(false);
	ItemMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	if (const UStaticMesh* Mesh = ItemMesh->GetStaticMesh())
	{
		const FBox Bounds = Mesh->GetBoundingBox().TransformBy(ItemMesh->GetRelativeTransform());
		const FVector Extent = Bounds.Min.GetAbs().ComponentMax(Bounds.Max.GetAbs());
		ItemCollision->SetBoxExtent(Extent.ComponentMax(FVector(2.0f)));
	}
}

void AInventoryWorldItem::InitializeItem(const FName ItemId, const int32 Quantity, const int32 MaxStackSize)
{
	if (ItemStack.ItemId != ItemId) ItemStack = FInventoryItemStack();
	ItemStack.ItemId = ItemId;
	ItemStack.Quantity = FMath::Max(1, Quantity);
	ItemStack.MaxStackSize = FMath::Max(1, MaxStackSize);
	ItemStack.WorldItemClass = GetClass();
	UBackpackStorage::InitializeInstance(ItemStack);
}

void AInventoryWorldItem::InitializeItemStack(const FInventoryItemStack& Stack)
{
	ItemStack = Stack;
	ItemDefinition = Stack.Definition;
	if (ItemDefinition) InitializeItemDefinition(ItemDefinition, Stack.Quantity);
	else InitializeItem(Stack.ItemId, Stack.Quantity, Stack.MaxStackSize);
}

void AInventoryWorldItem::InitializeItemDefinition(UInventoryItemDefinition* Definition, const int32 Quantity)
{
	if (!Definition || Definition->ItemId.IsNone())
	{
		return;
	}

	// Копируем в стак только данные, нужные во время игры. Полное описание
	// остаётся в Definition и используется интерфейсом.
	if (ItemStack.ItemId != Definition->ItemId) ItemStack = FInventoryItemStack();
	ItemDefinition = Definition;
	ItemStack.ItemId = Definition->ItemId;
	ItemStack.Quantity = FMath::Max(1, Quantity);
	ItemStack.MaxStackSize = (Definition->ItemCategory == EInventoryItemCategory::Weapon ||
		Definition->ItemCategory == EInventoryItemCategory::Backpack ||
		Definition->ItemCategory == EInventoryItemCategory::Plate ||
		Definition->ItemCategory == EInventoryItemCategory::PlateCarrier)
		? 1
		: FMath::Max(1, Definition->MaxStackSize);
	ItemStack.Width = FMath::Max(1, Definition->Width);
	ItemStack.Height = FMath::Max(1, Definition->Height);
	if (ItemStack.RotationQuarterTurns & 1) Swap(ItemStack.Width, ItemStack.Height);
	if (Definition->WorldItemClass)
	{
		ItemStack.WorldItemClass = Definition->WorldItemClass;
	}
	else
	{
		ItemStack.WorldItemClass = GetClass();
	}
	ItemStack.Definition = Definition;
	UBackpackStorage::InitializeInstance(ItemStack);
	UPlateCarrierStorage::InitializeInstance(ItemStack);

	// Data Asset может сразу дать модели оружия или предмета нужный вид в мире.
	// Если WorldMesh не назначен, оставляем модель из Blueprint или тестовый куб.
	if (Definition->WorldMesh)
	{
		ItemMesh->SetStaticMesh(Definition->WorldMesh);
		ItemMesh->SetRelativeTransform(Definition->WorldMeshTransform);
	}
	UpdateItemCollision();
}

int32 AInventoryWorldItem::PickUp(UInventoryComponent* TargetInventory)
{
	if (!TargetInventory || !ItemStack.IsValid())
	{
		return 0;
	}

	// Компонент может принять всё количество или только часть, если рюкзак заполнен.
	const int32 Added = TargetInventory->AddItemStack(ItemStack);

	// В мире остаётся только то количество, которое не поместилось.
	ItemStack.Quantity -= Added;
	if (ItemStack.Quantity <= 0)
	{
		// Ownership has passed to the inventory. The dead actor must not retain
		// a second usable copy of the same storage.
		ItemStack.BackpackStorage = nullptr;
		ItemStack.PlateCarrierStorage = nullptr;
		Destroy();
	}

	return Added;
}
