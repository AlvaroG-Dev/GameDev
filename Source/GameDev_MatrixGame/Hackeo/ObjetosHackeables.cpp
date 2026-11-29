// Objetos hackeables de prueba del H2.

#include "Hackeo/ObjetosHackeables.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/CollisionProfile.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/Controller.h"
#include "GameFramework/Pawn.h"
#include "Materials/MaterialInterface.h"
#include "Misc/App.h"
#include "TimerManager.h"
#include "UObject/ConstructorHelpers.h"

#define LOCTEXT_NAMESPACE "Hackeo"

namespace HackeoMateriales
{
	static const TCHAR* Base = TEXT("/Game/LevelPrototyping/Materials/MI_DefaultColorway.MI_DefaultColorway");
	static const TCHAR* Fantasma = TEXT("/Game/Hackeo/Materiales/M_HackFantasma.M_HackFantasma");
	static const TCHAR* Congelado = TEXT("/Game/Hackeo/Materiales/M_HackCongelado.M_HackCongelado");
	static const TCHAR* Chispa = TEXT("/Game/Hackeo/Materiales/M_HackChispa.M_HackChispa");
	static const TCHAR* Bloqueo = TEXT("/Game/Hackeo/Materiales/M_HackBloqueo.M_HackBloqueo");
	static const TCHAR* Luz = TEXT("/Game/Hackeo/Materiales/M_HackLuz.M_HackLuz");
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
		FAccionHackeo(TEXT("Fantasma"), LOCTEXT("Fantasma", "Fantasma"), 15.f),
		FAccionHackeo(TEXT("Congelar"), LOCTEXT("Congelar", "Congelar"), 15.f),
	};
}

void AContenedorHackeable::BeginPlay()
{
	Super::BeginPlay();
	if (UMaterialInterface* Mat = CargarMaterial(HackeoMateriales::Base))
	{
		Caja->SetMaterial(0, Mat);
	}
	MaterialOriginal = Caja->GetMaterial(0);
}

void AContenedorHackeable::EjecutarAccionHackeo(FName Accion, AActor* Instigador)
{
	if (Accion == TEXT("Lanzar")) { Lanzar(Instigador); }
	else if (Accion == TEXT("Fantasma")) { Fantasma(); }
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
	Caja->SetPhysicsAngularVelocityInDegrees(FVector(FMath::FRandRange(-60.f, 60.f), FMath::FRandRange(-60.f, 60.f), FMath::FRandRange(-90.f, 90.f)));
	GetWorldTimerManager().SetTimer(TimerFisica, this, &AContenedorHackeable::FinFisica, DuracionFisica, false);
}

void AContenedorHackeable::FinFisica()
{
	if (bCongelado || !Caja->IsSimulatingPhysics())
	{
		return;
	}
	// Si aún se mueve, espera un poco más.
	if (Caja->GetPhysicsLinearVelocity().Size() > 30.f)
	{
		GetWorldTimerManager().SetTimer(TimerFisica, this, &AContenedorHackeable::FinFisica, 1.f, false);
		return;
	}
	Caja->SetSimulatePhysics(false);
}

void AContenedorHackeable::Fantasma()
{
	Caja->SetCollisionResponseToChannel(ECC_Pawn, ECR_Ignore);
	Caja->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);
	if (UMaterialInterface* Mat = CargarMaterial(HackeoMateriales::Fantasma))
	{
		Caja->SetMaterial(0, Mat);
	}
	GetWorldTimerManager().SetTimer(TimerFantasma, this, &AContenedorHackeable::FinFantasma, DuracionFantasma, false);
}

void AContenedorHackeable::FinFantasma()
{
	Caja->SetCollisionResponseToChannel(ECC_Pawn, ECR_Block);
	Caja->SetCollisionResponseToChannel(ECC_Camera, ECR_Block);
	Caja->SetMaterial(0, bCongelado ? CargarMaterial(HackeoMateriales::Congelado) : MaterialOriginal.Get());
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
	if (!GetWorldTimerManager().IsTimerActive(TimerFantasma))
	{
		if (UMaterialInterface* Mat = CargarMaterial(HackeoMateriales::Congelado))
		{
			Caja->SetMaterial(0, Mat);
		}
	}
	GetWorldTimerManager().SetTimer(TimerCongelar, this, &AContenedorHackeable::FinCongelar, DuracionCongelar, false);
}

