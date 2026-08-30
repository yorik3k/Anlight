#include "Components/Fractions/FractionComponent.h"

void UFractionComponent::SetFraction(EFraction NewFraction)
{
	CurrentFraction = NewFraction;

	switch (NewFraction)
	{
	case EFraction::SCF:
		CurrentFractionInfo.DisplayName = FText::FromString(TEXT("Силы Особого Контроля"));
		CurrentFractionInfo.Icon = LoadObject<UTexture2D>(nullptr,
			TEXT("/Game/AnlightContent/UI/Sprites/FractionsIco/T_Inventory_FactionSCF.T_Inventory_FactionSCF"));
		break;
	case EFraction::Illegals:
		CurrentFractionInfo.DisplayName = FText::FromString(TEXT("Нелегалы"));
		CurrentFractionInfo.Icon = LoadObject<UTexture2D>(nullptr,
			TEXT("/Game/AnlightContent/UI/Sprites/FractionsIco/stalkers0_256x256.stalkers0_256x256"));
		break;
	default:
		CurrentFractionInfo.DisplayName = FText::FromString(TEXT("Неизвестные"));
		CurrentFractionInfo.Icon = nullptr;
		break;
	}
	OnFractionChanged.Broadcast(CurrentFraction, CurrentFractionInfo);
}

void UFractionComponent::RandomCharacterName()
{
	if (BotNames.Num() > 0)
	{
		int32 RandomIndex = FMath::RandRange(0, BotNames.Num() - 1);
		CharacterName = FText::FromString(BotNames[RandomIndex]);
	}
}


UFractionComponent::UFractionComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}
void UFractionComponent::BeginPlay()
{
	Super::BeginPlay();
	// Применение выбранной в редакторе фракции
	SetFraction(CurrentFraction);

}

void UFractionComponent::TickComponent(float DeltaTime, ELevelTick TickType,
	FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
}