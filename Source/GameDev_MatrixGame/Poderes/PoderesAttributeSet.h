// Atributos de los poderes (GAS).

#pragma once

#include "CoreMinimal.h"
#include "AttributeSet.h"
#include "AbilitySystemComponent.h"
#include "PoderesAttributeSet.generated.h"

#define PODERES_ATTRIBUTE_ACCESSORS(ClassName, PropertyName) \
	GAMEPLAYATTRIBUTE_PROPERTY_GETTER(ClassName, PropertyName) \
	GAMEPLAYATTRIBUTE_VALUE_GETTER(PropertyName) \
	GAMEPLAYATTRIBUTE_VALUE_SETTER(PropertyName) \
	GAMEPLAYATTRIBUTE_VALUE_INITTER(PropertyName)

/**
 * Banda y BandaMax. La Banda se limita siempre a [0, BandaMax].
 */
UCLASS()
class UPoderesAttributeSet : public UAttributeSet
{
	GENERATED_BODY()

public:
	UPoderesAttributeSet();

	UPROPERTY(BlueprintReadOnly, Category="Banda")
	FGameplayAttributeData Banda;
	PODERES_ATTRIBUTE_ACCESSORS(UPoderesAttributeSet, Banda)

	UPROPERTY(BlueprintReadOnly, Category="Banda")
	FGameplayAttributeData BandaMax;
	PODERES_ATTRIBUTE_ACCESSORS(UPoderesAttributeSet, BandaMax)

	virtual void PreAttributeChange(const FGameplayAttribute& Attribute, float& NewValue) override;
	virtual void PreAttributeBaseChange(const FGameplayAttribute& Attribute, float& NewValue) const override;

private:
	void Limitar(const FGameplayAttribute& Attribute, float& NewValue) const;
};
