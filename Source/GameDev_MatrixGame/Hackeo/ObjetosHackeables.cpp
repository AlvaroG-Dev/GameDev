// Objetos hackeables: contenedor, puerta/persiana, elevador de obra, grúa, cámara, coche y cajero.

#include "Hackeo/ObjetosHackeables.h"
#include "Components/BoxComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SpotLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/CollisionProfile.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/Controller.h"
#include "GameFramework/PlayerController.h"
#include "Golpe/ActoresGolpe.h"
#include "Golpe/GolpeSubsystem.h"
#include "Materials/MaterialInterface.h"
#include "Misc/App.h"
#include "PhysicalMaterials/PhysicalMaterial.h"
#include "TimerManager.h"
#include "UObject/ConstructorHelpers.h"

#define LOCTEXT_NAMESPACE "Hackeo"

namespace HackeoMateriales
{
	static const TCHAR* Base = TEXT("/Game/LevelPrototyping/Materials/MI_DefaultColorway.MI_DefaultColorway");
	static const TCHAR* Congelado = TEXT("/Game/Hackeo/Materiales/M_HackCongelado.M_HackCongelado");
	static const TCHAR* Bloqueo = TEXT("/Game/Hackeo/Materiales/M_HackBloqueo.M_HackBloqueo");
	static const TCHAR* Luz = TEXT("/Game/Hackeo/Materiales/M_HackLuz.M_HackLuz");
}

static UGolpeSubsystem* GetGolpe(const UObject* Contexto)
{
	const UWorld* World = Contexto ? Contexto->GetWorld() : nullptr;
	return World ? World->GetSubsystem<UGolpeSubsystem>() : nullptr;
}

// --- Base --------------------------------------------------------------------

AObjetoHackeable::AObjetoHackeable()
{
	PrimaryActorTick.bCanEverTick = false;
	Hackeable = CreateDefaultSubobject<UHackeableComponent>(TEXT("Hackeable"));

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CuboFinder(TEXT("/Engine/BasicShapes/Cube.Cube"));
	Cubo = CuboFinder.Object;
}

UStaticMeshComponent* AObjetoHackeable::CrearCaja(const TCHAR* Nombre, USceneComponent* Padre, const FVector& Tam, const FVector& BaseRelativa)
{
	UStaticMeshComponent* C = CreateDefaultSubobject<UStaticMeshComponent>(Nombre);
	C->SetStaticMesh(Cubo);
	if (Padre)
	{
		C->SetupAttachment(Padre);
	}
	C->SetRelativeScale3D(Tam / 100.f);
	C->SetRelativeLocation(BaseRelativa + FVector(0.f, 0.f, Tam.Z * 0.5f));
	C->SetCollisionProfileName(UCollisionProfile::BlockAllDynamic_ProfileName);
	C->SetMobility(EComponentMobility::Movable);
	return C;
}

FVector AObjetoHackeable::DireccionCamara(AActor* Instigador, bool bHorizontal)
{
	FVector Dir = Instigador ? Instigador->GetActorForwardVector() : FVector::ForwardVector;
	if (const APawn* Pawn = Cast<APawn>(Instigador))
	{
		if (const AController* C = Pawn->GetController())
		{
			FVector Loc;
			FRotator Rot;
			C->GetPlayerViewPoint(Loc, Rot);
			Dir = Rot.Vector();
		}
	}
	if (bHorizontal)
	{
		Dir.Z = 0.f;
	}
	return Dir.GetSafeNormal();
}

UMaterialInterface* AObjetoHackeable::CargarMaterial(const TCHAR* Ruta)
{
	return Cast<UMaterialInterface>(StaticLoadObject(UMaterialInterface::StaticClass(), nullptr, Ruta, nullptr, LOAD_NoWarn | LOAD_Quiet));
}

void AObjetoHackeable::AplicarMaterialBase()
{
	if (UMaterialInterface* Mat = CargarMaterial(HackeoMateriales::Base))
	{
		TArray<UStaticMeshComponent*> Mallas;
		GetComponents<UStaticMeshComponent>(Mallas);
		for (UStaticMeshComponent* M : Mallas)
		{
			M->SetMaterial(0, Mat);
		}
	}
}

// --- Contenedor --------------------------------------------------------------

AContenedorHackeable::AContenedorHackeable()
{
	// La raíz es la propia caja (necesario para simular física). El origen es el centro.
	Caja = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Caja"));
	Caja->SetStaticMesh(Cubo);
	Caja->SetCollisionProfileName(UCollisionProfile::BlockAllDynamic_ProfileName);
	Caja->SetMobility(EComponentMobility::Movable);
	RootComponent = Caja;
	SetActorScale3D(FVector(606.f, 244.f, 259.f) / 100.f);

	Hackeable->NombreObjeto = LOCTEXT("Contenedor", "Contenedor");
	Hackeable->Acciones = {
		FAccionHackeo(TEXT("Lanzar"), LOCTEXT("Lanzar", "Lanzar"), 20.f),
		FAccionHackeo(TEXT("Congelar"), LOCTEXT("Congelar", "Congelar"), 15.f),
	};
}

void AContenedorHackeable::BeginPlay()
{
	Super::BeginPlay();
	AplicarMaterialBase();
	MaterialOriginal = Caja->GetMaterial(0);
}

