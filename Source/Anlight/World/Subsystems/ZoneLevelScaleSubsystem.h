#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "ZoneLevelScaleSubsystem.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnZLSChanged, float, CurrentValue, bool, bIsPollenBoostActive);

UCLASS()
class ANLIGHT_API UZoneLevelScaleSubsystem : public UWorldSubsystem
{
    GENERATED_BODY()

public:
    virtual void Initialize(FSubsystemCollectionBase& Collection) override;
    virtual void Deinitialize() override;

    // Текущее значение ZLS (0-100)
    UPROPERTY(BlueprintReadOnly, Category = "Zone Level Scale (ZLS)")
    float CurrentZLS = 0.0f;

    // Максимальное значение
    UPROPERTY(EditDefaultsOnly, Category = "Zone Level Scale (ZLS)")
    float MaxZLS = 100.0f;

    // Сколько добавлять за одно обновление
    UPROPERTY(EditDefaultsOnly, Category = "Zone Level Scale (ZLS)")
    float GrowthAmount = 2.0f;

    // Интервал обновления в секундах
    UPROPERTY(EditDefaultsOnly, Category = "Zone Level Scale (ZLS)")
    float UpdateInterval = 3.0f;

    // === ДИАПАЗОН УСИЛЕНИЯ ПЫЛЬЦЫ ===
    UPROPERTY(EditDefaultsOnly, Category = "Zone Level Scale (ZLS)")
    float PollenBoostRangeMin = 35.0f;

    UPROPERTY(EditDefaultsOnly, Category = "Zone Level Scale (ZLS)")
    float PollenBoostRangeMax = 55.0f;

    // Находится ли ZLS в диапазоне усиления Пыльцы
    UFUNCTION(BlueprintPure, Category = "Zone Level Scale (ZLS)")
    bool IsPollenBoostActive() const
    {
        return CurrentZLS >= PollenBoostRangeMin && CurrentZLS <= PollenBoostRangeMax;
    }

    // Получить текущее значение ZLS
    UFUNCTION(BlueprintPure, Category = "Zone Level Scale (ZLS)")
    float GetZLS() const { return CurrentZLS; }

    // Вручную установить значение
    UFUNCTION(BlueprintCallable, Category = "Zone Level Scale (ZLS)")
    void SetZLS(float NewValue);

    // Событие изменения ZLS
    UPROPERTY(BlueprintAssignable, Category = "Zone Level Scale (ZLS)|Events")
    FOnZLSChanged OnZLSChanged;

private:
    // Таймер обновления
    FTimerHandle ZLSTimerHandle;

    // Метод обновления (вызывается таймером)
    void UpdateZLS();
};