// Desfase: el "tiempo bala" del prototipo (hito H1).

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "DesfaseComponent.generated.h"

class UCameraComponent;
class UBandaComponent;

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnDesfaseStarted);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnDesfaseEnded);

/**
 * Desfase: ralentiza el mundo y deja al jugador moverse más rápido que él.
 *
 * - Gasta Banda (UBandaComponent del dueño) mientras está activo; se apaga solo si se acaba.
 * - Pide la dilatación al UTimeDilationSubsystem (clave "Desfase"), que aplica la menor de
 *   todas las fuentes y compensa al jugador para que vaya a VelocidadEfectivaJugador.
 * - El gasto y el fundido visual van en tiempo real (sin dilatar).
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

	/** Desactiva el Desfase. */
	UFUNCTION(BlueprintCallable, Category="Desfase")
	void DesactivarDesfase();

	/** Pulsar para activar / pulsar para desactivar. */
	UFUNCTION(BlueprintCallable, Category="Desfase")
	void AlternarDesfase();

	UFUNCTION(BlueprintPure, Category="Desfase")
	bool IsDesfaseActivo() const { return bActivo; }

	UPROPERTY(BlueprintAssignable, Category="Desfase")
	FOnDesfaseStarted OnDesfaseStarted;

	UPROPERTY(BlueprintAssignable, Category="Desfase")
	FOnDesfaseEnded OnDesfaseEnded;

	// --- Banda ---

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

	/** Velocidad efectiva del jugador con el Desfase activo (1 = normal). */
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

	/** Clave con la que el Desfase pide dilatación al gestor de tiempo. */
	static const FName FuenteTiempo;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

private:
	void AplicarPostProceso(float Alpha);

	UPROPERTY(Transient)
	TObjectPtr<UCameraComponent> Camara;

	UPROPERTY(Transient)
	TObjectPtr<UBandaComponent> Banda;

	bool bActivo = false;
	float AlphaVisual = 0.f;
};