void AContenedorHackeable::EjecutarAccionHackeo(FName Accion, AActor* Instigador)
{
	if (Accion == TEXT("Lanzar")) { Lanzar(Instigador); }
	else if (Accion == TEXT("Congelar")) { Congelar(); }
}

void AContenedorHackeable::Lanzar(AActor* Instigador)
{
	if (bCongelado)
	{
		GetWorldTimerManager().ClearTimer(TimerCongelar);
		FinCongelar();
	}
	const FVector Dir = DireccionCamara(Instigador, false);
	Caja->SetSimulatePhysics(true);
	Caja->SetPhysicsLinearVelocity(Dir * VelocidadLanzar + FVector(0.f, 0.f, VelocidadLanzarArriba));
	Caja->SetPhysicsAngularVelocityInDegrees(FVector(FMath::FRandRange(-40.f, 40.f), FMath::FRandRange(-40.f, 40.f), FMath::FRandRange(-60.f, 60.f)));
	GetWorldTimerManager().SetTimer(TimerFisica, this, &AContenedorHackeable::FinFisica, DuracionFisica, false);
}

void AContenedorHackeable::FinFisica()
{
	if (bCongelado || !Caja->IsSimulatingPhysics())
	{
		return;
	}
	if (Caja->GetPhysicsLinearVelocity().Size() > 30.f)
	{
		GetWorldTimerManager().SetTimer(TimerFisica, this, &AContenedorHackeable::FinFisica, 1.f, false);
		return;
	}
	Caja->SetSimulatePhysics(false);
}

void AContenedorHackeable::Congelar()
{
	if (Caja->IsSimulatingPhysics())
	{
		VelocidadGuardada = Caja->GetPhysicsLinearVelocity();
		VelocidadAngularGuardada = Caja->GetPhysicsAngularVelocityInDegrees();
		Caja->SetSimulatePhysics(false);
		bFisicaTrasCongelar = true;
		GetWorldTimerManager().ClearTimer(TimerFisica);
	}
	bCongelado = true;
	if (UMaterialInterface* Mat = CargarMaterial(HackeoMateriales::Congelado))
	{
		Caja->SetMaterial(0, Mat);
	}
	GetWorldTimerManager().SetTimer(TimerCongelar, this, &AContenedorHackeable::FinCongelar, DuracionCongelar, false);
}

void AContenedorHackeable::FinCongelar()
{
	bCongelado = false;
	Caja->SetMaterial(0, MaterialOriginal);
	if (bFisicaTrasCongelar)
	{
		bFisicaTrasCongelar = false;
		Caja->SetSimulatePhysics(true);
		Caja->SetPhysicsLinearVelocity(VelocidadGuardada);
		Caja->SetPhysicsAngularVelocityInDegrees(VelocidadAngularGuardada);
		GetWorldTimerManager().SetTimer(TimerFisica, this, &AContenedorHackeable::FinFisica, DuracionFisica, false);
	}
}

// --- Puerta / persiana ---------------------------------------------------------

APuertaHackeable::APuertaHackeable()
{
	PrimaryActorTick.bCanEverTick = true;

	USceneComponent* Raiz = CreateDefaultSubobject<USceneComponent>(TEXT("Raiz"));
	RootComponent = Raiz;
	Bisagra = CreateDefaultSubobject<USceneComponent>(TEXT("Bisagra"));
	Bisagra->SetupAttachment(Raiz);
	Panel = CrearCaja(TEXT("Panel"), Bisagra, FVector(15.f, Ancho, Alto), FVector::ZeroVector);
	Candado = CrearCaja(TEXT("Candado"), Raiz, FVector(20.f, 40.f, 40.f), FVector::ZeroVector);
	Candado->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Candado->SetVisibility(false);

	Hackeable->NombreObjeto = LOCTEXT("Puerta", "Puerta");
	Hackeable->Acciones = {
		FAccionHackeo(TEXT("Abrir"), LOCTEXT("Abrir", "Abrir"), 12.f),
		FAccionHackeo(TEXT("Bloquear"), LOCTEXT("Bloquear", "Bloquear"), 8.f),
	};
	Colocar();
}

void APuertaHackeable::Colocar()
{
	Panel->SetRelativeScale3D(FVector(15.f, Ancho, Alto) / 100.f);
	if (Tipo == ETipoPuerta::Persiana)
	{
		Bisagra->SetRelativeLocation(FVector::ZeroVector);
		Panel->SetRelativeLocation(FVector(7.5f, 0.f, Alto * 0.5f));
		Hackeable->NombreObjeto = LOCTEXT("Persiana", "Persiana");
	}
	else
	{
		// La bisagra está en el lado -Y; el panel se extiende hacia +Y.
		Bisagra->SetRelativeLocation(FVector(0.f, -Ancho * 0.5f, 0.f));
		Panel->SetRelativeLocation(FVector(7.5f, Ancho * 0.5f, Alto * 0.5f));
		Hackeable->NombreObjeto = LOCTEXT("PuertaServicio", "Puerta de servicio");
	}
	Candado->SetRelativeLocation(FVector(25.f, 0.f, Alto * 0.45f));
}

void APuertaHackeable::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	Colocar();
}

void APuertaHackeable::BeginPlay()
{
	Super::BeginPlay();
	Colocar();
	AplicarMaterialBase();
	if (UMaterialInterface* Mat = CargarMaterial(HackeoMateriales::Bloqueo))
	{
		Candado->SetMaterial(0, Mat);
	}
	UInteraccionComponent::Registrar(this);
}

