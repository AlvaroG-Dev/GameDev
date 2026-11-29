// Interacción normal (sin poderes): tecla F / botón X del mando.

#include "Interaccion/InteraccionComponent.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"

TArray<TWeakObjectPtr<AActor>> UInteraccionComponent::Registrados;

FVector IInteractuable::GetPuntoInteraccion() const
{
	const AActor* Actor = Cast<AActor>(_getUObject());
	return Actor ? Actor->GetActorLocation() : FVector::ZeroVector;
}

void UInteraccionComponent::Registrar(AActor* Actor)
{
	Registrados.RemoveAll([](const TWeakObjectPtr<AActor>& P) { return !P.IsValid(); });
	Registrados.AddUnique(Actor);
}

void UInteraccionComponent::Desregistrar(AActor* Actor)
{
	Registrados.Remove(Actor);
}

UInteraccionComponent::UInteraccionComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
}

void UInteraccionComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	AActor* Owner = GetOwner();
	if (ObjetivoForzado.IsValid())
	{
		Objetivo = ObjetivoForzado;
		return;
	}

	const FVector Pos = Owner->GetActorLocation();
	const FVector Delante = Owner->GetActorForwardVector().GetSafeNormal2D();
	AActor* Mejor = nullptr;
	float MejorPuntos = TNumericLimits<float>::Max();

	for (const TWeakObjectPtr<AActor>& Ptr : Registrados)
	{
		AActor* A = Ptr.Get();
		IInteractuable* I = Cast<IInteractuable>(A);
		if (!A || !I || A->GetWorld() != GetWorld() || I->GetTextoInteraccion(Owner).IsEmpty())
		{
			continue;
		}
		const FVector Punto = I->GetPuntoInteraccion();
		const FVector Hacia = Punto - Pos;
		const float Dist = Hacia.Size2D();
		if (Dist > Distancia || FMath::Abs(Hacia.Z) > 220.f)
		{
			continue;
		}
		// Preferir lo que está delante.
		const float Frente = FVector::DotProduct(Hacia.GetSafeNormal2D(), Delante);
		const float Puntos = Dist * (1.6f - FMath::Max(Frente, -0.5f));
		if (Puntos < MejorPuntos)
		{
			MejorPuntos = Puntos;
			Mejor = A;
		}
	}
	Objetivo = Mejor;
}

FText UInteraccionComponent::GetTextoAviso() const
{
	const IInteractuable* I = Cast<IInteractuable>(Objetivo.Get());
	return I ? I->GetTextoInteraccion(GetOwner()) : FText::GetEmpty();
}

void UInteraccionComponent::Interactuar()
{
	if (IInteractuable* I = Cast<IInteractuable>(Objetivo.Get()))
	{
		if (!I->GetTextoInteraccion(GetOwner()).IsEmpty() && I->PuedeUsarse(GetOwner()))
		{
			I->Interactuar(GetOwner());
		}
	}
}

bool UInteraccionComponent::PuedeUsarObjetivo() const
{
	const IInteractuable* I = Cast<IInteractuable>(Objetivo.Get());
	return I && I->PuedeUsarse(GetOwner());
}
