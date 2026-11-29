// Atributos de los poderes (GAS).

#pragma once

#include "CoreMinimal.h"
#include "AttributeSet.h"
#include "AbilitySystemComponent.h"
#include "GameplayEffect.h"
#include "PoderesAttributeSet.generated.h"

#define PODERES_ATTRIBUTE_ACCESSORS(ClassName, PropertyName) \
	GAMEPLAYATTRIBUTE_PROPERTY_GETTER(ClassName, PropertyName) \
	GAMEPLAYATTRIBUTE_VALUE_GETTER(PropertyName) \
	GAMEPLAYATTRIBUTE_VALUE_SETTER(PropertyName) \
	GAMEPLAYATTRIBUTE_VALUE_INITTER(PropertyName)

/**
 * Ruido (0..RuidoMax): lo genera usar poderes y hackear; baja solo con el tiempo.
 * Al llegar al máximo hay sobrecarga (ver URuidoComponent).
 */
UCLASS()
class UPoderesAttributeSet : public UAttributeSet
{
	GENERATED_BODY()

public:
	UPoderesAttributeSet();

	UPROPERTY(BlueprintReadOnly, Category="Ruido")
	FGameplayAttributeData Ruido;
	PODERES_ATTRIBUTE_ACCESSORS(UPoderesAttributeSet, Ruido)

	UPROPERTY(BlueprintReadOnly, Category="Ruido")
	FGameplayAttributeData RuidoMax;
	PODERES_ATTRIBUTE_ACCESSORS(UPoderesAttributeSet, RuidoMax)

	virtual void PreAttributeChange(const FGameplayAttribute& Attribute, float& NewValue) override;
	virtual void PreAttributeBaseChange(const FGameplayAttribute& Attribute, float& NewValue) const override;

private:
	void Limitar(const FGameplayAttribute& Attribute, float& NewValue) const;
};

/**
 * GameplayEffect instantáneo que suma Ruido. La cantidad va por SetByCaller (Dato.Ruido).
 * Es el "coste" de las habilidades.
 */
UCLASS()
class UGE_Ruido : public UGameplayEffect
{
	GENERATED_BODY()

public:
	UGE_Ruido();
};