void APuertaHackeable::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	UInteraccionComponent::Desregistrar(this);
	Super::EndPlay(EndPlayReason);
}

bool APuertaHackeable::EstaDentro(const AActor* Quien) const
{
	return Quien && FVector::DotProduct(Quien->GetActorLocation() - GetActorLocation(), GetActorForwardVector()) < 0.f;
}

FVector APuertaHackeable::GetPuntoInteraccion() const
{
	return GetActorLocation() + FVector(0.f, 0.f, 100.f);
}

FText APuertaHackeable::GetTextoInteraccion(AActor* Quien) const
{
	if (bBloqueada)
	{
		return LOCTEXT("Bloqueada", "Bloqueada");
	}
	if (bAbierta)
	{
		return LOCTEXT("Cerrar", "Cerrar");
	}
	if (bCerradaConLlave && !EstaDentro(Quien))
	{
		return LOCTEXT("ConLlave", "Cerrada con llave");
	}
	return LOCTEXT("AbrirF", "Abrir");
}

bool APuertaHackeable::PuedeUsarse(AActor* Quien) const
{
	return !bBloqueada && (bAbierta || !bCerradaConLlave || EstaDentro(Quien));
}

void APuertaHackeable::Interactuar(AActor* Quien)
{
	if (PuedeUsarse(Quien))
	{
		bAbierta = !bAbierta;
	}
}

bool APuertaHackeable::PuedeEjecutarAccionHackeo(FName Accion) const
{
	if (bBloqueada)
	{
		return false;
	}
	if (Accion == TEXT("Abrir"))
	{
		return !bAbierta;
	}
	return true;
}

void APuertaHackeable::EjecutarAccionHackeo(FName Accion, AActor* Instigador)
{
	if (Accion == TEXT("Abrir"))
	{
		bCerradaConLlave = false;
		bAbierta = true;
		if (bAlarmaAlAbrir)
		{
			if (UGolpeSubsystem* Golpe = GetGolpe(this))
			{
				Golpe->ActivarAlerta(TEXT("SensorPersiana"));
			}
		}
	}
	else if (Accion == TEXT("Bloquear"))
	{
		bAbierta = false;
		bBloqueada = true;
		Candado->SetVisibility(true);
		Hackeable->RefrescarResaltado();
		GetWorldTimerManager().SetTimer(TimerBloqueo, this, &APuertaHackeable::FinBloqueo, DuracionBloqueo, false);
	}
}

void APuertaHackeable::FinBloqueo()
{
	bBloqueada = false;
	Candado->SetVisibility(false);
}

void APuertaHackeable::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	const float Objetivo = bAbierta ? 1.f : 0.f;
	if (Apertura != Objetivo)
	{
		const float Paso = static_cast<float>(FApp::GetDeltaTime()) / FMath::Max(DuracionMovimiento, 0.01f);
		Apertura = Objetivo > Apertura ? FMath::Min(Apertura + Paso, 1.f) : FMath::Max(Apertura - Paso, 0.f);
		const float A = FMath::SmoothStep(0.f, 1.f, Apertura);
		if (Tipo == ETipoPuerta::Persiana)
		{
			Panel->SetRelativeLocation(FVector(7.5f, 0.f, Alto * 0.5f + A * (Alto - 30.f)));
		}
		else
		{
			// Se abre hacia fuera.
			Bisagra->SetRelativeRotation(FRotator(0.f, -95.f * A, 0.f));
		}
	}
}

// --- Elevador de obra ------------------------------------------------------------

AElevadorObra::AElevadorObra()
{
	PrimaryActorTick.bCanEverTick = true;

	Raiz = CreateDefaultSubobject<USceneComponent>(TEXT("Raiz"));
	Raiz->SetMobility(EComponentMobility::Movable);
	RootComponent = Raiz;

	CrearCaja(TEXT("Base"), Raiz, FVector(320.f, 220.f, 30.f), FVector::ZeroVector);
	Tijera = CrearCaja(TEXT("Tijera"), Raiz, FVector(60.f, 160.f, 100.f), FVector::ZeroVector);
	Tijera->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	Cesta = CreateDefaultSubobject<USceneComponent>(TEXT("Cesta"));
	Cesta->SetupAttachment(Raiz);
	Cesta->SetMobility(EComponentMobility::Movable);
	Cesta->SetRelativeLocation(FVector(0.f, 0.f, 100.f));
	// El tablero queda con la cara de arriba en la altura de la cesta.
	Tablero = CrearCaja(TEXT("Tablero"), Cesta, FVector(300.f, 300.f, 30.f), FVector(0.f, 0.f, -30.f));
	CrearCaja(TEXT("Baranda"), Cesta, FVector(300.f, 8.f, 100.f), FVector(0.f, -146.f, 0.f));

	Hackeable->NombreObjeto = LOCTEXT("Elevador", "Elevador de obra");
	Hackeable->Acciones = {
		FAccionHackeo(TEXT("Subir"), LOCTEXT("Subir", "Subir"), 10.f),
		FAccionHackeo(TEXT("Bajar"), LOCTEXT("Bajar", "Bajar"), 10.f),
	};
}

void AElevadorObra::BeginPlay()
{
	Super::BeginPlay();
	AplicarMaterialBase();
	AlturaDesde = AlturaHasta = Cesta->GetRelativeLocation().Z;
}

