// Atributos de los poderes (GAS).

#include "Poderes/PoderesAttributeSet.h"
#include "Poderes/PoderesTags.h"

UPoderesAttributeSet::UPoderesAttributeSet()
{
	InitRuido(0.f);
	InitRuidoMax(100.f);
}

void UPoderesAttributeSet::Limitar(const FGameplayAttribute& Attribute, float& NewValue) const
{
	if (Attribute == GetRuidoAttribute())
	{
		NewValue = FMath::Clamp(NewValue, 0.f, GetRuidoMax());
	}
	else if (Attribute == GetRuidoMaxAttribute())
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

UGE_Ruido::UGE_Ruido()
{
	DurationPolicy = EGameplayEffectDurationType::Instant;

	FSetByCallerFloat PorLlamada;
	PorLlamada.DataTag = PoderesTags::Dato_Ruido;

	FGameplayModifierInfo Mod;
	Mod.Attribute = UPoderesAttributeSet::GetRuidoAttribute();
	Mod.ModifierOp = EGameplayModOp::Additive;
	Mod.ModifierMagnitude = FGameplayEffectModifierMagnitude(PorLlamada);
	Modifiers.Add(Mod);
}
