// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "Subsystems/ZoneLevelScaleSubsystem.h"
#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "PollenComponent.generated.h"

// Enum
UENUM(BlueprintType)
enum class EPollenStage : uint8
{
	None        UMETA(DisplayName = "No Stage"),
	Stage1      UMETA(DisplayName = "Stage 1 - Mild Effects"),
	Stage2      UMETA(DisplayName = "Stage 2 - Warning Effects"),
	Stage3      UMETA(DisplayName = "Stage 3 - Danger Effects"),
	Stage4      UMETA(DisplayName = "Stage 4 - Critical Effects")
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnPollenChanged, float, CurrentPollen, float, MaxPollenValue);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnPollenStageChanged, EPollenStage, NewStage);

UCLASS( ClassGroup=(Custom), meta=(BlueprintSpawnableComponent) )
class ANLIGHT_API UPollenComponent : public UActorComponent
{
	GENERATED_BODY()

public:	
	// Sets default values for this component's properties
	UPollenComponent();

	// === ИСКАЖЕНИЕ ===
	// 
	// > БАЗА <
	// Текущее состояние Искажения
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Pollen|State")
	float AccumulatedPollen = 0.0f;
	// Максимальное значение
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pollen|State")
	float MaxPollen = 5000.0f;
	// текущая скорость накопления (устанавливают Зоны Искажения)
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Pollen|State")
	float CurrentPollenRate = 0.0f;
	// Текущая скорость вывода (устанавливается при выходе из зоны)
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Pollen|State")
	float CurrentDecayRate = 0.0f;
	//
	// > ПОРОГИ СТАДИЙ <
	// Безопасный
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pollen|Stages")
	float SafeThreshold = 1001.0f;
	// легкие эффекты
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pollen|Stages")
	float WarningThreshold = 2700.0f;
	// опасный
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pollen|Stages")
	float DangerThreshold = 3900.0f;
	// критический
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pollen|Stages")
	float CriticalThreshold = 4999.0f;

	// Установить ссылку на EffectManager (вызывается из персонажа)
	UFUNCTION(BlueprintCallable, Category = "Pollen")
	void SetEffectManager(UEffectManager* InEffectManager);
	//
	// > ДЕЛЕГАТЫ <
	// Вызывается при изменении накопления
	UPROPERTY(BlueprintAssignable, Category = "Pollen|Events")
	FOnPollenChanged OnPollenChanged;

	// Вызывается при смене стадии
	UPROPERTY(BlueprintAssignable, Category = "Pollen|Events")
	FOnPollenStageChanged OnPollenStageChanged;



protected:
	// Called when the game starts
	virtual void BeginPlay() override;

public:	
	virtual void TickComponent(float DeltaTime, ELevelTick TickType,
		FActorComponentTickFunction* ThisTickFunction) override;
	UFUNCTION(BlueprintCallable, Category = "Pollen")
	void SetPollenRate(float NewRate) { CurrentPollenRate = NewRate; }
	// Установка скорости вывода
	UFUNCTION(BlueprintCallable, Category = "Pollen")
	void SetDecayRate(float NewRate) { CurrentDecayRate = NewRate; }
	// Получить текущее накопление
	UFUNCTION(BlueprintPure, Category = "Pollen")
	float GetAccumulatedPollen() const { return AccumulatedPollen; }
	// Получить текущую стадию
	UFUNCTION(BlueprintPure, Category = "Pollen")
	EPollenStage GetCurrentStage() const { return CurrentPollenStage; }

private:
	// Множитель ZLS
	float ZLSMultiplier = 1.0f;
	// Обновить множитель из ZLS
	void UpdateZLSMultiplier();

	// > СТАДИИ <
	EPollenStage CurrentPollenStage = EPollenStage::None;
	void UpdatePollenStage();

	// > ТАЙМЕР СМЕРТИ <
	FTimerHandle DeathTimerHandle;
	float DeathDelay = 180.0f;

	void StartDeathTimer();
	void OnDeathTimerExpired();

	UPROPERTY()
	class UEffectManager* EffectManager = nullptr;
	// Установить скорость накопления - вызывается зонами
	UFUNCTION(BlueprintCallable, Category = "Pollen")
	

	///
	/// Эффекты стадий (EffectManager)
	/// 
	// Применить эффекты текущей стадии
	void ApplyPollenEffects();
	// Удалить все эффекты пыльцы
	void RemoveAllPollenEffects();
	// Эффекты стадий
	void ApplyStage1Effects();
	void ApplyStage2Effects();
	void ApplyStage3Effects();
	void ApplyStage4Effects();


};
