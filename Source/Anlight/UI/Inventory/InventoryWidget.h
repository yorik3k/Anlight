// окно инвентаря

#pragma once
#include "Components/Fractions/FractionTypes.h"
#include "Components/Fractions/FractionComponent.h"
#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Components/RichTextBlock.h"
#include "Components/Inventory/InventoryTypes.h"
#include "InventoryWidget.generated.h"

// Forvard-declaration
class UInventoryComponent;
class UButton;
class UImage;
class USizeBox;
class UScrollBox;
class UTextBlock;
class UCanvasPanel;  
class UBorder;
class UNutritionComponent;
class URadiationComponent;
enum class EWeaponEquipmentSlot : uint8;



DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnInventoryWidgetClosed);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnItemUsed, FName, ItemId);

// Общее окно инвентаря для основного и тестового персонажей.
// Оно только показывает данные и передаёт команды настоящему InventoryComponent.
UCLASS(Blueprintable)
class ANLIGHT_API UInventoryWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	UInventoryWidget(const FObjectInitializer& ObjectInitializer);

	UFUNCTION(BlueprintCallable, Category = "Inventory")
	void InitializeInventory(UInventoryComponent* InInventory);

	// Это логический шаг одной квадратной клетки. Значение 32 означает 32x32
	// пикселя до применения общего DPI-масштаба интерфейса Unreal Engine.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Inventory UI|Grid Style", meta = (ClampMin = "16.0"))
	float GridCellSize;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Inventory UI|Grid Style", meta = (ClampMin = "0.0", ClampMax = "8.0"))
	float GridCellGap;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Inventory UI|Grid Style")
	FLinearColor GridBackgroundColor;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Inventory UI|Grid Style")
	FLinearColor EmptyCellColor;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Inventory UI|Grid Style")
	FLinearColor ItemCellColor;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Inventory UI|Grid Style")
	FLinearColor SelectedCellColor;

	// сообщает персонажу что окно закрыли кнопкой X
	UPROPERTY(BlueprintAssignable, Category = "Inventory")
	FOnInventoryWidgetClosed OnInventoryClosed;

	// ===== BindWidget — привязка к WBP =====
	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Inventory UI")
	TObjectPtr<UCanvasPanel> SlotGrid;

	// Внутренний размер полной сетки. В WBP он лежит внутри ScrollBox:
	// видимая область остаётся фиксированной, а более высокая сетка прокручивается.
	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Inventory UI")
	TObjectPtr<USizeBox> InventoryGridContent;

	// Фиксированная видимая рамка ScrollBox. Нужна также для проверки, что
	// ПКМ действительно находится над видимой частью рюкзака.
	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Inventory UI")
	TObjectPtr<USizeBox> InventoryGridViewport;

	// При прокрутке закрываем меню, чтобы оно не оставалось над другим предметом.
	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Inventory UI")
	TObjectPtr<UScrollBox> InventoryGridScroll;

	// These panels/controls are authored in WBP_Inventory, not positioned in C++.
	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Inventory UI|Backpack")
	TObjectPtr<UBorder> BackpackPanel;
	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Inventory UI|Backpack")
	TObjectPtr<UCanvasPanel> BackpackGrid;
	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Inventory UI|Backpack")
	TObjectPtr<USizeBox> BackpackGridContent;
	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Inventory UI|Backpack")
	TObjectPtr<USizeBox> BackpackGridViewport;
	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Inventory UI|Backpack")
	TObjectPtr<UScrollBox> BackpackGridScroll;
	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Inventory UI|Backpack")
	TObjectPtr<UTextBlock> BackpackTitle;
	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Inventory UI|Backpack")
	TObjectPtr<UTextBlock> BackpackCapacity;
	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Inventory UI|Backpack")
	TObjectPtr<UButton> Button_Backpack;
	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Inventory UI|Armor")
	TObjectPtr<UButton> Button_453;
	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Inventory UI|Armor")
	TObjectPtr<UImage> Image_894;
	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Inventory UI|Backpack")
	TObjectPtr<UImage> BackpackEquippedIcon;
	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Inventory UI|Backpack")
	TObjectPtr<UImage> BackpackIcon;
	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Inventory UI|Backpack")
	TObjectPtr<UButton> BackpackUnequip;
	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Inventory UI|Backpack")
	TObjectPtr<UButton> DetailsTransfer;
	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Inventory UI|Backpack")
	TObjectPtr<UTextBlock> DetailsTransferLabel;
	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Inventory UI|Backpack")
	TObjectPtr<UTextBlock> DetailsUseLabel;
	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Inventory UI|Backpack")
	TObjectPtr<UTextBlock> InventoryActionMessage;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Inventory UI")
	TObjectPtr<UTextBlock> Capacity;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Inventory UI")
	TObjectPtr<UTextBlock> Name;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Inventory UI")
	TObjectPtr<UTextBlock> ammount;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Inventory UI")
	TObjectPtr<UTextBlock> description;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Inventory UI")
	TObjectPtr<UTextBlock> characterisics;

	// Новый блок характеристик умеет окрашивать отдельные строки. Старый
	// characterisics оставлен выше как безопасный запасной вариант для старых WBP.
	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Inventory UI")
	TObjectPtr<URichTextBlock> characteristicsRichText;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Inventory UI")
	TObjectPtr<UImage> icon;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Inventory UI")
	TObjectPtr<UButton> close;

	// weapon slots
	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Inventory UI")
	TObjectPtr<UButton> WeapSlingButt;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Inventory UI")
	TObjectPtr<UButton> WeapSecondButt;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Inventory UI")
	TObjectPtr<UImage> WeapSlingImage;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Inventory UI")
	TObjectPtr<UImage> WeapSecondImage;

	UPROPERTY(BlueprintAssignable, Category = "Inventory")
	FOnItemUsed OnItemUsed;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Inventory UI")
	TObjectPtr<UTextBlock> Hunger_capacity;
	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Inventory UI")
	TObjectPtr<UTextBlock> Thirst_capacity;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Inventory UI")
	TObjectPtr<UTextBlock> RadCapacityZivert;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Inventory UI")
	TObjectPtr<UTextBlock> CharacterName;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Inventory UI")
	TObjectPtr<UTextBlock> Fraction;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Inventory UI")
	TObjectPtr<UImage> CharacterIdentityIcon;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Inventory UI")
	TObjectPtr<UTextBlock> portableWeight;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Inventory UI")
	TObjectPtr<UTextBlock> totalHealth;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Inventory UI")
	TObjectPtr<UCanvasPanel> ContextMenu;
	// Контекстное меню
	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Inventory UI")
	TObjectPtr<UButton> ContextUse;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Inventory UI")
	TObjectPtr<UButton> ContextDropOne;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Inventory UI")
	TObjectPtr<UButton> ContextDropAll;

	// Эти же действия постоянно видны в карточке выбранного предмета.
	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Inventory UI")
	TObjectPtr<UButton> DetailsUse;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Inventory UI")
	TObjectPtr<UButton> DetailsDropOne;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Inventory UI")
	TObjectPtr<UButton> DetailsDropAll;

