// GameplayAbilities de los poderes.

#include "Poderes/PoderesAbilities.h"
#include "AbilitySystemComponent.h"
#include "Desfase/DesfaseComponent.h"
#include "Hackeo/HackeoComponent.h"
#include "Movimiento/ParkourComponent.h"
#include "Poderes/CapaCodigoComponent.h"
#include "Poderes/PoderesAttributeSet.h"
#include "Poderes/PoderesTags.h"

// --- Base --------------------------------------------------------------------

UPoderAbility::UPoderAbility()
{
	InstancingPolicy = EGameplayAbilityInstancingPolicy::InstancedPerActor;
	NetExecutionPolicy = EGameplayAbilityNetExecutionPolicy::LocalOnly;
	ActivationBlockedTags.AddTag(PoderesTags::Estado_Sobrecarga);
}

void UPoderAbility::ApplyCost(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo) const
{
	Super::ApplyCost(Handle, ActorInfo, ActivationInfo);

	const float Cantidad = GetRuido(ActorInfo);
	if (Cantidad > 0.f)
	{
		// El "coste" es un GameplayEffect que suma Ruido.
		FGameplayEffectSpecHandle Spec = MakeOutgoingGameplayEffectSpec(Handle, ActorInfo, ActivationInfo, UGE_Ruido::StaticClass(), 1.f);
		if (Spec.IsValid())
		{
			Spec.Data->SetSetByCallerMagnitude(PoderesTags::Dato_Ruido, Cantidad);
			ApplyGameplayEffectSpecToOwner(Handle, ActorInfo, ActivationInfo, Spec);
		}
	}
}

// --- Desfase -----------------------------------------------------------------

UGA_Desfase::UGA_Desfase()
{
	SetAssetTags(FGameplayTagContainer(PoderesTags::Poder_Desfase));
	ActivationOwnedTags.AddTag(PoderesTags::Estado_EnDesfase);
	// Excluyente con la capa Código: activar el Desfase la cancela.
	CancelAbilitiesWithTag.AddTag(PoderesTags::Poder_CapaCodigo);
}

void UGA_Desfase::ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData)
{
	UDesfaseComponent* Comp = GetComponente<UDesfaseComponent>(ActorInfo);
	if (!Comp || !CommitAbility(Handle, ActorInfo, ActivationInfo))
	{
		EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
		return;
	}
	Comp->ActivarDesfase();
}

void UGA_Desfase::EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled)
{
	if (UDesfaseComponent* Comp = GetComponente<UDesfaseComponent>(ActorInfo))
	{
		Comp->DesactivarDesfase();
	}
	Super::EndAbility(Handle, ActorInfo, ActivationInfo, bReplicateEndAbility, bWasCancelled);
}

// --- Capa Código -------------------------------------------------------------

UGA_CapaCodigo::UGA_CapaCodigo()
{
	SetAssetTags(FGameplayTagContainer(PoderesTags::Poder_CapaCodigo));
	ActivationOwnedTags.AddTag(PoderesTags::Estado_EnCapa);
	// Excluyente con el Desfase: entrar en la capa lo cancela.
	CancelAbilitiesWithTag.AddTag(PoderesTags::Poder_Desfase);
}

void UGA_CapaCodigo::ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData)
{
	UCapaCodigoComponent* Comp = GetComponente<UCapaCodigoComponent>(ActorInfo);
	if (!Comp || !CommitAbility(Handle, ActorInfo, ActivationInfo))
	{
		EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
		return;
	}
	Comp->Activar();
}

void UGA_CapaCodigo::EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled)
{
	if (UCapaCodigoComponent* Comp = GetComponente<UCapaCodigoComponent>(ActorInfo))
	{
		Comp->Desactivar();
	}
	if (UHackeoComponent* Hackeo = GetComponente<UHackeoComponent>(ActorInfo))
	{
		Hackeo->CerrarRueda(false);
	}
	Super::EndAbility(Handle, ActorInfo, ActivationInfo, bReplicateEndAbility, bWasCancelled);
}

// --- Salto de fallo ----------------------------------------------------------

UGA_SaltoFallo::UGA_SaltoFallo()
{
	SetAssetTags(FGameplayTagContainer(PoderesTags::Poder_SaltoFallo));
}

float UGA_SaltoFallo::GetRuido(const FGameplayAbilityActorInfo* ActorInfo) const
{
	const UParkourComponent* Comp = GetComponente<UParkourComponent>(ActorInfo);
	return Comp ? Comp->RuidoSaltoFallo : 0.f;
}

void UGA_SaltoFallo::ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData)
{
	UParkourComponent* Comp = GetComponente<UParkourComponent>(ActorInfo);
	if (Comp && CommitAbility(Handle, ActorInfo, ActivationInfo))
	{
		Comp->EjecutarSaltoFallo();
	}
	EndAbility(Handle, ActorInfo, ActivationInfo, true, false);
}

// --- Hackeo ------------------------------------------------------------------

UGA_Hackeo::UGA_Hackeo()
{
	SetAssetTags(FGameplayTagContainer(PoderesTags::Poder_Hackeo));
	// Solo dentro de la capa Código.
	ActivationRequiredTags.AddTag(PoderesTags::Estado_EnCapa);
}

float UGA_Hackeo::GetRuido(const FGameplayAbilityActorInfo* ActorInfo) const
{
	const UHackeoComponent* Comp = GetComponente<UHackeoComponent>(ActorInfo);
	return Comp ? Comp->GetRuidoPendiente() : 0.f;
}

void UGA_Hackeo::ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData)
{
	UHackeoComponent* Comp = GetComponente<UHackeoComponent>(ActorInfo);
	if (Comp && Comp->TieneAccionPendiente() && CommitAbility(Handle, ActorInfo, ActivationInfo))
	{
		Comp->EjecutarAccionPendiente();
	}
	EndAbility(Handle, ActorInfo, ActivationInfo, true, false);
}
