// RadiationComponent.cpp

#include "Components/Radiation/RadiationComponent.h"
#include "Components/EffectManager/EffectManager.h"
#include "Components/Health/HealthComponent.h"


// Sets default values for this component's properties
URadiationComponent::URadiationComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.TickInterval = 1.0f;
}

// Add Radiation method
void URadiationComponent::AddRadiation(float Amount)
{
	// Применяем радиопротектор
	float ModifiedAmount = Amount;
	if (ProtectionRemaining > 0.0f)
	{
		ModifiedAmount = Amount * ProtectionMultiplier;
	}

	AccumRad = FMath::Clamp(AccumRad + ModifiedAmount, 0.0f, MaxAccumRad);
	UpdateRadiationStage();
	ApplyRadiationEffects();
	CheckDeathConditions();
	OnRadiationChanged.Broadcast(AccumRad, MaxAccumRad);
}
// Remove radiation method
void URadiationComponent::RemoveRadiation(float Amount)
{
	AccumRad = FMath::Clamp(AccumRad - Amount, 0.0f, MaxAccumRad);
	UpdateRadiationStage();
	ApplyRadiationEffects();
	CheckDeathConditions();
	OnRadiationChanged.Broadcast(AccumRad, MaxAccumRad);
}
// Set Radiation method
void URadiationComponent::SetRadiation(float NewValue)
{
	AccumRad = FMath::Clamp(NewValue, 0.0f, MaxAccumRad);
	UpdateRadiationStage();
	ApplyRadiationEffects();
	CheckDeathConditions();
	OnRadiationChanged.Broadcast(AccumRad, MaxAccumRad);
}
// Update Radiation Stage
void URadiationComponent::UpdateRadiationStage()
{
	int32 NewStage = 0;

	// проверки стадии
	if (AccumRad >= CriticalThreshold)
		NewStage = 4;
	else if (AccumRad >= DangerThreshold)
		NewStage = 3;
	else if (AccumRad >= WarningThreshold)
		NewStage = 2;
	else if (AccumRad >= SafeThreshold)
		NewStage = 1;

	if (NewStage != CurrentRadiationStage)
	{
		CurrentRadiationStage = NewStage;
		OnRadiationStageChanged.Broadcast(CurrentRadiationStage);
	}
}
// Эффекты от радиации
void URadiationComponent::ApplyRadiationEffects()
{
	if (!EffectManager)
		return;
	RemoveAllRadiationEffects();

	// эффекты стадий
	switch (CurrentRadiationStage)
	{
	case 0:
		break;
	case 1:
		ApplyStage1Effects();
		break;
	case 2: 
		ApplyStage2Effects();
		break;
	case 3:
		ApplyStage3Effects();
		break;
	case 4:
		ApplyStage4Effects();
		StartDeathTimer();
		break;
	default:
		break;
	}

	if (CurrentRadiationStage < 4)
		StopDeathTimer();

}
// удаление эффектов
void URadiationComponent::RemoveAllRadiationEffects()
{
	if (!EffectManager)
		return;

	EffectManager->RemoveEffect(FName("Radiation_Stage1_StaminaRegen"));
	EffectManager->RemoveEffect(FName("Radiation_Stage2_Stamina"));
	EffectManager->RemoveEffect(FName("Radiation_Stage2_StaminaRegen"));
	EffectManager->RemoveEffect(FName("Radiation_Stage2_Movement"));
	EffectManager->RemoveEffect(FName("Radiation_Stage3_Stamina"));
	EffectManager->RemoveEffect(FName("Radiation_Stage3_StaminaRegen"));
	EffectManager->RemoveEffect(FName("Radiation_Stage3_Movement"));
	EffectManager->RemoveEffect(FName("Radiation_Stage3_IncomingDamage"));
	EffectManager->RemoveEffect(FName("Radiation_Stage4_Stamina"));
	EffectManager->RemoveEffect(FName("Radiation_Stage4_StaminaRegen"));
	EffectManager->RemoveEffect(FName("Radiation_Stage4_Movement"));
	EffectManager->RemoveEffect(FName("Radiation_Stage4_IncomingDamage"));
}

// === СТАДИИ

