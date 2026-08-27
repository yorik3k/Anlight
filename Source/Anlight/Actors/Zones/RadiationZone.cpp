#include "Actors/Zones/RadiationZone.h"

// Get rad speed method
float ARadiationZone::GetRadiationRate() const
{
    // if zone d`t enable - rad off
    if (!bZoneEnabled) return 0.0;
    // if custom rate - return
    if (bUseCustomRate) return CustomRadiationRate;

    switch (ZoneLevel)
    {
    case ERadiationZoneLevel::Level1: return 2.0f;
    case ERadiationZoneLevel::Level2: return 7.0f;
    case ERadiationZoneLevel::Level3: return 11.0f;
    default: return 0.0f;
    }
}

void ARadiationZone::OnZoneBeginOverlap(UPrimitiveComponent* OverlappedComponent,
    AActor* OtherActor,
    UPrimitiveComponent* OtherComp,
    int32 OtherBodyIndex,
    bool bFromSweep,
    const FHitResult& SweepResult)
{
    // check valid
    if (!OtherActor || OtherActor == this) return;
    // ищем URadiationComponent у вошедшего актора
    URadiationComponent* RadiationComp = OtherActor->FindComponentByClass<URadiationComponent>();

    if (RadiationComp && !AffectedActors.Contains(OtherActor))
    {
        // запоминаем актора
        AffectedActors.Add(OtherActor, RadiationComp);
        // добавляем скорость накопления
        float CurrentRate = RadiationComp->GetRadiationRate();
        float NewRate = CurrentRate + GetRadiationRate();
        RadiationComp->SetRadiationRate(NewRate);

        // Вызываем событие для Blueprint'ов
        OnZoneEntered.Broadcast(ZoneLevel, GetRadiationRate());

        // debug log
        UE_LOG(LogTemp, Display, TEXT("[RadiationZone] %s entered zone. Rate: %.1f -> %.1f"),
            *OtherActor->GetName(), CurrentRate, NewRate);
    }

}

void ARadiationZone::OnZoneEndOverlap(UPrimitiveComponent* OverlappedComponent,
    AActor* OtherActor,
    UPrimitiveComponent* OtherComp,
    int32 OtherBodyIndex)
{
    if (!OtherActor || OtherActor == this) return;

    // Проверяем есть ли актор в списке
    if (URadiationComponent** RadiationCompPtr = AffectedActors.Find(OtherActor))
    {
        URadiationComponent* RadiationComp = *RadiationCompPtr;
        if (RadiationComp)
        {
            float CurrentRate = RadiationComp->GetRadiationRate();
            float NewRate = FMath::Max(0.0f, CurrentRate - GetRadiationRate());
            RadiationComp->SetRadiationRate(NewRate);

            // debug log
            UE_LOG(LogTemp, Display, TEXT("[RadiationZone] %s exited zone. Rate: %.1f -> %.1f"),
                *OtherActor->GetName(), CurrentRate, NewRate);
        }

        // Удаляем из списка
        AffectedActors.Remove(OtherActor);
        OnZoneExited.Broadcast();
    }
}

void ARadiationZone::SetZoneEnabled(bool bEnabled)
{
    bZoneEnabled = bEnabled;
    ZoneSphere->SetCollisionEnabled(bEnabled ? ECollisionEnabled::QueryOnly : ECollisionEnabled::NoCollision);

    // выключили - отключаем влияние на всех
    if (!bEnabled)
    {
        for (auto& Pair : AffectedActors)
        {
            if (Pair.Key && Pair.Value)
            {
                float CurrentRate = Pair.Value->GetRadiationRate();
                Pair.Value->SetRadiationRate(FMath::Max(0.0f, CurrentRate - GetRadiationRate()));
            }

        }
        AffectedActors.Empty();
    }
}

void ARadiationZone::UpdateZoneColor()
{
    if (!ZoneSphere) return;

    switch (ZoneLevel)
    {
    case ERadiationZoneLevel::Level1:
        ZoneSphere->ShapeColor = FColor(0, 255, 0, 150); // Зеленый
        break;
    case ERadiationZoneLevel::Level2:
        ZoneSphere->ShapeColor = FColor(255, 255, 0, 150); // Желтый
        break;
    case ERadiationZoneLevel::Level3:
        ZoneSphere->ShapeColor = FColor(255, 0, 0, 150); // Красный
        break;
    case ERadiationZoneLevel::LevelCustom:
        ZoneSphere->ShapeColor = FColor(255, 0, 255, 150); // Пурпурный
        break;
    }
    ZoneSphere->MarkRenderStateDirty();
}

#if WITH_EDITOR
void ARadiationZone::PostEditChangeChainProperty(FPropertyChangedChainEvent& PropertyChangedEvent)
{
    Super::PostEditChangeChainProperty(PropertyChangedEvent);

    FName PropertyName = PropertyChangedEvent.GetPropertyName();

    if (PropertyName == GET_MEMBER_NAME_CHECKED(ARadiationZone, ZoneLevel) ||
        PropertyName == GET_MEMBER_NAME_CHECKED(ARadiationZone, bUseCustomRate))
    {
        UpdateZoneColor();
    }
}
#endif

// Sets default values
ARadiationZone::ARadiationZone()
{
    PrimaryActorTick.bCanEverTick = false;

    // Creating sphere
    ZoneSphere = CreateDefaultSubobject<USphereComponent>(TEXT("ZoneSphere"));
    RootComponent = ZoneSphere;

    ZoneSphere->InitSphereRadius(300.0f);
    ZoneSphere->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
    ZoneSphere->SetCollisionResponseToAllChannels(ECR_Ignore);
    ZoneSphere->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);
    ZoneSphere->SetGenerateOverlapEvents(true);
    ZoneSphere->SetHiddenInGame(true);

    // Вызываем обновление цвета
    UpdateZoneColor();
}

void ARadiationZone::BeginPlay()
{
    Super::BeginPlay();

    // Подписываемся на события пересечения сферы
    ZoneSphere->OnComponentBeginOverlap.AddDynamic(this, &ARadiationZone::OnZoneBeginOverlap);
    ZoneSphere->OnComponentEndOverlap.AddDynamic(this, &ARadiationZone::OnZoneEndOverlap);

    if(!bZoneEnabled)
        ZoneSphere->SetCollisionEnabled(ECollisionEnabled::NoCollision);

}

void ARadiationZone::Tick(float DeltaTime)
{
    Super::Tick(DeltaTime);
}