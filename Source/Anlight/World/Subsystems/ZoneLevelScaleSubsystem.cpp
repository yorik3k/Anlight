#include "Subsystems/ZoneLevelScaleSubsystem.h"
#include "Engine/World.h"
#include "TimerManager.h"

void UZoneLevelScaleSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
    Super::Initialize(Collection);

    UE_LOG(LogTemp, Display, TEXT("[ZLS] Initialized at %.1f"), CurrentZLS);

    // Запускаем таймер обновления
    if (UWorld* World = GetWorld())
    {
        World->GetTimerManager().SetTimer(
            ZLSTimerHandle,
            this,
            &UZoneLevelScaleSubsystem::UpdateZLS,
            UpdateInterval,
            true // Зацикленный
        );
    }
}

void UZoneLevelScaleSubsystem::Deinitialize()
{
    // Очищаем таймер
    if (UWorld* World = GetWorld())
    {
        World->GetTimerManager().ClearTimer(ZLSTimerHandle);
    }

    UE_LOG(LogTemp, Display, TEXT("[ZLS] Deinitialized at %.1f"), CurrentZLS);
    Super::Deinitialize();
}

void UZoneLevelScaleSubsystem::UpdateZLS()
{
    float OldValue = CurrentZLS;
    CurrentZLS = FMath::Clamp(CurrentZLS + GrowthAmount, 0.0f, MaxZLS);

    // Если значение изменилось — оповещаем
    if (OldValue != CurrentZLS)
    {
        OnZLSChanged.Broadcast(CurrentZLS, IsPollenBoostActive());

        // Логируем каждые 10 единиц
        if (FMath::FloorToInt(CurrentZLS / 10.0f) != FMath::FloorToInt(OldValue / 10.0f))
        {
            UE_LOG(LogTemp, Display, TEXT("[ZLS] Value: %.1f / %.1f"), CurrentZLS, MaxZLS);
        }
    }
}

void UZoneLevelScaleSubsystem::SetZLS(float NewValue)
{
    CurrentZLS = FMath::Clamp(NewValue, 0.0f, MaxZLS);
    OnZLSChanged.Broadcast(CurrentZLS, IsPollenBoostActive());

    UE_LOG(LogTemp, Display, TEXT("[ZLS] Manually set to %.1f"), CurrentZLS);
}