// Generador de ciudad greybox para el prototipo (hito H1).

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "GreyboxCityGenerator.generated.h"

class UInstancedStaticMeshComponent;
class UMaterialInterface;
class UStaticMesh;

/**
 * Genera en OnConstruction una cuadrícula de manzanas con edificios, aceras, calles y obstáculos
 * usando cubos instanciados. Todo sale de una semilla: misma semilla, misma ciudad.
 *
 * Unidades en centímetros (1 m = 100 uu). La ciudad queda centrada en el actor.
 */
UCLASS()
class AGreyboxCityGenerator : public AActor
{
	GENERATED_BODY()

public:
	AGreyboxCityGenerator();

	virtual void OnConstruction(const FTransform& Transform) override;

	/** Vuelve a generar la ciudad con los parámetros actuales. */
	UFUNCTION(CallInEditor, BlueprintCallable, Category="Greybox")
	void Regenerar();

	/** Punto despejado en el centro de un cruce, a nivel de calle (espacio de mundo). Útil para el PlayerStart. */
	UFUNCTION(BlueprintPure, Category="Greybox")
	FVector GetPuntoSalida() const;

	/** Tamaño total de la ciudad en X/Y (cm). */
	UFUNCTION(BlueprintPure, Category="Greybox")
	float GetTamanoTotal() const;

	// --- General ---

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Greybox")
	int32 Semilla = 1337;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Greybox|Cuadricula", meta=(ClampMin="1", ClampMax="20"))
	int32 ManzanasX = 6;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Greybox|Cuadricula", meta=(ClampMin="1", ClampMax="20"))
	int32 ManzanasY = 6;

	/** Lado de cada manzana, acera incluida (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Greybox|Cuadricula", meta=(ClampMin="1000"))
	float TamanoManzana = 4000.f;

	/** Ancho de las calles (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Greybox|Cuadricula", meta=(ClampMin="400"))
	float AnchoCalle = 1600.f;

	/** Altura del bordillo de la acera (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Greybox|Cuadricula", meta=(ClampMin="0"))
	float AlturaAcera = 30.f;

	/** Ancho de la acera alrededor de cada manzana (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Greybox|Cuadricula", meta=(ClampMin="0"))
	float AnchoAcera = 400.f;

	// --- Edificios ---

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Greybox|Edificios", meta=(ClampMin="100"))
	float AlturaMin = 600.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Greybox|Edificios", meta=(ClampMin="100"))
	float AlturaMax = 4000.f;

	/** Parcelas por lado de manzana (mínimo y máximo). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Greybox|Edificios", meta=(ClampMin="1", ClampMax="6"))
	int32 ParcelasMin = 2;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Greybox|Edificios", meta=(ClampMin="1", ClampMax="6"))
	int32 ParcelasMax = 3;

	/** Separación entre edificios de una manzana (callejones saltables), mínimo y máximo (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Greybox|Edificios", meta=(ClampMin="0"))
	float CallejonMin = 120.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Greybox|Edificios", meta=(ClampMin="0"))
	float CallejonMax = 260.f;

	/** Probabilidad de que un edificio tenga tejado bajo (zona de parkour). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Greybox|Parkour", meta=(ClampMin="0", ClampMax="1"))
	float ProbTejadoBajo = 0.35f;

	/** Altura máxima de un tejado bajo (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Greybox|Parkour", meta=(ClampMin="100"))
	float AlturaTejadoBajoMax = 1100.f;

	/** Diferencia máxima de altura entre tejados bajos vecinos conectados (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Greybox|Parkour", meta=(ClampMin="0"))
	float DesnivelMaxConectado = 150.f;

	/** Probabilidad de poner equipos de aire acondicionado / cajas en un tejado. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Greybox|Parkour", meta=(ClampMin="0", ClampMax="1"))
	float ProbDetallesTejado = 0.6f;

	// --- Obstáculos de calle ---

	/** Probabilidad por tramo de calle de poner contenedores. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Greybox|Obstaculos", meta=(ClampMin="0", ClampMax="1"))
	float ProbContenedores = 0.6f;

	/** Probabilidad de apilar un segundo contenedor. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Greybox|Obstaculos", meta=(ClampMin="0", ClampMax="1"))
	float ProbApilar = 0.3f;

	/** Probabilidad de poner una rampa apoyada en un contenedor. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Greybox|Obstaculos", meta=(ClampMin="0", ClampMax="1"))
	float ProbRampa = 0.4f;

	/** Probabilidad por tramo de calle de poner bordillos altos / barreras. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Greybox|Obstaculos", meta=(ClampMin="0", ClampMax="1"))
	float ProbBordillos = 0.5f;

	/** Número de pasarelas elevadas que cruzan calles. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Greybox|Obstaculos", meta=(ClampMin="0"))
	int32 NumPasarelas = 6;

	/** Altura de las pasarelas elevadas (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Greybox|Obstaculos", meta=(ClampMin="100"))
	float AlturaPasarela = 550.f;

	// --- Hackeables (prueba para la capa Código) ---

	/** Marca objetos como hackeables: Render CustomDepth con stencil 1 (se ven en magenta en la capa Código). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Greybox|Hackeables")
	bool bMarcarHackeables = true;

	/** Probabilidad de que un contenedor sea hackeable. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Greybox|Hackeables", meta=(ClampMin="0", ClampMax="1"))
	float ProbContenedorHackeable = 0.5f;

	/** Pone farolas (solo decorado) en las esquinas de las manzanas. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Greybox|Decorado")
	bool bFarolas = true;

	/** Probabilidad de farola en cada esquina. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Greybox|Decorado", meta=(ClampMin="0", ClampMax="1"))
	float ProbFarola = 0.75f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Greybox|Decorado", meta=(ClampMin="100"))
	float AlturaFarola = 600.f;

	/** Deja sin obstáculos el tramo de calle al -Y del cruce de salida (allí va la tienda del golpe). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Greybox|Hackeables")
	bool bDespejarZonaGolpe = true;

	/** Valor de stencil de la vista previa de los hackeables en el editor. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Greybox|Hackeables", meta=(ClampMin="0", ClampMax="255"))
	int32 StencilHackeable = 1;

	/** Probabilidad de persiana de tienda en la fachada de cada edificio del perímetro de la manzana. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Greybox|Hackeables", meta=(ClampMin="0", ClampMax="1"))
	float ProbPersiana = 0.15f;

	/** Probabilidad por manzana de un elevador de obra delante de un edificio bajo (sirve para subir al tejado). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Greybox|Hackeables", meta=(ClampMin="0", ClampMax="1"))
	float ProbElevador = 0.5f;

	/** Probabilidad por tramo de calle de un coche aparcado. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Greybox|Hackeables", meta=(ClampMin="0", ClampMax="1"))
	float ProbCoche = 0.35f;

	/** Clases que se crean en juego en los puntos hackeables (en el editor se ve una vista previa). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Greybox|Hackeables")
	TSubclassOf<AActor> ClaseContenedor;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Greybox|Hackeables")
	TSubclassOf<AActor> ClasePersiana;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Greybox|Hackeables")
	TSubclassOf<AActor> ClaseElevador;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Greybox|Hackeables")
	TSubclassOf<AActor> ClaseCoche;

	// --- Materiales ---

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Greybox|Materiales")
	TObjectPtr<UMaterialInterface> MaterialCalle;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Greybox|Materiales")
	TObjectPtr<UMaterialInterface> MaterialAcera;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Greybox|Materiales")
	TObjectPtr<UMaterialInterface> MaterialEdificio;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Greybox|Materiales")
	TObjectPtr<UMaterialInterface> MaterialObstaculo;

protected:
	UPROPERTY(VisibleAnywhere, Category="Greybox|Componentes")
	TObjectPtr<USceneComponent> Raiz;

	UPROPERTY(VisibleAnywhere, Category="Greybox|Componentes")
	TObjectPtr<UInstancedStaticMeshComponent> Calles;

	UPROPERTY(VisibleAnywhere, Category="Greybox|Componentes")
	TObjectPtr<UInstancedStaticMeshComponent> Aceras;

	UPROPERTY(VisibleAnywhere, Category="Greybox|Componentes")
	TObjectPtr<UInstancedStaticMeshComponent> Edificios;

	UPROPERTY(VisibleAnywhere, Category="Greybox|Componentes")
	TObjectPtr<UInstancedStaticMeshComponent> Obstaculos;

	/** Objetos hackeables de prueba (CustomDepth + stencil). */
	UPROPERTY(VisibleAnywhere, Category="Greybox|Componentes")
	TObjectPtr<UInstancedStaticMeshComponent> Hackeables;

