// Objetos hackeables de prueba del H2: contenedor, farola, persiana y plataforma.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Hackeo/HackeableComponent.h"
#include "ObjetosHackeables.generated.h"

class UStaticMeshComponent;
class UStaticMesh;
class UMaterialInterface;
class UPointLightComponent;

/** Base común: componente de hackeo, cubo básico y utilidades. */
UCLASS(Abstract)
class AObjetoHackeable : public AActor, public IHackeable
{
	GENERATED_BODY()

public:
	AObjetoHackeable();

	virtual void EjecutarAccionHackeo(FName Accion, AActor* Instigador) override {}

protected:
	/** Crea un cubo (100 uu) escalado a Tam (cm) con la base en BaseRelativa. */
	UStaticMeshComponent* CrearCaja(const TCHAR* Nombre, USceneComponent* Padre, const FVector& Tam, const FVector& BaseRelativa);

	/** Dirección horizontal hacia la que mira la cámara del instigador. */
	static FVector DireccionCamara(AActor* Instigador, bool bHorizontal);

	static UMaterialInterface* CargarMaterial(const TCHAR* Ruta);

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Hackeo")
	TObjectPtr<UHackeableComponent> Hackeable;

	UPROPERTY()
	TObjectPtr<UStaticMesh> Cubo;
};

/**
 * Contenedor: Lanzar (impulso hacia donde mira la cámara, con física temporal),
 * Fantasma (el jugador lo atraviesa y se ve semitransparente) y Congelar (se queda quieto).
 */
UCLASS()
class AContenedorHackeable : public AObjetoHackeable
{
	GENERATED_BODY()

public:
	AContenedorHackeable();

	virtual void EjecutarAccionHackeo(FName Accion, AActor* Instigador) override;

	/** Velocidad que se le da al lanzarlo (cm/s), en la dirección de la cámara. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Contenedor")
	float VelocidadLanzar = 1800.f;

	/** Componente vertical extra al lanzarlo (cm/s). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Contenedor")
	float VelocidadLanzarArriba = 500.f;

	/** Segundos con física tras lanzarlo. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Contenedor")
	float DuracionFisica = 6.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Contenedor")
	float DuracionFantasma = 5.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Contenedor")
	float DuracionCongelar = 6.f;

protected:
	virtual void BeginPlay() override;

private:
	void Lanzar(AActor* Instigador);
	void Fantasma();
	void Congelar();
	void FinFisica();
	void FinFantasma();
	void FinCongelar();

	UPROPERTY(VisibleAnywhere, Category="Contenedor")
	TObjectPtr<UStaticMeshComponent> Caja;

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInterface> MaterialOriginal;

	FTimerHandle TimerFisica;
	FTimerHandle TimerFantasma;
	FTimerHandle TimerCongelar;
	bool bCongelado = false;
	bool bFisicaTrasCongelar = false;
	FVector VelocidadGuardada = FVector::ZeroVector;
	FVector VelocidadAngularGuardada = FVector::ZeroVector;
};

/** Farola: Apagar (8 s), Parpadeo (solo visual por ahora) y Reventar (chispas y apagada para siempre). */
UCLASS()
class AFarolaHackeable : public AObjetoHackeable
{
	GENERATED_BODY()

public:
	AFarolaHackeable();

	virtual void EjecutarAccionHackeo(FName Accion, AActor* Instigador) override;
	virtual bool PuedeEjecutarAccionHackeo(FName Accion) const override { return !bReventada; }
	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void Tick(float DeltaSeconds) override;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Farola", meta=(ClampMin="100"))
	float AlturaPoste = 600.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Farola")
	float DuracionApagar = 8.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Farola")
	float DuracionParpadeo = 5.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Farola")
	int32 NumChispas = 12;

protected:
	virtual void BeginPlay() override;

private:
	void Colocar();
	void SetLuz(bool bEncendida);

	UPROPERTY(VisibleAnywhere, Category="Farola")
	TObjectPtr<UStaticMeshComponent> Poste;

	UPROPERTY(VisibleAnywhere, Category="Farola")
	TObjectPtr<UStaticMeshComponent> Brazo;

