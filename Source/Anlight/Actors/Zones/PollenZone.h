// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Components/SphereComponent.h"
#include "PollenZone.generated.h"

UENUM(BlueprintType)
enum class EPollenZoneLevel : uint8
{
    Level1  UMETA(DisplayName = "Level 1 (3 u/s, decay 3)"),
    Level2  UMETA(DisplayName = "Level 2 (7 u/s, decay 5)"),
    Level3  UMETA(DisplayName = "Level 3 (13 u/s, decay 1)"),
    LevelCustom UMETA(DisplayName = "Custom Rate")
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnPollenZoneEntered, EPollenZoneLevel, ZoneLevel, float, PollenRate);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnPollenZoneExited);

UCLASS()
class ANLIGHT_API APollenZone : public AActor
{
    GENERATED_BODY()

public:
    APollenZone();

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
    class USphereComponent* ZoneSphere;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Pollen Zone")
    EPollenZoneLevel ZoneLevel = EPollenZoneLevel::Level1;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Pollen Zone")
    bool bUseCustomRates = false;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Pollen Zone",
        meta = (EditCondition = "bUseCustomRates", ClampMin = "0.0"))
    float CustomPollenRate = 0.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Pollen Zone",
        meta = (EditCondition = "bUseCustomRates", ClampMin = "0.0"))
    float CustomDecayRate = 0.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Pollen Zone")
    bool bZoneEnabled = true;

    UFUNCTION(BlueprintPure, Category = "Pollen Zone")
    float GetPollenRate() const;

    UFUNCTION(BlueprintPure, Category = "Pollen Zone")
    float GetDecayRate() const;

    UFUNCTION(BlueprintCallable, Category = "Pollen Zone")
    void SetZoneEnabled(bool bEnabled);

    UPROPERTY(BlueprintAssignable, Category = "Pollen Zone|Events")
    FOnPollenZoneEntered OnPollenZoneEntered;

    UPROPERTY(BlueprintAssignable, Category = "Pollen Zone|Events")
    FOnPollenZoneExited OnPollenZoneExited;

protected:
    virtual void BeginPlay() override;

    UFUNCTION()
    void OnZoneBeginOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
        UPrimitiveComponent* OtherComp, int32 OtherBodyIndex,
        bool bFromSweep, const FHitResult& SweepResult);

    UFUNCTION()
    void OnZoneEndOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
        UPrimitiveComponent* OtherComp, int32 OtherBodyIndex);

private:
    TMap<AActor*, class UPollenComponent*> AffectedActors;
};