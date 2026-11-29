// Banda: el recurso que comparten los poderes (Desfase, capa Código, salto de fallo...).

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "BandaComponent.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnBandaChanged, float, Banda, float, BandaMax);

/**
 * Recurso "Banda". Cada gasto reinicia la espera de recarga, así que mientras
 * algún poder gaste de forma continua no se recarga. Todo en tiempo real (sin dilatar).
 *
 * TODO(H2): pasará a ser un atributo de un AttributeSet de GAS con la recarga como GameplayEffect.
 */
UCLASS(ClassGroup=(Gameplay), meta=(BlueprintSpawnableComponent))
class UBandaComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UBandaComponent();

	/** Gasta una cantidad de golpe si hay suficiente. Devuelve si se ha gastado. */
	UFUNCTION(BlueprintCallable, Category="Banda")
	bool Consumir(float Cantidad);

	/** Gasto continuo: resta lo que haya (hasta 0). Devuelve si queda Banda. */
	UFUNCTION(BlueprintCallable, Category="Banda")
	bool Drenar(float Cantidad);

	UFUNCTION(BlueprintPure, Category="Banda")
	float GetBanda() const { return Banda; }

	UFUNCTION(BlueprintPure, Category="Banda")
	float GetBandaMax() const { return BandaMax; }

	UFUNCTION(BlueprintPure, Category="Banda")
	float GetPorcentaje() const { return BandaMax > 0.f ? Banda / BandaMax : 0.f; }

	UPROPERTY(BlueprintAssignable, Category="Banda")
	FOnBandaChanged OnBandaChanged;

	/** Banda máxima. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Banda", meta=(ClampMin="1"))
	float BandaMax = 100.f;

	/** Banda que se recarga por segundo (tiempo real). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Banda", meta=(ClampMin="0"))
	float RecargaPorSegundo = 8.f;

	/** Segundos (tiempo real) sin gastar antes de empezar a recargar. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Banda", meta=(ClampMin="0"))
	float EsperaRecarga = 1.f;

protected:
	virtual void BeginPlay() override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

private:
	void SetBanda(float Nueva);

	float Banda = 100.f;
	float TiempoSinGastar = 0.f;
};
