// внешний вид и работа окна инвентаря

#include "UI/Inventory/InventoryWidget.h"

#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/Button.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/Image.h"
#include "Components/Inventory/InventoryComponent.h"
#include "Components/Nutrition/NutritionComponent.h"
#include "Components/Radiation/RadiationComponent.h"
#include "Character/MainCharacter.h"
#include "Components/Overlay.h"
#include "Components/OverlaySlot.h"
#include "Components/PanelWidget.h"
#include "Components/ScaleBox.h"
#include "Components/SizeBox.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBoxSlot.h"
#include "GameFramework/PlayerController.h"
#include "Items/InventoryItemDefinition.h"
#include "UI/Inventory/InventorySlotButton.h"

namespace InventoryUI
{
	FText GetItemName(const FInventoryItemStack& Stack)
	{
		if (Stack.Definition && !Stack.Definition->DisplayName.IsEmpty())
		{
			return Stack.Definition->DisplayName;
		}
		if (Stack.ItemId == FName(TEXT("Bandage")))
		{
			return FText::FromString(TEXT("БИНТ"));
		}

		return FText::FromName(Stack.ItemId);
	}

	FText GetItemDescription(const FInventoryItemStack& Stack)
	{
		if (Stack.Definition && !Stack.Definition->Description.IsEmpty())
		{
			return Stack.Definition->Description;
		}
		if (Stack.ItemId == FName(TEXT("Bandage")))
		{
			return FText::FromString(TEXT("Обычный армейский бинт. Останавливает лёгкое кровотечение."));
		}

		return FText::FromString(TEXT("Предмет находится в рюкзаке."));
	}
}

UInventoryWidget::UInventoryWidget(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	// Нейтральная серо-графитовая база. Все значения видны и меняются
	// в Class Defaults у WBP_Inventory без правки C++.
	GridCellSize = 84.0f;
	GridCellGap = 2.0f;
	GridBackgroundColor = FLinearColor(0.045f, 0.05f, 0.055f, 1.0f);
	EmptyCellColor = FLinearColor(0.14f, 0.15f, 0.16f, 1.0f);
	ItemCellColor = FLinearColor(0.21f, 0.22f, 0.24f, 1.0f);
	SelectedCellColor = FLinearColor(0.39f, 0.42f, 0.46f, 1.0f);
}

void UInventoryWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	PrepareFixedAspectImages();
	AddWeaponSlotLabel(WeapSlingButt, FText::FromString(TEXT("СЛОТ 1  •  КЛАВИША 5")));
	AddWeaponSlotLabel(WeapSecondButt, FText::FromString(TEXT("СЛОТ 2  •  КЛАВИША 6")));

	// Биндим кнопки из WBP
	if (Use)
	{
		Use->OnClicked.AddDynamic(this, &UInventoryWidget::HandleUseClicked);
	}
	if (Drop_one)
	{
		Drop_one->OnClicked.AddDynamic(this, &UInventoryWidget::HandleDropClicked);
	}
	if (Drop_all)
	{
		Drop_all->OnClicked.AddDynamic(this, &UInventoryWidget::HandleDropAllClicked);
	}
	if (close)
	{
		close->OnClicked.AddDynamic(this, &UInventoryWidget::HandleCloseClicked);
	}
	if (WeapSlingButt)
	{
		WeapSlingButt->OnClicked.AddDynamic(this, &UInventoryWidget::HandleWeapSlingClicked);

	}
	if (WeapSecondButt)
	{
		WeapSecondButt->OnClicked.AddDynamic(this, &UInventoryWidget::HandleWeapSecondClicked);

	}

	RefreshInventory();
}

void UInventoryWidget::NativeDestruct()
{
	if (Inventory)
	{
		Inventory->OnInventoryChanged.RemoveDynamic(this, &UInventoryWidget::RefreshInventory);
	}

	if (RadiationComponent)
	{
		RadiationComponent->OnRadiationChanged.RemoveDynamic(this, &UInventoryWidget::UpdateRadiationText);
	}
	if (NutritionComponent)
	{
		NutritionComponent->OnHungerChanged.RemoveDynamic(this, &UInventoryWidget::UpdateHungerText);
		NutritionComponent->OnThirstChanged.RemoveDynamic(this, &UInventoryWidget::UpdateThirstText);
	}

	Super::NativeDestruct();
}

