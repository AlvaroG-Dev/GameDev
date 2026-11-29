// Actores del golpe.

#include "Golpe/ActoresGolpe.h"
#include "Components/BoxComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/CollisionProfile.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "Materials/MaterialInterface.h"
#include "UObject/ConstructorHelpers.h"

#define LOCTEXT_NAMESPACE "Golpe"

// --- Misión --------------------------------------------------------------------

AMisionGolpe::AMisionGolpe()
{
	Titulo = LOCTEXT("TituloPorDefecto", "Golpe");
}

void AMisionGolpe::BeginPlay()
{
	Super::BeginPlay();
	if (UGolpeSubsystem* Golpe = GetWorld()->GetSubsystem<UGolpeSubsystem>())
	{
		Golpe->IniciarGolpe(Titulo, Objetivos);
	}
}

// --- Base greybox ----------------------------------------------------------------

AActorGreybox::AActorGreybox()
{
	static ConstructorHelpers::FObjectFinder<UStaticMesh> CuboFinder(TEXT("/Engine/BasicShapes/Cube.Cube"));
	Cubo = CuboFinder.Object;
}

UStaticMeshComponent* AActorGreybox::CrearCaja(const TCHAR* Nombre, USceneComponent* Padre, const FVector& Tam, const FVector& BaseRelativa)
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
	return C;
}

static UMaterialInterface* CargarMaterialGolpe(const TCHAR* Ruta)
{
	return Cast<UMaterialInterface>(StaticLoadObject(UMaterialInterface::StaticClass(), nullptr, Ruta, nullptr, LOAD_NoWarn | LOAD_Quiet));
}

// --- Botín -----------------------------------------------------------------------

ABolsaDinero::ABolsaDinero()
{
	USceneComponent* Raiz = CreateDefaultSubobject<USceneComponent>(TEXT("Raiz"));
	RootComponent = Raiz;
	Bolsa = CrearCaja(TEXT("Bolsa"), Raiz, FVector(60.f, 40.f, 35.f), FVector::ZeroVector);
	Bolsa->SetCollisionProfileName(UCollisionProfile::NoCollision_ProfileName);
}

void ABolsaDinero::BeginPlay()
{
	Super::BeginPlay();
	if (UMaterialInterface* Mat = CargarMaterialGolpe(TEXT("/Game/Hackeo/Materiales/M_HackLuz.M_HackLuz")))
	{
		Bolsa->SetMaterial(0, Mat);
	}
	UInteraccionComponent::Registrar(this);
}

void ABolsaDinero::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	UInteraccionComponent::Desregistrar(this);
	Super::EndPlay(EndPlayReason);
}

FText ABolsaDinero::GetTextoInteraccion(AActor* Quien) const
{
	return LOCTEXT("Coger", "Coger");
}

void ABolsaDinero::Interactuar(AActor* Quien)
{
	if (UGolpeSubsystem* Golpe = GetWorld()->GetSubsystem<UGolpeSubsystem>())
	{
		Golpe->SumarDinero(Dinero);
		Golpe->CompletarObjetivo(IdObjetivo);
	}
	Destroy();
}

// --- Punto de recogida ---------------------------------------------------------------

APuntoRecogida::APuntoRecogida()
{
	PrimaryActorTick.bCanEverTick = true;

	Zona = CreateDefaultSubobject<UBoxComponent>(TEXT("Zona"));
	Zona->SetBoxExtent(FVector(250.f, 250.f, 200.f));
	Zona->SetCollisionProfileName(UCollisionProfile::DefaultProjectile_ProfileName);
	Zona->SetCollisionResponseToAllChannels(ECR_Ignore);
	Zona->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);
	Zona->SetGenerateOverlapEvents(true);
	RootComponent = Zona;

	Columna = CrearCaja(TEXT("Columna"), Zona, FVector(160.f, 160.f, 3000.f), FVector(0.f, 0.f, -200.f));
	Columna->SetCollisionProfileName(UCollisionProfile::NoCollision_ProfileName);
	Columna->SetCastShadow(false);
}

void APuntoRecogida::NotifyActorBeginOverlap(AActor* Otro)
{
	Super::NotifyActorBeginOverlap(Otro);
	const APawn* Pawn = Cast<APawn>(Otro);
	if (Pawn && Pawn->IsPlayerControlled())
	{
		if (UGolpeSubsystem* Golpe = GetWorld()->GetSubsystem<UGolpeSubsystem>())
		{
			Golpe->CompletarObjetivo(IdObjetivo);
		}
	}
}

