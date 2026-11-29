// Movimiento del H1: salto de fallo y escalada de bordes.

#include "Movimiento/ParkourComponent.h"
#include "Components/CapsuleComponent.h"
#include "DrawDebugHelpers.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "AbilitySystemComponent.h"
#include "AbilitySystemGlobals.h"
#include "Poderes/BandaComponent.h"
#include "Poderes/CapaCodigoComponent.h"
#include "Poderes/PoderesAbilities.h"

UParkourComponent::UParkourComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
}

void UParkourComponent::BeginPlay()
{
	Super::BeginPlay();

	Personaje = Cast<ACharacter>(GetOwner());
	if (Personaje)
	{
		Banda = Personaje->FindComponentByClass<UBandaComponent>();
		CapaCodigo = Personaje->FindComponentByClass<UCapaCodigoComponent>();
		GravedadOriginal = Personaje->GetCharacterMovement()->GravityScale;
	}
}

bool UParkourComponent::AlPulsarSalto()
{
	if (!Personaje)
	{
		return false;
	}
	if (bEscalando)
	{
		return true;
	}
	if (IntentarEscalada())
	{
		return true;
	}

	UCharacterMovementComponent* CMC = Personaje->GetCharacterMovement();
	if (!CMC->IsFalling())
	{
		return false; // salto normal
	}

	// Coyote time: acaba de dejar el suelo sin saltar, se le permite el salto normal.
	if (bCayendoSinSaltar && TiempoCayendo <= CoyoteTime)
	{
		bCayendoSinSaltar = false;
		Personaje->LaunchCharacter(FVector(0.f, 0.f, CMC->JumpZVelocity), false, true);
		return true;
	}

	return IntentarSaltoFallo();
}

bool UParkourComponent::IntentarSaltoFallo()
{
	if (SaltosFalloUsados >= SaltosFalloPorSalto)
	{
		return true; // ya gastado: no hace nada
	}

	// La habilidad UGA_SaltoFallo comprueba y paga la Banda y llama a EjecutarSaltoFallo.
	// Sin Banda no ocurre nada.
	if (UAbilitySystemComponent* ASC = UAbilitySystemGlobals::GetAbilitySystemComponentFromActor(Personaje))
	{
		ASC->TryActivateAbilityByClass(UGA_SaltoFallo::StaticClass());
	}
	return true;
}

void UParkourComponent::EjecutarSaltoFallo()
{
	if (!Personaje)
	{
		return;
	}
	UCharacterMovementComponent* CMC = Personaje->GetCharacterMovement();
	++SaltosFalloUsados;
	bCayendoSinSaltar = false;

	Personaje->LaunchCharacter(FVector(0.f, 0.f, ImpulsoSaltoFallo), false, true);

	if (GravedadBajaRestante <= 0.f)
	{
		GravedadOriginal = CMC->GravityScale;
	}
	CMC->GravityScale = GravedadOriginal * GravedadSaltoFallo;
	GravedadBajaRestante = DuracionGravedadBaja;

	if (CapaCodigo)
	{
		CapaCodigo->PulsoGlitch(DuracionGlitchSalto);
	}
	OnSaltoFallo.Broadcast();
}

void UParkourComponent::AlAterrizar()
{
	SaltosFalloUsados = 0;
	bCayendoSinSaltar = false;
	if (GravedadBajaRestante > 0.f && Personaje)
	{
		GravedadBajaRestante = 0.f;
		Personaje->GetCharacterMovement()->GravityScale = GravedadOriginal;
	}
}

void UParkourComponent::AlCambiarModoMovimiento()
{
	if (Personaje && Personaje->GetCharacterMovement()->IsFalling())
	{
		TiempoCayendo = 0.f;
		// Si se cae sin haber pulsado salto (por ejemplo, al bajar de un bordillo), hay coyote time.
		bCayendoSinSaltar = !Personaje->bPressedJump;
	}
}

