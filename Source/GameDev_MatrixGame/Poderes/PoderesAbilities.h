// GameplayAbilities de los poderes: Desfase, capa Código, salto de fallo y hackeo.

#pragma once

#include "CoreMinimal.h"
#include "Abilities/GameplayAbility.h"
#include "PoderesAbilities.generated.h"

/**
 * Base de los poderes. Usar un poder no gasta energía: su "coste" es Ruido, que se suma con el
 * GameplayEffect UGE_Ruido. Todas se bloquean con Estado.Sobrecarga.
 */
UCLASS(Abstract)
class UPoderAbility : public UGameplayAbility
{
	GENERATED_BODY()

public:
	UPoderAbility();

	virtual void ApplyCost(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo) const override;

protected:
	/** Ruido que suma al activarse. */
	virtual float GetRuido(const FGameplayAbilityActorInfo* ActorInfo) const { return 0.f; }

	template<class T>
	static T* GetComponente(const FGameplayAbilityActorInfo* ActorInfo)
	{
		AActor* Avatar = ActorInfo ? ActorInfo->AvatarActor.Get() : nullptr;
		return Avatar ? Avatar->FindComponentByClass<T>() : nullptr;
	}
};

/**
 * Desfase: activa el UDesfaseComponent mientras la habilidad está activa (el Ruido continuo lo
 * genera el componente). Cancela la capa Código (son excluyentes) y concede Estado.EnDesfase.
 */
UCLASS()
class UGA_Desfase : public UPoderAbility
{
	GENERATED_BODY()

public:
	UGA_Desfase();

	virtual void ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData) override;
	virtual void EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled) override;
};

/**
 * Capa Código: activa el UCapaCodigoComponent mientras la habilidad está activa.
 * Cancela el Desfase (son excluyentes) y concede Estado.EnCapa.
 */
UCLASS()
class UGA_CapaCodigo : public UPoderAbility
{
	GENERATED_BODY()

public:
	UGA_CapaCodigo();

	virtual void ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData) override;
	virtual void EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled) override;
};

/** Salto de fallo: habilidad instantánea; el movimiento lo hace UParkourComponent. */
UCLASS()
class UGA_SaltoFallo : public UPoderAbility
{
	GENERATED_BODY()

public:
	UGA_SaltoFallo();

	virtual void ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData) override;

protected:
	virtual float GetRuido(const FGameplayAbilityActorInfo* ActorInfo) const override;
};

/**
 * Hackeo: ejecuta la acción que el UHackeoComponent tiene pendiente sobre el objeto apuntado.
 * Solo se puede activar dentro de la capa Código (requiere Estado.EnCapa).
 */
UCLASS()
class UGA_Hackeo : public UPoderAbility
{
	GENERATED_BODY()

public:
	UGA_Hackeo();

	virtual void ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData) override;

protected:
	virtual float GetRuido(const FGameplayAbilityActorInfo* ActorInfo) const override;
};