void UInventoryWidget::InitializeInventory(UInventoryComponent* InInventory)
{
	if (Inventory)
	{
		Inventory->OnInventoryChanged.RemoveDynamic(this, &UInventoryWidget::RefreshInventory);
	}

	Inventory = InInventory;
	if (Inventory)
	{
		Inventory->OnInventoryChanged.AddUniqueDynamic(this, &UInventoryWidget::RefreshInventory);
	}
	if (NutritionComponent)
	{
		NutritionComponent->OnHungerChanged.RemoveDynamic(this, &UInventoryWidget::UpdateHungerText);
		NutritionComponent->OnThirstChanged.RemoveDynamic(this, &UInventoryWidget::UpdateThirstText);
	}
	if (RadiationComponent)
	{
		RadiationComponent->OnRadiationChanged.RemoveDynamic(this, &UInventoryWidget::UpdateRadiationText);
	}
	if (AMainCharacter* MainChar = Cast<AMainCharacter>(GetOwningPlayerPawn()))
	{
		NutritionComponent = MainChar->NutritionComponent;
		if (NutritionComponent)
		{
			NutritionComponent->OnHungerChanged.AddUniqueDynamic(this, &UInventoryWidget::UpdateHungerText);
			NutritionComponent->OnThirstChanged.AddUniqueDynamic(this, &UInventoryWidget::UpdateThirstText);
			UpdateHungerText(NutritionComponent->GetHunger(), NutritionComponent->MaxHunger);
			UpdateThirstText(NutritionComponent->GetThirst(), NutritionComponent->MaxThirst);
		}

		RadiationComponent = MainChar->RadiationComponent;
		if (RadiationComponent)
		{
			RadiationComponent->OnRadiationChanged.AddUniqueDynamic(this, &UInventoryWidget::UpdateRadiationText);

			UpdateRadiationText(
				RadiationComponent->GetCurrentRadiation(),
				RadiationComponent->GetMaxRadiation());
		}
	}


	RefreshInventory();
}

void UInventoryWidget::UpdateHungerText(float CurrentHunger, float MaxHunger)
{
	if (Hunger_capacity)
	{
		Hunger_capacity->SetText(FText::FromString(
			FString::Printf(TEXT("%.0f / %.0f"), CurrentHunger, MaxHunger)));
	}
}

void UInventoryWidget::UpdateThirstText(float CurrentThirst, float MaxThirst)
{
	if (Thirst_capacity)
	{
		Thirst_capacity->SetText(FText::FromString(
			FString::Printf(TEXT("%.0f / %.0f"), CurrentThirst, MaxThirst)));
	}
}

void UInventoryWidget::UpdateRadiationText(float CurrentRadiation, float MaxRadiation)
{
	if (RadCapacityZivert)
	{
		// Конвертируем в Зиверты (делим на 1000)
		float Sieverts = CurrentRadiation / 1000.0f;

		RadCapacityZivert->SetText(FText::FromString(
			FString::Printf(TEXT("%.2f Зв"), Sieverts)));
	}
}

