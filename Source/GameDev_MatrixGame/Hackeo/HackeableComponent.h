// Objetos hackeables: interfaz y componente con la lista de acciones.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "UObject/Interface.h"
#include "HackeableComponent.generated.h"

/** Una acción de hackeo que ofrece un objeto. */
USTRUCT(BlueprintType)
struct FAccionHackeo
{
	GENERATED_BODY()

	/** Identificador que recibe el actor en EjecutarAccionHackeo. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Hackeo")
	FName Id;

	/** Nombre que se muestra en la rueda. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Hackeo")
	FText Nombre;

	/** Ruido que genera. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Hackeo", meta=(ClampMin="0"))
	float Ruido = 10.f;

	FAccionHackeo() = default;
	FAccionHackeo(FName InId, const FText& InNombre, float InRuido) : Id(InId), Nombre(InNombre), Ruido(InRuido) {}
};

UINTERFACE(MinimalAPI, meta=(CannotImplementInterfaceInBlueprint))
class UHackeable : public UInterface
{
	GENERATED_BODY()
};

/** Cada actor hackeable implementa sus acciones. */
class IHackeable
{
	GENERATED_BODY()

public:
	/** Ejecuta la acción (ya pagada). Instigador es el personaje que hackea. */
	virtual void EjecutarAccionHackeo(FName Accion, AActor* Instigador) = 0;

	/** Si la acción se puede usar ahora (por ejemplo, una farola reventada ya no). */
	virtual bool PuedeEjecutarAccionHackeo(FName Accion) const { return true; }
};

/**
 * Marca un actor como hackeable: lista de acciones, resaltado en la capa Código
 * (CustomDepth stencil: 1 normal, 2 apuntado, 3 glitch) y glitch al ejecutar una acción.
 * El actor dueño debe implementar IHackeable.
 */
UCLASS(ClassGroup=(Gameplay), meta=(BlueprintSpawnableComponent))
class UHackeableComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UHackeableComponent();

	static constexpr int32 StencilNormal = 1;
	static constexpr int32 StencilApuntado = 2;
	static constexpr int32 StencilGlitch = 3;

	/** Nombre del objeto en el HUD. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Hackeo")
	FText NombreObjeto;

	/** Acciones (la rueda muestra las tres primeras). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Hackeo")
	TArray<FAccionHackeo> Acciones;

	/** Segundos (tiempo real) que tarda el objeto en poder volver a hackearse. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Hackeo", meta=(ClampMin="0"))
	float Enfriamiento = 3.f;

	/** Enfriamiento que queda (s). */
	float GetEnfriamientoRestante() const { return EnfriamientoRestante; }

	/** Duración del glitch sobre el objeto al ejecutar una acción (s, tiempo real). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Hackeo", meta=(ClampMin="0"))
	float DuracionGlitch = 0.35f;

	UFUNCTION(BlueprintCallable, Category="Hackeo")
	void SetApuntado(bool bNuevo);

	UFUNCTION(BlueprintPure, Category="Hackeo")
	bool IsApuntado() const { return bApuntado; }

	/** Si la acción está disponible ahora (lo decide el actor). */
	bool PuedeEjecutar(int32 Indice) const;

	/** Ejecuta la acción (ya pagada) y lanza el glitch. */
	void Ejecutar(int32 Indice, AActor* Instigador);

	/** Vuelve a aplicar el stencil a todas las primitivas del dueño (por si se han añadido). */
	void RefrescarResaltado();

	/** Hackeables activos en el mundo (para la ayuda al apuntado). */
	static const TArray<TWeakObjectPtr<UHackeableComponent>>& GetRegistrados() { return Registrados; }

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	static TArray<TWeakObjectPtr<UHackeableComponent>> Registrados;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

private:
	void AplicarStencil(int32 Valor);

	bool bApuntado = false;
	float GlitchRestante = 0.f;
	float EnfriamientoRestante = 0.f;
};