bool AElevadorObra::PuedeEjecutarAccionHackeo(FName Accion) const
{
	if (bMoviendo)
	{
		return false;
	}
	if (Accion == TEXT("Subir")) { return Nivel < NivelesArriba; }
	if (Accion == TEXT("Bajar")) { return Nivel > 0; }
	return false;
}

void AElevadorObra::EjecutarAccionHackeo(FName Accion, AActor* Instigador)
{
	const int32 Delta = Accion == TEXT("Subir") ? 1 : (Accion == TEXT("Bajar") ? -1 : 0);
	if (Delta == 0)
	{
		return;
	}
	AlturaDesde = Cesta->GetRelativeLocation().Z;
	AlturaHasta = AlturaDesde + Delta * Paso;
	Nivel += Delta;
	TiempoMovimiento = 0.f;
	bMoviendo = true;
}

void AElevadorObra::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (!bMoviendo)
	{
		return;
	}
	// Tiempo real: responde igual dentro de la capa Código.
	TiempoMovimiento += static_cast<float>(FApp::GetDeltaTime());
	const float A = FMath::Clamp(TiempoMovimiento / FMath::Max(DuracionMovimiento, 0.01f), 0.f, 1.f);
	const float Z = FMath::Lerp(AlturaDesde, AlturaHasta, FMath::SmoothStep(0.f, 1.f, A));
	Cesta->SetRelativeLocation(FVector(0.f, 0.f, Z));
	Tijera->SetRelativeScale3D(FVector(0.6f, 1.6f, FMath::Max(Z - 30.f, 1.f) / 100.f));
	Tijera->SetRelativeLocation(FVector(0.f, 0.f, 30.f + (Z - 30.f) * 0.5f));
	if (A >= 1.f)
	{
		bMoviendo = false;
	}
}

// --- Grúa ----------------------------------------------------------------------

AGruaObra::AGruaObra()
{
	PrimaryActorTick.bCanEverTick = true;

	USceneComponent* Raiz = CreateDefaultSubobject<USceneComponent>(TEXT("Raiz"));
	Raiz->SetMobility(EComponentMobility::Movable);
	RootComponent = Raiz;

	Mastil = CrearCaja(TEXT("Mastil"), Raiz, FVector(150.f, 150.f, AlturaMastil), FVector::ZeroVector);
	Giro = CreateDefaultSubobject<USceneComponent>(TEXT("Giro"));
	Giro->SetupAttachment(Raiz);
	Giro->SetMobility(EComponentMobility::Movable);
	Pluma = CrearCaja(TEXT("Pluma"), Giro, FVector(Radio + 300.f, 80.f, 100.f), FVector::ZeroVector);
	Contrapluma = CrearCaja(TEXT("Contrapluma"), Giro, FVector(500.f, 80.f, 100.f), FVector::ZeroVector);
	Cable = CrearCaja(TEXT("Cable"), Giro, FVector(6.f, 6.f, 100.f), FVector::ZeroVector);
	Cable->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Carga = CrearCaja(TEXT("Carga"), Giro, FVector(400.f, 250.f, 40.f), FVector::ZeroVector);

	Hackeable->NombreObjeto = LOCTEXT("Grua", "Grúa");
	Hackeable->Acciones = {
		FAccionHackeo(TEXT("Elevar"), LOCTEXT("Elevar", "Subir/Bajar carga"), 12.f),
		FAccionHackeo(TEXT("Girar"), LOCTEXT("GirarGrua", "Girar 90°"), 12.f),
		FAccionHackeo(TEXT("Soltar"), LOCTEXT("Soltar", "Soltar carga"), 20.f),
	};
	Hackeable->Enfriamiento = 1.5f;

	AlturaCarga = AlturaObjetivo = AlturaAbajo;
	Colocar();
}

void AGruaObra::Colocar()
{
	Mastil->SetRelativeScale3D(FVector(150.f, 150.f, AlturaMastil) / 100.f);
	Mastil->SetRelativeLocation(FVector(0.f, 0.f, AlturaMastil * 0.5f));
	Giro->SetRelativeLocation(FVector(0.f, 0.f, AlturaMastil));
	Giro->SetRelativeRotation(FRotator(0.f, GiroActual, 0.f));
	Pluma->SetRelativeScale3D(FVector(Radio + 300.f, 80.f, 100.f) / 100.f);
	Pluma->SetRelativeLocation(FVector((Radio + 300.f) * 0.5f, 0.f, 50.f));
	Contrapluma->SetRelativeLocation(FVector(-250.f, 0.f, 50.f));

	if (!bSinCarga)
	{
		// La carga cuelga del extremo con la cara de arriba en AlturaCarga (medida desde la base).
		const float TopeRel = AlturaCarga - AlturaMastil;
		Carga->SetRelativeLocation(FVector(Radio, 0.f, TopeRel - 20.f));
		Carga->SetRelativeRotation(FRotator::ZeroRotator);
		const float Largo = FMath::Max(-TopeRel, 1.f);
		Cable->SetRelativeScale3D(FVector(0.06f, 0.06f, Largo / 100.f));
		Cable->SetRelativeLocation(FVector(Radio, 0.f, TopeRel + Largo * 0.5f));
	}
}

void AGruaObra::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	AlturaCarga = AlturaObjetivo = AlturaAbajo;
	Colocar();
}