void UInventoryWidget::RefreshInventory()
{
	if (!SlotGrid || !Capacity)
	{
		return;
	}

	SlotGrid->ClearChildren();

	if (Inventory && !Inventory->Containers.IsEmpty())
	{
		const FContainerData& Container = Inventory->Containers[0]; // Пока только рюкзак

		// Общая подложка точно равна размеру сетки. Логический размер клетки
		// немного больше 64, потому что UE уменьшает виджеты через DPI Scale.
		UBorder* GridBackground = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
		GridBackground->SetBrushColor(GridBackgroundColor);
		GridBackground->SetVisibility(ESlateVisibility::HitTestInvisible);
		if (UCanvasPanelSlot* BackgroundSlot = SlotGrid->AddChildToCanvas(GridBackground))
		{
			BackgroundSlot->SetPosition(FVector2D::ZeroVector);
			BackgroundSlot->SetSize(FVector2D(
				Container.Width * GridCellSize,
				Container.Height * GridCellSize));
			BackgroundSlot->SetAutoSize(false);
			BackgroundSlot->SetZOrder(0);
		}

		// Рисуем пустые клетки
		for (int32 Y = 0; Y < Container.Height; ++Y)
		{
			for (int32 X = 0; X < Container.Width; ++X)
			{
				UBorder* EmptyCell = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
				EmptyCell->SetBrushColor(EmptyCellColor);
				EmptyCell->SetVisibility(ESlateVisibility::HitTestInvisible);

				if (UCanvasPanelSlot* CellSlot = SlotGrid->AddChildToCanvas(EmptyCell))
				{
					CellSlot->SetPosition(FVector2D(
						X * GridCellSize + GridCellGap,
						Y * GridCellSize + GridCellGap));
					CellSlot->SetSize(FVector2D(
						GridCellSize - GridCellGap * 2.0f,
						GridCellSize - GridCellGap * 2.0f));
					CellSlot->SetAutoSize(false);
					CellSlot->SetZOrder(1);
				}
			}
		}

		// Рисуем предметы
		for (int32 Index = 0; Index < Inventory->GetItems().Num(); ++Index)
		{
			const FInventoryItemStack& Stack = Inventory->GetItems()[Index];

			// Пропускаем неразмещённые предметы
			if (Stack.ContainerIndex != 0 || Stack.PositionX < 0 || Stack.PositionY < 0)
			{
				continue;
			}

			UInventorySlotButton* ItemButton = WidgetTree->ConstructWidget<UInventorySlotButton>(UInventorySlotButton::StaticClass());
			ItemButton->SetInventoryIndex(Index);
			ItemButton->OnSlotSelected.AddDynamic(this, &UInventoryWidget::HandleSlotSelected);
			ItemButton->SetBackgroundColor(Index == SelectedStackIndex ? SelectedCellColor : ItemCellColor);

			if (UCanvasPanelSlot* ItemSlot = SlotGrid->AddChildToCanvas(ItemButton))
			{
				ItemSlot->SetPosition(FVector2D(
					Stack.PositionX * GridCellSize + GridCellGap,
					Stack.PositionY * GridCellSize + GridCellGap));
				ItemSlot->SetSize(FVector2D(
					Stack.Width * GridCellSize - GridCellGap * 2.0f,
					Stack.Height * GridCellSize - GridCellGap * 2.0f));
				ItemSlot->SetAutoSize(false);
				ItemSlot->SetZOrder(2);
			}

			// Содержимое кнопки
			UOverlay* ItemOverlay = WidgetTree->ConstructWidget<UOverlay>(UOverlay::StaticClass());
			ItemButton->SetContent(ItemOverlay);

			// Иконка или цветной квадрат
			if (Stack.Definition && Stack.Definition->InventoryIcon)
			{
				UScaleBox* IconScaleBox = WidgetTree->ConstructWidget<UScaleBox>(UScaleBox::StaticClass());
				IconScaleBox->SetStretch(EStretch::ScaleToFit);
				IconScaleBox->SetStretchDirection(EStretchDirection::DownOnly);
				IconScaleBox->SetVisibility(ESlateVisibility::HitTestInvisible);
				if (UOverlaySlot* ScaleSlot = ItemOverlay->AddChildToOverlay(IconScaleBox))
				{
					ScaleSlot->SetHorizontalAlignment(HAlign_Fill);
					ScaleSlot->SetVerticalAlignment(VAlign_Fill);
					ScaleSlot->SetPadding(FMargin(6.0f));
				}

				UImage* IconImage = WidgetTree->ConstructWidget<UImage>(UImage::StaticClass());
				IconImage->SetBrushFromTexture(Stack.Definition->InventoryIcon, true);
				IconImage->SetVisibility(ESlateVisibility::HitTestInvisible);
				IconScaleBox->AddChild(IconImage);
			}
			else if (Stack.Definition)
			{
				UBorder* Cube = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
				Cube->SetBrushColor(Stack.Definition->InventoryColor);
				if (UOverlaySlot* CubeSlot = ItemOverlay->AddChildToOverlay(Cube))
				{
					CubeSlot->SetHorizontalAlignment(HAlign_Fill);
					CubeSlot->SetVerticalAlignment(VAlign_Fill);
					CubeSlot->SetPadding(FMargin(8.0f));
				}
			}

			// Количество
			if (Stack.Quantity > 1)
			{
				UTextBlock* QuantityText = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
				QuantityText->SetText(FText::FromString(FString::Printf(TEXT("x%d"), Stack.Quantity)));
				QuantityText->SetColorAndOpacity(FSlateColor(FLinearColor::White));
				FSlateFontInfo Font = QuantityText->GetFont();
				Font.Size = 14;
				QuantityText->SetFont(Font);
				if (UOverlaySlot* QuantitySlot = ItemOverlay->AddChildToOverlay(QuantityText))
				{
					QuantitySlot->SetHorizontalAlignment(HAlign_Right);
					QuantitySlot->SetVerticalAlignment(VAlign_Bottom);
					QuantitySlot->SetPadding(FMargin(4.0f));
				}
			}
		}
	}

	// Обновляем Capacity
	int32 UsedCells = 0;
	int32 TotalCells = 0;
	int32 TotalItems = 0;
	if (Inventory)
	{
		if (!Inventory->Containers.IsEmpty())
		{
			TotalCells = Inventory->Containers[0].Width * Inventory->Containers[0].Height;
		}
		for (const FInventoryItemStack& Stack : Inventory->GetItems())
		{
			TotalItems += Stack.Quantity;
			if (Stack.ContainerIndex == 0)
			{
				UsedCells += Stack.Width * Stack.Height;
			}
		}
	}
	Capacity->SetText(FText::FromString(FString::Printf(
		TEXT("%d / %d ячеек  •  %d предметов"), UsedCells, TotalCells, TotalItems)));

	// Обновляем выбор
	if (Inventory && !Inventory->GetItems().IsEmpty())
	{
		if (!Inventory->GetItems().IsValidIndex(SelectedStackIndex))
		{
			SelectedStackIndex = 0;
		}
		SelectedItemId = Inventory->GetItems()[SelectedStackIndex].ItemId;
	}
	else
	{
		SelectedItemId = NAME_None;
		SelectedStackIndex = INDEX_NONE;
	}

	UpdateSelectionPanel();
	UpdateWeaponSlots();
}

