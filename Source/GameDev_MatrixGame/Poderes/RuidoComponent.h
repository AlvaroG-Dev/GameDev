// Ruido: lo que genera usar los poderes. Sustituye al antiguo recurso de energía.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "RuidoComponent.generated.h"

class UAbilitySystemComponent;
struct FOnAttributeChangeData;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnRuidoChanged, float, Ruido, float, RuidoMax);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnSobrecarga);

/**
 * Gestiona el atributo Ruido (UPoderesAttributeSet) del dueño.
 *
 * - Los poderes continuos (capa Código, Desfase) generan Ruido por segundo con Generar().
 *   Los puntuales (salto de fallo, hackeo) lo suman con el GameplayEffect UGE_Ruido.
 * - Baja solo (DescensoPorSegundo) tras EsperaDescenso sin generar, en tiempo real.
 * - Por encima de UmbralDistorsion hay distorsión visual creciente.
 * - Al llegar al máximo: Sobrecarga. Cancela la capa y el Desfase, concede Estado.Sobrecarga
 *   (las habilidades lo tienen como tag de bloqueo) durante DuracionSobrecarga y lanza un glitch fuerte.
 *
 * OnRuidoChanged queda preparado para alimentar la futura "Atención del Sistema".
 */
UCLASS(ClassGroup=(Gameplay), meta=(BlueprintSpawnableComponent))
class URuidoComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	URuidoComponent();

	/** Suma Ruido directamente (para efectos continuos; Cantidad ya multiplicada por el tiempo). */
	UFUNCTION(BlueprintCallable, Category="Ruido")
	void Generar(float Cantidad);

	UFUNCTION(BlueprintPure, Category="Ruido")
	float GetRuido() const;

	UFUNCTION(BlueprintPure, Category="Ruido")
	float GetRuidoMax() const;

	UFUNCTION(BlueprintPure, Category="Ruido")
	float GetPorcentaje() const;

	UFUNCTION(BlueprintPure, Category="Ruido")
	bool EnSobrecarga() const { return SobrecargaRestante > 0.f; }

	/** 0..1: cuánto distorsiona la imagen (0 por debajo del umbral). */
	UFUNCTION(BlueprintPure, Category="Ruido")
	float GetDistorsion() const;

	/** Cambia el Ruido. Pensado para que la futura Atención del Sistema escuche. */
	UPROPERTY(BlueprintAssignable, Category="Ruido")
	FOnRuidoChanged OnRuidoChanged;

	UPROPERTY(BlueprintAssignable, Category="Ruido")
	FOnSobrecarga OnSobrecarga;

	/** Ruido máximo (valor inicial del atributo RuidoMax). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Ruido", meta=(ClampMin="1"))
	float RuidoMax = 100.f;

	/** Ruido que baja por segundo (tiempo real). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Ruido", meta=(ClampMin="0"))
	float DescensoPorSegundo = 10.f;

	/** Segundos (tiempo real) sin generar Ruido antes de que empiece a bajar. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Ruido", meta=(ClampMin="0"))
	float EsperaDescenso = 1.5f;

	/** A partir de este Ruido empieza la distorsión visual. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Ruido", meta=(ClampMin="0"))
	float UmbralDistorsion = 70.f;

	/** Segundos (tiempo real) con los poderes bloqueados tras una sobrecarga. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Ruido", meta=(ClampMin="0"))
	float DuracionSobrecarga = 4.f;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

private:
	void SetRuido(float Nuevo);
	void AlCambiarAtributo(const FOnAttributeChangeData& Datos);
	void EntrarSobrecarga();
	void SalirSobrecarga();

	UPROPERTY(Transient)
	TObjectPtr<UAbilitySystemComponent> ASC;

	FDelegateHandle HandleCambio;
	float TiempoSinGenerar = 0.f;
	float SobrecargaRestante = 0.f;
};
