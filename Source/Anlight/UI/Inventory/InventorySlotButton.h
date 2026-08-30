// кнопка слота инвентаря

#pragma once

#include "CoreMinimal.h"
#include "Components/Button.h"
#include "InventorySlotButton.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnInventorySlotSelected, int32, SlotIndex);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnSlotRightClicked, int32, SlotIndex, FVector2D, MousePosition);

// Обычная UMG-кнопка, которая дополнительно запоминает номер своего слота.
UCLASS()
class ANLIGHT_API UInventorySlotButton : public UButton
{
	GENERATED_BODY()

public:
	UInventorySlotButton();

	UPROPERTY(BlueprintAssignable, Category = "Inventory")
	FOnInventorySlotSelected OnSlotSelected;

	void SetInventoryIndex(int32 InSlotIndex);

	UPROPERTY(BlueprintAssignable, Category = "Inventory")
	FOnSlotRightClicked OnSlotRightClicked;


private:
	UFUNCTION()
	void HandleClicked();

	int32 SlotIndex = INDEX_NONE;

};
