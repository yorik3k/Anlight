#pragma once

#include "CoreMinimal.h"
#include "Blueprint/DragDropOperation.h"
#include "Blueprint/UserWidget.h"
#include "Components/Inventory/InventoryTypes.h"
#include "InventoryDragOperation.generated.h"

class UInventoryWidget;
class USizeBox;
class UWidgetTree;

// UUserWidget itself is abstract; the drag preview needs a concrete widget class.
UCLASS()
class ANLIGHT_API UInventoryDragVisual : public UUserWidget
{
	GENERATED_BODY()
public:
	void UpdatePreview(const FInventoryItemStack& Item, float CellSize);
private:
	UPROPERTY()
	TObjectPtr<USizeBox> Frame;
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
	UPROPERTY()
	FInventoryItemStack PreviewItem;
	float VisualCellSize = 72.f;
	void RotateClockwise();
	void UpdatePreview();
};

// The unrotated image is fitted first; its whole frame is then rotated. This
// preserves the aspect ratio even for non-square textures and footprints.
USizeBox* CreateInventoryItemIcon(UWidgetTree* Tree, const FInventoryItemStack& Item,
	FVector2D Area, float Padding, float Opacity = 1.f);