void AContenedorHackeable::FinCongelar()
{
	bCongelado = false;
	if (!GetWorldTimerManager().IsTimerActive(TimerFantasma))
	{
		Caja->SetMaterial(0, MaterialOriginal);
	}
	if (bFisicaTrasCongelar)
	{
		bFisicaTrasCongelar = false;
		Caja->SetSimulatePhysics(true);
		Caja->SetPhysicsLinearVelocity(VelocidadGuardada);
		Caja->SetPhysicsAngularVelocityInDegrees(VelocidadAngularGuardada);
		GetWorldTimerManager().SetTimer(TimerFisica, this, &AContenedorHackeable::FinFisica, DuracionFisica, false);
	}
}

// --- Farola ------------------------------------------------------------------

AFarolaHackeable::AFarolaHackeable()
{
	PrimaryActorTick.bCanEverTick = true;

	USceneComponent* Raiz = CreateDefaultSubobject<USceneComponent>(TEXT("Raiz"));
	RootComponent = Raiz;

	Poste = CrearCaja(TEXT("Poste"), Raiz, FVector(25.f, 25.f, AlturaPoste), FVector::ZeroVector);
	Brazo = CrearCaja(TEXT("Brazo"), Raiz, FVector(170.f, 14.f, 14.f), FVector::ZeroVector);
	Cabeza = CrearCaja(TEXT("Cabeza"), Raiz, FVector(50.f, 30.f, 18.f), FVector::ZeroVector);

	Luz = CreateDefaultSubobject<UPointLightComponent>(TEXT("Luz"));
	Luz->SetupAttachment(Raiz);
	Luz->SetIntensityUnits(ELightUnits::Candelas);
	Luz->SetIntensity(40.f);
	Luz->SetAttenuationRadius(1600.f);
	Luz->SetLightColor(FLinearColor(1.f, 0.78f, 0.5f));
	Luz->SetCastShadows(false);

	Hackeable->NombreObjeto = LOCTEXT("Farola", "Farola");
	Hackeable->Acciones = {
		FAccionHackeo(TEXT("Apagar"), LOCTEXT("Apagar", "Apagar"), 10.f),
		FAccionHackeo(TEXT("Parpadeo"), LOCTEXT("Parpadeo", "Parpadeo"), 8.f),
		FAccionHackeo(TEXT("Reventar"), LOCTEXT("Reventar", "Reventar"), 25.f),
	};

	Colocar();
}

void AFarolaHackeable::Colocar()
{
	Poste->SetRelativeScale3D(FVector(25.f, 25.f, AlturaPoste) / 100.f);
	Poste->SetRelativeLocation(FVector(0.f, 0.f, AlturaPoste * 0.5f));
	Brazo->SetRelativeLocation(FVector(80.f, 0.f, AlturaPoste - 20.f + 7.f));
	Cabeza->SetRelativeLocation(FVector(160.f, 0.f, AlturaPoste - 35.f + 9.f));
	Luz->SetRelativeLocation(FVector(160.f, 0.f, AlturaPoste - 60.f));
}

void AFarolaHackeable::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	Colocar();
}

void AFarolaHackeable::BeginPlay()
{
	Super::BeginPlay();
	IntensidadBase = Luz->Intensity;
	if (UMaterialInterface* Mat = CargarMaterial(HackeoMateriales::Base))
	{
		Poste->SetMaterial(0, Mat);
		Brazo->SetMaterial(0, Mat);
	}
	SetLuz(true);
}

void AFarolaHackeable::SetLuz(bool bEncendida)
{
	Luz->SetIntensity(bEncendida ? IntensidadBase : 0.f);
	UMaterialInterface* Mat = CargarMaterial(bEncendida ? HackeoMateriales::Luz : HackeoMateriales::Base);
	if (Mat)
	{
		Cabeza->SetMaterial(0, Mat);
	}
}

