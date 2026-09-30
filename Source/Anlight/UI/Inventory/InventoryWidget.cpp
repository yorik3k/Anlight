// внешний вид и работа окна инвентаря

#include "UI/Inventory/InventoryWidget.h"

#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/Button.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/Image.h"
#include "Components/Inventory/InventoryComponent.h"
#include "Components/Inventory/BackpackStorage.h"
#include "Components/Inventory/PlateCarrierStorage.h"
#include "UI/Inventory/InventoryDragOperation.h"
#include "Components/Nutrition/NutritionComponent.h"
#include "Components/Radiation/RadiationComponent.h"
#include "Components/Health/HealthComponent.h"
#include "Components/Fractions/FractionComponent.h"
#include "Character/MainCharacter.h"
#include "Components/Overlay.h"
#include "Components/OverlaySlot.h"
#include "Components/PanelWidget.h"
#include "Components/ScaleBox.h"
#include "Components/ScrollBox.h"
#include "Components/SizeBox.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBoxSlot.h"
#include "GameFramework/PlayerController.h"
#include "Items/InventoryItemDefinition.h"
#include "UI/Inventory/InventorySlotButton.h"

void UInventoryWidget::UpdateFractionUI(EFraction NewFraction, FFractionInfo FractionInfo)
{
	if (CharacterName && FractionComponent)
	{
		CharacterName->SetText(FractionComponent->GetCharacterName());
	}

	if (Fraction)
	{
		Fraction->SetText(FractionInfo.DisplayName);
	}

	if (CharacterIdentityIcon && FractionInfo.Icon)
	{
		CharacterIdentityIcon->SetBrushFromTexture(FractionInfo.Icon, true);
	}
}

