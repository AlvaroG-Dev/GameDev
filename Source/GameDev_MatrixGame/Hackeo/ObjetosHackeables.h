// Objetos hackeables: contenedor, puerta/persiana, elevador de obra, grúa, cámara, coche y cajero.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Hackeo/HackeableComponent.h"
#include "Interaccion/InteraccionComponent.h"
#include "ObjetosHackeables.generated.h"

class UBoxComponent;
class UMaterialInterface;
class UPointLightComponent;
class USpotLightComponent;
class UStaticMesh;
class UStaticMeshComponent;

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

	/** Dirección hacia la que mira la cámara del instigador. */
	static FVector DireccionCamara(AActor* Instigador, bool bHorizontal);

	static UMaterialInterface* CargarMaterial(const TCHAR* Ruta);

	/** Aplica el material base de greybox a todas las mallas. */
	void AplicarMaterialBase();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Hackeo")
	TObjectPtr<UHackeableComponent> Hackeable;

	UPROPERTY()
	TObjectPtr<UStaticMesh> Cubo;
};

// -----------------------------------------------------------------------------

/** Contenedor: Lanzar (impulso hacia donde mira la cámara, con física temporal) y Congelar (se queda quieto, también en el aire). */
UCLASS()
class AContenedorHackeable : public AObjetoHackeable
{
	GENERATED_BODY()

public:
	AContenedorHackeable();

	virtual void EjecutarAccionHackeo(FName Accion, AActor* Instigador) override;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Contenedor")
	float VelocidadLanzar = 1800.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Contenedor")
	float VelocidadLanzarArriba = 500.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Contenedor")
	float DuracionFisica = 6.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Contenedor")
	float DuracionCongelar = 6.f;

protected:
	virtual void BeginPlay() override;

private:
	void Lanzar(AActor* Instigador);
	void Congelar();
	void FinFisica();
	void FinCongelar();

	UPROPERTY(VisibleAnywhere, Category="Contenedor")
	TObjectPtr<UStaticMeshComponent> Caja;

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInterface> MaterialOriginal;

	FTimerHandle TimerFisica;
	FTimerHandle TimerCongelar;
	bool bCongelado = false;
	bool bFisicaTrasCongelar = false;
	FVector VelocidadGuardada = FVector::ZeroVector;
	FVector VelocidadAngularGuardada = FVector::ZeroVector;
};

// -----------------------------------------------------------------------------

UENUM(BlueprintType)
enum class ETipoPuerta : uint8
{
	Puerta,
	Persiana
};

/**
 * Puerta de servicio o persiana de tienda.
 * - Con F se abre o cierra si no está cerrada con llave (desde dentro siempre se puede).
 * - Hackeo: Abrir (quita la llave y abre) y Bloquear (cierra y no se puede abrir un rato).
 * - bAlarmaAlAbrir: abrirla por la fuerza (hackeo) salta la alarma (persiana con sensor).
 * El actor mira hacia +X (hacia fuera); el panel es de Ancho x Alto.
 */
UCLASS()
class APuertaHackeable : public AObjetoHackeable, public IInteractuable
{
	GENERATED_BODY()

public:
	APuertaHackeable();

	virtual void EjecutarAccionHackeo(FName Accion, AActor* Instigador) override;
	virtual bool PuedeEjecutarAccionHackeo(FName Accion) const override;
	virtual FText GetTextoInteraccion(AActor* Quien) const override;
	virtual void Interactuar(AActor* Quien) override;
	virtual bool PuedeUsarse(AActor* Quien) const override;
	virtual FVector GetPuntoInteraccion() const override;
	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void Tick(float DeltaSeconds) override;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Puerta")
	ETipoPuerta Tipo = ETipoPuerta::Puerta;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Puerta")
	float Ancho = 120.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Puerta")
	float Alto = 240.f;

	/** Cerrada con llave: desde fuera no se abre con F. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Puerta")
	bool bCerradaConLlave = true;

	/** Si se abre hackeándola, salta la alarma. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Puerta")
	bool bAlarmaAlAbrir = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Puerta")
	float DuracionBloqueo = 20.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Puerta")
	float DuracionMovimiento = 0.6f;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	void Colocar();
	bool EstaDentro(const AActor* Quien) const;
	void FinBloqueo();

	UPROPERTY(VisibleAnywhere, Category="Puerta")
	TObjectPtr<USceneComponent> Bisagra;

	UPROPERTY(VisibleAnywhere, Category="Puerta")
	TObjectPtr<UStaticMeshComponent> Panel;

	UPROPERTY(VisibleAnywhere, Category="Puerta")
	TObjectPtr<UStaticMeshComponent> Candado;

	FTimerHandle TimerBloqueo;
	bool bAbierta = false;
	bool bBloqueada = false;
	float Apertura = 0.f;
};

// -----------------------------------------------------------------------------

/** Plataforma elevadora de obra: Subir y Bajar (pasos de 3 m). El origen es la cara de arriba. */
UCLASS()
class AElevadorObra : public AObjetoHackeable
{
	GENERATED_BODY()

public:
	AElevadorObra();

