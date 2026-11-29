// GameplayAbilities de los poderes: Desfase, capa Código, salto de fallo y hackeo.

#pragma once

#include "CoreMinimal.h"
#include "Abilities/GameplayAbility.h"
#include "PoderesAbilities.generated.h"

class UBandaComponent;

/**
 * Base de los poderes: el coste se paga en Banda (atributo de UPoderesAttributeSet)
 * a través del UBandaComponent del avatar.
 */
UCLASS(Abstract)
class UPoderAbility : public UGameplayAbility
{
	GENERATED_BODY()

public:
	UPoderAbility();

	virtual bool CheckCost(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, FGameplayTagContainer* OptionalRelevantTags = nullptr) const override;
	virtual void ApplyCost(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo) const override;

protected:
	/** Banda que se paga al activar. */
	virtual float GetCosteBanda(const FGameplayAbilityActorInfo* ActorInfo) const { return 0.f; }

	/** Banda mínima necesaria para activar (aunque no se pague). */
	virtual float GetBandaMinima(const FGameplayAbilityActorInfo* ActorInfo) const { return 0.f; }

	static UBandaComponent* GetBanda(const FGameplayAbilityActorInfo* ActorInfo);

	template<class T>
	static T* GetComponente(const FGameplayAbilityActorInfo* ActorInfo)
	{
		AActor* Avatar = ActorInfo ? ActorInfo->AvatarActor.Get() : nullptr;
		return Avatar ? Avatar->FindComponentByClass<T>() : nullptr;
	}
};

/**
 * Desfase: activa el UDesfaseComponent mientras la habilidad está activa.
 * Cancela la capa Código (son excluyentes) y concede Estado.EnDesfase.
 */
UCLASS()
class UGA_Desfase : public UPoderAbility
{
	GENERATED_BODY()

public:
	UGA_Desfase();

	virtual void ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData) override;
	virtual void EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled) override;

protected:
	virtual float GetBandaMinima(const FGameplayAbilityActorInfo* ActorInfo) const override;

	UFUNCTION()
	void AlTerminarComponente();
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

protected:
	virtual float GetBandaMinima(const FGameplayAbilityActorInfo* ActorInfo) const override;

	UFUNCTION()
	void AlTerminarComponente();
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
	virtual float GetCosteBanda(const FGameplayAbilityActorInfo* ActorInfo) const override;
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
	virtual float GetCosteBanda(const FGameplayAbilityActorInfo* ActorInfo) const override;
};