void UInventoryWidget::UpdateTotalHealth(float CurrentHealth, float MaxHealth)
{
	if (totalHealth)
	{
		totalHealth->SetText(FText::FromString(
			FString::Printf(TEXT("%.0f / %.0f"), CurrentHealth, MaxHealth)));
	}
}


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
	FString FormatWeight(int32 Grams)
	{
		if (Grams >= 1000)
		{
			return FString::Printf(TEXT("%.2f КГ"), Grams / 1000.0f);
		}
		return FString::Printf(TEXT("%d Г"), Grams);
	}
	// Получить тип предмета
	FString GetUsageTypeName(EItemUsageType UsageType)
	{
		switch (UsageType)
		{
			case EItemUsageType::PrimitiveMedkit: return TEXT("Лечение части тела");
			case EItemUsageType::TourniquetType: return TEXT("Остановка кровотечения");
			case EItemUsageType::PainkillerItem: return TEXT("Обезболивающее");
			case EItemUsageType::Antidote: return TEXT("Вывод токсинов");
			case EItemUsageType::Food: return TEXT("Восстановление сытости");
			case EItemUsageType::Water: return TEXT("Утоление жажды");
			case EItemUsageType::Radioprotector: return TEXT("Защита от радиации");
			case EItemUsageType::Radioreducer: return TEXT("Вывод радиации");
			default: return TEXT("");
		}
	}

	// Calories persent
	float GetFoodVariancePercent(EFoodType FoodType)
	{
		switch (FoodType)
		{
			case EFoodType::Canned: return 2.0f;
			case EFoodType::Bakery: return 3.0f;
			case EFoodType::MeatFish: return 6.0f;
			case EFoodType::Vegetables: return 10.0f;
			case EFoodType::SweetsSnacks: return 3.0f;
			default: return 0.0f;
		}
	}
	// Convert Hunger to calories with persent
	int32 ConvertNutritionToCalories(float NutritionValue, FName ItemId, EFoodType FoodType)
	{
		const float BaseCalories = NutritionValue * 25.0f; // 1 hung = 1 cal.
		const float VariancePercent = GetFoodVariancePercent(FoodType);

		if (VariancePercent < 0.0f)
		{
			return FMath::RoundToInt(BaseCalories);
		}
		// Decrement hash from ItemID get
		const uint32 Hash = GetTypeHash(ItemId);
		const float NormalizedHash = (static_cast<float>(Hash % 10000) / 5000.0f) - 1.0f;
		const float Variance = BaseCalories * (VariancePercent / 100.0f) * NormalizedHash;
		return FMath::RoundToInt(BaseCalories + Variance);

	}

	// RichTextBlock понимает теги вида <green>...</>. Для старого обычного
	// TextBlock эта же функция может вернуть текст без служебных тегов.
	void AddPropertyLine(
		FString& Properties,
		const FString& Text,
		const TCHAR* StyleName,
		const bool bUseRichText)
	{
		if (bUseRichText)
		{
			Properties += FString::Printf(TEXT("<%s>%s</>\n"), StyleName, *Text);
		}
		else
		{
			Properties += Text + TEXT("\n");
		}
	}

	FString GetItemProperties(const FInventoryItemStack& Stack, const bool bUseRichText)
	{
		if (!Stack.Definition)
		{
			return TEXT("");
		}
		FString Properties;
		const UInventoryItemDefinition* Def = Stack.Definition;
		if (Def->ItemCategory == EInventoryItemCategory::Plate)
		{
			const FString ClassName = StaticEnum<EArmorProtectionClass>()->GetNameStringByValue(static_cast<int64>(Def->PlateProps.ProtectionClass));
			AddPropertyLine(Properties, FString::Printf(TEXT("Класс защиты: %s"), *ClassName), TEXT("yellow"), bUseRichText);
			const int32 MaxDurability = Def->GetPlateMaxDurability();
			const float Percent = MaxDurability > 0 ? 100.0f * FMath::Clamp(Stack.PlateDurability, 0, MaxDurability) / MaxDurability : 0.0f;
			AddPropertyLine(Properties, FString::Printf(TEXT("Прочность: %.0f%%"), Percent),
				Percent > 0 ? TEXT("green") : TEXT("red"), bUseRichText);
			return Properties;
		}
		if (Def->ItemCategory == EInventoryItemCategory::PlateCarrier)
		{
			const UPlateCarrierStorage* Holder = Stack.PlateCarrierStorage;
			if (Holder && Holder->HasPlate())
			{
				AddPropertyLine(Properties, FString::Printf(TEXT("Плита: %s"), *Holder->Plate.Definition->DisplayName.ToString()),
					TEXT("yellow"), bUseRichText);
				AddPropertyLine(Properties, FString::Printf(TEXT("Прочность плиты: %.0f%%"), Holder->GetPlateDurabilityPercent()),
					Holder->Plate.PlateDurability > 0 ? TEXT("green") : TEXT("red"), bUseRichText);
			}
			else AddPropertyLine(Properties, TEXT("Плита не установлена"), TEXT("yellow"), bUseRichText);
			return Properties;
		}
		if (Stack.BackpackStorage)
		{
			const auto& Grid = Stack.BackpackStorage->Grid;
			int32 Used = 0;
			for (const auto& Item : Stack.BackpackStorage->Items) Used += Item.Width * Item.Height;
			AddPropertyLine(Properties, FString::Printf(TEXT("Сетка: %d × %d  •  %d ячеек"),
				Grid.Width, Grid.Height, Grid.Width * Grid.Height), TEXT("green"), bUseRichText);
			AddPropertyLine(Properties, FString::Printf(TEXT("Занято: %d / %d"), Used, Grid.Width * Grid.Height), TEXT("yellow"), bUseRichText);
		}

		// Медицина
		if (Def->MedicineProps.MedicinePower > 0.0f && Def->UsageType == EItemUsageType::PrimitiveMedkit)
		{
			AddPropertyLine(Properties,
				FString::Printf(TEXT("Лечение: +%.0f"), Def->MedicineProps.MedicinePower),
				TEXT("green"), bUseRichText);
		}
		if (Def->MedicineProps.Duration > 0.0f)
		{
			AddPropertyLine(Properties,
				FString::Printf(TEXT("Время действия: %.0f сек"), Def->MedicineProps.Duration),
				TEXT("yellow"), bUseRichText);
		}
		if (Def->MedicineProps.ToxicityAmount > 0.0f)
		{
			AddPropertyLine(Properties,
				FString::Printf(TEXT("Токсичность: +%.0f"), Def->MedicineProps.ToxicityAmount),
				TEXT("red"), bUseRichText);
		}
		else if (Def->MedicineProps.ToxicityAmount < 0.0f)
		{
			AddPropertyLine(Properties,
				FString::Printf(TEXT("Токсичность: %.0f"), Def->MedicineProps.ToxicityAmount),
				TEXT("green"), bUseRichText);
		}
		if (Def->MedicineProps.ToxinReductionRate > 0.0f)
		{
			AddPropertyLine(Properties,
				FString::Printf(TEXT("Вывод токсинов: %.0f/сек"), Def->MedicineProps.ToxinReductionRate),
				TEXT("green"), bUseRichText);
		}

		// Радиация
		if (Def->RadiationProps.ProtectionPercent > 0.0f)
		{
			AddPropertyLine(Properties,
				FString::Printf(TEXT("Защита от радиации: %.0f%%"), Def->RadiationProps.ProtectionPercent * 100.0f),
				TEXT("green"), bUseRichText);
		}
		if (Def->RadiationProps.ReductionPerSecond > 0.0f)
		{
			AddPropertyLine(Properties,
				FString::Printf(TEXT("Вывод радиации: %.0f/сек"), Def->RadiationProps.ReductionPerSecond),
				TEXT("green"), bUseRichText);
		}
		if (Def->RadiationProps.Duration > 0.0f)
		{
			AddPropertyLine(Properties,
				FString::Printf(TEXT("Время действия: %.0f сек"), Def->RadiationProps.Duration),
				TEXT("yellow"), bUseRichText);
		}

		// Еда
		if (Def->FoodProps.NutritionValue > 0.0f)
		{
			AddPropertyLine(Properties,
				FString::Printf(TEXT("Энергетическая ценность: %d ккал"), ConvertNutritionToCalories(
					Def->FoodProps.NutritionValue, Stack.ItemId, Def->FoodProps.FoodType)),
				TEXT("yellow"), bUseRichText);
		}
		else if (Def->FoodProps.NutritionValue < 0.0f)
		{
			AddPropertyLine(Properties,
				FString::Printf(TEXT("Увеличивает голод")),
				TEXT("red"), bUseRichText);
		}
		if (Def->FoodProps.HydrationValue > 0.0f)
		{
			AddPropertyLine(Properties,
				FString::Printf(TEXT("Гидратация: +%.0f"), Def->FoodProps.HydrationValue),
				TEXT("green"), bUseRichText);
		}
		else if (Def->FoodProps.HydrationValue < 0.0f)
		{
			AddPropertyLine(Properties,
				FString::Printf(TEXT("Гидратация: %.0f"), Def->FoodProps.HydrationValue),
				TEXT("red"), bUseRichText);
		}

		// Оружие
		if (Def->ItemCategory == EInventoryItemCategory::Weapon)
		{
			AddPropertyLine(Properties,
				FString::Printf(TEXT("Урон: %.0f"), Def->WeaponProps.WeaponDamage),
				TEXT("red"), bUseRichText);
			AddPropertyLine(Properties,
				FString::Printf(TEXT("Магазин: %d"), Def->WeaponProps.MagazineSize),
				TEXT("yellow"), bUseRichText);
			AddPropertyLine(Properties,
				FString::Printf(TEXT("Скорострельность: %.0f выстр/мин"), Def->WeaponProps.RoundsPerMinute),
				TEXT("yellow"), bUseRichText);
			AddPropertyLine(Properties,
				FString::Printf(TEXT("Перезарядка: %.1f сек"), Def->WeaponProps.ReloadSeconds),
				TEXT("yellow"), bUseRichText);
		}

		return Properties;
	}
}


