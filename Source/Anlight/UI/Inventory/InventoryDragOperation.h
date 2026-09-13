#pragma once

#include "CoreMinimal.h"
#include "Blueprint/DragDropOperation.h"
#include "Blueprint/UserWidget.h"
#include "Components/Inventory/InventoryTypes.h"
#include "InventoryDragOperation.generated.h"

class UInventoryWidget;

// UUserWidget itself is abstract; the drag preview needs a concrete widget class.
UCLASS()
class ANLIGHT_API UInventoryDragVisual : public UUserWidget
{
	GENERATED_BODY()
};

UCLASS()
class ANLIGHT_API UInventoryDragOperation : public UDragDropOperation
{
	GENERATED_BODY()
public:
	UPROPERTY()
	TObjectPtr<UInventoryWidget> SourceWidget;
	EInventoryStorage Storage = EInventoryStorage::Base;
	FGuid ItemInstance;
	FGuid BackpackInstance;
	FIntPoint CellOffset = FIntPoint::ZeroValue;
};
