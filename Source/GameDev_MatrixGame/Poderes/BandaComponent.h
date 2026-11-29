// Banda: el recurso que comparten los poderes (Desfase, capa Código, salto de fallo, hackeo).

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "BandaComponent.generated.h"

class UAbilitySystemComponent;
struct FOnAttributeChangeData;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnBandaChanged, float, Banda, float, BandaMax);

/**
 * Fachada de la Banda sobre GAS: el valor vive en el atributo UPoderesAttributeSet::Banda
 * del AbilitySystemComponent del dueño; este componente lo gasta y lo recarga.
 *
 * La recarga se hace aquí y no con un GameplayEffect periódico porque debe ir en tiempo
 * real: los periodos de los GameplayEffects usan el tiempo del mundo, que el Desfase y la
 * capa Código dilatan. Cada gasto reinicia la espera de recarga.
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
	float GetBanda() const;

	UFUNCTION(BlueprintPure, Category="Banda")
	float GetBandaMax() const;

	UFUNCTION(BlueprintPure, Category="Banda")
	float GetPorcentaje() const;

	UPROPERTY(BlueprintAssignable, Category="Banda")
	FOnBandaChanged OnBandaChanged;

	/** Banda máxima (valor inicial del atributo BandaMax). */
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
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

private:
	void SetBanda(float Nueva);
	void AlCambiarAtributo(const FOnAttributeChangeData& Datos);

	UPROPERTY(Transient)
	TObjectPtr<UAbilitySystemComponent> ASC;

	FDelegateHandle HandleCambio;
	float TiempoSinGastar = 0.f;
};
