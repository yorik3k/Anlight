// RadiationComponent.h

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Components/EffectManager/EffectManager.h"
#include "Components/Health/HealthComponent.h"
#include "RadiationComponent.generated.h"

// Делегаты
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnRadiationChanged, float, CurrentRadiation, float, MaxRadiation);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnRadiationThresholdReached, float, ThresholdValue);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnRadiationStageChanged, int32, NewStage);

UCLASS(ClassGroup = (Custom), meta = (BlueprintSpawnableComponent))
class ANLIGHT_API URadiationComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	// Sets default values for this component's properties
	URadiationComponent();

	// === + делегаты
	UPROPERTY(BlueprintAssignable, Category = "Radiation | Events")
	FOnRadiationChanged OnRadiationChanged;
	UPROPERTY(BlueprintAssignable, Category = "Radiation | Events")
	FOnRadiationThresholdReached OnRadiationThresholdReached;
	UPROPERTY(BlueprintAssignable, Category = "Radiation | Events")
	FOnRadiationStageChanged OnRadiationStageChanged;

	// ===

	// add & remove radiation
	UFUNCTION(BlueprintCallable, Category = "Radiation")
	void AddRadiation(float Amount);
	UFUNCTION(BlueprintCallable, Category = "Radiation")
	void RemoveRadiation(float Amount);
	// set radiation
	UFUNCTION(BlueprintCallable, Category = "Radiation")
	void SetRadiation(float NewValue);
	// get curr & max radiation
	UFUNCTION(BlueprintPure, Category = "Radiation")
	float GetCurrentRadiation() const { return AccumRad; }
	UFUNCTION(BlueprintPure, Category = "Radiation")
	float GetMaxRadiation() const { return MaxAccumRad; }

	UFUNCTION(BlueprintCallable, Category = "Radiation")
	void SetEffectManager(UEffectManager* InEffects);
	UFUNCTION(BlueprintCallable, Category = "Radiation")
	void SetHealthComponent(UHealthComponent* InHealth);

	UFUNCTION(BlueprintCallable, Category = "Radiation")
	void SetRadiationRate(float NewRate) { CurrentRadiationRate = NewRate; }
	UFUNCTION(BlueprintPure, Category = "Radiation")
	float GetRadiationRate() const { return CurrentRadiationRate; }

	// Радиопротектор: снижает накопление радиации
	UFUNCTION(BlueprintCallable, Category = "Radiation")
	void ApplyRadioprotector(float ProtectionPercent, float Duration);

	// Декорпоратор: выводит накопленную радиацию
	UFUNCTION(BlueprintCallable, Category = "Radiation")
	void ApplyRadioreducer(float ReductionPerSecond, float Duration);

protected:
	// Called when the game starts
	virtual void BeginPlay() override;

	// накопленая доза
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Radiation | Character")
	float AccumRad;

	// max accum dose
	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Category = "Radiation | Character")
	float MaxAccumRad = 5000.0f;
	// скорость накопления радиации от зон. устанавливается из зон радиации
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Radiation | Character")
	float CurrentRadiationRate = 0.0f;

	// уровни (стадии) радиации)
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Radiation | Stages")
	float SafeThreshold = 350.0f;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Radiation | Stages")
	float WarningThreshold = 2000.0f;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Radiation | Stages")
	float DangerThreshold = 3500.0f;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Radiation | Stages")
	float CriticalThreshold = 4995.0f;

public:
	// Called every frame
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;


private:

	float PreviousRadiation = 0.0f;
	int32 CurrentRadiationStage = 0;

	UPROPERTY()
	class UEffectManager* EffectManager = nullptr;

	UPROPERTY()
	class UHealthComponent* HealthComponent = nullptr;

	// Накопление токсичности
	float ToxicityAccumulator = 0.0f;
	float ToxicityTickInterval = 2.0f;
	float ToxicityAmountStage1 = 3.0f;
	float ToxicityAmountStage2 = 6.0f;
	float ToxicityAmountStage3 = 10.0f;
	float ToxicityAmountStage4 = 15.0f;


	// Таймер смерти
	FTimerHandle DeathTimerHandle;
	float DeathDelay = 600.0f;

	// Для декорпоратора
	float ReductionRate = 0.0f;
	float ReductionRemaining = 0.0f;
	float ReductionDuration = 0.0f;

	// Для радиопротектора
	float ProtectionMultiplier = 1.0f;
	float ProtectionRemaining = 0.0f;

	void UpdateRadiationStage();
	void ApplyRadiationEffects();
	void CheckDeathConditions();
	void RemoveAllRadiationEffects();
	void ApplyStage1Effects();
	void ApplyStage2Effects();
	void ApplyStage3Effects();
	void ApplyStage4Effects();
	void UpdateRadiationToxicity(float DeltaTime);
	void StartDeathTimer();
	void StopDeathTimer();
	void OnDeathTimerExpired();
};
