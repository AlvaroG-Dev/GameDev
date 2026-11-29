// Movimiento del H1: salto de fallo (salto amplificado en el aire) y escalada de bordes.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "ParkourComponent.generated.h"

class ACharacter;
class UBandaComponent;
class UCapaCodigoComponent;

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnSaltoFallo);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnEscaladaIniciada);

/**
 * Parkour básico para el personaje:
 *
 * - Salto de fallo: en el aire, al pulsar salto otra vez, impulso vertical + gravedad baja
 *   durante un momento, gastando Banda. Una vez por salto (se recupera al aterrizar).
 * - Escalada de bordes: si hay un borde delante a una altura alcanzable, la cápsula sube
 *   hasta él interpolada (sin animación). Se intenta al pulsar salto y automáticamente
 *   al caer contra un borde mientras se empuja hacia delante.
 *
 * Inspirado en la variante Platforming de la plantilla (coyote time, multisalto), que vive en
 * otra clase de personaje; aquí se reimplementa como componente para el personaje principal.
 *
 * Los tiempos van en el tiempo del jugador (con su CustomTimeDilation aplicado).
 */
UCLASS(ClassGroup=(Gameplay), meta=(BlueprintSpawnableComponent))
class UParkourComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UParkourComponent();

	/**
	 * Llamar al pulsar salto. Devuelve true si el componente ha gestionado la pulsación
	 * (escalada o salto de fallo); si devuelve false el personaje hace su salto normal.
	 */
	bool AlPulsarSalto();

	/** Llamar desde ACharacter::Landed. */
	void AlAterrizar();

	/** Llamar desde ACharacter::OnMovementModeChanged. */
	void AlCambiarModoMovimiento();

	UFUNCTION(BlueprintPure, Category="Parkour")
	bool EstaEscalando() const { return bEscalando; }

	/** Hace el salto de fallo (impulso, gravedad baja y glitch). Lo llama UGA_SaltoFallo tras pagar la Banda. */
	void EjecutarSaltoFallo();

	UPROPERTY(BlueprintAssignable, Category="Parkour")
	FOnSaltoFallo OnSaltoFallo;

	UPROPERTY(BlueprintAssignable, Category="Parkour")
	FOnEscaladaIniciada OnEscaladaIniciada;

	// --- Salto de fallo ---

	/** Velocidad vertical del salto de fallo (cm/s). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Parkour|Salto de fallo", meta=(ClampMin="0", Units="cm/s"))
	float ImpulsoSaltoFallo = 900.f;

	/** Multiplicador de gravedad durante el salto de fallo. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Parkour|Salto de fallo", meta=(ClampMin="0", ClampMax="1"))
	float GravedadSaltoFallo = 0.3f;

	/** Duración de la gravedad baja (s, tiempo del jugador). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Parkour|Salto de fallo", meta=(ClampMin="0", Units="s"))
	float DuracionGravedadBaja = 0.4f;

	/** Banda que cuesta. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Parkour|Salto de fallo", meta=(ClampMin="0"))
	float CosteSaltoFallo = 15.f;

	/** Saltos de fallo permitidos por salto (se recuperan al aterrizar). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Parkour|Salto de fallo", meta=(ClampMin="0"))
	int32 SaltosFalloPorSalto = 1;

	/** Duración del glitch visual al hacer el salto de fallo (s). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Parkour|Salto de fallo", meta=(ClampMin="0", Units="s"))
	float DuracionGlitchSalto = 0.15f;

	// --- Coyote time (como en la variante Platforming) ---

	/** Tiempo tras empezar a caer en el que aún se permite el salto normal (s). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Parkour|Coyote", meta=(ClampMin="0", Units="s"))
	float CoyoteTime = 0.16f;

	// --- Escalada ---

	/** Altura máxima de borde que se puede escalar, medida desde los pies (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Parkour|Escalada", meta=(ClampMin="0", Units="cm"))
	float AlturaMaxEscalada = 220.f;

	/** Altura mínima del borde para escalar (por debajo se salta o se sube andando) (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Parkour|Escalada", meta=(ClampMin="0", Units="cm"))
	float AlturaMinEscalada = 60.f;

	/** Distancia hacia delante para buscar la pared (cm, desde el borde de la cápsula). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Parkour|Escalada", meta=(ClampMin="0", Units="cm"))
	float DistanciaDeteccion = 60.f;

	/** Cuánto se mete la cápsula sobre el borde al terminar (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Parkour|Escalada", meta=(ClampMin="0", Units="cm"))
	float AvanceSobreBorde = 50.f;

	/** Duración de la subida (s, tiempo del jugador). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Parkour|Escalada", meta=(ClampMin="0.05", Units="s"))
	float DuracionEscalada = 0.35f;

	/** Escalar automáticamente al caer contra un borde empujando hacia delante. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Parkour|Escalada")
	bool bEscaladaAutomaticaEnElAire = true;

	/** Dibuja las trazas de detección. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Parkour|Debug")
	bool bDebug = false;

protected:
	virtual void BeginPlay() override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

private:
	bool IntentarEscalada();
	bool BuscarBorde(FVector& OutDestino) const;
	bool IntentarSaltoFallo();

	UPROPERTY(Transient)
	TObjectPtr<ACharacter> Personaje;

	UPROPERTY(Transient)
	TObjectPtr<UBandaComponent> Banda;

	UPROPERTY(Transient)
	TObjectPtr<UCapaCodigoComponent> CapaCodigo;

	float GravedadOriginal = 1.f;
	float GravedadBajaRestante = 0.f;
	int32 SaltosFalloUsados = 0;
	float TiempoCayendo = 0.f;
	bool bCayendoSinSaltar = false;

	bool bEscalando = false;
	float TiempoEscalada = 0.f;
	FVector InicioEscalada = FVector::ZeroVector;
	FVector DestinoEscalada = FVector::ZeroVector;
};