	virtual void EjecutarAccionHackeo(FName Accion, AActor* Instigador) override;
	virtual bool PuedeEjecutarAccionHackeo(FName Accion) const override;
	virtual void Tick(float DeltaSeconds) override;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Elevador")
	float Paso = 300.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Elevador")
	int32 NivelesArriba = 3;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Elevador")
	float DuracionMovimiento = 1.2f;

protected:
	virtual void BeginPlay() override;

private:
	UPROPERTY(VisibleAnywhere, Category="Elevador")
	TObjectPtr<USceneComponent> Raiz;

	UPROPERTY(VisibleAnywhere, Category="Elevador")
	TObjectPtr<USceneComponent> Cesta;

	UPROPERTY(VisibleAnywhere, Category="Elevador")
	TObjectPtr<UStaticMeshComponent> Tablero;

	UPROPERTY(VisibleAnywhere, Category="Elevador")
	TObjectPtr<UStaticMeshComponent> Tijera;

	float AlturaDesde = 0.f;
	float AlturaHasta = 0.f;
	float TiempoMovimiento = 0.f;
	bool bMoviendo = false;
	int32 Nivel = 0;
};

// -----------------------------------------------------------------------------

/**
 * Grúa de obra con una carga colgada (un palé grande sobre el que se puede ir).
 * - Elevar: sube o baja la carga entre AlturaAbajo y AlturaArriba.
 * - Girar: gira la pluma 90° (la carga se mueve con ella; sirve de ascensor y de puente).
 * - Soltar: la carga cae con física (para abrir paso o romper algo); al rato cuelga una nueva.
 * La pluma empieza mirando hacia +X del actor.
 */
UCLASS()
class AGruaObra : public AObjetoHackeable
{
	GENERATED_BODY()

public:
	AGruaObra();

	virtual void EjecutarAccionHackeo(FName Accion, AActor* Instigador) override;
	virtual bool PuedeEjecutarAccionHackeo(FName Accion) const override;
	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void Tick(float DeltaSeconds) override;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Grua")
	float AlturaMastil = 1600.f;

	/** Distancia de la carga al mástil (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Grua")
	float Radio = 1200.f;

	/** Altura de la cara de arriba de la carga abajo y arriba (cm, desde la base). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Grua")
	float AlturaAbajo = 45.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Grua")
	float AlturaArriba = 470.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Grua")
	float DuracionElevar = 2.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Grua")
	float DuracionGiro = 2.5f;

	/** Segundos hasta que cuelga una carga nueva tras soltarla. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Grua")
	float TiempoNuevaCarga = 10.f;

protected:
	virtual void BeginPlay() override;

private:
	void Colocar();
	void NuevaCarga();

	UPROPERTY(VisibleAnywhere, Category="Grua")
	TObjectPtr<UStaticMeshComponent> Mastil;

	UPROPERTY(VisibleAnywhere, Category="Grua")
	TObjectPtr<USceneComponent> Giro;

	UPROPERTY(VisibleAnywhere, Category="Grua")
	TObjectPtr<UStaticMeshComponent> Pluma;

	UPROPERTY(VisibleAnywhere, Category="Grua")
	TObjectPtr<UStaticMeshComponent> Contrapluma;

	UPROPERTY(VisibleAnywhere, Category="Grua")
	TObjectPtr<UStaticMeshComponent> Cable;

	UPROPERTY(VisibleAnywhere, Category="Grua")
	TObjectPtr<UStaticMeshComponent> Carga;

	float AlturaCarga = 0.f;
	float AlturaObjetivo = 0.f;
	float AlturaInicio = 0.f;
	float TiempoElevar = 0.f;
	bool bElevando = false;

	float GiroActual = 0.f;
	float GiroObjetivo = 0.f;
	float GiroInicio = 0.f;
	float TiempoGiro = 0.f;
	bool bGirando = false;

	bool bSinCarga = false;
	FTimerHandle TimerCarga;
};

// -----------------------------------------------------------------------------

/**
 * Cámara de seguridad con cono de visión real (Alcance, AnguloVision). Si ve al jugador,
 * sube la detección en el UGolpeSubsystem; al llenarse, alerta.
 * Hackeo: Bucle (no detecta durante un rato), Girar (90°) y Apagar.
 */
UCLASS()
class ACamaraSeguridad : public AObjetoHackeable
{
	GENERATED_BODY()

public:
	ACamaraSeguridad();

	virtual void EjecutarAccionHackeo(FName Accion, AActor* Instigador) override;
	virtual bool PuedeEjecutarAccionHackeo(FName Accion) const override;
	virtual void Tick(float DeltaSeconds) override;

	/** Si ahora mismo vigila (no está apagada ni en bucle). */
	bool EstaOperativa() const { return !bApagada && BucleRestante <= 0.f; }

	/** Nivel de detección propio (0-1). */
	float GetDeteccion() const { return Deteccion; }

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Camara")
	float Alcance = 1500.f;