void AFarolaHackeable::EjecutarAccionHackeo(FName Accion, AActor* Instigador)
{
	if (bReventada)
	{
		return;
	}
	if (Accion == TEXT("Apagar"))
	{
		ParpadeoRestante = 0.f;
		SetLuz(false);
		GetWorldTimerManager().SetTimer(TimerApagar, FTimerDelegate::CreateWeakLambda(this, [this]()
		{
			if (!bReventada) { SetLuz(true); }
		}), DuracionApagar, false);
	}
	else if (Accion == TEXT("Parpadeo"))
	{
		// TODO(IA): más adelante el parpadeo distraerá a los guardias cercanos.
		GetWorldTimerManager().ClearTimer(TimerApagar);
		ParpadeoRestante = DuracionParpadeo;
		SiguienteCambio = 0.f;
	}
	else if (Accion == TEXT("Reventar"))
	{
		bReventada = true;
		ParpadeoRestante = 0.f;
		GetWorldTimerManager().ClearTimer(TimerApagar);
		SetLuz(false);

		const FVector Origen = Cabeza->GetComponentLocation();
		UMaterialInterface* MatChispa = CargarMaterial(HackeoMateriales::Chispa);
		for (int32 I = 0; I < NumChispas; ++I)
		{
			FActorSpawnParameters Params;
			Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
			if (AChispaHackeo* Chispa = GetWorld()->SpawnActor<AChispaHackeo>(Origen, FRotator::ZeroRotator, Params))
			{
				if (MatChispa)
				{
					Chispa->Malla->SetMaterial(0, MatChispa);
				}
				const FVector Vel = FMath::VRand() * FMath::FRandRange(150.f, 500.f) + FVector(0.f, 0.f, 150.f);
				Chispa->Malla->SetPhysicsLinearVelocity(Vel);
			}
		}
	}
}

void AFarolaHackeable::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	if (ParpadeoRestante > 0.f)
	{
		const float Dt = static_cast<float>(FApp::GetDeltaTime());
		ParpadeoRestante -= Dt;
		SiguienteCambio -= Dt;
		if (ParpadeoRestante <= 0.f)
		{
			SetLuz(true);
		}
		else if (SiguienteCambio <= 0.f)
		{
			SetLuz(FMath::RandBool());
			SiguienteCambio = FMath::FRandRange(0.04f, 0.18f);
		}
	}
}

// --- Persiana ----------------------------------------------------------------

APersianaHackeable::APersianaHackeable()
{
	PrimaryActorTick.bCanEverTick = true;

	USceneComponent* Raiz = CreateDefaultSubobject<USceneComponent>(TEXT("Raiz"));
	RootComponent = Raiz;

	// La persiana mira hacia +X (la calle); el panel va pegado a la fachada.
	Panel = CrearCaja(TEXT("Panel"), Raiz, FVector(15.f, Ancho, Alto), FVector(7.5f, 0.f, 0.f));
	Candado = CrearCaja(TEXT("Candado"), Raiz, FVector(20.f, 50.f, 50.f), FVector(25.f, 0.f, Alto * 0.4f));
	Candado->SetVisibility(false);
	Candado->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	Hackeable->NombreObjeto = LOCTEXT("Persiana", "Persiana");
	Hackeable->Acciones = {
		FAccionHackeo(TEXT("Abrir"), LOCTEXT("Abrir", "Abrir"), 8.f),
		FAccionHackeo(TEXT("Bloquear"), LOCTEXT("Bloquear", "Bloquear"), 10.f),
		FAccionHackeo(TEXT("Borrar"), LOCTEXT("Borrar", "Borrar"), 20.f),
	};
}

bool APersianaHackeable::PuedeEjecutarAccionHackeo(FName Accion) const
{
	if (bBorrada)
	{
		return false;
	}
	if (Accion == TEXT("Abrir"))
	{
		return !bBloqueada;
	}
	return true;
}