void UInventoryWidget::UpdateSelectionPanel()
{
	if (!Name || !ammount || !description || !Drop_one || !Drop_all)
	{
		return;
	}

	const int32 Count = Inventory && !SelectedItemId.IsNone() ? Inventory->GetItemCount(SelectedItemId) : 0;
	const bool bHasSelection = Count > 0;
	const FInventoryItemStack* SelectedStack = Inventory && Inventory->GetItems().IsValidIndex(SelectedStackIndex)
		? &Inventory->GetItems()[SelectedStackIndex]
		: nullptr;

	Name->SetText(SelectedStack ? InventoryUI::GetItemName(*SelectedStack)
		: FText::FromString(TEXT("НЕТ ПРЕДМЕТА")));

	ammount->SetText(SelectedStack
		? FText::FromString(FString::Printf(TEXT("СТАК: %d / %d   •   ВСЕГО: %d"),
			SelectedStack->Quantity, SelectedStack->MaxStackSize, Count))
		: FText::FromString(TEXT("КОЛИЧЕСТВО: 0")));

	description->SetText(SelectedStack ? InventoryUI::GetItemDescription(*SelectedStack)
		: FText::FromString(TEXT("Выберите предмет в рюкзаке.")));

	if (icon)
	{
		const bool bHasIcon = SelectedStack && SelectedStack->Definition && SelectedStack->Definition->InventoryIcon;
		icon->SetVisibility(bHasIcon ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
		if (SelectedIconFrame)
		{
			SelectedIconFrame->SetVisibility(bHasIcon ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
		}
		if (bHasIcon)
		{
			icon->SetBrushFromTexture(SelectedStack->Definition->InventoryIcon, true);
		}
	}

	Drop_one->SetIsEnabled(bHasSelection);
	Drop_all->SetIsEnabled(bHasSelection);
	if (Use)
	{
		const bool bCanUse = SelectedStack && SelectedStack->Definition &&
			SelectedStack->Definition->ItemCategory != EInventoryItemCategory::Weapon &&
			SelectedStack->Definition->UsageType != EItemUsageType::None;
		Use->SetIsEnabled(bCanUse);
	}
}

void UInventoryWidget::PrepareFixedAspectImages()
{
	// Большая иконка выбранного предмета раньше занимала всю ширину панели
	// и искажалась. SizeBox задаёт ей понятную область, а ScaleBox сохраняет пропорции.
	if (icon && icon->GetParent() && !Cast<UScaleBox>(icon->GetParent()))
	{
		UPanelWidget* Parent = icon->GetParent();
		const int32 ChildIndex = Parent->GetChildIndex(icon);
		Parent->RemoveChild(icon);

		SelectedIconFrame = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
		SelectedIconFrame->SetWidthOverride(220.0f);
		SelectedIconFrame->SetHeightOverride(120.0f);

		UScaleBox* ScaleBox = WidgetTree->ConstructWidget<UScaleBox>(UScaleBox::StaticClass());
		ScaleBox->SetStretch(EStretch::ScaleToFit);
		ScaleBox->SetStretchDirection(EStretchDirection::DownOnly);
		SelectedIconFrame->AddChild(ScaleBox);
		ScaleBox->AddChild(icon);

		if (UVerticalBoxSlot* FrameSlot = Cast<UVerticalBoxSlot>(Parent->InsertChildAt(ChildIndex, SelectedIconFrame)))
		{
			FrameSlot->SetHorizontalAlignment(HAlign_Center);
			FrameSlot->SetVerticalAlignment(VAlign_Center);
			FrameSlot->SetPadding(FMargin(10.0f, 8.0f));
		}
	}

	// В оружейных слотах фиксируем область отдельно. Тогда настоящая квадратная
	// текстура АК не раздувает панель и не превращается в широкий прямоугольник.
	for (UImage* WeaponImage : {WeapSlingImage.Get(), WeapSecondImage.Get()})
	{
		if (!WeaponImage || !WeaponImage->GetParent() || Cast<UScaleBox>(WeaponImage->GetParent()))
		{
			continue;
		}

		UPanelWidget* Parent = WeaponImage->GetParent();
		const int32 ChildIndex = Parent->GetChildIndex(WeaponImage);
		Parent->RemoveChild(WeaponImage);

		USizeBox* ImageFrame = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
		ImageFrame->SetWidthOverride(164.0f);
		ImageFrame->SetHeightOverride(82.0f);
		if (UOverlaySlot* FrameSlot = Cast<UOverlaySlot>(Parent->InsertChildAt(ChildIndex, ImageFrame)))
		{
			FrameSlot->SetHorizontalAlignment(HAlign_Center);
			FrameSlot->SetVerticalAlignment(VAlign_Center);
			FrameSlot->SetPadding(FMargin(10.0f, 8.0f, 10.0f, 24.0f));
		}

		UScaleBox* ScaleBox = WidgetTree->ConstructWidget<UScaleBox>(UScaleBox::StaticClass());
		ScaleBox->SetStretch(EStretch::ScaleToFit);
		ScaleBox->SetStretchDirection(EStretchDirection::DownOnly);
		ImageFrame->AddChild(ScaleBox);
		ScaleBox->AddChild(WeaponImage);
	}
}

void UInventoryWidget::AddWeaponSlotLabel(UButton* Button, const FText& Label)
{
	if (!Button)
	{
		return;
	}

	UOverlay* Overlay = Cast<UOverlay>(Button->GetContent());
	if (!Overlay)
	{
		return;
	}

	UTextBlock* LabelText = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
	LabelText->SetText(Label);
	LabelText->SetColorAndOpacity(FSlateColor(FLinearColor(0.78f, 0.81f, 0.74f, 1.0f)));
	LabelText->SetVisibility(ESlateVisibility::HitTestInvisible);
	FSlateFontInfo Font = LabelText->GetFont();
	Font.Size = 12;
	LabelText->SetFont(Font);
	if (UOverlaySlot* LabelSlot = Overlay->AddChildToOverlay(LabelText))
	{
		LabelSlot->SetHorizontalAlignment(HAlign_Center);
		LabelSlot->SetVerticalAlignment(VAlign_Bottom);
		LabelSlot->SetPadding(FMargin(6.0f));
	}
}

void UInventoryWidget::UpdateWeaponSlots()
{
	if (!Inventory)
	{
		return;
	}

	const FInventoryItemStack Sling = Inventory->GetEquippedWeapon(EWeaponEquipmentSlot::Sling);
	const FInventoryItemStack Secondary = Inventory->GetEquippedWeapon(EWeaponEquipmentSlot::Secondary);

	auto UpdateSlotImage = [](UImage* SlotImage, const FInventoryItemStack& Weapon)
	{
		if (!SlotImage)
		{
			return;
		}

		const bool bHasIcon = Weapon.IsValid() && Weapon.Definition && Weapon.Definition->InventoryIcon;
		SlotImage->SetVisibility(bHasIcon ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Hidden);
		if (bHasIcon)
		{
			// Настоящий размер нужен ScaleBox, чтобы сохранить пропорции текстуры.
			// Снаружи уже стоит фиксированный SizeBox, поэтому панель не раздуется.
			SlotImage->SetBrushFromTexture(Weapon.Definition->InventoryIcon, true);
		}
	};

	UpdateSlotImage(WeapSlingImage, Sling);
	UpdateSlotImage(WeapSecondImage, Secondary);

	const FInventoryItemStack* SelectedStack = Inventory->GetItems().IsValidIndex(SelectedStackIndex)
		? &Inventory->GetItems()[SelectedStackIndex]
		: nullptr;
	const bool bSelectedWeapon = SelectedStack && SelectedStack->Definition &&
		SelectedStack->Definition->ItemCategory == EInventoryItemCategory::Weapon;

	if (WeapSlingButt)
	{
		WeapSlingButt->SetIsEnabled(bSelectedWeapon || Sling.IsValid());
	}
	if (WeapSecondButt)
	{
		WeapSecondButt->SetIsEnabled(bSelectedWeapon || Secondary.IsValid());
	}
}

void UInventoryWidget::HandleSlotSelected(const int32 SlotIndex)
{
	SelectedStackIndex = SlotIndex;
	if (Inventory && Inventory->GetItems().IsValidIndex(SelectedStackIndex))
	{
		SelectedItemId = Inventory->GetItems()[SelectedStackIndex].ItemId;
	}
	RefreshInventory();
}

void UInventoryWidget::HandleUseClicked()
{
	if (Inventory && !SelectedItemId.IsNone())
	{
		OnItemUsed.Broadcast(SelectedItemId);
	}
}

void UInventoryWidget::HandleDropClicked()
{
	if (Inventory && !SelectedItemId.IsNone())
	{
		Inventory->DropItem(SelectedItemId, 1);
	}
}

void UInventoryWidget::HandleDropAllClicked()
{
	if (Inventory && !SelectedItemId.IsNone())
	{
		Inventory->DropItem(SelectedItemId, Inventory->GetItemCount(SelectedItemId));
	}
}

void UInventoryWidget::HandleCloseClicked()
{
	SetVisibility(ESlateVisibility::Collapsed);
	if (APlayerController* PlayerController = GetOwningPlayer())
	{
		PlayerController->SetShowMouseCursor(false);
		PlayerController->SetInputMode(FInputModeGameOnly());
	}

	OnInventoryClosed.Broadcast();
}

void UInventoryWidget::HandleWeapSlingClicked()
{
	HandleWeaponSlotClicked(EWeaponEquipmentSlot::Sling);
}

void UInventoryWidget::HandleWeapSecondClicked()
{
	HandleWeaponSlotClicked(EWeaponEquipmentSlot::Secondary);
}

void UInventoryWidget::HandleWeaponSlotClicked(const EWeaponEquipmentSlot EquipmentSlot)
{
	if (!Inventory)
	{
		return;
	}

	const FInventoryItemStack* SelectedStack = Inventory->GetItems().IsValidIndex(SelectedStackIndex)
		? &Inventory->GetItems()[SelectedStackIndex]
		: nullptr;
	const bool bSelectedWeapon = SelectedStack && SelectedStack->Definition &&
		SelectedStack->Definition->ItemCategory == EInventoryItemCategory::Weapon;

	if (bSelectedWeapon)
	{
		Inventory->EquipWeapon(SelectedStackIndex, EquipmentSlot);
	}
	else
	{
		// Если оружие не выбрано, нажатие по занятому слоту возвращает его в рюкзак.
		Inventory->UnequipWeapon(EquipmentSlot);
	}
}
