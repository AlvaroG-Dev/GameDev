// Desfase: el "tiempo bala" del prototipo (hito H1).

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "DesfaseComponent.generated.h"

class UCameraComponent;
class URuidoComponent;

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnDesfaseStarted);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnDesfaseEnded);

/**
 * Desfase: ralentiza el mundo y deja al jugador moverse más rápido que él.
 *
 * - Genera Ruido (URuidoComponent del dueño) mientras está activo; la sobrecarga lo apaga.
 * - Pide la dilatación al UTimeDilationSubsystem (clave "Desfase"), que aplica la menor de
 *   todas las fuentes y compensa al jugador para que vaya a VelocidadEfectivaJugador.
 * - El Ruido y el fundido visual van en tiempo real (sin dilatar).
 *
 * Lo activa y desactiva la habilidad UGA_Desfase (GAS), que se encarga de la exclusión con la
 * capa Código mediante GameplayTags; este componente aplica el efecto y los valores ajustables.
 */
UCLASS(ClassGroup=(Gameplay), meta=(BlueprintSpawnableComponent))
class UDesfaseComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UDesfaseComponent();

	/** Activa el Desfase. */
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

	// --- Ruido ---

	/** Ruido que genera por segundo (tiempo real) con el Desfase activo. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Desfase|Ruido", meta=(ClampMin="0"))
	float RuidoPorSegundo = 12.f;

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
	TObjectPtr<URuidoComponent> Ruido;

	bool bActivo = false;
	float AlphaVisual = 0.f;
};