void APersianaHackeable::EjecutarAccionHackeo(FName Accion, AActor* Instigador)
{
	if (Accion == TEXT("Abrir"))
	{
		bAbierta = !bAbierta;
	}
	else if (Accion == TEXT("Bloquear"))
	{
		bAbierta = false;
		bBloqueada = true;
		Candado->SetVisibility(true);
		if (UMaterialInterface* Mat = CargarMaterial(HackeoMateriales::Bloqueo))
		{
			Candado->SetMaterial(0, Mat);
		}
		Hackeable->RefrescarResaltado();
		GetWorldTimerManager().SetTimer(TimerBloqueo, this, &APersianaHackeable::FinBloqueo, DuracionBloqueo, false);
	}
	else if (Accion == TEXT("Borrar"))
	{
		bBorrada = true;
		Panel->SetVisibility(false);
		Panel->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Candado->SetVisibility(false);
		GetWorldTimerManager().SetTimer(TimerBorrar, this, &APersianaHackeable::FinBorrar, DuracionBorrar, false);
	}
}

void APersianaHackeable::FinBloqueo()
{
	bBloqueada = false;
	Candado->SetVisibility(false);
}

void APersianaHackeable::FinBorrar()
{
	bBorrada = false;
	Panel->SetVisibility(true);
	Panel->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
	Candado->SetVisibility(bBloqueada);
	Hackeable->RefrescarResaltado();
}

void APersianaHackeable::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	const float Objetivo = bAbierta ? 1.f : 0.f;
	if (Apertura != Objetivo)
	{
		const float Paso = static_cast<float>(FApp::GetDeltaTime()) / FMath::Max(DuracionMovimiento, 0.01f);
		Apertura = Objetivo > Apertura ? FMath::Min(Apertura + Paso, 1.f) : FMath::Max(Apertura - Paso, 0.f);
		const float Subida = FMath::SmoothStep(0.f, 1.f, Apertura) * (Alto - 30.f);
		Panel->SetRelativeLocation(FVector(7.5f, 0.f, Alto * 0.5f + Subida));
	}
}

// --- Plataforma --------------------------------------------------------------

APlataformaHackeable::APlataformaHackeable()
{
	PrimaryActorTick.bCanEverTick = true;

	Raiz = CreateDefaultSubobject<USceneComponent>(TEXT("Raiz"));
	Raiz->SetMobility(EComponentMobility::Movable);
	RootComponent = Raiz;

	// El origen del actor es el centro de la cara de arriba.
	Tablero = CrearCaja(TEXT("Tablero"), Raiz, FVector(300.f, 300.f, 40.f), FVector(0.f, 0.f, -40.f));
	Puente = CrearCaja(TEXT("Puente"), Raiz, FVector(100.f, 200.f, 25.f), FVector(0.f, 0.f, -25.f));
	Puente->SetVisibility(false);
	Puente->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	Hackeable->NombreObjeto = LOCTEXT("Plataforma", "Plataforma");
	Hackeable->Acciones = {
		FAccionHackeo(TEXT("Subir"), LOCTEXT("Subir", "Subir"), 12.f),
		FAccionHackeo(TEXT("Bajar"), LOCTEXT("Bajar", "Bajar"), 12.f),
		FAccionHackeo(TEXT("Puente"), LOCTEXT("Puente", "Puente"), 18.f),
	};
}

void APlataformaHackeable::BeginPlay()
{
	Super::BeginPlay();
	PosicionInicial = GetActorLocation();
	if (UMaterialInterface* Mat = CargarMaterial(HackeoMateriales::Base))
	{
		Tablero->SetMaterial(0, Mat);
		Puente->SetMaterial(0, Mat);
	}
}

bool APlataformaHackeable::PuedeEjecutarAccionHackeo(FName Accion) const
{
	if (Accion == TEXT("Subir"))
	{
		return !bMoviendo && Nivel < NivelesArriba;
	}
	if (Accion == TEXT("Bajar"))
	{
		return !bMoviendo && Nivel > -NivelesAbajo;
	}
	if (Accion == TEXT("Puente"))
	{
		return ObjetivoPuente <= 0.f && ExtensionPuente <= 0.f;
	}
	return false;
}

void APlataformaHackeable::EjecutarAccionHackeo(FName Accion, AActor* Instigador)
{
	if (Accion == TEXT("Subir")) { Mover(+1); }
	else if (Accion == TEXT("Bajar")) { Mover(-1); }
	else if (Accion == TEXT("Puente")) { ExtenderPuente(Instigador); }
}

