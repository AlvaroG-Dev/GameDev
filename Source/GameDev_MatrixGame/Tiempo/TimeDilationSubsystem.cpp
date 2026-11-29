// Gestor único de la dilatación del tiempo.

#include "Tiempo/TimeDilationSubsystem.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "Kismet/GameplayStatics.h"

bool UTimeDilationSubsystem::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

void UTimeDilationSubsystem::PedirDilatacion(FName Fuente, float DilatacionMundo, float VelocidadJugador, AActor* Jugador)
{
	FPeticionDilatacion& P = Peticiones.FindOrAdd(Fuente);
	P.DilatacionMundo = FMath::Clamp(DilatacionMundo, 0.01f, 1.f);
	P.VelocidadJugador = FMath::Clamp(VelocidadJugador, 0.01f, 1.f);
	P.Jugador = Jugador;
	Aplicar();
}

void UTimeDilationSubsystem::QuitarDilatacion(FName Fuente)
{
	if (Peticiones.Remove(Fuente) > 0)
	{
		Aplicar();
	}
}

void UTimeDilationSubsystem::Deinitialize()
{
	Peticiones.Reset();
	Aplicar();
	Super::Deinitialize();
}

void UTimeDilationSubsystem::Aplicar()
{
	// La petición que manda es la de menor dilatación del mundo.
	const FPeticionDilatacion* Manda = nullptr;
	for (const TPair<FName, FPeticionDilatacion>& Par : Peticiones)
	{
		if (!Manda || Par.Value.DilatacionMundo < Manda->DilatacionMundo)
		{
			Manda = &Par.Value;
		}
	}

	DilatacionActual = Manda ? Manda->DilatacionMundo : 1.f;
	if (UWorld* World = GetWorld())
	{
		if (World->GetWorldSettings())
		{
			UGameplayStatics::SetGlobalTimeDilation(World, DilatacionActual);
		}
	}

	// Restaura a todos los compensados y compensa solo al jugador de la petición que manda.
	for (const TWeakObjectPtr<AActor>& Actor : Compensados)
	{
		if (Actor.IsValid())
		{
			Actor->CustomTimeDilation = 1.f;
		}
	}
	Compensados.Reset();

	if (Manda && Manda->Jugador.IsValid())
	{
		Manda->Jugador->CustomTimeDilation = Manda->VelocidadJugador / DilatacionActual;
		Compensados.Add(Manda->Jugador);
	}
}