void AGruaObra::BeginPlay()
{
	Super::BeginPlay();
	AplicarMaterialBase();
	if (UMaterialInterface* Mat = CargarMaterial(HackeoMateriales::Luz))
	{
		Carga->SetMaterial(0, CargarMaterial(HackeoMateriales::Base));
		Pluma->SetMaterial(0, Mat);
	}
	AlturaCarga = AlturaObjetivo = AlturaAbajo;
	Colocar();
}

bool AGruaObra::PuedeEjecutarAccionHackeo(FName Accion) const
{
	if (bSinCarga || bElevando || bGirando)
	{
		return false;
	}
	return true;
}

void AGruaObra::EjecutarAccionHackeo(FName Accion, AActor* Instigador)
{
	if (Accion == TEXT("Elevar"))
	{
		AlturaInicio = AlturaCarga;
		AlturaObjetivo = FMath::IsNearlyEqual(AlturaCarga, AlturaArriba, 5.f) ? AlturaAbajo : AlturaArriba;
		TiempoElevar = 0.f;
		bElevando = true;
	}
	else if (Accion == TEXT("Girar"))
	{
		GiroInicio = GiroActual;
		GiroObjetivo = GiroActual + 90.f;
		TiempoGiro = 0.f;
		bGirando = true;
	}
	else if (Accion == TEXT("Soltar"))
	{
		bSinCarga = true;
		Cable->SetVisibility(false);
		Carga->SetCollisionProfileName(UCollisionProfile::PhysicsActor_ProfileName);
		Carga->SetSimulatePhysics(true);
		GetWorldTimerManager().SetTimer(TimerCarga, this, &AGruaObra::NuevaCarga, TiempoNuevaCarga, false);
	}
}

void AGruaObra::NuevaCarga()
{
	Carga->SetSimulatePhysics(false);
	Carga->AttachToComponent(Giro, FAttachmentTransformRules::KeepWorldTransform);
	Carga->SetCollisionProfileName(UCollisionProfile::BlockAllDynamic_ProfileName);
	Cable->SetVisibility(true);
	bSinCarga = false;
	AlturaCarga = AlturaObjetivo = AlturaArriba;
	Colocar();
	Hackeable->RefrescarResaltado();
}

void AGruaObra::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	const float Dt = static_cast<float>(FApp::GetDeltaTime());

	if (bElevando)
	{
		TiempoElevar += Dt;
		const float A = FMath::Clamp(TiempoElevar / FMath::Max(DuracionElevar, 0.01f), 0.f, 1.f);
		AlturaCarga = FMath::Lerp(AlturaInicio, AlturaObjetivo, FMath::SmoothStep(0.f, 1.f, A));
		bElevando = A < 1.f;
		Colocar();
	}
	if (bGirando)
	{
		TiempoGiro += Dt;
		const float A = FMath::Clamp(TiempoGiro / FMath::Max(DuracionGiro, 0.01f), 0.f, 1.f);
		GiroActual = FMath::Lerp(GiroInicio, GiroObjetivo, FMath::SmoothStep(0.f, 1.f, A));
		if (A >= 1.f)
		{
			bGirando = false;
			GiroActual = FMath::Fmod(GiroObjetivo, 360.f);
		}
		Giro->SetRelativeRotation(FRotator(0.f, GiroActual, 0.f));
	}
}

// --- Cámara de seguridad ---------------------------------------------------------

ACamaraSeguridad::ACamaraSeguridad()
{
	PrimaryActorTick.bCanEverTick = true;

	USceneComponent* Raiz = CreateDefaultSubobject<USceneComponent>(TEXT("Raiz"));
	RootComponent = Raiz;
	Soporte = CrearCaja(TEXT("Soporte"), Raiz, FVector(40.f, 20.f, 20.f), FVector(-20.f, 0.f, -10.f));

	Cabezal = CreateDefaultSubobject<USceneComponent>(TEXT("Cabezal"));
	Cabezal->SetupAttachment(Raiz);
	Cabezal->SetMobility(EComponentMobility::Movable);
	Cuerpo = CrearCaja(TEXT("Cuerpo"), Cabezal, FVector(50.f, 22.f, 22.f), FVector(10.f, 0.f, -11.f));

	Cono = CreateDefaultSubobject<USpotLightComponent>(TEXT("Cono"));
	Cono->SetupAttachment(Cabezal);
	Cono->SetRelativeLocation(FVector(40.f, 0.f, 0.f));
	Cono->SetIntensityUnits(ELightUnits::Candelas);
	Cono->SetIntensity(60.f);
	Cono->SetCastShadows(false);

	Hackeable->NombreObjeto = LOCTEXT("Camara", "Cámara de seguridad");
	Hackeable->Acciones = {
		FAccionHackeo(TEXT("Bucle"), LOCTEXT("Bucle", "Bucle (10 s)"), 15.f),
		FAccionHackeo(TEXT("Girar"), LOCTEXT("GirarCamara", "Girar 90°"), 10.f),
		FAccionHackeo(TEXT("Apagar"), LOCTEXT("Apagar", "Apagar (30 s)"), 25.f),
	};
}

void ACamaraSeguridad::BeginPlay()
{
	Super::BeginPlay();
	AplicarMaterialBase();
	Cabezal->SetRelativeRotation(FRotator(-Inclinacion, 0.f, 0.f));
	Cono->SetOuterConeAngle(AnguloVision * 0.5f);
	Cono->SetInnerConeAngle(AnguloVision * 0.4f);
	Cono->SetAttenuationRadius(Alcance);
	GiroDesde = GiroHasta = 0.f;
	TiempoGiro = 1.f;
	ActualizarLuz();
}