UInventoryWidget::UInventoryWidget(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	// Нейтральная серо-графитовая база. Все значения видны и меняются
	// в Class Defaults у WBP_Inventory без правки C++.
	GridCellSize = 32.0f;
	GridCellGap = 2.0f;
	GridBackgroundColor = FLinearColor(0.045f, 0.05f, 0.055f, 1.0f);
	EmptyCellColor = FLinearColor(0.14f, 0.15f, 0.16f, 1.0f);
	ItemCellColor = FLinearColor(0.21f, 0.22f, 0.24f, 1.0f);
	SelectedCellColor = FLinearColor(0.39f, 0.42f, 0.46f, 1.0f);
}

void UInventoryWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	SetIsFocusable(true);
	PrepareFixedAspectImages();
	if (Button_Backpack) Button_Backpack->OnClicked.AddUniqueDynamic(this, &UInventoryWidget::HandleBackpackSlotClicked);
	if (Button_453) Button_453->OnClicked.AddUniqueDynamic(this, &UInventoryWidget::HandleArmorSlotClicked);
	if (BackpackUnequip) BackpackUnequip->OnClicked.AddUniqueDynamic(this, &UInventoryWidget::HandleBackpackUnequip);
	if (DetailsTransfer) DetailsTransfer->OnClicked.AddUniqueDynamic(this, &UInventoryWidget::HandleTransferClicked);
	if (BackpackGridScroll) BackpackGridScroll->OnUserScrolled.AddUniqueDynamic(this, &UInventoryWidget::HandleInventoryGridScrolled);
	AddWeaponSlotLabel(WeapSlingButt, FText::FromString(TEXT("СЛОТ 1  •  КЛАВИША 5")));
	AddWeaponSlotLabel(WeapSecondButt, FText::FromString(TEXT("СЛОТ 2  •  КЛАВИША 6")));

	// Клавиша I скрывает весь виджет через SetVisibility. Следим за этим здесь,
	// чтобы при следующем открытии старое меню не появлялось снова.
	OnVisibilityChanged.AddUniqueDynamic(this, &UInventoryWidget::HandleInventoryVisibilityChanged);
	if (InventoryGridScroll)
	{
		InventoryGridScroll->OnUserScrolled.AddUniqueDynamic(this, &UInventoryWidget::HandleInventoryGridScrolled);
	}

	// Биндим кнопки из WBP
	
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
	if (ContextUse)
	{
		ContextUse->OnClicked.AddDynamic(this, &UInventoryWidget::HandleUseClicked);
	}
	if (ContextDropOne)
	{
		ContextDropOne->OnClicked.AddDynamic(this, &UInventoryWidget::HandleDropClicked);
	}
	if (ContextDropAll)
	{
		ContextDropAll->OnClicked.AddDynamic(this, &UInventoryWidget::HandleDropAllClicked);
	}
	if (DetailsUse)
	{
		DetailsUse->OnClicked.AddDynamic(this, &UInventoryWidget::HandleUseClicked);
	}
	if (DetailsDropOne)
	{
		DetailsDropOne->OnClicked.AddDynamic(this, &UInventoryWidget::HandleDropClicked);
	}
	if (DetailsDropAll)
	{
		DetailsDropAll->OnClicked.AddDynamic(this, &UInventoryWidget::HandleDropAllClicked);
	}

	HideContextMenu();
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
	if (FractionComponent)
	{
		FractionComponent->OnFractionChanged.RemoveDynamic(this, &UInventoryWidget::UpdateFractionUI);
	}
	if (HealthComponent)
	{
		HealthComponent->OnHealthChanged.RemoveDynamic(this, &UInventoryWidget::UpdateTotalHealth);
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
		FractionComponent = MainChar->FractionComponent;
		if (FractionComponent)
		{
			FractionComponent->OnFractionChanged.AddUniqueDynamic(this, &UInventoryWidget::UpdateFractionUI);
			UpdateFractionUI(FractionComponent->CurrentFraction, FractionComponent->CurrentFractionInfo);
		}
		HealthComponent = MainChar->HealthComponent;
		if (HealthComponent)
		{
			HealthComponent->OnHealthChanged.AddUniqueDynamic(this, &UInventoryWidget::UpdateTotalHealth);
			UpdateTotalHealth(HealthComponent->GetTotalHealth(), HealthComponent->GetTotalMaxHealth());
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

void UInventoryWidget::BuildStorageGrid(UCanvasPanel* Grid, USizeBox* Content, EInventoryStorage Storage)
{
    if (!Grid) return;
    Grid->ClearChildren();
    if (!Inventory) return;
		const FContainerData Container = Inventory->GetStorageGrid(Storage);
		if (Content)
		{
			// SizeBox задаёт полный размер содержимого ScrollBox. Сам viewport в
			// WBP остаётся 8x16 клеток, даже если будущий рюкзак станет выше.
			Content->SetWidthOverride(Container.Width * GridCellSize);
			Content->SetHeightOverride(Container.Height * GridCellSize);
		}

		// Общая подложка точно равна полному логическому размеру сетки.
		// Если WBP обёрнут прокруткой, она меняет только видимую область.
		UBorder* GridBackground = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
		GridBackground->SetBrushColor(GridBackgroundColor);
		GridBackground->SetVisibility(ESlateVisibility::HitTestInvisible);
		if (UCanvasPanelSlot* BackgroundSlot = Grid->AddChildToCanvas(GridBackground))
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

				if (UCanvasPanelSlot* CellSlot = Grid->AddChildToCanvas(EmptyCell))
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

		// Отступы и подпись количества зависят от размера клетки. Поэтому после
		// уменьшения шага до 32 пикселей иконки не становятся крошечными, а текст
		// стака не перекрывает весь предмет. При большем шаге сохраняется старый вид.
		const float ItemIconPadding = FMath::Clamp(GridCellSize * 0.08f, 2.0f, 6.0f);
		const float FallbackColorPadding = FMath::Clamp(GridCellSize * 0.10f, 3.0f, 8.0f);
		const float QuantityPadding = FMath::Clamp(GridCellSize * 0.0625f, 2.0f, 4.0f);
		const int32 QuantityFontSize = FMath::Clamp(
			FMath::RoundToInt(GridCellSize * 0.34f), 10, 14);

		// Рисуем предметы
		for (int32 Index = 0; Index < Inventory->GetItemsInStorage(Storage).Num(); ++Index)
		{
			const FInventoryItemStack& Stack = Inventory->GetItemsInStorage(Storage)[Index];

			// Пропускаем неразмещённые предметы
			if (Stack.ContainerIndex != 0 || Stack.PositionX < 0 || Stack.PositionY < 0)
			{
				continue;
			}

			UInventorySlotButton* ItemButton = WidgetTree->ConstructWidget<UInventorySlotButton>(UInventorySlotButton::StaticClass());
			ItemButton->SetInventoryIndex(Index);
			if (Storage == EInventoryStorage::Backpack)
                ItemButton->OnSlotSelected.AddDynamic(this, &UInventoryWidget::HandleBackpackItemSelected);
            else ItemButton->OnSlotSelected.AddDynamic(this, &UInventoryWidget::HandleSlotSelected);
			ItemButton->SetBackgroundColor(Index == SelectedStackIndex && Storage == SelectedStorage ? SelectedCellColor : ItemCellColor);

			if (UCanvasPanelSlot* ItemSlot = Grid->AddChildToCanvas(ItemButton))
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
				auto* IconFrame = CreateInventoryItemIcon(WidgetTree, Stack,
					FVector2D(Stack.Width * GridCellSize - GridCellGap, Stack.Height * GridCellSize - GridCellGap), ItemIconPadding);
				if (UOverlaySlot* ScaleSlot = ItemOverlay->AddChildToOverlay(IconFrame))
				{
					ScaleSlot->SetHorizontalAlignment(HAlign_Center);
					ScaleSlot->SetVerticalAlignment(VAlign_Center);
				}
			}
			else if (Stack.Definition)
			{
				UBorder* Cube = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
				Cube->SetBrushColor(Stack.Definition->InventoryColor);
				if (UOverlaySlot* CubeSlot = ItemOverlay->AddChildToOverlay(Cube))
				{
					CubeSlot->SetHorizontalAlignment(HAlign_Fill);
					CubeSlot->SetVerticalAlignment(VAlign_Fill);
					CubeSlot->SetPadding(FMargin(FallbackColorPadding));
				}
			}

			// Количество
			if (Stack.Quantity > 1)
			{
				UTextBlock* QuantityText = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
				QuantityText->SetText(FText::FromString(FString::Printf(TEXT("x%d"), Stack.Quantity)));
				QuantityText->SetColorAndOpacity(FSlateColor(FLinearColor::White));
				FSlateFontInfo Font = QuantityText->GetFont();
				Font.Size = QuantityFontSize;
				QuantityText->SetFont(Font);
				if (UOverlaySlot* QuantitySlot = ItemOverlay->AddChildToOverlay(QuantityText))
				{
					QuantitySlot->SetHorizontalAlignment(HAlign_Right);
					QuantitySlot->SetVerticalAlignment(VAlign_Bottom);
					QuantitySlot->SetPadding(FMargin(QuantityPadding));
				}
			}
		}

}

void UInventoryWidget::RefreshInventory()
{
    HideContextMenu();
    if (!Inventory) return;
    // Preserve selection by instance, not by an array index reused after deletion.
    const auto& SelectedItems = Inventory->GetItemsInStorage(SelectedStorage);
    SelectedStackIndex = SelectedItems.IndexOfByPredicate([this](const FInventoryItemStack& Item) {
        return Item.InstanceId == SelectedInstanceId && SelectedInstanceId.IsValid();
    });
    if (SelectedStackIndex == INDEX_NONE)
    {
        const auto Other = SelectedStorage == EInventoryStorage::Base ? EInventoryStorage::Backpack : EInventoryStorage::Base;
        const auto& OtherItems = Inventory->GetItemsInStorage(Other);
        SelectedStackIndex = OtherItems.IndexOfByPredicate([this](const FInventoryItemStack& Item) {
            return Item.InstanceId == SelectedInstanceId && SelectedInstanceId.IsValid();
        });
        if (SelectedStackIndex != INDEX_NONE) SelectedStorage = Other;
        else
        {
            SelectedStorage = Inventory->GetItems().IsEmpty() ? EInventoryStorage::Backpack : EInventoryStorage::Base;
            SelectedStackIndex = Inventory->GetItemsInStorage(SelectedStorage).IsEmpty() ? INDEX_NONE : 0;
        }
    }
    const auto* Stack = GetSelectedStack();
    SelectedItemId = Stack ? Stack->ItemId : NAME_None;
    SelectedInstanceId = Stack ? Stack->InstanceId : FGuid();

    BuildStorageGrid(SlotGrid, InventoryGridContent, EInventoryStorage::Base);
    UpdateBackpackPanel();
    int32 Used = 0, Count = 0;
    for (const auto& Item : Inventory->GetItems())
    {
        if (Item.ContainerIndex == 0) { Used += Item.Width * Item.Height; Count += Item.Quantity; }
    }
    const auto Grid = Inventory->GetStorageGrid(EInventoryStorage::Base);
    if (Capacity) Capacity->SetText(FText::FromString(FString::Printf(
        TEXT("%d / %d ячеек  •  %d предметов"), Used, Grid.Width * Grid.Height, Count)));
    if (portableWeight) portableWeight->SetText(FText::FromString(FString::Printf(
        TEXT("%s / 30 кг"), *InventoryUI::FormatWeight(Inventory->GetTotalWeightGrams()))));
    UpdateSelectionPanel();
    UpdateWeaponSlots();
	UpdateArmorSlot();
}

void UInventoryWidget::UpdateSelectionPanel()
{
	if (!Name || !ammount || !description)
	{
		return;
	}

	const bool bHasSelection = GetSelectedStack() != nullptr;
	const FInventoryItemStack* SelectedStack = GetSelectedStack();

	for (UButton* ActionButton : {
		ContextUse.Get(), ContextDropOne.Get(), ContextDropAll.Get(),
		DetailsUse.Get(), DetailsDropOne.Get(), DetailsDropAll.Get() })
	{
		if (ActionButton)
		{
			ActionButton->SetIsEnabled(bHasSelection);
		}
	}

	Name->SetText(SelectedStack ? InventoryUI::GetItemName(*SelectedStack)
		: FText::FromString(TEXT("НЕТ ПРЕДМЕТА")));

	const bool bBackpack = SelectedStack && SelectedStack->BackpackStorage;
	const bool bArmor = SelectedStack && SelectedStack->Definition &&
		(SelectedStack->Definition->ItemCategory == EInventoryItemCategory::Plate ||
		 SelectedStack->Definition->ItemCategory == EInventoryItemCategory::PlateCarrier);
	const bool bUsable = bBackpack || bArmor || (SelectedStack && SelectedStack->Definition &&
		SelectedStack->Definition->UsageType != EItemUsageType::None);
	if (DetailsUse) DetailsUse->SetIsEnabled(bUsable);
	if (ContextUse) ContextUse->SetIsEnabled(bUsable);
	const bool bInstalledPlate = Inventory && Inventory->HasEquippedPlateCarrier() &&
		Inventory->GetEquippedPlateCarrier().PlateCarrierStorage &&
		Inventory->GetEquippedPlateCarrier().PlateCarrierStorage->HasPlate();
	const FText UseLabel = FText::FromString(bBackpack ? TEXT("Надеть рюкзак") : bArmor ?
		(SelectedStack->Definition->ItemCategory == EInventoryItemCategory::Plate
			? (bInstalledPlate ? TEXT("Достать старую плиту") : TEXT("Установить плиту"))
			: (Inventory && Inventory->HasEquippedPlateCarrier() ? TEXT("Снять плитник") : TEXT("Надеть плитник")))
		: TEXT("Использовать"));
	if (DetailsUseLabel) DetailsUseLabel->SetText(UseLabel);
	if (ContextUse) if (auto* Label = Cast<UTextBlock>(ContextUse->GetContent())) Label->SetText(UseLabel);
	if (DetailsTransfer) DetailsTransfer->SetIsEnabled(bHasSelection && !bBackpack && Inventory->HasEquippedBackpack());
	if (DetailsTransferLabel) DetailsTransferLabel->SetText(FText::FromString(
		SelectedStorage == EInventoryStorage::Base ? TEXT("В надетый рюкзак →") : TEXT("← В основной инвентарь")));

	if (SelectedStack)
	{
		// Описание + применение
		FString DescriptionText = InventoryUI::GetItemDescription(*SelectedStack).ToString();
		const FString UsageText = SelectedStack->Definition && !bArmor
			? InventoryUI::GetUsageTypeName(SelectedStack->Definition->UsageType)
			: FString();
		if (!UsageText.IsEmpty())
		{
			DescriptionText += TEXT("\nПрименение: ") + UsageText;
		}
		description->SetText(FText::FromString(DescriptionText));

		// Характеристики отдельно
		
		// Характеристики
		if (characteristicsRichText)
		{
			const FString PropertiesText = InventoryUI::GetItemProperties(*SelectedStack, true);
			characteristicsRichText->SetText(FText::FromString(PropertiesText));
			characteristicsRichText->SetAutoWrapText(true);
		}
		else if (characterisics)
		{
			// Старые копии WBP без RichTextBlock всё ещё показывают обычный текст.
			characterisics->SetText(FText::FromString(
				InventoryUI::GetItemProperties(*SelectedStack, false)));
		}
	}
	else
	{
		description->SetText(FText::FromString(TEXT("Выберите предмет в рюкзаке.")));
		if (characteristicsRichText)
		{
			characteristicsRichText->SetText(FText::GetEmpty());
		}
		if (characterisics)
		{
			characterisics->SetText(FText::GetEmpty());
		}
	}
	if (SelectedStack)
	{
		int32 StackWeight = UInventoryComponent::GetStackWeightGrams(*SelectedStack);

		ammount->SetText(FText::FromString(FString::Printf(
			TEXT("ВЕС: %s   •   СТАК: %d / %d"),
			*InventoryUI::FormatWeight(StackWeight),
			SelectedStack->Quantity, SelectedStack->MaxStackSize)));
	}
	else
	{
		ammount->SetText(FText::FromString(TEXT("ВЕС: 0 Г   •   СТАК: 0")));
	}

	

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

	
	
	if (description)
	{
		// Включаем перенос текста
		description->SetAutoWrapText(true);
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

	const FInventoryItemStack* SelectedStack = GetSelectedStack();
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

void UInventoryWidget::HandleSlotSelected(int32 Index) { SelectItem(EInventoryStorage::Base, Index); }
void UInventoryWidget::HandleBackpackItemSelected(int32 Index) { SelectItem(EInventoryStorage::Backpack, Index); }

const FInventoryItemStack* UInventoryWidget::GetSelectedStack() const
{
    if (!Inventory) return nullptr;
    const auto& Items = Inventory->GetItemsInStorage(SelectedStorage);
    return Items.IsValidIndex(SelectedStackIndex) ? &Items[SelectedStackIndex] : nullptr;
}

void UInventoryWidget::SelectItem(EInventoryStorage Storage, int32 Index)
{
    if (!Inventory || !Inventory->GetItemsInStorage(Storage).IsValidIndex(Index)) return;
    SelectedStorage = Storage;
    SelectedStackIndex = Index;
    SelectedInstanceId = Inventory->GetItemsInStorage(Storage)[Index].InstanceId;
    RefreshInventory();
}

void UInventoryWidget::HandleUseClicked()
{
    HideContextMenu();
    const auto* Stack = GetSelectedStack();
    if (!Stack) return;
    if (Stack->BackpackStorage) { HandleBackpackSlotClicked(); return; }
	if (Stack->Definition && (Stack->Definition->ItemCategory == EInventoryItemCategory::Plate ||
		Stack->Definition->ItemCategory == EInventoryItemCategory::PlateCarrier))
	{
		HandleArmorSlotClicked();
		return;
	}
    if (auto* Character = Cast<AMainCharacter>(GetOwningPlayerPawn()))
        Character->UseItemFromStorage(SelectedStorage, SelectedStackIndex);
    else if (SelectedStorage == EInventoryStorage::Base) OnItemUsed.Broadcast(SelectedItemId);
}

void UInventoryWidget::HandleDropClicked()
{
    HideContextMenu();
    if (GetSelectedStack()) ShowActionResult(Inventory->DropStack(SelectedStorage, SelectedStackIndex, 1),
        FText::FromString(TEXT("Не удалось выбросить предмет.")));
}

void UInventoryWidget::HandleDropAllClicked()
{
    HideContextMenu();
    const auto* Stack = GetSelectedStack();
    // The action affects this stack only. Identical bags must NEVER be grouped by ItemId.
    if (Stack) ShowActionResult(Inventory->DropStack(SelectedStorage, SelectedStackIndex, Stack->Quantity),
        FText::FromString(TEXT("Не удалось выбросить выбранный стак.")));
}

void UInventoryWidget::HandleCloseClicked()
{
	HideContextMenu();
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

void UInventoryWidget::UpdateArmorSlot()
{
	if (!Inventory || !Image_894) return;
	const FInventoryItemStack Carrier = Inventory->GetEquippedPlateCarrier();
	UTexture2D* Texture = Carrier.IsValid() && Carrier.Definition && Carrier.Definition->InventoryIcon
		? Carrier.Definition->InventoryIcon.Get()
		: LoadObject<UTexture2D>(nullptr, TEXT("/Game/AnlightContent/UI/Inventory/EquipmentIcons/T_Equipment_Armor.T_Equipment_Armor"));
	if (Texture) Image_894->SetBrushFromTexture(Texture, false);
	if (Button_453)
	{
		FString Tooltip = TEXT("Плитник: выберите его в инвентаре и нажмите здесь. Выберите плиту и нажмите ещё раз.");
		if (Carrier.IsValid() && Carrier.PlateCarrierStorage)
		{
			const auto* Holder = Carrier.PlateCarrierStorage.Get();
			Tooltip = Holder->HasPlate()
				? FString::Printf(TEXT("%s • %s • %.0f%%. Нажмите, чтобы достать плиту."),
					*Carrier.Definition->DisplayName.ToString(), *Holder->Plate.Definition->DisplayName.ToString(),
					Holder->GetPlateDurabilityPercent())
				: TEXT("Плитник без плиты. Выберите плиту и нажмите слот; без выбранной плиты снимите плитник.");
		}
		Button_453->SetToolTipText(FText::FromString(Tooltip));
	}
}

void UInventoryWidget::HandleArmorSlotClicked()
{
	HideContextMenu();
	if (!Inventory) return;
	const FInventoryItemStack* Selected = GetSelectedStack();
	bool bSuccess = false;
	if (Selected && Selected->Definition && Selected->Definition->ItemCategory == EInventoryItemCategory::PlateCarrier)
		bSuccess = Inventory->HasEquippedPlateCarrier()
			? Inventory->UnequipPlateCarrier() : Inventory->EquipPlateCarrier(SelectedStorage, SelectedStackIndex);
	else if (Selected && Selected->Definition && Selected->Definition->ItemCategory == EInventoryItemCategory::Plate)
	{
		const FInventoryItemStack Carrier = Inventory->GetEquippedPlateCarrier();
		bSuccess = Carrier.PlateCarrierStorage && Carrier.PlateCarrierStorage->HasPlate()
			? Inventory->RemovePlate() : Inventory->InsertPlate(SelectedStorage, SelectedStackIndex);
	}
	else if (Inventory->HasEquippedPlateCarrier())
	{
		const auto Carrier = Inventory->GetEquippedPlateCarrier();
		bSuccess = Carrier.PlateCarrierStorage && Carrier.PlateCarrierStorage->HasPlate()
			? Inventory->RemovePlate() : Inventory->UnequipPlateCarrier();
	}
	ShowActionResult(bSuccess, FText::FromString(TEXT("Не удалось изменить броню: проверьте плиту и свободное место в инвентаре.")));
}

void UInventoryWidget::HandleWeapSecondClicked()
{
	HandleWeaponSlotClicked(EWeaponEquipmentSlot::Secondary);
}

void UInventoryWidget::HandleWeaponSlotClicked(const EWeaponEquipmentSlot EquipmentSlot)
{
	HideContextMenu();
	if (!Inventory)
	{
		return;
	}

	const FInventoryItemStack* SelectedStack = GetSelectedStack();
	const bool bSelectedWeapon = SelectedStack && SelectedStack->Definition &&
		SelectedStack->Definition->ItemCategory == EInventoryItemCategory::Weapon;

	if (bSelectedWeapon)
	{
		Inventory->EquipWeaponFromStorage(SelectedStorage, SelectedStackIndex, EquipmentSlot);
	}
	else
	{
		// Если оружие не выбрано, нажатие по занятому слоту возвращает его в рюкзак.
		Inventory->UnequipWeapon(EquipmentSlot);
	}
}
void UInventoryWidget::HandleSlotRightClicked(int32 SlotIndex, FVector2D MousePosition)
{
	if (!Inventory || !Inventory->GetItemsInStorage(SelectedStorage).IsValidIndex(SlotIndex))
	{
		HideContextMenu();
		return;
	}

	SelectedStackIndex = SlotIndex;
	SelectedInstanceId = Inventory->GetItemsInStorage(SelectedStorage)[SlotIndex].InstanceId;
	SelectedItemId = Inventory->GetItemsInStorage(SelectedStorage)[SlotIndex].ItemId;
	RefreshInventory();

	if (ContextMenu)
	{
		ContextMenu->SetVisibility(ESlateVisibility::Visible);
		ContextMenu->ForceLayoutPrepass();

		if (UCanvasPanelSlot* MenuSlot = Cast<UCanvasPanelSlot>(ContextMenu->Slot))
		{
			UPanelWidget* MenuParent = ContextMenu->GetParent();
			const FGeometry& ParentGeometry = MenuParent
				? MenuParent->GetCachedGeometry()
				: GetCachedGeometry();
			const FVector2D LocalMousePosition = ParentGeometry.AbsoluteToLocal(MousePosition);
			FVector2D MenuSize = MenuSlot->GetSize();
			if (MenuSize.X <= 0.0f || MenuSize.Y <= 0.0f)
			{
				MenuSize = ContextMenu->GetDesiredSize();
			}
			const FVector2D WidgetSize = ParentGeometry.GetLocalSize();
			const FVector2D DesiredPosition = LocalMousePosition + FVector2D(8.0f, 8.0f);
			MenuSlot->SetAnchors(FAnchors(0.0f, 0.0f));
			MenuSlot->SetAlignment(FVector2D::ZeroVector);
			MenuSlot->SetPosition(FVector2D(
				FMath::Clamp(DesiredPosition.X, 0.0f, FMath::Max(0.0f, WidgetSize.X - MenuSize.X)),
				FMath::Clamp(DesiredPosition.Y, 0.0f, FMath::Max(0.0f, WidgetSize.Y - MenuSize.Y))));
		}
	}
}

void UInventoryWidget::HideContextMenu()
{
	if (ContextMenu)
	{
		ContextMenu->SetVisibility(ESlateVisibility::Collapsed);
	}
}

void UInventoryWidget::HandleInventoryVisibilityChanged(const ESlateVisibility InVisibility)
{
	if (InVisibility == ESlateVisibility::Hidden || InVisibility == ESlateVisibility::Collapsed)
	{
		HideContextMenu();
	}
}

void UInventoryWidget::HandleInventoryGridScrolled(float /*CurrentOffset*/)
{
	HideContextMenu();
}
