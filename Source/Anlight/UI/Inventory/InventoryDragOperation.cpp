#include "UI/Inventory/InventoryDragOperation.h"
#include "Blueprint/WidgetTree.h"
#include "Components/SizeBox.h"
#include "Components/SizeBoxSlot.h"
#include "Components/Image.h"
#include "Components/ScaleBox.h"
#include "Items/InventoryItemDefinition.h"

USizeBox* CreateInventoryItemIcon(UWidgetTree* Tree, const FInventoryItemStack& Item,
	FVector2D Area, float Padding, float Opacity)
{
	Area.X = FMath::Max(1., Area.X - 2 * Padding);
	Area.Y = FMath::Max(1., Area.Y - 2 * Padding);
	if (Item.RotationQuarterTurns & 1) Swap(Area.X, Area.Y);
	auto* Frame = Tree->ConstructWidget<USizeBox>();
	Frame->SetWidthOverride(Area.X);
	Frame->SetHeightOverride(Area.Y);
	Frame->SetRenderTransformPivot(FVector2D(.5, .5));
	Frame->SetRenderTransformAngle(90.f * Item.RotationQuarterTurns);
	Frame->SetVisibility(ESlateVisibility::HitTestInvisible);
	auto* Fit = Tree->ConstructWidget<UScaleBox>();
	Fit->SetStretch(EStretch::ScaleToFit);
	Fit->SetStretchDirection(EStretchDirection::DownOnly);
	auto* Image = Tree->ConstructWidget<UImage>();
	if (Item.Definition) Image->SetBrushFromTexture(Item.Definition->InventoryIcon, true);
	Image->SetColorAndOpacity(FLinearColor(1, 1, 1, Opacity));
	Frame->SetContent(Fit);
	Fit->SetContent(Image);
	return Frame;
}

void UInventoryDragVisual::UpdatePreview(const FInventoryItemStack& Item, float CellSize)
{
	if (!WidgetTree) WidgetTree = NewObject<UWidgetTree>(this);
	if (!Frame)
	{
		Frame = WidgetTree->ConstructWidget<USizeBox>();
		WidgetTree->RootWidget = Frame;
	}
	const FVector2D Area(Item.Width * CellSize, Item.Height * CellSize);
	Frame->SetWidthOverride(Area.X);
	Frame->SetHeightOverride(Area.Y);
	Frame->SetContent(CreateInventoryItemIcon(WidgetTree, Item, Area, 4.f, .8f));
	auto* ImageSlot = CastChecked<USizeBoxSlot>(Frame->GetContent()->Slot);
	ImageSlot->SetHorizontalAlignment(HAlign_Center);
	ImageSlot->SetVerticalAlignment(VAlign_Center);
	InvalidateLayoutAndVolatility();
}

void UInventoryDragOperation::RotateClockwise()
{
	CellOffset = FIntPoint(PreviewItem.Height - 1 - CellOffset.Y, CellOffset.X);
	PreviewItem.SetRotation(PreviewItem.RotationQuarterTurns + 1);
	UpdatePreview();
}

void UInventoryDragOperation::UpdatePreview()
{
	// Anchor the preview at the grabbed cell, including after a quarter turn.
	Pivot = EDragPivot::TopLeft;
	Offset = FVector2D(-(CellOffset.X + .5) / PreviewItem.Width, -(CellOffset.Y + .5) / PreviewItem.Height);
	if (auto* Visual = Cast<UInventoryDragVisual>(DefaultDragVisual))
		Visual->UpdatePreview(PreviewItem, VisualCellSize);
}
