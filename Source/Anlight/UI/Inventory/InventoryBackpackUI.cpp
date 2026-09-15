#include "UI/Inventory/InventoryWidget.h"
#include "UI/Inventory/InventoryDragOperation.h"
#include "UI/Inventory/InventorySlotButton.h"
#include "Blueprint/WidgetTree.h"
#include "Blueprint/WidgetBlueprintLibrary.h"
#include "Blueprint/WidgetLayoutLibrary.h"
#include "Components/Inventory/InventoryComponent.h"
#include "Components/Border.h"
#include "Components/CanvasPanel.h"
#include "Components/Image.h"
#include "Components/ScaleBox.h"
#include "Components/SizeBox.h"
#include "Components/TextBlock.h"
#include "Items/InventoryItemDefinition.h"

void UInventoryWidget::UpdateBackpackPanel()
{
	const bool bEquipped = Inventory && Inventory->HasEquippedBackpack();
	if (BackpackPanel) BackpackPanel->SetVisibility(bEquipped ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
	if (BackpackIcon) BackpackIcon->SetVisibility(bEquipped ? ESlateVisibility::Collapsed : ESlateVisibility::HitTestInvisible);
	if (BackpackEquippedIcon) BackpackEquippedIcon->SetVisibility(bEquipped ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
	if (!bEquipped)
	{
		if (BackpackGrid) BackpackGrid->ClearChildren();
		return;
	}
	const auto Item = Inventory->GetEquippedBackpack();
	if (BackpackEquippedIcon && Item.Definition)
		BackpackEquippedIcon->SetBrushFromTexture(Item.Definition->InventoryIcon, true);
	if (BackpackTitle) BackpackTitle->SetText(Item.Definition->DisplayName);
	BuildStorageGrid(BackpackGrid, BackpackGridContent, EInventoryStorage::Backpack);
	int32 Used = 0;
	for (const auto& Stack : Inventory->GetItemsInStorage(EInventoryStorage::Backpack)) Used += Stack.Width * Stack.Height;
	const auto Grid = Inventory->GetStorageGrid(EInventoryStorage::Backpack);
	if (BackpackCapacity) BackpackCapacity->SetText(FText::FromString(FString::Printf(
		TEXT("%d × %d  •  %d / %d ячеек\nГруз: %.2f кг"), Grid.Width, Grid.Height, Used, Grid.Width * Grid.Height,
		Inventory->GetStorageWeightGrams(EInventoryStorage::Backpack) / 1000.f)));
}

void UInventoryWidget::ShowActionResult(bool bSuccess, const FText& Failure)
{
	if (InventoryActionMessage) InventoryActionMessage->SetText(bSuccess ? FText::GetEmpty() : Failure);
}

void UInventoryWidget::HandleBackpackSlotClicked()
{
	HideContextMenu();
	if (!Inventory) return;
	const auto* Stack = GetSelectedStack();
	if (Stack && Stack->BackpackStorage && SelectedStorage == EInventoryStorage::Base)
		ShowActionResult(Inventory->EquipBackpack(SelectedStackIndex), FText::FromString(TEXT("Нет места для снятого рюкзака.")));
	else HandleBackpackUnequip();
}

void UInventoryWidget::HandleBackpackUnequip()
{
	HideContextMenu();
	if (Inventory && Inventory->HasEquippedBackpack())
		ShowActionResult(Inventory->UnequipBackpack(), FText::FromString(TEXT("Освободите место в основном инвентаре, чтобы снять рюкзак.")));
}

void UInventoryWidget::HandleTransferClicked()
{
	HideContextMenu();
	if (!GetSelectedStack()) return;
	const EInventoryStorage Target = SelectedStorage == EInventoryStorage::Base ? EInventoryStorage::Backpack : EInventoryStorage::Base;
	ShowActionResult(Inventory->TransferItem(SelectedStorage, SelectedStackIndex, Target),
		FText::FromString(TEXT("Предмет не помещается. Рюкзаки внутрь рюкзаков класть нельзя.")));
}

FReply UInventoryWidget::NativeOnPreviewMouseButtonDown(const FGeometry& Geometry, const FPointerEvent& Event)
{
	const FVector2D Position = Event.GetScreenSpacePosition();
	if (ContextMenu && ContextMenu->IsVisible() && ContextMenu->GetCachedGeometry().IsUnderLocation(Position))
		return Super::NativeOnPreviewMouseButtonDown(Geometry, Event);
	HideContextMenu();
	for (EInventoryStorage Storage : {EInventoryStorage::Base, EInventoryStorage::Backpack})
	{
		UCanvasPanel* Grid = Storage == EInventoryStorage::Base ? SlotGrid.Get() : BackpackGrid.Get();
		USizeBox* View = Storage == EInventoryStorage::Base ? InventoryGridViewport.Get() : BackpackGridViewport.Get();
		if (!Grid || !View || !Inventory || (Storage == EInventoryStorage::Backpack && !Inventory->HasEquippedBackpack()) ||
			!View->GetCachedGeometry().IsUnderLocation(Position)) continue;
		for (int32 Child = Grid->GetChildrenCount() - 1; Child >= 0; --Child)
		{
			auto* Button = Cast<UInventorySlotButton>(Grid->GetChildAt(Child));
			if (!Button || !Button->GetCachedGeometry().IsUnderLocation(Position)) continue;
			const int32 Index = Button->GetInventoryIndex();
			const auto& Items = Inventory->GetItemsInStorage(Storage);
			if (!Items.IsValidIndex(Index)) continue;
			const auto Local = Grid->GetCachedGeometry().AbsoluteToLocal(Position);
			DragCellOffset = FIntPoint(FMath::FloorToInt(Local.X / GridCellSize) - Items[Index].PositionX,
				FMath::FloorToInt(Local.Y / GridCellSize) - Items[Index].PositionY);
			SelectedStorage = Storage;
			if (Event.GetEffectingButton() == EKeys::RightMouseButton)
			{
				HandleSlotRightClicked(Index, Position);
				return FReply::Handled();
			}
			if (Event.GetEffectingButton() == EKeys::LeftMouseButton)
			{
				SelectItem(Storage, Index);
				if (Event.IsShiftDown()) { HandleTransferClicked(); return FReply::Handled(); }
				return FReply::Handled().SetUserFocus(TakeWidget()).DetectDrag(TakeWidget(), EKeys::LeftMouseButton);
			}
		}
	}
	return Super::NativeOnPreviewMouseButtonDown(Geometry, Event);
}

void UInventoryWidget::NativeOnDragDetected(const FGeometry& Geometry, const FPointerEvent& Event, UDragDropOperation*& OutOperation)
{
	const auto* Item = GetSelectedStack();
	if (!Item) return;
	auto* Operation = NewObject<UInventoryDragOperation>();
	Operation->SourceWidget = this;
	Operation->Storage = SelectedStorage;
	Operation->ItemInstance = Item->InstanceId;
	Operation->BackpackInstance = Inventory->GetEquippedBackpack().InstanceId;
	Operation->CellOffset = DragCellOffset;
	Operation->PreviewItem = *Item;
	auto* SourceGrid = SelectedStorage == EInventoryStorage::Base ? SlotGrid.Get() : BackpackGrid.Get();
	const float ViewportScale = FMath::Max(.01f, UWidgetLayoutLibrary::GetViewportScale(this));
	Operation->VisualCellSize = GridCellSize * (SourceGrid ? SourceGrid->GetCachedGeometry().GetAccumulatedLayoutTransform().GetScale() : 1.f) / ViewportScale;
	auto* Visual = CreateWidget<UInventoryDragVisual>(GetOwningPlayer());
	if (Visual)
	{
		Visual->SetVisibility(ESlateVisibility::HitTestInvisible);
		Operation->DefaultDragVisual = Visual;
	}
	Operation->UpdatePreview();
	HideContextMenu();
	OutOperation = Operation;
}

FReply UInventoryWidget::NativeOnPreviewKeyDown(const FGeometry& Geometry, const FKeyEvent& Event)
{
	auto* Operation = Cast<UInventoryDragOperation>(UWidgetBlueprintLibrary::GetDragDroppingContent());
	if (Event.GetKey() == EKeys::R && Operation && Operation->SourceWidget == this)
	{
		if (!Event.IsRepeat()) Operation->RotateClockwise();
		return FReply::Handled();
	}
	return Super::NativeOnPreviewKeyDown(Geometry, Event);
}

bool UInventoryWidget::NativeOnDrop(const FGeometry& Geometry, const FDragDropEvent& Event, UDragDropOperation* InOperation)
{
	const auto* Operation = Cast<UInventoryDragOperation>(InOperation);
	if (!Operation || Operation->SourceWidget != this || !Inventory) return false;
	// Do not apply a stale drag to a different backpack after an equipment change.
	if (Operation->BackpackInstance != Inventory->GetEquippedBackpack().InstanceId) return true;
	const auto& Items = Inventory->GetItemsInStorage(Operation->Storage);
	const int32 Index = Items.IndexOfByPredicate([Operation](const FInventoryItemStack& Item) { return Item.InstanceId == Operation->ItemInstance; });
	if (Index == INDEX_NONE) return true;
	const auto Position = Event.GetScreenSpacePosition();
	if (Button_Backpack && Button_Backpack->GetCachedGeometry().IsUnderLocation(Position))
	{
		ShowActionResult(Operation->Storage == EInventoryStorage::Base && Inventory->EquipBackpack(Index),
			FText::FromString(TEXT("Слот принимает только рюкзак. Для замены нужно место.")));
		return true;
	}
	for (EInventoryStorage Target : {EInventoryStorage::Base, EInventoryStorage::Backpack})
	{
		UCanvasPanel* Grid = Target == EInventoryStorage::Base ? SlotGrid.Get() : BackpackGrid.Get();
		USizeBox* View = Target == EInventoryStorage::Base ? InventoryGridViewport.Get() : BackpackGridViewport.Get();
		if (!Grid || !View || (Target == EInventoryStorage::Backpack && !Inventory->HasEquippedBackpack()) ||
			!View->GetCachedGeometry().IsUnderLocation(Position)) continue;
		const auto Local = Grid->GetCachedGeometry().AbsoluteToLocal(Position);
		ShowActionResult(Inventory->TransferItem(Operation->Storage, Index, Target,
			FMath::FloorToInt(Local.X / GridCellSize) - Operation->CellOffset.X,
			FMath::FloorToInt(Local.Y / GridCellSize) - Operation->CellOffset.Y, Operation->PreviewItem.RotationQuarterTurns),
			FText::FromString(TEXT("Место занято, предмет выходит за границы или это другой рюкзак.")));
		return true;
	}
	return false;
}
