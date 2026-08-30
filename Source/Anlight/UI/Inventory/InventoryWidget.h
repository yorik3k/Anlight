// окно инвентаря

#pragma once
#include "Components/Fractions/FractionTypes.h"
#include "Components/Fractions/FractionComponent.h"
#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Components/RichTextBlock.h"
#include "InventoryWidget.generated.h"

// Forvard-declaration
class UInventoryComponent;
class UButton;
class UImage;
class USizeBox;
class UTextBlock;
class UCanvasPanel;  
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

	// Размер и цвета сетки настраиваются в Class Defaults у WBP_Inventory.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Inventory UI|Grid Style", meta = (ClampMin = "48.0"))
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

protected:
	virtual void NativeOnInitialized() override;
	virtual void NativeDestruct() override;
	virtual FReply NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;

private:
	// Полностью обновляет слоты после любого изменения содержимого рюкзака.
	UFUNCTION()
	void RefreshInventory();

	UFUNCTION()
	void HandleSlotSelected(int32 SlotIndex);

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
};
