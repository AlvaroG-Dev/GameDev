// Gestor de golpes (misiones): objetivos encadenados, dinero, detección y alerta.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "GolpeSubsystem.generated.h"

class USoundBase;

/** Un objetivo de un golpe. Se completa por su Id. */
USTRUCT(BlueprintType)
struct FObjetivoGolpe
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Golpe")
	FName Id;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Golpe")
	FText Texto;
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnObjetivoCambiado, int32, Indice);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnGolpeCompletado);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnAlerta, FName, Motivo);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnDistraccion, FVector, Lugar, float, Radio);

/**
 * Estado del golpe en curso. Lo inicia un AMisionGolpe del mapa; los objetos del mundo
 * completan objetivos por Id (por ejemplo "Botin" o "Recogida").
 *
 * También centraliza:
 * - Dinero del jugador (cajeros, botín).
 * - Detección por cámaras (0-1 por fotograma; al llegar a 1 hay alerta).
 * - Alerta (de momento solo se muestra en el HUD y suena) y distracciones
 *   (alarma de coche), preparadas para la IA futura.
 */
UCLASS()
class UGolpeSubsystem : public UTickableWorldSubsystem
{
	GENERATED_BODY()

public:
	// --- Golpe ---
	void IniciarGolpe(const FText& Titulo, const TArray<FObjetivoGolpe>& Objetivos);

	/** Completa el objetivo actual si su Id coincide. Devuelve si se ha completado. */
	UFUNCTION(BlueprintCallable, Category="Golpe")
	bool CompletarObjetivo(FName Id);

	UFUNCTION(BlueprintPure, Category="Golpe")
	bool EnCurso() const { return Objetivos.Num() > 0 && !bCompletado; }

	UFUNCTION(BlueprintPure, Category="Golpe")
	bool EsObjetivoActual(FName Id) const;

	bool IsCompletado() const { return bCompletado; }
	FText GetTextoObjetivo() const;
	const FText& GetTitulo() const { return Titulo; }
	float GetTiempo() const;

	// --- Dinero ---
	UFUNCTION(BlueprintCallable, Category="Golpe")
	void SumarDinero(int32 Cantidad);

	UFUNCTION(BlueprintPure, Category="Golpe")
	int32 GetDinero() const { return Dinero; }

	// --- Detección y alerta ---
	/** Las cámaras informan cada fotograma de su nivel de detección (0-1). */
	void ReportarDeteccion(float Nivel) { DeteccionFotograma = FMath::Max(DeteccionFotograma, Nivel); }

	float GetDeteccion() const { return Deteccion; }

	UFUNCTION(BlueprintCallable, Category="Golpe")
	void ActivarAlerta(FName Motivo);

	UFUNCTION(BlueprintPure, Category="Golpe")
	bool HayAlerta() const { return bAlerta; }

	/** Ruido llamativo en el mundo (alarma de coche...). Para la IA futura. */
	UFUNCTION(BlueprintCallable, Category="Golpe")
	void Distraccion(FVector Lugar, float Radio);

	/** Reproduce un sonido de aviso si hay alguno disponible. */
	void SonarAviso(FVector Lugar, float Volumen = 1.f, float Tono = 1.f);

	UPROPERTY(BlueprintAssignable, Category="Golpe")
	FOnObjetivoCambiado OnObjetivoCambiado;

	UPROPERTY(BlueprintAssignable, Category="Golpe")
	FOnGolpeCompletado OnGolpeCompletado;

	UPROPERTY(BlueprintAssignable, Category="Golpe")
	FOnAlerta OnAlerta;

	UPROPERTY(BlueprintAssignable, Category="Golpe")
	FOnDistraccion OnDistraccion;

	// UTickableWorldSubsystem
	virtual void Tick(float DeltaTime) override;
	virtual TStatId GetStatId() const override { RETURN_QUICK_DECLARE_CYCLE_STAT(UGolpeSubsystem, STATGROUP_Tickables); }

protected:
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;

private:
	FText Titulo;
	TArray<FObjetivoGolpe> Objetivos;
	int32 Indice = 0;
	bool bCompletado = false;
	double TiempoInicio = 0.0;
	double TiempoFin = 0.0;

	int32 Dinero = 0;
	float Deteccion = 0.f;
	float DeteccionFotograma = 0.f;
	bool bAlerta = false;
	float SiguienteSirena = 0.f;

	UPROPERTY(Transient)
	TObjectPtr<USoundBase> SonidoAviso;
	bool bSonidoBuscado = false;
};
