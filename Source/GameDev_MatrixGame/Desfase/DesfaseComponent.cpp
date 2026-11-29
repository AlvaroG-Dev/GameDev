// Desfase: el "tiempo bala" del prototipo (hito H1).

#include "Desfase/DesfaseComponent.h"
#include "Camera/CameraComponent.h"
#include "GameFramework/Actor.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/App.h"

UDesfaseComponent::UDesfaseComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.bStartWithTickEnabled = true;
}

void UDesfaseComponent::BeginPlay()
{
	Super::BeginPlay();

	Banda = BandaMax;
	TiempoDesdeDesactivar = EsperaRecarga;

	if (AActor* Owner = GetOwner())
	{
		Camara = Owner->FindComponentByClass<UCameraComponent>();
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

	OnBandaChanged.Broadcast(Banda, BandaMax);
}

void UDesfaseComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (bActivo)
	{
		bActivo = false;
		AplicarDilatacion(false);
	}
	Super::EndPlay(EndPlayReason);
}

void UDesfaseComponent::ActivarDesfase()
{
	if (bActivo || Banda < BandaMinimaActivar)
	{
		return;
	}

	bActivo = true;
	AplicarDilatacion(true);
	OnDesfaseStarted.Broadcast();
}

void UDesfaseComponent::DesactivarDesfase()
{
	if (!bActivo)
	{
		return;
	}

	bActivo = false;
	TiempoDesdeDesactivar = 0.f;
	AplicarDilatacion(false);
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

	// DeltaTime llega dilatado; la Banda y el fundido van en tiempo real.
	const float DeltaReal = static_cast<float>(FApp::GetDeltaTime());

	if (bActivo)
	{
		SetBanda(Banda - GastoPorSegundo * DeltaReal);
		if (Banda <= 0.f)
		{
			DesactivarDesfase();
		}
	}
	else
	{
		TiempoDesdeDesactivar += DeltaReal;
		if (TiempoDesdeDesactivar >= EsperaRecarga && Banda < BandaMax)
		{
			SetBanda(Banda + RecargaPorSegundo * DeltaReal);
		}
	}

	const float Objetivo = bActivo ? 1.f : 0.f;
	if (AlphaVisual != Objetivo)
	{
		const float Paso = DuracionFundido > 0.f ? DeltaReal / DuracionFundido : 1.f;
		AlphaVisual = FMath::Clamp(AlphaVisual + (Objetivo > AlphaVisual ? Paso : -Paso), 0.f, 1.f);
		AplicarPostProceso(AlphaVisual);
	}
}

void UDesfaseComponent::AplicarDilatacion(bool bDesfase)
{
	const float Mundo = bDesfase ? DilatacionMundo : 1.f;
	UGameplayStatics::SetGlobalTimeDilation(this, Mundo);

	if (AActor* Owner = GetOwner())
	{
		Owner->CustomTimeDilation = bDesfase ? VelocidadEfectivaJugador / DilatacionMundo : 1.f;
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

void UDesfaseComponent::SetBanda(float NuevaBanda)
{
	NuevaBanda = FMath::Clamp(NuevaBanda, 0.f, BandaMax);
	if (NuevaBanda != Banda)
	{
		Banda = NuevaBanda;
		OnBandaChanged.Broadcast(Banda, BandaMax);
	}
}