	virtual void BeginPlay() override;

	/** Puntos (espacio local) donde se crean los hackeables al empezar la partida. */
	UPROPERTY()
	TArray<FTransform> PuntosContenedor;

	UPROPERTY()
	TArray<FTransform> PuntosPersiana;

	UPROPERTY()
	TArray<FTransform> PuntosElevador;

	UPROPERTY()
	TArray<FTransform> PuntosCoche;

private:
	/** Aleatoriedad aparte para los hackeables, para no cambiar la ciudad al tocar sus opciones. */
	FRandomStream RngHackeables;

	void CrearHackeables();

	bool EsTramoGolpe(int32 Columna, int32 Tramo) const;

	void Generar();

	/** Añade un cubo con su centro en Centro y tamaño Tam (cm), en espacio local. */
	static void AddCaja(UInstancedStaticMeshComponent* ISM, const FVector& Centro, const FVector& Tam, const FRotator& Rot = FRotator::ZeroRotator);

	/** Añade una caja apoyada en el suelo (Base = centro de la base). */
	static void AddCajaSobre(UInstancedStaticMeshComponent* ISM, const FVector& Base, const FVector& Tam, float Yaw = 0.f);

	void GenerarManzana(FRandomStream& Rng, const FVector2D& Origen);
	void GenerarTramoCalle(FRandomStream& Rng, const FVector2D& Inicio, const FVector2D& Dir, float Longitud);
	void GenerarPasarela(FRandomStream& Rng);

	UInstancedStaticMeshComponent* CrearISM(const TCHAR* Nombre);

	UPROPERTY()
	TObjectPtr<UStaticMesh> Cubo;

	/** Esquina mínima de la ciudad en espacio local. */
	FVector2D Esquina = FVector2D::ZeroVector;
};
