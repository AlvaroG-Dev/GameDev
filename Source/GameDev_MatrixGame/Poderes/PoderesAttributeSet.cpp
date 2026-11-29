// Atributos de los poderes (GAS).

#include "Poderes/PoderesAttributeSet.h"

UPoderesAttributeSet::UPoderesAttributeSet()
{
	InitBanda(100.f);
	InitBandaMax(100.f);
}

void UPoderesAttributeSet::Limitar(const FGameplayAttribute& Attribute, float& NewValue) const
{
	if (Attribute == GetBandaAttribute())
	{
		NewValue = FMath::Clamp(NewValue, 0.f, GetBandaMax());
	}
	else if (Attribute == GetBandaMaxAttribute())
	{
		NewValue = FMath::Max(NewValue, 1.f);
	}
}

void UPoderesAttributeSet::PreAttributeChange(const FGameplayAttribute& Attribute, float& NewValue)
{
	Super::PreAttributeChange(Attribute, NewValue);
	Limitar(Attribute, NewValue);
}

void UPoderesAttributeSet::PreAttributeBaseChange(const FGameplayAttribute& Attribute, float& NewValue) const
{
	Super::PreAttributeBaseChange(Attribute, NewValue);
	Limitar(Attribute, NewValue);
}
