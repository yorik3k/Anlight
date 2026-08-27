// PollenComponent.cpp

// Includes
#include "Components/Pollen/PollenComponent.h"
#include "Components/Health/HealthComponent.h"
#include "Components/EffectManager/EffectManager.h"

// Обновление множителя в зависимотри от ZLS
void UPollenComponent::UpdateZLSMultiplier()
{
	if (UWorld* World = GetWorld())
	{
		if (UZoneLevelScaleSubsystem* ZLS = World->GetSubsystem<UZoneLevelScaleSubsystem>())
		{
			float CurrentZLS = ZLS->GetZLS();

			if (CurrentZLS <= 25.0f)
				ZLSMultiplier = 1.0f;   // Спокойный
			else if (CurrentZLS <= 50.0f)
				ZLSMultiplier = 1.5f;   // Умеренный
			else if (CurrentZLS <= 75.0f)
				ZLSMultiplier = 4.0f;   // Активный (пик опасности)
			else
				ZLSMultiplier = 2.5f;   // Критический (спад, но всё ещё опасно)
		}
	}
}
// Обновление Стадий искажения
void UPollenComponent::UpdatePollenStage()
{
	EPollenStage NewStage = EPollenStage::None;

	if (AccumulatedPollen >= CriticalThreshold)
		NewStage = EPollenStage::Stage4;
	else if (AccumulatedPollen >= DangerThreshold)
		NewStage = EPollenStage::Stage3;
	else if (AccumulatedPollen >= WarningThreshold)
		NewStage = EPollenStage::Stage2;
	else if (AccumulatedPollen >= SafeThreshold)
		NewStage = EPollenStage::Stage1;

	if (NewStage != CurrentPollenStage)
	{
		CurrentPollenStage = NewStage;
		ApplyPollenEffects();
		OnPollenStageChanged.Broadcast(CurrentPollenStage);

		UE_LOG(LogTemp, Warning, TEXT("[Pollen] Stage changed to %s"),
			*UEnum::GetValueAsString(CurrentPollenStage));
	}
}
// Применение Эффектов Искажения
void UPollenComponent::ApplyPollenEffects()
{
	if (!EffectManager) return;
	RemoveAllPollenEffects();
	switch (CurrentPollenStage)
	{
	case EPollenStage::None:
		break;
	case EPollenStage::Stage1:
		ApplyStage1Effects();
		break;
	case EPollenStage::Stage2:
		ApplyStage2Effects();
		break;
	case EPollenStage::Stage3:
		ApplyStage3Effects();
		break;
	case EPollenStage::Stage4:
		ApplyStage4Effects();
		break;
	}
}
// Удаление эффектов
void UPollenComponent::RemoveAllPollenEffects()
{
	if (!EffectManager) return;
	EffectManager->RemoveEffect(FName("Pollen_Stage3_Stamina"));
	EffectManager->RemoveEffect(FName("Pollen_Stage4_Stamina"));
}
void UPollenComponent::ApplyStage1Effects()
{
	// Визуальные эффекты через BP (цвет -30%, тахикардия)
	// Здесь пусто — только делегат в BP
}

void UPollenComponent::ApplyStage2Effects()
{
	// Визуальные эффекты через BP (+ хриплое дыхание)
	// Здесь пусто — только делегат в BP
}
void UPollenComponent::ApplyStage3Effects()
{
	if (!EffectManager) return;
	FStatusEffect StaminaPenalty;
	StaminaPenalty.EffectID = FName("Pollen_Stage3_Stamina");
	StaminaPenalty.AffectedStat = EAnlightStat::StaminaMultiplier;
	StaminaPenalty.Value = -0.30f; // -30% выносливости
	StaminaPenalty.Duration = 0.0f;
	EffectManager->ApplyEffect(StaminaPenalty);
}
void UPollenComponent::ApplyStage4Effects()
{
	if (!EffectManager) return;

	FStatusEffect StaminaPenalty;
	StaminaPenalty.EffectID = FName("Pollen_Stage4_Stamina");
	StaminaPenalty.AffectedStat = EAnlightStat::StaminaMultiplier;
	StaminaPenalty.Value = -0.30f; // -30% выносливости
	StaminaPenalty.Duration = 0.0f;
	EffectManager->ApplyEffect(StaminaPenalty);
}
// Запуск таймера смерти (искажение >5000)
void UPollenComponent::StartDeathTimer()
{
	if (!DeathTimerHandle.IsValid() && GetWorld())
	{
		GetWorld()->GetTimerManager().SetTimer(DeathTimerHandle, this, &UPollenComponent::OnDeathTimerExpired,
			DeathDelay, false);

		UE_LOG(LogTemp, Error, TEXT("[Pollen] DEATH TIMER STARTED! 3 minutes remaining."));
	}
}
void UPollenComponent::OnDeathTimerExpired()
{
	UE_LOG(LogTemp, Error, TEXT("[Pollen] DEATH!"));

	if(UHealthComponent* Health = GetOwner()->FindComponentByClass<UHealthComponent>())\
		Health->OnHealthDepleted.Broadcast();
}

void UPollenComponent::SetEffectManager(UEffectManager* InEffectManager)
{
	EffectManager = InEffectManager;
}

// Sets default values for this component's properties
UPollenComponent::UPollenComponent()
{
	// Set this component to be initialized when the game starts, and to be ticked every frame.  You can turn these features
	// off to improve performance if you don't need them.
	PrimaryComponentTick.bCanEverTick = true;

	// ...
}


// Called when the game starts
void UPollenComponent::BeginPlay()
{
	Super::BeginPlay();

	// ...
	
}


void UPollenComponent::TickComponent(float DeltaTime, ELevelTick TickType,
	FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	// Обновляем множитель ZLS
	UpdateZLSMultiplier();

	// Если в зоне - накапливаем
	if (CurrentPollenRate > 0.0f)
	{
		float ModifiedRate = CurrentPollenRate * ZLSMultiplier;
		AccumulatedPollen = FMath::Clamp(AccumulatedPollen + ModifiedRate * DeltaTime, 0.0f, MaxPollen);
	}
	// Если вне зоны - выводим
	else if (CurrentDecayRate > 0.0f && AccumulatedPollen > 0.0f)
	{
		AccumulatedPollen = FMath::Clamp(AccumulatedPollen - CurrentDecayRate * DeltaTime, 0.0f, MaxPollen);
	}

	// Оповещаем об изменении
	OnPollenChanged.Broadcast(AccumulatedPollen, MaxPollen);

	// Обновляем стадию
	UpdatePollenStage();

	// Если достигли максимума — запускаем таймер смерти
	if (AccumulatedPollen >= MaxPollen)
	{
		StartDeathTimer();
	}
}