bool UParkourComponent::BuscarBorde(FVector& OutDestino) const
{
	UWorld* World = GetWorld();
	const UCapsuleComponent* Capsula = Personaje->GetCapsuleComponent();
	const float Radio = Capsula->GetScaledCapsuleRadius();
	const float MedioAlto = Capsula->GetScaledCapsuleHalfHeight();
	const FVector Pos = Personaje->GetActorLocation();
	const FVector Pies = Pos - FVector(0.f, 0.f, MedioAlto);
	const FVector Delante = Personaje->GetActorForwardVector().GetSafeNormal2D();

	FCollisionQueryParams Params(SCENE_QUERY_STAT(Parkour), false, Personaje);

	// 1) Pared delante, probando a varias alturas dentro del rango escalable.
	FHitResult Pared;
	bool bPared = false;
	const float Alturas[] = { AlturaMinEscalada + 10.f, (AlturaMinEscalada + AlturaMaxEscalada) * 0.5f, AlturaMaxEscalada - 10.f };
	for (const float A : Alturas)
	{
		const FVector Ini = FVector(Pos.X, Pos.Y, Pies.Z + A);
		const FVector Fin = Ini + Delante * (Radio + DistanciaDeteccion);
		if (World->LineTraceSingleByChannel(Pared, Ini, Fin, ECC_Visibility, Params) && FMath::Abs(Pared.ImpactNormal.Z) < 0.5f)
		{
			bPared = true;
			if (bDebug) { DrawDebugLine(World, Ini, Pared.ImpactPoint, FColor::Cyan, false, 1.f); }
			break;
		}
		if (bDebug) { DrawDebugLine(World, Ini, Fin, FColor::Red, false, 1.f); }
	}
	if (!bPared)
	{
		return false;
	}

	// 2) Parte de arriba del borde: traza hacia abajo justo detrás de la cara de la pared.
	const FVector Dentro = -Pared.ImpactNormal.GetSafeNormal2D();
	const FVector XY = Pared.ImpactPoint + Dentro * 20.f;
	const FVector IniBaja(XY.X, XY.Y, Pies.Z + AlturaMaxEscalada + 30.f);
	const FVector FinBaja(XY.X, XY.Y, Pies.Z + AlturaMinEscalada - 10.f);
	FHitResult Techo;
	if (!World->LineTraceSingleByChannel(Techo, IniBaja, FinBaja, ECC_Visibility, Params) || Techo.bStartPenetrating || Techo.ImpactNormal.Z < 0.7f)
	{
		if (bDebug) { DrawDebugLine(World, IniBaja, FinBaja, FColor::Red, false, 1.f); }
		return false;
	}
	const float Altura = Techo.ImpactPoint.Z - Pies.Z;
	if (Altura < AlturaMinEscalada || Altura > AlturaMaxEscalada)
	{
		return false;
	}

	// 3) ¿Cabe la cápsula encima?
	const FVector Destino = Techo.ImpactPoint + Dentro * AvanceSobreBorde + FVector(0.f, 0.f, MedioAlto + 2.f);
	if (World->OverlapBlockingTestByChannel(Destino, FQuat::Identity, ECC_Pawn, FCollisionShape::MakeCapsule(Radio, MedioAlto), Params))
	{
		if (bDebug) { DrawDebugCapsule(World, Destino, MedioAlto, Radio, FQuat::Identity, FColor::Red, false, 1.f); }
		return false;
	}

	if (bDebug) { DrawDebugCapsule(World, Destino, MedioAlto, Radio, FQuat::Identity, FColor::Green, false, 1.f); }
	OutDestino = Destino;
	return true;
}

bool UParkourComponent::IntentarEscalada()
{
	if (bEscalando || !Personaje)
	{
		return false;
	}

	FVector Destino;
	if (!BuscarBorde(Destino))
	{
		return false;
	}

	UCharacterMovementComponent* CMC = Personaje->GetCharacterMovement();
	if (GravedadBajaRestante > 0.f)
	{
		GravedadBajaRestante = 0.f;
		CMC->GravityScale = GravedadOriginal;
	}
	CMC->StopMovementImmediately();
	CMC->SetMovementMode(MOVE_Flying);

	bEscalando = true;
	TiempoEscalada = 0.f;
	InicioEscalada = Personaje->GetActorLocation();
	DestinoEscalada = Destino;
	OnEscaladaIniciada.Broadcast();
	return true;
}

void UParkourComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	if (!Personaje)
	{
		return;
	}
	UCharacterMovementComponent* CMC = Personaje->GetCharacterMovement();

	// DeltaTime ya viene en el tiempo del jugador (incluye su CustomTimeDilation).
	if (bEscalando)
	{
		TiempoEscalada += DeltaTime;
		const float Alpha = FMath::Clamp(TiempoEscalada / DuracionEscalada, 0.f, 1.f);

		// Primero sube (60 %), luego avanza sobre el borde (40 %).
		const float Subida = FMath::SmoothStep(0.f, 1.f, FMath::Clamp(Alpha / 0.6f, 0.f, 1.f));
		const float Avance = FMath::SmoothStep(0.f, 1.f, FMath::Clamp((Alpha - 0.6f) / 0.4f, 0.f, 1.f));
		const FVector P(
			FMath::Lerp(InicioEscalada.X, DestinoEscalada.X, Avance),
			FMath::Lerp(InicioEscalada.Y, DestinoEscalada.Y, Avance),
			FMath::Lerp(InicioEscalada.Z, DestinoEscalada.Z, Subida));
		Personaje->SetActorLocation(P, false, nullptr, ETeleportType::TeleportPhysics);
		CMC->Velocity = FVector::ZeroVector;

		if (Alpha >= 1.f)
		{
			bEscalando = false;
			SaltosFalloUsados = 0;
			CMC->SetMovementMode(MOVE_Walking);
		}
		return;
	}

	if (CMC->IsFalling())
	{
		TiempoCayendo += DeltaTime;

		// Escalada automática al caer contra un borde empujando hacia delante.
		if (bEscaladaAutomaticaEnElAire && CMC->Velocity.Z < 250.f)
		{
			const FVector Accel = CMC->GetCurrentAcceleration().GetSafeNormal2D();
			if (!Accel.IsNearlyZero() && FVector::DotProduct(Accel, Personaje->GetActorForwardVector().GetSafeNormal2D()) > 0.6f)
			{
				IntentarEscalada();
			}
		}
	}

	if (GravedadBajaRestante > 0.f)
	{
		GravedadBajaRestante -= DeltaTime;
		if (GravedadBajaRestante <= 0.f)
		{
			CMC->GravityScale = GravedadOriginal;
		}
	}
}