// Первая
void URadiationComponent::ApplyStage1Effects()
{
	if (!EffectManager)
		return;
	FStatusEffect StaminaRegenPenalty;
	StaminaRegenPenalty.EffectID = FName("Radiation_Stage1_StaminaRegen");
	StaminaRegenPenalty.AffectedStat = EAnlightStat::StaminaRegenMultiplier;
	StaminaRegenPenalty.Value = -0.05f;
	StaminaRegenPenalty.Duration = 0.0f;
	EffectManager->ApplyEffect(StaminaRegenPenalty);
}
// Вторая
void URadiationComponent::ApplyStage2Effects()
{
	if (!EffectManager) return;

	FStatusEffect StaminaPenalty;
	StaminaPenalty.EffectID = FName("Radiation_Stage2_Stamina");
	StaminaPenalty.AffectedStat = EAnlightStat::StaminaMultiplier;
	StaminaPenalty.Value = -0.15f;
	StaminaPenalty.Duration = 0.0f;
	EffectManager->ApplyEffect(StaminaPenalty);

	FStatusEffect StaminaRegenPenalty;
	StaminaRegenPenalty.EffectID = FName("Radiation_Stage2_StaminaRegen");
	StaminaRegenPenalty.AffectedStat = EAnlightStat::StaminaRegenMultiplier;
	StaminaRegenPenalty.Value = -0.25f;
	StaminaRegenPenalty.Duration = 0.0f;
	EffectManager->ApplyEffect(StaminaRegenPenalty);

	FStatusEffect MovementPenalty;
	MovementPenalty.EffectID = FName("Radiation_Stage2_Movement");
	MovementPenalty.AffectedStat = EAnlightStat::MovementSpeedMultiplier;
	MovementPenalty.Value = -0.05f;
	MovementPenalty.Duration = 0.0f;
	EffectManager->ApplyEffect(MovementPenalty);
}
// Третья
void URadiationComponent::ApplyStage3Effects()
{
	if (!EffectManager) return;

	FStatusEffect StaminaPenalty;
	StaminaPenalty.EffectID = FName("Radiation_Stage3_Stamina");
	StaminaPenalty.AffectedStat = EAnlightStat::StaminaMultiplier;
	StaminaPenalty.Value = -0.25f;
	StaminaPenalty.Duration = 0.0f;
	EffectManager->ApplyEffect(StaminaPenalty);

	FStatusEffect StaminaRegenPenalty;
	StaminaRegenPenalty.EffectID = FName("Radiation_Stage3_StaminaRegen");
	StaminaRegenPenalty.AffectedStat = EAnlightStat::StaminaRegenMultiplier;
	StaminaRegenPenalty.Value = -0.50f;
	StaminaRegenPenalty.Duration = 0.0f;
	EffectManager->ApplyEffect(StaminaRegenPenalty);

	FStatusEffect MovementPenalty;
	MovementPenalty.EffectID = FName("Radiation_Stage3_Movement");
	MovementPenalty.AffectedStat = EAnlightStat::MovementSpeedMultiplier;
	MovementPenalty.Value = -0.10f;
	MovementPenalty.Duration = 0.0f;
	EffectManager->ApplyEffect(MovementPenalty);

	FStatusEffect DamagePenalty;
	DamagePenalty.EffectID = FName("Radiation_Stage3_IncomingDamage");
	DamagePenalty.AffectedStat = EAnlightStat::IncomingDamageModifier;
	DamagePenalty.Value = 0.20f;
	DamagePenalty.Duration = 0.0f;
	EffectManager->ApplyEffect(DamagePenalty);
}
// Четвертая
void URadiationComponent::ApplyStage4Effects()
{
	if (!EffectManager) return;

	FStatusEffect StaminaPenalty;
	StaminaPenalty.EffectID = FName("Radiation_Stage4_Stamina");
	StaminaPenalty.AffectedStat = EAnlightStat::StaminaMultiplier;
	StaminaPenalty.Value = -0.25f;
	StaminaPenalty.Duration = 0.0f;
	EffectManager->ApplyEffect(StaminaPenalty);

	FStatusEffect StaminaRegenPenalty;
	StaminaRegenPenalty.EffectID = FName("Radiation_Stage4_StaminaRegen");
	StaminaRegenPenalty.AffectedStat = EAnlightStat::StaminaRegenMultiplier;
	StaminaRegenPenalty.Value = -0.50f;
	StaminaRegenPenalty.Duration = 0.0f;
	EffectManager->ApplyEffect(StaminaRegenPenalty);

	FStatusEffect MovementPenalty;
	MovementPenalty.EffectID = FName("Radiation_Stage4_Movement");
	MovementPenalty.AffectedStat = EAnlightStat::MovementSpeedMultiplier;
	MovementPenalty.Value = -0.10f;
	MovementPenalty.Duration = 0.0f;
	EffectManager->ApplyEffect(MovementPenalty);

	FStatusEffect DamagePenalty;
	DamagePenalty.EffectID = FName("Radiation_Stage4_IncomingDamage");
	DamagePenalty.AffectedStat = EAnlightStat::IncomingDamageModifier;
	DamagePenalty.Value = 0.20f;
	DamagePenalty.Duration = 0.0f;
	EffectManager->ApplyEffect(DamagePenalty);
}