bool ACamaraSeguridad::PuedeEjecutarAccionHackeo(FName Accion) const
{
	if (Accion == TEXT("Bucle")) { return !bApagada && BucleRestante <= 0.f; }
	if (Accion == TEXT("Apagar")) { return !bApagada; }
	return TiempoGiro >= 1.f;
}

void ACamaraSeguridad::EjecutarAccionHackeo(FName Accion, AActor* Instigador)
{
	if (Accion == TEXT("Bucle"))
	{
		BucleRestante = DuracionBucle;
		Deteccion = 0.f;
	}
	else if (Accion == TEXT("Girar"))
	{
		GiroDesde = GiroHasta;
		GiroHasta = GiroHasta + 90.f;
		TiempoGiro = 0.f;
	}
	else if (Accion == TEXT("Apagar"))
	{
		bApagada = true;
		Deteccion = 0.f;
		GetWorldTimerManager().SetTimer(TimerApagada, FTimerDelegate::CreateWeakLambda(this, [this]() { bApagada = false; }), DuracionApagada, false);
	}
	ActualizarLuz();
}

bool ACamaraSeguridad::VeAlJugador() const
{
	const APlayerController* PC = GetWorld()->GetFirstPlayerController();
	const APawn* Pawn = PC ? PC->GetPawn() : nullptr;
	if (!Pawn || Pawn->IsHidden())
	{
		return false;
	}
	const FVector Ojo = Cabezal->GetComponentLocation();
	const FVector Delante = Cabezal->GetForwardVector();
	const float CosMax = FMath::Cos(FMath::DegreesToRadians(AnguloVision * 0.5f));

	FCollisionQueryParams Params(SCENE_QUERY_STAT(CamaraSeguridad), false, this);
	// Comprueba el centro y la cabeza del jugador.
	for (const float Alto : { 0.f, 60.f })
	{
		const FVector Punto = Pawn->GetActorLocation() + FVector(0.f, 0.f, Alto);
		const FVector Hacia = Punto - Ojo;
		const float Dist = Hacia.Size();
		if (Dist > Alcance || FVector::DotProduct(Hacia / Dist, Delante) < CosMax)
		{
			continue;
		}
		FHitResult Hit;
		if (!GetWorld()->LineTraceSingleByChannel(Hit, Ojo, Punto, ECC_Visibility, Params) || Hit.GetActor() == Pawn)
		{
			return true;
		}
	}
	return false;
}

void ACamaraSeguridad::ActualizarLuz()
{
	Cono->SetVisibility(!bApagada);
	if (BucleRestante > 0.f)
	{
		Cono->SetLightColor(FLinearColor(0.f, 0.8f, 1.f));
	}
	else if (bViendo)
	{
		Cono->SetLightColor(FLinearColor(1.f, 0.05f, 0.05f));
	}
	else
	{
		Cono->SetLightColor(FLinearColor(1.f, 0.85f, 0.6f));
	}
}

void ACamaraSeguridad::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	const float Dt = static_cast<float>(FApp::GetDeltaTime());

	if (TiempoGiro < 1.f)
	{
		TiempoGiro = FMath::Min(TiempoGiro + Dt / 0.6f, 1.f);
		const float Yaw = FMath::Lerp(GiroDesde, GiroHasta, FMath::SmoothStep(0.f, 1.f, TiempoGiro));
		Cabezal->SetRelativeRotation(FRotator(-Inclinacion, Yaw, 0.f));
	}

	BucleRestante = FMath::Max(BucleRestante - Dt, 0.f);
	const bool bAntes = bViendo;
	bViendo = EstaOperativa() && VeAlJugador();
	Deteccion = bViendo ? FMath::Min(Deteccion + Dt / FMath::Max(TiempoDeteccion, 0.05f), 1.f) : FMath::Max(Deteccion - 0.5f * Dt, 0.f);

	if (UGolpeSubsystem* Golpe = GetGolpe(this))
	{
		Golpe->ReportarDeteccion(Deteccion);
	}
	if (bAntes != bViendo || BucleRestante > 0.f)
	{
		ActualizarLuz();
	}
}

// --- Coche aparcado ----------------------------------------------------------------

