// Lado del jugador del hackeo: apuntado, rueda radial y ejecución de acciones.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "HackeoComponent.generated.h"

class UHackeableComponent;
class UCapaCodigoComponent;

/**
 * Hackeo del jugador.
 *
 * - Dentro de la capa Código traza desde la cámara (hasta DistanciaMaxima) y resalta el
 *   objeto hackeable apuntado.
 * - Mantener el botón de hackeo abre la rueda radial; el ratón o el stick eligen la acción
 *   por dirección y al soltar se confirma (UGA_Hackeo suma el Ruido y la ejecuta).
 */
UCLASS(ClassGroup=(Gameplay), meta=(BlueprintSpawnableComponent))
class UHackeoComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UHackeoComponent();

	/** Abre la rueda si hay un objeto apuntado dentro de la capa Código. */
	void AbrirRueda();

	/** Cierra la rueda; si bConfirmar y hay una acción elegida, la ejecuta. */
	void CerrarRueda(bool bConfirmar);

	/** Entrada de dirección (ratón o stick) mientras la rueda está abierta. */
	void AcumularDireccion(float X, float Y);

	UFUNCTION(BlueprintPure, Category="Hackeo")
	bool IsRuedaAbierta() const { return bRuedaAbierta; }

	UFUNCTION(BlueprintPure, Category="Hackeo")
	UHackeableComponent* GetObjetivo() const { return Objetivo.Get(); }

	/** Índice de la acción elegida en la rueda (-1 si ninguna). */
	UFUNCTION(BlueprintPure, Category="Hackeo")
	int32 GetSeleccion() const { return Seleccion; }

	/** Ángulo en pantalla (grados, 0 = derecha, 90 = arriba) de la acción I de la rueda. */
	static float GetAnguloAccion(int32 I);

	/** Número de acciones que caben en la rueda. */
	static constexpr int32 AccionesRueda = 3;

	/** Ejecuta directamente una acción sobre un hackeable (sin rueda; para depuración). */
	void ForzarAccion(UHackeableComponent* Objetivo, int32 Indice);

	/** Abre la rueda sobre un objetivo con una acción elegida (para depuración y capturas). */
	void DebugAbrirRueda(UHackeableComponent* Objetivo, int32 Indice);

	// --- Para UGA_Hackeo ---
	bool TieneAccionPendiente() const;
	float GetRuidoPendiente() const;
	void EjecutarAccionPendiente();

	/** Distancia máxima de hackeo desde la cámara (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Hackeo", meta=(ClampMin="0", Units="cm"))
	float DistanciaMaxima = 2500.f;

	/** Radio de la traza de apuntado (cm); da algo de margen con objetos finos. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Hackeo", meta=(ClampMin="0", Units="cm"))
	float RadioApuntado = 35.f;

	/** Ayuda al apuntado: ángulo (grados) alrededor del centro de la vista en el que se busca un hackeable. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Hackeo", meta=(ClampMin="0", ClampMax="30"))
	float AnguloAyudaApuntado = 5.f;

	/** Sensibilidad de la elección en la rueda. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Hackeo", meta=(ClampMin="0"))
	float SensibilidadRueda = 0.08f;

	/** Desplazamiento mínimo (0-1) para elegir una acción. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Hackeo", meta=(ClampMin="0", ClampMax="1"))
	float ZonaMuertaRueda = 0.3f;

protected:
	virtual void BeginPlay() override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

private:
	UHackeableComponent* BuscarObjetivo() const;
	void SetObjetivo(UHackeableComponent* Nuevo);
	bool EnCapa() const;

	UPROPERTY(Transient)
	TObjectPtr<UCapaCodigoComponent> CapaCodigo;

	TWeakObjectPtr<UHackeableComponent> Objetivo;
	bool bRuedaAbierta = false;
	FVector2D Direccion = FVector2D::ZeroVector;
	int32 Seleccion = INDEX_NONE;

	TWeakObjectPtr<UHackeableComponent> ObjetivoPendiente;
	int32 AccionPendiente = INDEX_NONE;
};