protected:
	virtual void NativeOnInitialized() override;
	virtual void NativeDestruct() override;
	virtual FReply NativeOnPreviewKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent) override;
	virtual FReply NativeOnPreviewMouseButtonDown(
		const FGeometry& InGeometry,
		const FPointerEvent& InMouseEvent) override;
	virtual void NativeOnDragDetected(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent, UDragDropOperation*& OutOperation) override;
	virtual bool NativeOnDrop(const FGeometry& InGeometry, const FDragDropEvent& InDragDropEvent, UDragDropOperation* InOperation) override;

private:
	friend class FBackpackWidgetTest;
	// Полностью обновляет слоты после любого изменения содержимого рюкзака.
	UFUNCTION()
	void RefreshInventory();

	UFUNCTION()
	void HandleSlotSelected(int32 SlotIndex);
	UFUNCTION()
	void HandleBackpackItemSelected(int32 SlotIndex);
	UFUNCTION()
	void HandleBackpackSlotClicked();
	UFUNCTION()
	void HandleBackpackUnequip();
	UFUNCTION()
	void HandleTransferClicked();
	void SelectItem(EInventoryStorage Storage, int32 Index);
	const FInventoryItemStack* GetSelectedStack() const;
	void BuildStorageGrid(UCanvasPanel* Grid, USizeBox* Content, EInventoryStorage Storage);
	void UpdateBackpackPanel();
	void ShowActionResult(bool bSuccess, const FText& Failure);

	UFUNCTION()
	void HandleUseClicked();

	UFUNCTION()
	void HandleDropClicked();

	UFUNCTION()
	void HandleDropAllClicked();

	UFUNCTION()
	void HandleCloseClicked();

	void UpdateSelectionPanel();
	void UpdateWeaponSlots();
	void UpdateArmorSlot();
	UFUNCTION()
	void HandleArmorSlotClicked();
	void HandleWeaponSlotClicked(EWeaponEquipmentSlot EquipmentSlot);
	void PrepareFixedAspectImages();
	void AddWeaponSlotLabel(UButton* Button, const FText& Label);

	UFUNCTION()
	void HandleWeapSlingClicked();

	UFUNCTION()
	void HandleWeapSecondClicked();

	UPROPERTY()
	TObjectPtr<UInventoryComponent> Inventory;

	// Храним и номер стака, и Item Id: номер нужен для подсветки,
	// а Item Id — для подсчёта и выбрасывания всех одинаковых предметов.
	FName SelectedItemId = NAME_None;
	int32 SelectedStackIndex = INDEX_NONE;
	EInventoryStorage SelectedStorage = EInventoryStorage::Base;
	FGuid SelectedInstanceId;
	FIntPoint DragCellOffset = FIntPoint::ZeroValue;

	// Рамка остаётся фиксированного размера, а сама иконка вписывается внутрь
	// без растягивания по ширине или высоте.
	UPROPERTY()
	TObjectPtr<USizeBox> SelectedIconFrame;

	
	UPROPERTY()
	TObjectPtr<UNutritionComponent> NutritionComponent;

	UFUNCTION()
	void UpdateHungerText(float CurrentHunger, float MaxHunger);

	UFUNCTION()
	void UpdateThirstText(float CurrentThirst, float MaxThirst);
	UPROPERTY()
	TObjectPtr<URadiationComponent> RadiationComponent;
	UFUNCTION()
	void UpdateRadiationText(float CurrentRadiation, float MaxRadiation);

	UPROPERTY()
	TObjectPtr<UFractionComponent> FractionComponent;

	UFUNCTION()
	void UpdateFractionUI(EFraction NewFraction, FFractionInfo FractionInfo);

	UPROPERTY()
	TObjectPtr<class UHealthComponent> HealthComponent;

	UFUNCTION()
	void UpdateTotalHealth(float CurrentHealth, float MaxHealth);

	// Контекстное меню
	UFUNCTION()
	void HandleSlotRightClicked(int32 SlotIndex, FVector2D MousePosition);

	UFUNCTION()
	void HideContextMenu();

	UFUNCTION()
	void HandleInventoryVisibilityChanged(ESlateVisibility InVisibility);

	UFUNCTION()
	void HandleInventoryGridScrolled(float CurrentOffset);
};
