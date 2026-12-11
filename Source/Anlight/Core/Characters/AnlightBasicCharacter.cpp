// Fill out your copyright notice in the Description page of Project Settings.


#include "Core/Characters/AnlightBasicCharacter.h"

// Sets default values
AAnlightBasicCharacter::AAnlightBasicCharacter()
{
 	// Set this character to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
	PrimaryActorTick.bCanEverTick = true;

	// Health Component
	// Здоровье
	HealthComponent = CreateDefaultSubobject<UHealthComponent>(TEXT("HealthComponent"));

}

// Called when the game starts or when spawned
void AAnlightBasicCharacter::BeginPlay()
{
	Super::BeginPlay();
	
}

// Called every frame
void AAnlightBasicCharacter::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

}

// Called to bind functionality to input
void AAnlightBasicCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);

}