	/** Ángulo total del cono (grados). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Camara")
	float AnguloVision = 60.f;

	/** Inclinación hacia abajo (grados). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Camara")
	float Inclinacion = 20.f;

	/** Segundos viendo al jugador hasta detectarlo del todo. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Camara")
	float TiempoDeteccion = 1.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Camara")
	float DuracionBucle = 10.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Camara")
	float DuracionApagada = 30.f;

protected:
	virtual void BeginPlay() override;

private:
	bool VeAlJugador() const;
	void ActualizarLuz();

	UPROPERTY(VisibleAnywhere, Category="Camara")
	TObjectPtr<UStaticMeshComponent> Soporte;

	UPROPERTY(VisibleAnywhere, Category="Camara")
	TObjectPtr<USceneComponent> Cabezal;

	UPROPERTY(VisibleAnywhere, Category="Camara")
	TObjectPtr<UStaticMeshComponent> Cuerpo;

	UPROPERTY(VisibleAnywhere, Category="Camara")
	TObjectPtr<USpotLightComponent> Cono;

	float Deteccion = 0.f;
	float BucleRestante = 0.f;
	bool bApagada = false;
	FTimerHandle TimerApagada;
	float GiroDesde = 0.f;
	float GiroHasta = 0.f;
	float TiempoGiro = 1.f;
	bool bViendo = false;
};

// -----------------------------------------------------------------------------

/**
 * Coche aparcado (greybox, sin conducción).
 * Hackeo: Abrir (desbloquea; luego F para entrar y salir), Alarma (sirena y luces: distracción)
 * y Soltar freno (rueda con un empujón; puede romper una barrera ligera).
 * El coche mira hacia +X.
 */
UCLASS()
class ACocheAparcado : public AObjetoHackeable, public IInteractuable
{
	GENERATED_BODY()

public:
	ACocheAparcado();

	virtual void EjecutarAccionHackeo(FName Accion, AActor* Instigador) override;
	virtual bool PuedeEjecutarAccionHackeo(FName Accion) const override;
	virtual FText GetTextoInteraccion(AActor* Quien) const override;
	virtual void Interactuar(AActor* Quien) override;
	virtual bool PuedeUsarse(AActor* Quien) const override;
	virtual void Tick(float DeltaSeconds) override;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Coche")
	float VelocidadEmpujon = 900.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Coche")
	float DuracionAlarma = 10.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Coche")
	float RadioDistraccion = 2500.f;

	UFUNCTION()
	void AlGolpear(UPrimitiveComponent* Propio, AActor* Otro, UPrimitiveComponent* OtroComp, FVector Impulso, const FHitResult& Hit);

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	void Entrar(AActor* Quien);
	void Salir();

	UPROPERTY(VisibleAnywhere, Category="Coche")
	TObjectPtr<UBoxComponent> Chasis;

	UPROPERTY(VisibleAnywhere, Category="Coche")
	TObjectPtr<UStaticMeshComponent> Carroceria;

	UPROPERTY(VisibleAnywhere, Category="Coche")
	TObjectPtr<UStaticMeshComponent> Cabina;

	UPROPERTY(VisibleAnywhere, Category="Coche")
	TArray<TObjectPtr<UStaticMeshComponent>> Ruedas;

	UPROPERTY(VisibleAnywhere, Category="Coche")
	TObjectPtr<UPointLightComponent> LuzIzquierda;

	UPROPERTY(VisibleAnywhere, Category="Coche")
	TObjectPtr<UPointLightComponent> LuzDerecha;

	TWeakObjectPtr<AActor> Conductor;
	bool bAbierto = false;
	bool bFrenoSuelto = false;
	float AlarmaRestante = 0.f;
	float SiguientePitido = 0.f;
	float Parpadeo = 0.f;
};

// -----------------------------------------------------------------------------

/**
 * Cajero automático: Extraer (tarda TiempoExtraccion, da dinero entre DineroMin y DineroMax,
 * genera mucho Ruido y, si hay una cámara operativa cerca, salta la alarma). Se vacía.
 */
UCLASS()
class ACajeroHackeable : public AObjetoHackeable
{
	GENERATED_BODY()

public:
	ACajeroHackeable();

	virtual void EjecutarAccionHackeo(FName Accion, AActor* Instigador) override;
	virtual bool PuedeEjecutarAccionHackeo(FName Accion) const override;
	virtual void Tick(float DeltaSeconds) override;

	/** Progreso de la extracción en curso (0-1), o -1 si no hay. */
	float GetProgreso() const { return ExtraccionRestante > 0.f ? 1.f - ExtraccionRestante / TiempoExtraccion : -1.f; }

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Cajero")
	float TiempoExtraccion = 3.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Cajero")
	int32 DineroMin = 50;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Cajero")
	int32 DineroMax = 200;

	/** Distancia a la que una cámara operativa "ve" la extracción. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Cajero")
	float RadioCamaras = 2000.f;

protected:
	virtual void BeginPlay() override;

private:
	UPROPERTY(VisibleAnywhere, Category="Cajero")
	TObjectPtr<UStaticMeshComponent> Cuerpo;

	UPROPERTY(VisibleAnywhere, Category="Cajero")
	TObjectPtr<UStaticMeshComponent> Pantalla;

	float ExtraccionRestante = 0.f;
	bool bVacio = false;
};
