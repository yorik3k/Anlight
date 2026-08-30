#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "FractionTypes.h"
#include "FractionComponent.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnFractionChanged, EFraction, NewFraction, FFractionInfo, FractionInfo);

UCLASS(ClassGroup = (Custom), meta = (BlueprintSpawnableComponent))
class ANLIGHT_API UFractionComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UFractionComponent();

	// Текущая фракция
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Fraction")
	EFraction CurrentFraction = EFraction::None;
	// Информация о текущей фракции
	UPROPERTY(BlueprintReadOnly, Category = "Fraction")
	FFractionInfo CurrentFractionInfo;
	// Имя персонажа
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Fraction | Character")
	FText CharacterName = FText::FromString(TEXT("Гектор"));

	// Событие смены фракции
	UPROPERTY(BlueprintAssignable, Category = "Fraction|Events")
	FOnFractionChanged OnFractionChanged;

	//
	// МЕТОДЫ public
	// 
	// Установить фракцию
	UFUNCTION(BlueprintCallable, Category = "Fraction")
	void SetFraction(EFraction NewFraction);
	// Получить информацию о фракции
	UFUNCTION(BlueprintCallable, Category = "Fraction")
	FFractionInfo  GetFractionInfo() const { return CurrentFractionInfo; }
	// Получить Имя персонажа
	UFUNCTION(BlueprintCallable, Category = "Fraction | Character")
	void SetCharacterName(const FText& NewName) { CharacterName = NewName; }
	UFUNCTION(BlueprintPure, Category = "Fraction | Character")
	FText GetCharacterName() const { return CharacterName; }
	// Рандомное имя для ботов
	UFUNCTION(BlueprintCallable, Category = "Fraction | Character")
	void RandomCharacterName();
	// Получить Имя персонажа
	

public:
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, 
		FActorComponentTickFunction* ThisTickFunction) override;

protected:
	virtual void BeginPlay() override;

private:
	TArray<FString> BotNames =
	{
		TEXT("Леха Седой"),
		TEXT("Максон Бурый"),
		TEXT("Даня Мусорщик"),
		TEXT("Саня Мономах")
	};

};