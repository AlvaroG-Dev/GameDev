// Lado del jugador del hackeo.

#include "Hackeo/HackeoComponent.h"
#include "AbilitySystemComponent.h"
#include "AbilitySystemGlobals.h"
#include "Engine/World.h"
#include "GameFramework/Controller.h"
#include "GameFramework/Pawn.h"
#include "Hackeo/HackeableComponent.h"
#include "Poderes/CapaCodigoComponent.h"
#include "Poderes/PoderesAbilities.h"

UHackeoComponent::UHackeoComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
}

void UHackeoComponent::BeginPlay()
{
	Super::BeginPlay();
	if (AActor* Owner = GetOwner())
	{
		CapaCodigo = Owner->FindComponentByClass<UCapaCodigoComponent>();
	}
}

float UHackeoComponent::GetAnguloAccion(int32 I)
{
	// Arriba, abajo a la izquierda y abajo a la derecha.
	static const float Angulos[AccionesRueda] = { 90.f, 210.f, 330.f };
	return Angulos[FMath::Clamp(I, 0, AccionesRueda - 1)];
}

bool UHackeoComponent::EnCapa() const
{
	return CapaCodigo && CapaCodigo->IsActiva();
}

UHackeableComponent* UHackeoComponent::BuscarObjetivo() const
{
	const APawn* Pawn = Cast<APawn>(GetOwner());
	const AController* Controller = Pawn ? Pawn->GetController() : nullptr;
	if (!Controller)
	{
		return nullptr;
	}

	FVector Origen;
	FRotator Rotacion;
	Controller->GetPlayerViewPoint(Origen, Rotacion);
	const FVector Fin = Origen + Rotacion.Vector() * DistanciaMaxima;

	FCollisionQueryParams Params(SCENE_QUERY_STAT(Hackeo), false, Pawn);
	FHitResult Hit;
	const bool bHit = RadioApuntado > 0.f
		? GetWorld()->SweepSingleByChannel(Hit, Origen, Fin, FQuat::Identity, ECC_Visibility, FCollisionShape::MakeSphere(RadioApuntado), Params)
		: GetWorld()->LineTraceSingleByChannel(Hit, Origen, Fin, ECC_Visibility, Params);

	if (bHit && Hit.GetActor())
	{
		if (UHackeableComponent* Directo = Hit.GetActor()->FindComponentByClass<UHackeableComponent>())
		{
			return Directo;
		}
	}

	// Ayuda al apuntado: el hackeable más cercano al centro de la vista dentro de un cono,
	// con línea de visión (para objetos finos como las farolas).
	const FVector Dir = Rotacion.Vector();
	const float CosMax = FMath::Cos(FMath::DegreesToRadians(AnguloAyudaApuntado));
	UHackeableComponent* Mejor = nullptr;
	float MejorCos = CosMax;
	for (const TWeakObjectPtr<UHackeableComponent>& Ptr : UHackeableComponent::GetRegistrados())
	{
		UHackeableComponent* H = Ptr.Get();
		AActor* Actor = H ? H->GetOwner() : nullptr;
		if (!Actor || Actor->GetWorld() != GetWorld())
		{
			continue;
		}
		FVector Centro, Extension;
		Actor->GetActorBounds(true, Centro, Extension);
		const FVector A = Centro - Origen;
		const float Dist = A.Size();
		if (Dist > DistanciaMaxima || Dist < KINDA_SMALL_NUMBER)
		{
			continue;
		}
		const float Cos = FVector::DotProduct(A / Dist, Dir);
		if (Cos <= MejorCos)
		{
			continue;
		}
		FHitResult Vision;
		// Bloqueado solo si algo distinto del objeto se interpone claramente antes de llegar a él.
		const bool bBloqueado = GetWorld()->LineTraceSingleByChannel(Vision, Origen, Centro, ECC_Visibility, Params)
			&& Vision.GetActor() != Actor && Vision.Distance < Dist - 100.f;
		if (!bBloqueado)
		{
			Mejor = H;
			MejorCos = Cos;
		}
	}
	return Mejor;
}

void UHackeoComponent::SetObjetivo(UHackeableComponent* Nuevo)
{
	if (Objetivo.Get() == Nuevo)
	{
		return;
	}
	if (UHackeableComponent* Anterior = Objetivo.Get())
	{
		Anterior->SetApuntado(false);
	}
	Objetivo = Nuevo;
	if (Nuevo)
	{
		Nuevo->SetApuntado(true);
	}
}

void UHackeoComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	if (!EnCapa())
	{
		CerrarRueda(false);
		SetObjetivo(nullptr);
		return;
	}

	// Con la rueda abierta el objetivo queda fijo.
	if (!bRuedaAbierta)
	{
		SetObjetivo(BuscarObjetivo());
	}
	else if (!Objetivo.IsValid())
	{
		CerrarRueda(false);
	}
}

void UHackeoComponent::AbrirRueda()
{
	if (bRuedaAbierta || !EnCapa() || !Objetivo.IsValid() || Objetivo->Acciones.Num() == 0)
	{
		return;
	}
	bRuedaAbierta = true;
	Direccion = FVector2D::ZeroVector;
	Seleccion = INDEX_NONE;
}

void UHackeoComponent::AcumularDireccion(float X, float Y)
{
	if (!bRuedaAbierta)
	{
		return;
	}
	Direccion += FVector2D(X, Y) * SensibilidadRueda;
	if (Direccion.SizeSquared() > 1.f)
	{
		Direccion.Normalize();
	}

	Seleccion = INDEX_NONE;
	if (Direccion.Size() >= ZonaMuertaRueda && Objetivo.IsValid())
	{
		const float Angulo = FMath::RadiansToDegrees(FMath::Atan2(Direccion.Y, Direccion.X));
		float MejorDif = 999.f;
		const int32 N = FMath::Min(AccionesRueda, Objetivo->Acciones.Num());
		for (int32 I = 0; I < N; ++I)
		{
			const float Dif = FMath::Abs(FMath::FindDeltaAngleDegrees(Angulo, GetAnguloAccion(I)));
			if (Dif < MejorDif)
			{
				MejorDif = Dif;
				Seleccion = I;
			}
		}
	}
}

void UHackeoComponent::CerrarRueda(bool bConfirmar)
{
	if (!bRuedaAbierta)
	{
		return;
	}
	bRuedaAbierta = false;

	if (bConfirmar && Objetivo.IsValid() && Seleccion != INDEX_NONE && Objetivo->PuedeEjecutar(Seleccion))
	{
		ObjetivoPendiente = Objetivo;
		AccionPendiente = Seleccion;
		if (UAbilitySystemComponent* ASC = UAbilitySystemGlobals::GetAbilitySystemComponentFromActor(GetOwner()))
		{
			ASC->TryActivateAbilityByClass(UGA_Hackeo::StaticClass());
		}
		ObjetivoPendiente.Reset();
		AccionPendiente = INDEX_NONE;
	}
	Seleccion = INDEX_NONE;
	Direccion = FVector2D::ZeroVector;
}

bool UHackeoComponent::TieneAccionPendiente() const
{
	return ObjetivoPendiente.IsValid() && ObjetivoPendiente->Acciones.IsValidIndex(AccionPendiente);
}

float UHackeoComponent::GetRuidoPendiente() const
{
	return TieneAccionPendiente() ? ObjetivoPendiente->Acciones[AccionPendiente].Ruido : 0.f;
}

void UHackeoComponent::EjecutarAccionPendiente()
{
	if (TieneAccionPendiente())
	{
		ObjetivoPendiente->Ejecutar(AccionPendiente, GetOwner());
	}
}

void UHackeoComponent::ForzarAccion(UHackeableComponent* InObjetivo, int32 Indice)
{
	if (!InObjetivo || !InObjetivo->PuedeEjecutar(Indice))
	{
		return;
	}
	ObjetivoPendiente = InObjetivo;
	AccionPendiente = Indice;
	if (UAbilitySystemComponent* ASC = UAbilitySystemGlobals::GetAbilitySystemComponentFromActor(GetOwner()))
	{
		ASC->TryActivateAbilityByClass(UGA_Hackeo::StaticClass());
	}
	ObjetivoPendiente.Reset();
	AccionPendiente = INDEX_NONE;
}
void UHackeoComponent::DebugAbrirRueda(UHackeableComponent* InObjetivo, int32 Indice)
{
	SetObjetivo(InObjetivo);
	bRuedaAbierta = InObjetivo != nullptr;
	Seleccion = Indice;
	Direccion = FVector2D::ZeroVector;
}