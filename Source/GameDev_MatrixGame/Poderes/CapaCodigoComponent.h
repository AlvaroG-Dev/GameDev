// Capa Código: el poder central. Muestra la "estructura" del mundo y ralentiza el tiempo.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "CapaCodigoComponent.generated.h"

class UBandaComponent;
class UMaterialInterface;
class UMaterialInstanceDynamic;
class UPostProcessComponent;

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnCapaCodigoStarted);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnCapaCodigoEnded);

/**
 * Capa Código.
 *
 * - Pulsar para entrar o salir. Gasta Banda mientras está activa y sale sola si se acaba.
 * - Pide dilatación al UTimeDilationSubsystem (clave "CapaCodigo"). Es excluyente con el Desfase.
 * - Visual: material de post-proceso M_PP_CapaCodigo (gris pizarra, bordes cian, hackeables
 *   con stencil 1 en magenta) en un PostProcessComponent propio, con transición y glitch.
 * - También ofrece un "pulso de glitch" corto que usan otros poderes (salto de fallo).
 *
 * Lo activa y desactiva la habilidad UGA_CapaCodigo (GAS), que concede Estado.EnCapa
 * (requisito del hackeo) y cancela el Desfase.
 */
UCLASS(ClassGroup=(Gameplay), meta=(BlueprintSpawnableComponent))
class UCapaCodigoComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UCapaCodigoComponent();

	UFUNCTION(BlueprintCallable, Category="Capa Codigo")
	void Activar();

	UFUNCTION(BlueprintCallable, Category="Capa Codigo")
	void Desactivar();

	UFUNCTION(BlueprintCallable, Category="Capa Codigo")
	void Alternar();

	UFUNCTION(BlueprintPure, Category="Capa Codigo")
	bool IsActiva() const { return bActiva; }

	/** Lanza un glitch visual corto (sin entrar en la capa). */
	UFUNCTION(BlueprintCallable, Category="Capa Codigo")
	void PulsoGlitch(float Duracion = 0.18f);

	UPROPERTY(BlueprintAssignable, Category="Capa Codigo")
	FOnCapaCodigoStarted OnCapaCodigoStarted;

	UPROPERTY(BlueprintAssignable, Category="Capa Codigo")
	FOnCapaCodigoEnded OnCapaCodigoEnded;

	/** Banda que se gasta por segundo (tiempo real) con la capa activa. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Capa Codigo|Banda", meta=(ClampMin="0"))
	float GastoPorSegundo = 6.f;

	/** Banda mínima para poder entrar. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Capa Codigo|Banda", meta=(ClampMin="0"))
	float BandaMinimaActivar = 3.f;

	/** Dilatación global del mundo con la capa activa. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Capa Codigo|Tiempo", meta=(ClampMin="0.01", ClampMax="1"))
	float DilatacionMundo = 0.3f;

	/** Velocidad efectiva del jugador con la capa activa (1 = normal). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Capa Codigo|Tiempo", meta=(ClampMin="0.01", ClampMax="1"))
	float VelocidadEfectivaJugador = 0.8f;

	/** Material de post-proceso de la capa. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Capa Codigo|Visual")
	TSoftObjectPtr<UMaterialInterface> MaterialCapa;

	/** Segundos (tiempo real) de la transición de entrada y salida. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Capa Codigo|Visual", meta=(ClampMin="0.01"))
	float DuracionTransicion = 0.2f;

	/** Intensidad máxima del glitch durante la transición (0-1). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Capa Codigo|Visual", meta=(ClampMin="0", ClampMax="1"))
	float IntensidadGlitch = 1.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Capa Codigo|Visual")
	FLinearColor ColorFondo = FLinearColor(0.085f, 0.10f, 0.12f, 1.f);

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Capa Codigo|Visual")
	FLinearColor ColorBorde = FLinearColor(0.f, 0.95f, 1.f, 1.f);

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Capa Codigo|Visual")
	FLinearColor ColorHackeable = FLinearColor(1.f, 0.f, 0.85f, 1.f);

	static const FName FuenteTiempo;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

private:
	void ActualizarVisual();

	UPROPERTY(Transient)
	TObjectPtr<UBandaComponent> Banda;

	UPROPERTY(Transient)
	TObjectPtr<UPostProcessComponent> PostProceso;

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> MID;

	bool bActiva = false;
	float Transicion = 0.f;
	float GlitchRestante = 0.f;
	float GlitchDuracion = 0.f;
	float TiempoReal = 0.f;
};