ACocheAparcado::ACocheAparcado()
{
	PrimaryActorTick.bCanEverTick = true;

	// El chasis (caja de colisión con física opcional) es la raíz; su centro está a 55 cm del suelo.
	Chasis = CreateDefaultSubobject<UBoxComponent>(TEXT("Chasis"));
	Chasis->SetBoxExtent(FVector(225.f, 95.f, 55.f));
	Chasis->SetCollisionProfileName(UCollisionProfile::BlockAllDynamic_ProfileName);
	Chasis->SetNotifyRigidBodyCollision(true);
	Chasis->SetMobility(EComponentMobility::Movable);
	RootComponent = Chasis;

	Carroceria = CrearCaja(TEXT("Carroceria"), Chasis, FVector(450.f, 190.f, 70.f), FVector(0.f, 0.f, -25.f));
	Cabina = CrearCaja(TEXT("Cabina"), Chasis, FVector(230.f, 170.f, 60.f), FVector(-20.f, 0.f, 45.f));
	Carroceria->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Cabina->SetCollisionProfileName(UCollisionProfile::BlockAllDynamic_ProfileName);

	int32 N = 0;
	for (const float SX : { -1.f, 1.f })
	{
		for (const float SY : { -1.f, 1.f })
		{
			UStaticMeshComponent* R = CrearCaja(*FString::Printf(TEXT("Rueda%d"), N++), Chasis, FVector(70.f, 30.f, 70.f), FVector(SX * 150.f, SY * 100.f, -55.f));
			R->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			Ruedas.Add(R);
		}
	}

	LuzIzquierda = CreateDefaultSubobject<UPointLightComponent>(TEXT("LuzIzquierda"));
	LuzIzquierda->SetupAttachment(Chasis);
	LuzIzquierda->SetRelativeLocation(FVector(230.f, -70.f, 10.f));
	LuzDerecha = CreateDefaultSubobject<UPointLightComponent>(TEXT("LuzDerecha"));
	LuzDerecha->SetupAttachment(Chasis);
	LuzDerecha->SetRelativeLocation(FVector(230.f, 70.f, 10.f));
	for (UPointLightComponent* L : { LuzIzquierda.Get(), LuzDerecha.Get() })
	{
		L->SetIntensityUnits(ELightUnits::Candelas);
		L->SetIntensity(0.f);
		L->SetAttenuationRadius(800.f);
		L->SetLightColor(FLinearColor(1.f, 0.55f, 0.1f));
		L->SetCastShadows(false);
	}

	Hackeable->NombreObjeto = LOCTEXT("Coche", "Coche aparcado");
	Hackeable->Acciones = {
		FAccionHackeo(TEXT("Abrir"), LOCTEXT("AbrirCoche", "Abrir"), 10.f),
		FAccionHackeo(TEXT("Alarma"), LOCTEXT("Alarma", "Alarma"), 15.f),
		FAccionHackeo(TEXT("Freno"), LOCTEXT("Freno", "Soltar freno"), 15.f),
	};
}

void ACocheAparcado::BeginPlay()
{
	Super::BeginPlay();
	AplicarMaterialBase();
	Chasis->OnComponentHit.AddDynamic(this, &ACocheAparcado::AlGolpear);
	UInteraccionComponent::Registrar(this);
}

void ACocheAparcado::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	UInteraccionComponent::Desregistrar(this);
	Super::EndPlay(EndPlayReason);
}

bool ACocheAparcado::PuedeEjecutarAccionHackeo(FName Accion) const
{
	if (Accion == TEXT("Abrir")) { return !bAbierto; }
	if (Accion == TEXT("Alarma")) { return AlarmaRestante <= 0.f; }
	if (Accion == TEXT("Freno")) { return !bFrenoSuelto && !Conductor.IsValid(); }
	return false;
}

void ACocheAparcado::EjecutarAccionHackeo(FName Accion, AActor* Instigador)
{
	if (Accion == TEXT("Abrir"))
	{
		bAbierto = true;
		Parpadeo = 0.6f; // doble destello de "abierto"
	}
	else if (Accion == TEXT("Alarma"))
	{
		AlarmaRestante = DuracionAlarma;
		SiguientePitido = 0.f;
		if (UGolpeSubsystem* Golpe = GetGolpe(this))
		{
			Golpe->Distraccion(GetActorLocation(), RadioDistraccion);
		}
	}
	else if (Accion == TEXT("Freno"))
	{
		bFrenoSuelto = true;
		UPhysicalMaterial* Resbaladizo = NewObject<UPhysicalMaterial>(this);
		Resbaladizo->Friction = 0.02f;
		Resbaladizo->StaticFriction = 0.02f;
		Chasis->SetPhysMaterialOverride(Resbaladizo);
		Chasis->SetMassOverrideInKg(NAME_None, 1200.f, true);
		Chasis->SetLinearDamping(0.05f);
		Chasis->SetAngularDamping(4.f);
		Chasis->SetSimulatePhysics(true);
		Chasis->SetPhysicsLinearVelocity(GetActorForwardVector() * VelocidadEmpujon);
	}
}

void ACocheAparcado::AlGolpear(UPrimitiveComponent* Propio, AActor* Otro, UPrimitiveComponent* OtroComp, FVector Impulso, const FHitResult& Hit)
{
	if (ABarreraLigera* Barrera = Cast<ABarreraLigera>(Otro))
	{
		const FVector Vel = Chasis->GetPhysicsLinearVelocity();
		if (Vel.Size() >= Barrera->VelocidadRotura)
		{
			Barrera->Romper(Vel.GetSafeNormal());
		}
	}
}

FText ACocheAparcado::GetTextoInteraccion(AActor* Quien) const
{
	if (Conductor.IsValid())
	{
		return LOCTEXT("Salir", "Salir");
	}
	return bAbierto ? LOCTEXT("Entrar", "Entrar") : LOCTEXT("CocheCerrado", "Cerrado");
}

bool ACocheAparcado::PuedeUsarse(AActor* Quien) const
{
	return Conductor.IsValid() || bAbierto;
}

void ACocheAparcado::Interactuar(AActor* Quien)
{
	if (Conductor.IsValid())
	{
		Salir();
	}
	else if (bAbierto)
	{
		Entrar(Quien);
	}
}