void APuntoRecogida::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	// Solo se ve cuando es el objetivo actual.
	const UGolpeSubsystem* Golpe = GetWorld()->GetSubsystem<UGolpeSubsystem>();
	const bool bActivo = Golpe && Golpe->EsObjetivoActual(IdObjetivo);
	if (Columna->IsVisible() != bActivo)
	{
		Columna->SetVisibility(bActivo);
		if (bActivo)
		{
			if (UMaterialInterface* Mat = CargarMaterialGolpe(TEXT("/Game/Hackeo/Materiales/M_HackFantasma.M_HackFantasma")))
			{
				Columna->SetMaterial(0, Mat);
			}
		}
	}
}

// --- Trampilla -----------------------------------------------------------------------

ATrampilla::ATrampilla()
{
	USceneComponent* Raiz = CreateDefaultSubobject<USceneComponent>(TEXT("Raiz"));
	RootComponent = Raiz;
	// La bisagra está en el borde -X; la tapa cubre un hueco de 140 x 140 cm.
	Bisagra = CreateDefaultSubobject<USceneComponent>(TEXT("Bisagra"));
	Bisagra->SetupAttachment(Raiz);
	Bisagra->SetRelativeLocation(FVector(-70.f, 0.f, 0.f));
	Tapa = CrearCaja(TEXT("Tapa"), Bisagra, FVector(140.f, 140.f, 8.f), FVector(70.f, 0.f, 0.f));
}

void ATrampilla::BeginPlay()
{
	Super::BeginPlay();
	UInteraccionComponent::Registrar(this);
}

void ATrampilla::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	UInteraccionComponent::Desregistrar(this);
	Super::EndPlay(EndPlayReason);
}

FText ATrampilla::GetTextoInteraccion(AActor* Quien) const
{
	return bAbierta ? FText::GetEmpty() : LOCTEXT("AbrirTrampilla", "Abrir trampilla");
}

void ATrampilla::Interactuar(AActor* Quien)
{
	bAbierta = true;
	// Se abre hacia arriba y deja el hueco libre.
	Bisagra->SetRelativeRotation(FRotator(-100.f, 0.f, 0.f));
	Tapa->SetCollisionEnabled(ECollisionEnabled::NoCollision);
}

// --- Barrera ligera --------------------------------------------------------------------

ABarreraLigera::ABarreraLigera()
{
	USceneComponent* Raiz = CreateDefaultSubobject<USceneComponent>(TEXT("Raiz"));
	RootComponent = Raiz;

	// Tres tramos de valla de obra a lo largo de Y (300 cm en total, 250 cm de alto).
	for (int32 I = 0; I < 3; ++I)
	{
		UStaticMeshComponent* T = CrearCaja(*FString::Printf(TEXT("Tramo%d"), I), Raiz, FVector(12.f, 98.f, 250.f), FVector(0.f, -100.f + I * 100.f, 0.f));
		T->SetMobility(EComponentMobility::Movable);
		T->SetNotifyRigidBodyCollision(true);
		Tramos.Add(T);
	}
}

void ABarreraLigera::BeginPlay()
{
	Super::BeginPlay();
	for (UStaticMeshComponent* T : Tramos)
	{
		T->OnComponentHit.AddDynamic(this, &ABarreraLigera::AlGolpear);
	}
}

void ABarreraLigera::AlGolpear(UPrimitiveComponent* Propio, AActor* Otro, UPrimitiveComponent* OtroComp, FVector Impulso, const FHitResult& Hit)
{
	if (bRota || !OtroComp || !OtroComp->IsSimulatingPhysics())
	{
		return;
	}
	const FVector Vel = OtroComp->GetPhysicsLinearVelocity();
	if (Vel.Size() >= VelocidadRotura)
	{
		Romper(Vel.GetSafeNormal());
	}
}

void ABarreraLigera::Romper(const FVector& Direccion)
{
	bRota = true;
	for (UStaticMeshComponent* T : Tramos)
	{
		T->SetCollisionProfileName(UCollisionProfile::PhysicsActor_ProfileName);
		T->SetSimulatePhysics(true);
		T->AddImpulse(Direccion * 400.f + FVector(0.f, 0.f, 150.f), NAME_None, true);
	}
}

#undef LOCTEXT_NAMESPACE
