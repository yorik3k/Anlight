
#include "Actors/Zones/PollenZone.h"
#include "Components/Pollen/PollenComponent.h"

// Функции получения скоростей
float APollenZone::GetPollenRate() const
{
    if (!bZoneEnabled) return 0.0f;

    if (bUseCustomRates) return CustomPollenRate;

    switch (ZoneLevel)
    {
    case EPollenZoneLevel::Level1: return 3.0f;
    case EPollenZoneLevel::Level2: return 7.0f;
    case EPollenZoneLevel::Level3: return 13.0f;
    default: return 0.0f;
    }
}

float APollenZone::GetDecayRate() const
{
    if (!bZoneEnabled) return 0.0f;

    if (bUseCustomRates) return CustomDecayRate;

    switch (ZoneLevel)
    {
    case EPollenZoneLevel::Level1: return 3.0f;
    case EPollenZoneLevel::Level2: return 5.0f;
    case EPollenZoneLevel::Level3: return 1.0f;
    default: return 0.0f;
    }
}
// Обработчики пересечения
void APollenZone::OnZoneBeginOverlap(UPrimitiveComponent* OverlappedComponent,
    AActor* OtherActor,
    UPrimitiveComponent* OtherComp,
    int32 OtherBodyIndex,
    bool bFromSweep,
    const FHitResult& SweepResult)
{
    if (!OtherActor || OtherActor == this) return;

    UPollenComponent* PollenComp = OtherActor->FindComponentByClass<UPollenComponent>();

    if (PollenComp && !AffectedActors.Contains(OtherActor))
    {
        AffectedActors.Add(OtherActor, PollenComp);

        // Устанавливаем скорость накопления
        PollenComp->SetPollenRate(GetPollenRate());
        // Сбрасываем скорость вывода (мы в зоне)
        PollenComp->SetDecayRate(0.0f);

        OnPollenZoneEntered.Broadcast(ZoneLevel, GetPollenRate());

        UE_LOG(LogTemp, Display, TEXT("[PollenZone] %s entered. Rate: %.1f"),
            *OtherActor->GetName(), GetPollenRate());
    }
}

void APollenZone::OnZoneEndOverlap(UPrimitiveComponent* OverlappedComponent,
    AActor* OtherActor,
    UPrimitiveComponent* OtherComp,
    int32 OtherBodyIndex)
{
    if (!OtherActor || OtherActor == this) return;

    if (UPollenComponent** PollenCompPtr = AffectedActors.Find(OtherActor))
    {
        UPollenComponent* PollenComp = *PollenCompPtr;

        if (PollenComp)
        {
            // Прекращаем накопление
            PollenComp->SetPollenRate(0.0f);
            // Начинаем вывод
            PollenComp->SetDecayRate(GetDecayRate());
        }

        AffectedActors.Remove(OtherActor);
        OnPollenZoneExited.Broadcast();

        UE_LOG(LogTemp, Display, TEXT("[PollenZone] %s exited. Decay: %.1f"),
            *OtherActor->GetName(), GetDecayRate());
    }
}

void APollenZone::SetZoneEnabled(bool bEnabled)
{
    bZoneEnabled = bEnabled;
    ZoneSphere->SetCollisionEnabled(bEnabled ? ECollisionEnabled::QueryOnly : ECollisionEnabled::NoCollision);

    if (!bEnabled)
    {
        for (auto& Pair : AffectedActors)
        {
            if (Pair.Key && Pair.Value)
            {
                Pair.Value->SetPollenRate(0.0f);
                Pair.Value->SetDecayRate(GetDecayRate());
            }
        }
        AffectedActors.Empty();
    }
}

APollenZone::APollenZone()
{
    PrimaryActorTick.bCanEverTick = false;

    ZoneSphere = CreateDefaultSubobject<USphereComponent>(TEXT("ZoneSphere"));
    RootComponent = ZoneSphere;

    ZoneSphere->InitSphereRadius(300.0f);
    ZoneSphere->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
    ZoneSphere->SetCollisionResponseToAllChannels(ECR_Ignore);
    ZoneSphere->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);
    ZoneSphere->SetGenerateOverlapEvents(true);
    ZoneSphere->SetHiddenInGame(true);
}

void APollenZone::BeginPlay()
{
    Super::BeginPlay();

    ZoneSphere->OnComponentBeginOverlap.AddDynamic(this, &APollenZone::OnZoneBeginOverlap);
    ZoneSphere->OnComponentEndOverlap.AddDynamic(this, &APollenZone::OnZoneEndOverlap);

    if (!bZoneEnabled)
    {
        ZoneSphere->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    }
}