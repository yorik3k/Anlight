// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Components/Radiation/RadiationComponent.h"
#include "Components/SphereComponent.h"
#include "RadiationZone.generated.h"


UENUM(BlueprintType)
enum class ERadiationZoneLevel : uint8
{
	Level1 UMETA(DisplayName = "Level 1 - 2 u/ps"),
	Level2 UMETA(DisplayName = "Level 2 - 7 u/ps"),
	Level3 UMETA(DisplayName = "Level 3 - 11 u/ps"),
	LevelCustom UMETA(DisplayName = "Custom zone")
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnZoneEntered, ERadiationZoneLevel, ZoneLevel, float, RadiationRate);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnZoneExited);

UCLASS()
class ANLIGHT_API ARadiationZone : public AActor
{
	GENERATED_BODY()
	
public:	
	// Sets default values for this actor's properties
	ARadiationZone();

	

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	class USphereComponent* ZoneSphere;

	UPROPERTY(EditAnywhere,BlueprintReadWrite,Category = "Radiation Zone")
	ERadiationZoneLevel ZoneLevel = ERadiationZoneLevel::Level1;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Radiation Zone")
	bool bUseCustomRate = false;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Radiation Zone",
		meta = (ClampMin = "0.0", EditCondition = "bUseCustomRate"))
	float CustomRadiationRate = 0.0f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Radiation Zone")
	bool bZoneEnabled = true;
	

	UFUNCTION(BlueprintPure,Category = "Radiation Zone")
	float GetRadiationRate() const;

	UFUNCTION(BlueprintCallable, Category = "Radiation Zone")
	void SetZoneEnabled(bool bEnabled);

protected:
	// Called when the game starts or when spawned
	virtual void BeginPlay() override;

	UFUNCTION()
	void OnZoneBeginOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
		UPrimitiveComponent* OtherComp, int32 OtherBodyIndex,
		bool bFromSweep, const FHitResult& SweepResult);
	UFUNCTION()
	void OnZoneEndOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
		UPrimitiveComponent* OtherComp, int32 OtherBodyIndex);

public:	
	// Called every frame
	virtual void Tick(float DeltaTime) override;

	// вход в зону
	UPROPERTY(BlueprintAssignable, Category = "Radiation Zone|Events")
	FOnZoneEntered OnZoneEntered;
	// выход в зону
	UPROPERTY(BlueprintAssignable, Category = "Radiation Zone|Events")
	FOnZoneExited OnZoneExited;

#if WITH_EDITOR
	virtual void PostEditChangeChainProperty(FPropertyChangedChainEvent& PropertyChangedEvent) override;
#endif

private:

	TMap<AActor*, class URadiationComponent*> AffectedActors;
	void UpdateZoneColor();
};