void ACocheAparcado::Entrar(AActor* Quien)
{
	ACharacter* Personaje = Cast<ACharacter>(Quien);
	if (!Personaje)
	{
		return;
	}
	Conductor = Personaje;
	Personaje->GetCharacterMovement()->DisableMovement();
	Personaje->SetActorEnableCollision(false);
	Personaje->SetActorHiddenInGame(true);
	Personaje->AttachToComponent(Chasis, FAttachmentTransformRules::SnapToTargetNotIncludingScale);
	Personaje->SetActorRelativeLocation(FVector(-20.f, 0.f, 60.f));
	if (UInteraccionComponent* I = Personaje->FindComponentByClass<UInteraccionComponent>())
	{
		I->ObjetivoForzado = this;
	}
}

void ACocheAparcado::Salir()
{
	ACharacter* Personaje = Cast<ACharacter>(Conductor.Get());
	Conductor.Reset();
	if (!Personaje)
	{
		return;
	}
	Personaje->DetachFromActor(FDetachmentTransformRules::KeepWorldTransform);
	Personaje->SetActorLocation(GetActorLocation() + GetActorRightVector() * -180.f + FVector(0.f, 0.f, 60.f), false, nullptr, ETeleportType::TeleportPhysics);
	Personaje->SetActorRotation(FRotator(0.f, GetActorRotation().Yaw, 0.f));
	Personaje->SetActorHiddenInGame(false);
	Personaje->SetActorEnableCollision(true);
	Personaje->GetCharacterMovement()->SetMovementMode(MOVE_Walking);
	if (UInteraccionComponent* I = Personaje->FindComponentByClass<UInteraccionComponent>())
	{
		I->ObjetivoForzado.Reset();
	}
}

void ACocheAparcado::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	const float Dt = static_cast<float>(FApp::GetDeltaTime());

	float Intensidad = 0.f;
	if (AlarmaRestante > 0.f)
	{
		AlarmaRestante -= Dt;
		const bool bEncendida = FMath::Fmod(AlarmaRestante, 0.5f) > 0.25f;
		Intensidad = bEncendida ? 300.f : 0.f;
		SiguientePitido -= Dt;
		if (SiguientePitido <= 0.f)
		{
			SiguientePitido = 0.5f;
			if (UGolpeSubsystem* Golpe = GetGolpe(this))
			{
				Golpe->SonarAviso(GetActorLocation(), 0.8f, 2.f);
			}
		}
	}
	else if (Parpadeo > 0.f)
	{
		Parpadeo -= Dt;
		Intensidad = FMath::Fmod(Parpadeo, 0.3f) > 0.15f ? 200.f : 0.f;
	}
	LuzIzquierda->SetIntensity(Intensidad);
	LuzDerecha->SetIntensity(Intensidad);
}

// --- Cajero ----------------------------------------------------------------------------

ACajeroHackeable::ACajeroHackeable()
{
	PrimaryActorTick.bCanEverTick = true;

	USceneComponent* Raiz = CreateDefaultSubobject<USceneComponent>(TEXT("Raiz"));
	RootComponent = Raiz;
	// Empotrado en la pared, sobresale hacia +X.
	Cuerpo = CrearCaja(TEXT("Cuerpo"), Raiz, FVector(40.f, 80.f, 190.f), FVector(20.f, 0.f, 0.f));
	Pantalla = CrearCaja(TEXT("Pantalla"), Raiz, FVector(6.f, 50.f, 35.f), FVector(42.f, 0.f, 120.f));
	Pantalla->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	Hackeable->NombreObjeto = LOCTEXT("Cajero", "Cajero automático");
	Hackeable->Acciones = {
		FAccionHackeo(TEXT("Extraer"), LOCTEXT("Extraer", "Extraer dinero"), 35.f),
	};
}

void ACajeroHackeable::BeginPlay()
{
	Super::BeginPlay();
	AplicarMaterialBase();
	if (UMaterialInterface* Mat = CargarMaterial(HackeoMateriales::Congelado))
	{
		Pantalla->SetMaterial(0, Mat);
	}
}

bool ACajeroHackeable::PuedeEjecutarAccionHackeo(FName Accion) const
{
	return !bVacio && ExtraccionRestante <= 0.f;
}

void ACajeroHackeable::EjecutarAccionHackeo(FName Accion, AActor* Instigador)
{
	if (Accion != TEXT("Extraer"))
	{
		return;
	}
	ExtraccionRestante = TiempoExtraccion;

	// Si una cámara operativa vigila la zona, la extracción salta la alarma.
	for (TActorIterator<ACamaraSeguridad> It(GetWorld()); It; ++It)
	{
		if (It->EstaOperativa() && FVector::Dist(It->GetActorLocation(), GetActorLocation()) <= RadioCamaras)
		{
			if (UGolpeSubsystem* Golpe = GetGolpe(this))
			{
				Golpe->ActivarAlerta(TEXT("Cajero"));
			}
			break;
		}
	}
}

void ACajeroHackeable::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (ExtraccionRestante <= 0.f)
	{
		return;
	}
	ExtraccionRestante -= static_cast<float>(FApp::GetDeltaTime());
	if (ExtraccionRestante <= 0.f)
	{
		ExtraccionRestante = 0.f;
		bVacio = true;
		if (UGolpeSubsystem* Golpe = GetGolpe(this))
		{
			Golpe->SumarDinero(FMath::RandRange(DineroMin, DineroMax));
			Golpe->SonarAviso(GetActorLocation(), 0.7f, 1.8f);
		}
		if (UMaterialInterface* Mat = CargarMaterial(HackeoMateriales::Base))
		{
			Pantalla->SetMaterial(0, Mat);
		}
	}
}

#undef LOCTEXT_NAMESPACE
