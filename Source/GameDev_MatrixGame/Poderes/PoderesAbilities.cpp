// GameplayAbilities de los poderes.

#include "Poderes/PoderesAbilities.h"
#include "Desfase/DesfaseComponent.h"
#include "Hackeo/HackeoComponent.h"
#include "Movimiento/ParkourComponent.h"
#include "Poderes/BandaComponent.h"
#include "Poderes/CapaCodigoComponent.h"
#include "Poderes/PoderesTags.h"

// --- Base --------------------------------------------------------------------

UPoderAbility::UPoderAbility()
{
	InstancingPolicy = EGameplayAbilityInstancingPolicy::InstancedPerActor;
	NetExecutionPolicy = EGameplayAbilityNetExecutionPolicy::LocalOnly;
}

UBandaComponent* UPoderAbility::GetBanda(const FGameplayAbilityActorInfo* ActorInfo)
{
	return GetComponente<UBandaComponent>(ActorInfo);
}

bool UPoderAbility::CheckCost(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, FGameplayTagContainer* OptionalRelevantTags) const
{
	if (!Super::CheckCost(Handle, ActorInfo, OptionalRelevantTags))
	{
		return false;
	}
	const UBandaComponent* Banda = GetBanda(ActorInfo);
	const float Necesaria = FMath::Max(GetCosteBanda(ActorInfo), GetBandaMinima(ActorInfo));
	return !Banda || Banda->GetBanda() >= Necesaria;
}

void UPoderAbility::ApplyCost(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo) const
{
	Super::ApplyCost(Handle, ActorInfo, ActivationInfo);
	if (UBandaComponent* Banda = GetBanda(ActorInfo))
	{
		Banda->Consumir(GetCosteBanda(ActorInfo));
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

float UGA_Desfase::GetBandaMinima(const FGameplayAbilityActorInfo* ActorInfo) const
{
	const UDesfaseComponent* Comp = GetComponente<UDesfaseComponent>(ActorInfo);
	return Comp ? Comp->BandaMinimaActivar : 0.f;
}

void UGA_Desfase::ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData)
{
	UDesfaseComponent* Comp = GetComponente<UDesfaseComponent>(ActorInfo);
	if (!Comp || !CommitAbility(Handle, ActorInfo, ActivationInfo))
	{
		EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
		return;
	}
	Comp->OnDesfaseEnded.AddUniqueDynamic(this, &UGA_Desfase::AlTerminarComponente);
	Comp->ActivarDesfase();
	if (!Comp->IsDesfaseActivo())
	{
		EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
	}
}

void UGA_Desfase::AlTerminarComponente()
{
	// Se acabó la Banda: termina la habilidad.
	if (IsActive())
	{
		EndAbility(GetCurrentAbilitySpecHandle(), GetCurrentActorInfo(), GetCurrentActivationInfo(), true, false);
	}
}

void UGA_Desfase::EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled)
{
	if (UDesfaseComponent* Comp = GetComponente<UDesfaseComponent>(ActorInfo))
	{
		Comp->OnDesfaseEnded.RemoveDynamic(this, &UGA_Desfase::AlTerminarComponente);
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

float UGA_CapaCodigo::GetBandaMinima(const FGameplayAbilityActorInfo* ActorInfo) const
{
	const UCapaCodigoComponent* Comp = GetComponente<UCapaCodigoComponent>(ActorInfo);
	return Comp ? Comp->BandaMinimaActivar : 0.f;
}

void UGA_CapaCodigo::ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData)
{
	UCapaCodigoComponent* Comp = GetComponente<UCapaCodigoComponent>(ActorInfo);
	if (!Comp || !CommitAbility(Handle, ActorInfo, ActivationInfo))
	{
		EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
		return;
	}
	Comp->OnCapaCodigoEnded.AddUniqueDynamic(this, &UGA_CapaCodigo::AlTerminarComponente);
	Comp->Activar();
	if (!Comp->IsActiva())
	{
		EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
	}
}

void UGA_CapaCodigo::AlTerminarComponente()
{
	if (IsActive())
	{
		EndAbility(GetCurrentAbilitySpecHandle(), GetCurrentActorInfo(), GetCurrentActivationInfo(), true, false);
	}
}

void UGA_CapaCodigo::EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled)
{
	if (UCapaCodigoComponent* Comp = GetComponente<UCapaCodigoComponent>(ActorInfo))
	{
		Comp->OnCapaCodigoEnded.RemoveDynamic(this, &UGA_CapaCodigo::AlTerminarComponente);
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

float UGA_SaltoFallo::GetCosteBanda(const FGameplayAbilityActorInfo* ActorInfo) const
{
	const UParkourComponent* Comp = GetComponente<UParkourComponent>(ActorInfo);
	return Comp ? Comp->CosteSaltoFallo : 0.f;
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

float UGA_Hackeo::GetCosteBanda(const FGameplayAbilityActorInfo* ActorInfo) const
{
	const UHackeoComponent* Comp = GetComponente<UHackeoComponent>(ActorInfo);
	return Comp ? Comp->GetCostePendiente() : 0.f;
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
