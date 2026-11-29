// Desfase: el "tiempo bala" del prototipo (hito H1).

#include "Desfase/DesfaseComponent.h"
#include "Camera/CameraComponent.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "Misc/App.h"
#include "Poderes/BandaComponent.h"
#include "Tiempo/TimeDilationSubsystem.h"

const FName UDesfaseComponent::FuenteTiempo(TEXT("Desfase"));

UDesfaseComponent::UDesfaseComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.bStartWithTickEnabled = true;
}

void UDesfaseComponent::BeginPlay()
{
	Super::BeginPlay();

	if (AActor* Owner = GetOwner())
	{
		Camara = Owner->FindComponentByClass<UCameraComponent>();
		Banda = Owner->FindComponentByClass<UBandaComponent>();
	}

	if (Camara)
	{
		// El post-proceso del Desfase se aplica siempre con estos valores; lo que se funde es su peso.
		FPostProcessSettings& PP = Camara->PostProcessSettings;
		PP.bOverride_ColorSaturation = true;
		PP.ColorSaturation = FVector4(Saturacion, Saturacion, Saturacion, 1.f);
		PP.bOverride_SceneFringeIntensity = true;
		PP.SceneFringeIntensity = AberracionCromatica;
		PP.bOverride_VignetteIntensity = true;
		PP.VignetteIntensity = VinetaDesfase;
		Camara->PostProcessBlendWeight = 0.f;
	}
}

void UDesfaseComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (bActivo)
	{
		bActivo = false;
		if (UTimeDilationSubsystem* Tiempo = GetWorld() ? GetWorld()->GetSubsystem<UTimeDilationSubsystem>() : nullptr)
		{
			Tiempo->QuitarDilatacion(FuenteTiempo);
		}
	}
	Super::EndPlay(EndPlayReason);
}

void UDesfaseComponent::ActivarDesfase()
{
	if (bActivo || (Banda && Banda->GetBanda() < BandaMinimaActivar))
	{
		return;
	}

	bActivo = true;
	if (UTimeDilationSubsystem* Tiempo = GetWorld()->GetSubsystem<UTimeDilationSubsystem>())
	{
		Tiempo->PedirDilatacion(FuenteTiempo, DilatacionMundo, VelocidadEfectivaJugador, GetOwner());
	}
	OnDesfaseStarted.Broadcast();
}

void UDesfaseComponent::DesactivarDesfase()
{
	if (!bActivo)
	{
		return;
	}

	bActivo = false;
	if (UTimeDilationSubsystem* Tiempo = GetWorld()->GetSubsystem<UTimeDilationSubsystem>())
	{
		Tiempo->QuitarDilatacion(FuenteTiempo);
	}
	OnDesfaseEnded.Broadcast();
}

void UDesfaseComponent::AlternarDesfase()
{
	if (bActivo)
	{
		DesactivarDesfase();
	}
	else
	{
		ActivarDesfase();
	}
}

void UDesfaseComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	// DeltaTime llega dilatado; el gasto y el fundido van en tiempo real.
	const float DeltaReal = static_cast<float>(FApp::GetDeltaTime());

	if (bActivo && Banda && !Banda->Drenar(GastoPorSegundo * DeltaReal))
	{
		DesactivarDesfase();
	}

	const float Objetivo = bActivo ? 1.f : 0.f;
	if (AlphaVisual != Objetivo)
	{
		const float Paso = DuracionFundido > 0.f ? DeltaReal / DuracionFundido : 1.f;
		AlphaVisual = FMath::Clamp(AlphaVisual + (Objetivo > AlphaVisual ? Paso : -Paso), 0.f, 1.f);
		AplicarPostProceso(AlphaVisual);
	}
}

void UDesfaseComponent::AplicarPostProceso(float Alpha)
{
	if (Camara)
	{
		// SmoothStep para que la entrada y la salida no sean lineales.
		Camara->PostProcessBlendWeight = FMath::SmoothStep(0.f, 1.f, Alpha);
	}
}