void APlataformaHackeable::Mover(int32 Delta)
{
	Nivel = FMath::Clamp(Nivel + Delta, -NivelesAbajo, NivelesArriba);
	Origen = GetActorLocation();
	Destino = PosicionInicial + FVector(0.f, 0.f, Nivel * Paso);
	TiempoMovimiento = 0.f;
	bMoviendo = true;
}

void APlataformaHackeable::ExtenderPuente(AActor* Instigador)
{
	// Hacia donde mira la cámara, ajustado al eje de la plataforma más cercano.
	const FVector DirMundo = DireccionCamara(Instigador, true);
	const FVector Local = GetActorTransform().InverseTransformVectorNoScale(DirMundo);
	FVector Eje = FMath::Abs(Local.X) >= FMath::Abs(Local.Y) ? FVector(FMath::Sign(Local.X), 0.f, 0.f) : FVector(0.f, FMath::Sign(Local.Y), 0.f);
	if (Eje.IsNearlyZero())
	{
		Eje = FVector::ForwardVector;
	}
	DireccionPuente = Eje;
	ObjetivoPuente = LargoPuente;
	Puente->SetRelativeRotation(DireccionPuente.Rotation());
	Puente->SetVisibility(true);
	Puente->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
	Hackeable->RefrescarResaltado();
	GetWorldTimerManager().SetTimer(TimerPuente, this, &APlataformaHackeable::RecogerPuente, DuracionPuente, false);
}

void APlataformaHackeable::RecogerPuente()
{
	ObjetivoPuente = 0.f;
}

void APlataformaHackeable::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	// Las animaciones del hackeo van en tiempo real para que respondan igual dentro de la capa.
	const float Dt = static_cast<float>(FApp::GetDeltaTime());

	if (bMoviendo)
	{
		TiempoMovimiento += Dt;
		const float Alpha = FMath::Clamp(TiempoMovimiento / FMath::Max(DuracionMovimiento, 0.01f), 0.f, 1.f);
		SetActorLocation(FMath::Lerp(Origen, Destino, FMath::SmoothStep(0.f, 1.f, Alpha)));
		if (Alpha >= 1.f)
		{
			bMoviendo = false;
		}
	}

	if (ExtensionPuente != ObjetivoPuente)
	{
		const float Velocidad = LargoPuente / FMath::Max(DuracionExtenderPuente, 0.01f);
		ExtensionPuente = ObjetivoPuente > ExtensionPuente
			? FMath::Min(ExtensionPuente + Velocidad * Dt, ObjetivoPuente)
			: FMath::Max(ExtensionPuente - Velocidad * Dt, ObjetivoPuente);

		if (ExtensionPuente <= 1.f && ObjetivoPuente <= 0.f)
		{
			ExtensionPuente = 0.f;
			Puente->SetVisibility(false);
			Puente->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		}
		else
		{
			// Empieza en el borde de la plataforma (150 cm) y crece hacia fuera.
			Puente->SetRelativeScale3D(FVector(FMath::Max(ExtensionPuente, 1.f) / 100.f, 2.f, 0.25f));
			Puente->SetRelativeLocation(DireccionPuente * (150.f + ExtensionPuente * 0.5f) + FVector(0.f, 0.f, -12.5f));
		}
	}
}

// --- Chispa ------------------------------------------------------------------

AChispaHackeo::AChispaHackeo()
{
	InitialLifeSpan = 1.5f;

	Malla = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Malla"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> CuboFinder(TEXT("/Engine/BasicShapes/Cube.Cube"));
	Malla->SetStaticMesh(CuboFinder.Object);
	Malla->SetMobility(EComponentMobility::Movable);
	Malla->SetCollisionProfileName(UCollisionProfile::PhysicsActor_ProfileName);
	Malla->SetCollisionResponseToChannel(ECC_Pawn, ECR_Ignore);
	Malla->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);
	Malla->SetSimulatePhysics(true);
	Malla->SetRelativeScale3D(FVector(0.06f));
	Malla->SetCastShadow(false);
	RootComponent = Malla;
}

#undef LOCTEXT_NAMESPACE