	UPROPERTY(VisibleAnywhere, Category="Farola")
	TObjectPtr<UStaticMeshComponent> Cabeza;

	UPROPERTY(VisibleAnywhere, Category="Farola")
	TObjectPtr<UPointLightComponent> Luz;

	FTimerHandle TimerApagar;
	float IntensidadBase = 0.f;
	float ParpadeoRestante = 0.f;
	float SiguienteCambio = 0.f;
	bool bReventada = false;
};

/** Persiana o puerta en un bajo: Abrir, Bloquear (cerrada y sin poder abrirse) y Borrar (desaparece 5 s). */
UCLASS()
class APersianaHackeable : public AObjetoHackeable
{
	GENERATED_BODY()

public:
	APersianaHackeable();

	virtual void EjecutarAccionHackeo(FName Accion, AActor* Instigador) override;
	virtual bool PuedeEjecutarAccionHackeo(FName Accion) const override;
	virtual void Tick(float DeltaSeconds) override;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Persiana")
	float Ancho = 300.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Persiana")
	float Alto = 280.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Persiana")
	float DuracionBloqueo = 10.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Persiana")
	float DuracionBorrar = 5.f;

	/** Segundos que tarda en abrirse o cerrarse. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Persiana")
	float DuracionMovimiento = 0.6f;

private:
	void FinBloqueo();
	void FinBorrar();

	UPROPERTY(VisibleAnywhere, Category="Persiana")
	TObjectPtr<UStaticMeshComponent> Panel;

	UPROPERTY(VisibleAnywhere, Category="Persiana")
	TObjectPtr<UStaticMeshComponent> Candado;

	FTimerHandle TimerBloqueo;
	FTimerHandle TimerBorrar;
	bool bAbierta = false;
	bool bBloqueada = false;
	bool bBorrada = false;
	float Apertura = 0.f;
};

/** Plataforma: Subir (+3 m), Bajar (-3 m) y Puente (pasarela de 8 m hacia delante durante 10 s). */
UCLASS()
class APlataformaHackeable : public AObjetoHackeable
{
	GENERATED_BODY()

public:
	APlataformaHackeable();

	virtual void EjecutarAccionHackeo(FName Accion, AActor* Instigador) override;
	virtual bool PuedeEjecutarAccionHackeo(FName Accion) const override;
	virtual void Tick(float DeltaSeconds) override;

	/** Desplazamiento de Subir / Bajar (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Plataforma")
	float Paso = 300.f;

	/** Niveles por encima y por debajo de la posición inicial. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Plataforma")
	int32 NivelesArriba = 3;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Plataforma")
	int32 NivelesAbajo = 1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Plataforma")
	float DuracionMovimiento = 1.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Plataforma")
	float LargoPuente = 800.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Plataforma")
	float DuracionPuente = 10.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Plataforma")
	float DuracionExtenderPuente = 0.5f;

protected:
	virtual void BeginPlay() override;

private:
	void Mover(int32 Delta);
	void ExtenderPuente(AActor* Instigador);
	void RecogerPuente();

	UPROPERTY(VisibleAnywhere, Category="Plataforma")
	TObjectPtr<USceneComponent> Raiz;

	UPROPERTY(VisibleAnywhere, Category="Plataforma")
	TObjectPtr<UStaticMeshComponent> Tablero;

	UPROPERTY(VisibleAnywhere, Category="Plataforma")
	TObjectPtr<UStaticMeshComponent> Puente;

	FVector PosicionInicial = FVector::ZeroVector;
	FVector Origen = FVector::ZeroVector;
	FVector Destino = FVector::ZeroVector;
	float TiempoMovimiento = 0.f;
	bool bMoviendo = false;
	int32 Nivel = 0;

	FTimerHandle TimerPuente;
	float ExtensionPuente = 0.f;
	float ObjetivoPuente = 0.f;
	FVector DireccionPuente = FVector::ForwardVector;
};

/** Chispa de la farola reventada: cubito con física que desaparece solo. */
UCLASS()
class AChispaHackeo : public AActor
{
	GENERATED_BODY()

public:
	AChispaHackeo();

	UPROPERTY(VisibleAnywhere, Category="Chispa")
	TObjectPtr<UStaticMeshComponent> Malla;
};
