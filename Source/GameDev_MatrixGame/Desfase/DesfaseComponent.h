// Desfase: el "tiempo bala" del prototipo (hito H1).

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Engine/Scene.h"
#include "DesfaseComponent.generated.h"

class UCameraComponent;

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnDesfaseStarted);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnDesfaseEnded);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnBandaChanged, float, Banda, float, BandaMax);

/**
 * Desfase: ralentiza el mundo y deja al jugador moverse más rápido que él.
 *
 * - Gasta el recurso "Banda" mientras está activo y lo recarga cuando no lo está.
 * - Usa la dilatación global del tiempo para el mundo y CustomTimeDilation del dueño
 *   para compensar al jugador (velocidad efectiva = DilatacionMundo * CustomTimeDilation).
 * - Banda y fundido visual se calculan en tiempo real (sin dilatar).
 *
 * TODO(H2): este componente es deliberadamente sencillo para el H1. Cuando llegue el hackeo
 * en el H2 se migrará al Gameplay Ability System: el Desfase pasará a ser una GameplayAbility,
 * la Banda un atributo de un AttributeSet (con su regeneración como GameplayEffect) y el estado
 * activo una GameplayTag, para que el hackeo y el Desfase compartan coste, bloqueos y cooldowns.
 */
UCLASS(ClassGroup=(Gameplay), meta=(BlueprintSpawnableComponent))
class UDesfaseComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UDesfaseComponent();

	/** Activa el Desfase si hay Banda suficiente. */
	UFUNCTION(BlueprintCallable, Category="Desfase")
	void ActivarDesfase();

	/** Desactiva el Desfase y devuelve el tiempo a la normalidad. */
	UFUNCTION(BlueprintCallable, Category="Desfase")
	void DesactivarDesfase();

	/** Pulsar para activar / pulsar para desactivar. */
	UFUNCTION(BlueprintCallable, Category="Desfase")
	void AlternarDesfase();

	UFUNCTION(BlueprintPure, Category="Desfase")
	bool IsDesfaseActivo() const { return bActivo; }

	UFUNCTION(BlueprintPure, Category="Desfase")
	float GetBanda() const { return Banda; }

	UFUNCTION(BlueprintPure, Category="Desfase")
	float GetBandaMax() const { return BandaMax; }

	/** Banda / BandaMax, entre 0 y 1. */
	UFUNCTION(BlueprintPure, Category="Desfase")
	float GetBandaPorcentaje() const { return BandaMax > 0.f ? Banda / BandaMax : 0.f; }

	UPROPERTY(BlueprintAssignable, Category="Desfase")
	FOnDesfaseStarted OnDesfaseStarted;

	UPROPERTY(BlueprintAssignable, Category="Desfase")
	FOnDesfaseEnded OnDesfaseEnded;

	UPROPERTY(BlueprintAssignable, Category="Desfase")
	FOnBandaChanged OnBandaChanged;

	// --- Banda ---

	/** Banda máxima. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Desfase|Banda", meta=(ClampMin="1"))
	float BandaMax = 100.f;

	/** Banda que se recarga por segundo (tiempo real) cuando el Desfase no está activo. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Desfase|Banda", meta=(ClampMin="0"))
	float RecargaPorSegundo = 8.f;

	/** Segundos (tiempo real) de espera tras desactivar antes de empezar a recargar. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Desfase|Banda", meta=(ClampMin="0"))
	float EsperaRecarga = 1.f;

	/** Banda que se gasta por segundo (tiempo real) con el Desfase activo. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Desfase|Banda", meta=(ClampMin="0"))
	float GastoPorSegundo = 20.f;

	/** Banda mínima para poder activarlo. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Desfase|Banda", meta=(ClampMin="0"))
	float BandaMinimaActivar = 5.f;

	// --- Tiempo ---

	/** Dilatación global del mundo con el Desfase activo. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Desfase|Tiempo", meta=(ClampMin="0.01", ClampMax="1"))
	float DilatacionMundo = 0.2f;

	/** Velocidad efectiva del jugador con el Desfase activo (1 = normal). CustomTimeDilation = esto / DilatacionMundo. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Desfase|Tiempo", meta=(ClampMin="0.01", ClampMax="1"))
	float VelocidadEfectivaJugador = 0.6f;

	// --- Efecto visual ---

	/** Segundos (tiempo real) del fundido del post-proceso. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Desfase|Visual", meta=(ClampMin="0"))
	float DuracionFundido = 0.15f;

	/** Saturación con el Desfase activo (1 = normal). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Desfase|Visual", meta=(ClampMin="0", ClampMax="2"))
	float Saturacion = 0.35f;

	/** Intensidad de la aberración cromática con el Desfase activo. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Desfase|Visual", meta=(ClampMin="0", ClampMax="5"))
	float AberracionCromatica = 2.f;

	/** Viñeta con el Desfase activo (la de por defecto del motor es 0.4). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Desfase|Visual", meta=(ClampMin="0", ClampMax="1"))
	float VinetaDesfase = 0.7f;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

private:
	void AplicarDilatacion(bool bDesfase);
	void AplicarPostProceso(float Alpha);
	void SetBanda(float NuevaBanda);

	UPROPERTY(Transient)
	TObjectPtr<UCameraComponent> Camara;

	float Banda = 100.f;
	bool bActivo = false;
	float TiempoDesdeDesactivar = 0.f;
	float AlphaVisual = 0.f;
};
