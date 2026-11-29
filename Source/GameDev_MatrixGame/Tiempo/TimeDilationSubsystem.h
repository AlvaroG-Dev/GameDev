// Gestor único de la dilatación del tiempo.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "TimeDilationSubsystem.generated.h"

/** Una petición de dilatación de una fuente (Desfase, capa Código, cinemáticas...). */
USTRUCT(BlueprintType)
struct FPeticionDilatacion
{
	GENERATED_BODY()

	/** Dilatación global que pide esta fuente (1 = normal). */
	UPROPERTY(BlueprintReadWrite, Category="Tiempo")
	float DilatacionMundo = 1.f;

	/** Velocidad efectiva que debe conservar el jugador mientras esta fuente manda (1 = normal). */
	UPROPERTY(BlueprintReadWrite, Category="Tiempo")
	float VelocidadJugador = 1.f;

	/** Actor del jugador al que se compensa con CustomTimeDilation (opcional). */
	UPROPERTY(BlueprintReadWrite, Category="Tiempo")
	TWeakObjectPtr<AActor> Jugador;
};

/**
 * Centraliza la dilatación del tiempo: cada fuente pide una dilatación con una clave
 * y se aplica la menor. El jugador de la petición que manda (la de menor dilatación)
 * se compensa con CustomTimeDilation para ir a su velocidad efectiva.
 *
 * Así el Desfase y la capa Código pueden estar activos a la vez sin pisarse.
 */
UCLASS()
class UTimeDilationSubsystem : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	/** Añade o actualiza la petición de una fuente. */
	UFUNCTION(BlueprintCallable, Category="Tiempo")
	void PedirDilatacion(FName Fuente, float DilatacionMundo, float VelocidadJugador, AActor* Jugador);

	/** Retira la petición de una fuente. */
	UFUNCTION(BlueprintCallable, Category="Tiempo")
	void QuitarDilatacion(FName Fuente);

	/** Dilatación global aplicada ahora mismo. */
	UFUNCTION(BlueprintPure, Category="Tiempo")
	float GetDilatacionActual() const { return DilatacionActual; }

	UFUNCTION(BlueprintPure, Category="Tiempo")
	bool TienePeticion(FName Fuente) const { return Peticiones.Contains(Fuente); }

	virtual void Deinitialize() override;

protected:
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;

private:
	void Aplicar();

	TMap<FName, FPeticionDilatacion> Peticiones;

	/** Actores a los que se ha tocado el CustomTimeDilation, para restaurarlos. */
	TArray<TWeakObjectPtr<AActor>> Compensados;

	float DilatacionActual = 1.f;
};
