// Actores del golpe: misión, botín, punto de recogida, trampilla y barrera ligera.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Golpe/GolpeSubsystem.h"
#include "Interaccion/InteraccionComponent.h"
#include "ActoresGolpe.generated.h"

class UBoxComponent;
class UStaticMeshComponent;
class UStaticMesh;

/** Define un golpe en el mapa (título y objetivos) y lo inicia al empezar. Reutilizable. */
UCLASS()
class AMisionGolpe : public AActor
{
	GENERATED_BODY()

public:
	AMisionGolpe();

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Golpe")
	FText Titulo;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Golpe")
	TArray<FObjetivoGolpe> Objetivos;

protected:
	virtual void BeginPlay() override;
};

/** Base con un cubo de greybox. */
UCLASS(Abstract)
class AActorGreybox : public AActor
{
	GENERATED_BODY()

public:
	AActorGreybox();

protected:
	UStaticMeshComponent* CrearCaja(const TCHAR* Nombre, USceneComponent* Padre, const FVector& Tam, const FVector& BaseRelativa);

	UPROPERTY()
	TObjectPtr<UStaticMesh> Cubo;
};

/** Botín: se coge con F. Completa el objetivo "Botin" y suma el dinero. */
UCLASS()
class ABolsaDinero : public AActorGreybox, public IInteractuable
{
	GENERATED_BODY()

public:
	ABolsaDinero();

	virtual FText GetTextoInteraccion(AActor* Quien) const override;
	virtual void Interactuar(AActor* Quien) override;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Botin")
	int32 Dinero = 1500;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Botin")
	FName IdObjetivo = TEXT("Botin");

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	UPROPERTY(VisibleAnywhere, Category="Botin")
	TObjectPtr<UStaticMeshComponent> Bolsa;
};

/** Punto de recogida: al entrar con el objetivo "Recogida" activo, se completa. Columna de luz visible. */
UCLASS()
class APuntoRecogida : public AActorGreybox
{
	GENERATED_BODY()

public:
	APuntoRecogida();

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Recogida")
	FName IdObjetivo = TEXT("Recogida");

protected:
	virtual void NotifyActorBeginOverlap(AActor* Otro) override;
	virtual void Tick(float DeltaSeconds) override;

private:
	UPROPERTY(VisibleAnywhere, Category="Recogida")
	TObjectPtr<UBoxComponent> Zona;

	UPROPERTY(VisibleAnywhere, Category="Recogida")
	TObjectPtr<UStaticMeshComponent> Columna;
};

/** Trampilla de tejado: F para abrirla (deja el hueco libre). */
UCLASS()
class ATrampilla : public AActorGreybox, public IInteractuable
{
	GENERATED_BODY()

public:
	ATrampilla();

	virtual FText GetTextoInteraccion(AActor* Quien) const override;
	virtual void Interactuar(AActor* Quien) override;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	UPROPERTY(VisibleAnywhere, Category="Trampilla")
	TObjectPtr<USceneComponent> Bisagra;

	UPROPERTY(VisibleAnywhere, Category="Trampilla")
	TObjectPtr<UStaticMeshComponent> Tapa;

	bool bAbierta = false;
};

/** Valla ligera: un coche que la golpee con fuerza la tira (sus tramos pasan a tener física). */
UCLASS()
class ABarreraLigera : public AActorGreybox
{
	GENERATED_BODY()

public:
	ABarreraLigera();

	/** Velocidad mínima (cm/s) del golpe para romperla. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Barrera")
	float VelocidadRotura = 300.f;

	UFUNCTION()
	void AlGolpear(UPrimitiveComponent* Propio, AActor* Otro, UPrimitiveComponent* OtroComp, FVector Impulso, const FHitResult& Hit);

	void Romper(const FVector& Direccion);

protected:
	virtual void BeginPlay() override;

private:
	UPROPERTY(VisibleAnywhere, Category="Barrera")
	TArray<TObjectPtr<UStaticMeshComponent>> Tramos;

	bool bRota = false;
};
