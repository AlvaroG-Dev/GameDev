// Interacción normal (sin poderes): tecla F / botón X del mando.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "UObject/Interface.h"
#include "InteraccionComponent.generated.h"

UINTERFACE(MinimalAPI, meta=(CannotImplementInterfaceInBlueprint))
class UInteractuable : public UInterface
{
	GENERATED_BODY()
};

/** Algo con lo que el jugador puede interactuar con F. */
class IInteractuable
{
	GENERATED_BODY()

public:
	/** Texto del aviso ("Abrir", "Coger", "Entrar"...). Vacío si ahora no se puede. */
	virtual FText GetTextoInteraccion(AActor* Quien) const = 0;

	virtual void Interactuar(AActor* Quien) = 0;

	/** Si ahora se puede usar (si no, el aviso sale en gris y F no hace nada). */
	virtual bool PuedeUsarse(AActor* Quien) const { return true; }

	/** Punto de referencia para la distancia (por defecto, el centro del actor). */
	virtual FVector GetPuntoInteraccion() const;
};

/**
 * Busca el interactuable más cercano delante del jugador y lo usa al pulsar F.
 * El HUD muestra "F <texto>".
 */
UCLASS(ClassGroup=(Gameplay), meta=(BlueprintSpawnableComponent))
class UInteraccionComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UInteraccionComponent();

	/** Usa el interactuable actual. */
	void Interactuar();

	/** Actor interactuable actual (o nullptr). */
	AActor* GetObjetivo() const { return Objetivo.Get(); }

	/** Texto del aviso del objetivo actual. */
	FText GetTextoAviso() const;

	/** Si el objetivo actual se puede usar ahora. */
	bool PuedeUsarObjetivo() const;

	/** Distancia máxima de interacción (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Interaccion", meta=(ClampMin="0", Units="cm"))
	float Distancia = 260.f;

	/** Interactuables (actores registrados por los objetos al empezar). */
	static TArray<TWeakObjectPtr<AActor>> Registrados;
	static void Registrar(AActor* Actor);
	static void Desregistrar(AActor* Actor);

	/** Si el jugador está dentro de un vehículo, el vehículo puede fijarse aquí como objetivo exclusivo. */
	TWeakObjectPtr<AActor> ObjetivoForzado;

protected:
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

private:
	TWeakObjectPtr<AActor> Objetivo;
};