void URadiationComponent::UpdateRadiationToxicity(float DeltaTime)
{
	if (!HealthComponent) return;

	float ToxicityAmount = 0.0f;

	switch (CurrentRadiationStage)
	{
	case 1:
		ToxicityAmount = ToxicityAmountStage1;
		break;

	case 2:
		ToxicityAmount = ToxicityAmountStage2;
		break;

	case 3:
		ToxicityAmount = ToxicityAmountStage3;
		break;

	case 4:
		ToxicityAmount = ToxicityAmountStage4;
		break;

	default:
		ToxicityAccumulator = 0.0f;
		return;
	}

	ToxicityAccumulator += DeltaTime;

	if (ToxicityAccumulator >= ToxicityTickInterval)
	{
		HealthComponent->AddToxicity(ToxicityAmount);
		ToxicityAccumulator = 0.0f;
	}
}
// === ТАЙМЕР СМЕРТИ - СТАРТ\СТОП ===
void URadiationComponent::StartDeathTimer()
{
	if (!GetWorld()) return;

	if (!DeathTimerHandle.IsValid())
	{
		GetWorld()->GetTimerManager().SetTimer(
			DeathTimerHandle,
			this,
			&URadiationComponent::OnDeathTimerExpired,
			DeathDelay,
			false
		);
	}
}
void URadiationComponent::StopDeathTimer()
{
	if (GetWorld() && DeathTimerHandle.IsValid())
	{
		GetWorld()->GetTimerManager().ClearTimer(DeathTimerHandle);
	}
}
// когда таймер смерти истек - вызываем смерть
void URadiationComponent::OnDeathTimerExpired()
{
	if (HealthComponent)
	{
		HealthComponent->OnHealthDepleted.Broadcast();
	}
}
void URadiationComponent::CheckDeathConditions()
{
	if (AccumRad >= MaxAccumRad && HealthComponent)
	{
		HealthComponent->OnHealthDepleted.Broadcast();
	}
}
// передаем ссылку на менеджер эффектов извне
void URadiationComponent::SetEffectManager(UEffectManager* InEffects)
{
	EffectManager = InEffects;
}
void URadiationComponent::SetHealthComponent(UHealthComponent* InHealth)
{
	HealthComponent = InHealth;
}
// радиопроектор
void URadiationComponent::ApplyRadioprotector(float ProtectionPercent, float Duration)
{
	// Конвертируем процент в множитель
	// 50% защита = множитель 0.5 (получаем половину)
	ProtectionMultiplier = 1.0f - ProtectionPercent;
	ProtectionRemaining = Duration;
}
// 
void URadiationComponent::ApplyRadioreducer(float ReductionPerSecond, float Duration)
{
	ReductionRate = ReductionPerSecond;
	ReductionRemaining = Duration;
	UE_LOG(LogTemp, Warning, TEXT("RadiationComponent created"));
}


// Called when the game starts
void URadiationComponent::BeginPlay()
{
	Super::BeginPlay();

	PreviousRadiation = AccumRad;
	ToxicityAccumulator = 0.0f;
	// временные логи
	UE_LOG(LogTemp, Warning, TEXT("RadiationComponent BeginPlay: AccumRad=%f, MaxAccumRad=%f"), AccumRad, MaxAccumRad);
}


// Called every frame
void URadiationComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	// Накопление от зон
	if (CurrentRadiationRate > 0.0f)
	{
		AddRadiation(CurrentRadiationRate * DeltaTime);
	}

	// Обновляем радиопротектор
	if (ProtectionRemaining > 0.0f)
	{
		ProtectionRemaining -= DeltaTime;
		if (ProtectionRemaining <= 0.0f)
		{
			ProtectionRemaining = 0.0f;
			ProtectionMultiplier = 1.0f;
		}
	}

	// Обновляем декорпоратор
	if (ReductionRemaining > 0.0f)
	{
		float Reduction = ReductionRate * DeltaTime;
		AccumRad = FMath::Max(0.0f, AccumRad - Reduction);
		ReductionRemaining -= DeltaTime;

		if (ReductionRemaining <= 0.0f)
		{
			ReductionRemaining = 0.0f;
			ReductionRate = 0.0f;
		}

		UpdateRadiationStage();
		ApplyRadiationEffects();
		OnRadiationChanged.Broadcast(AccumRad, MaxAccumRad);
	}

	// Логирование каждые 5 секунд
	static float LogTimer = 0.0f;
	LogTimer += DeltaTime;
	if (LogTimer >= 5.0f)
	{
		UE_LOG(LogTemp, Warning, TEXT("Radiation: %.1f / %.1f (Stage: %d, Rate: %.1f)"),
			AccumRad, MaxAccumRad, CurrentRadiationStage, CurrentRadiationRate);
		LogTimer = 0.0f;
	}

	UpdateRadiationToxicity(DeltaTime);
}

