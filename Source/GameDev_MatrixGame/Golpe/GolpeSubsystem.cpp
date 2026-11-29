// Gestor de golpes (misiones).

#include "Golpe/GolpeSubsystem.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/App.h"
#include "Sound/SoundBase.h"

bool UGolpeSubsystem::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

void UGolpeSubsystem::IniciarGolpe(const FText& InTitulo, const TArray<FObjetivoGolpe>& InObjetivos)
{
	Titulo = InTitulo;
	Objetivos = InObjetivos;
	Indice = 0;
	bCompletado = false;
	TiempoInicio = GetWorld()->GetRealTimeSeconds();
	OnObjetivoCambiado.Broadcast(Indice);
}

bool UGolpeSubsystem::EsObjetivoActual(FName Id) const
{
	return EnCurso() && Objetivos.IsValidIndex(Indice) && Objetivos[Indice].Id == Id;
}

bool UGolpeSubsystem::CompletarObjetivo(FName Id)
{
	if (!EsObjetivoActual(Id))
	{
		return false;
	}
	++Indice;
	if (Indice >= Objetivos.Num())
	{
		bCompletado = true;
		TiempoFin = GetWorld()->GetRealTimeSeconds();
		OnGolpeCompletado.Broadcast();
	}
	else
	{
		OnObjetivoCambiado.Broadcast(Indice);
	}
	return true;
}

FText UGolpeSubsystem::GetTextoObjetivo() const
{
	return Objetivos.IsValidIndex(Indice) ? Objetivos[Indice].Texto : FText::GetEmpty();
}

float UGolpeSubsystem::GetTiempo() const
{
	if (Objetivos.Num() == 0)
	{
		return 0.f;
	}
	const double Fin = bCompletado ? TiempoFin : GetWorld()->GetRealTimeSeconds();
	return static_cast<float>(Fin - TiempoInicio);
}

void UGolpeSubsystem::SumarDinero(int32 Cantidad)
{
	Dinero += FMath::Max(Cantidad, 0);
}

void UGolpeSubsystem::ActivarAlerta(FName Motivo)
{
	if (!bAlerta)
	{
		bAlerta = true;
		UE_LOG(LogTemp, Log, TEXT("Golpe: ALERTA (%s)"), *Motivo.ToString());
		OnAlerta.Broadcast(Motivo);
	}
}

void UGolpeSubsystem::Distraccion(FVector Lugar, float Radio)
{
	// TODO(IA): los agentes escucharán OnDistraccion para ir a investigar.
	OnDistraccion.Broadcast(Lugar, Radio);
}

void UGolpeSubsystem::SonarAviso(FVector Lugar, float Volumen, float Tono)
{
	if (!bSonidoBuscado)
	{
		bSonidoBuscado = true;
		// Sonido provisional del motor (puede no existir en un juego empaquetado).
		SonidoAviso = Cast<USoundBase>(StaticLoadObject(USoundBase::StaticClass(), nullptr,
			TEXT("/Engine/EditorSounds/Notifications/CompileFailed_Cue.CompileFailed_Cue"), nullptr, LOAD_NoWarn | LOAD_Quiet));
	}
	if (SonidoAviso)
	{
		UGameplayStatics::PlaySoundAtLocation(GetWorld(), SonidoAviso, Lugar, Volumen, Tono);
	}
}

void UGolpeSubsystem::Tick(float DeltaTime)
{
	const float DeltaReal = static_cast<float>(FApp::GetDeltaTime());

	// Detección: lo que reportan las cámaras en este fotograma (sube rápido, baja despacio).
	Deteccion = DeteccionFotograma > Deteccion ? DeteccionFotograma : FMath::Max(Deteccion - 0.5f * DeltaReal, 0.f);
	DeteccionFotograma = 0.f;
	if (Deteccion >= 1.f)
	{
		ActivarAlerta(TEXT("Camara"));
	}

	// Sirena simple mientras hay alerta.
	if (bAlerta)
	{
		SiguienteSirena -= DeltaReal;
		if (SiguienteSirena <= 0.f)
		{
			SiguienteSirena = 1.2f;
			if (const APlayerController* PC = GetWorld()->GetFirstPlayerController())
			{
				if (const APawn* Pawn = PC->GetPawn())
				{
					SonarAviso(Pawn->GetActorLocation(), 0.6f, 1.4f);
				}
			}
		}
	}
}
