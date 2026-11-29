// Capa Código: el poder central.

#include "Poderes/CapaCodigoComponent.h"
#include "Components/PostProcessComponent.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/App.h"
#include "Poderes/BandaComponent.h"
#include "Tiempo/TimeDilationSubsystem.h"

const FName UCapaCodigoComponent::FuenteTiempo(TEXT("CapaCodigo"));

UCapaCodigoComponent::UCapaCodigoComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	MaterialCapa = TSoftObjectPtr<UMaterialInterface>(FSoftObjectPath(TEXT("/Game/PostProcess/M_PP_CapaCodigo.M_PP_CapaCodigo")));
}

void UCapaCodigoComponent::BeginPlay()
{
	Super::BeginPlay();

	AActor* Owner = GetOwner();
	if (!Owner)
	{
		return;
	}
	Banda = Owner->FindComponentByClass<UBandaComponent>();

	// Post-proceso propio (independiente del de la cámara que usa el Desfase).
	PostProceso = NewObject<UPostProcessComponent>(Owner, TEXT("PostProcesoCapaCodigo"));
	PostProceso->bUnbound = true;
	PostProceso->Priority = 10.f;
	PostProceso->BlendWeight = 0.f;
	PostProceso->SetupAttachment(Owner->GetRootComponent());
	PostProceso->RegisterComponent();

	if (UMaterialInterface* Mat = MaterialCapa.LoadSynchronous())
	{
		MID = UMaterialInstanceDynamic::Create(Mat, this);
		MID->SetVectorParameterValue(TEXT("ColorFondo"), ColorFondo);
		MID->SetVectorParameterValue(TEXT("ColorBorde"), ColorBorde);
		MID->SetVectorParameterValue(TEXT("ColorHackeable"), ColorHackeable);
		PostProceso->Settings.WeightedBlendables.Array.Add(FWeightedBlendable(1.f, MID));
	}
	else
	{
		UE_LOG(LogTemp, Warning, TEXT("Capa Codigo: no se encuentra el material %s"), *MaterialCapa.ToString());
	}
	ActualizarVisual();
}

void UCapaCodigoComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (bActiva)
	{
		bActiva = false;
		if (UTimeDilationSubsystem* Tiempo = GetWorld() ? GetWorld()->GetSubsystem<UTimeDilationSubsystem>() : nullptr)
		{
			Tiempo->QuitarDilatacion(FuenteTiempo);
		}
	}
	Super::EndPlay(EndPlayReason);
}

void UCapaCodigoComponent::Activar()
{
	if (bActiva || (Banda && Banda->GetBanda() < BandaMinimaActivar))
	{
		return;
	}
	bActiva = true;
	PulsoGlitch(DuracionTransicion);
	if (UTimeDilationSubsystem* Tiempo = GetWorld()->GetSubsystem<UTimeDilationSubsystem>())
	{
		Tiempo->PedirDilatacion(FuenteTiempo, DilatacionMundo, VelocidadEfectivaJugador, GetOwner());
	}
	OnCapaCodigoStarted.Broadcast();
}

void UCapaCodigoComponent::Desactivar()
{
	if (!bActiva)
	{
		return;
	}
	bActiva = false;
	PulsoGlitch(DuracionTransicion);
	if (UTimeDilationSubsystem* Tiempo = GetWorld()->GetSubsystem<UTimeDilationSubsystem>())
	{
		Tiempo->QuitarDilatacion(FuenteTiempo);
	}
	OnCapaCodigoEnded.Broadcast();
}

void UCapaCodigoComponent::Alternar()
{
	if (bActiva)
	{
		Desactivar();
	}
	else
	{
		Activar();
	}
}

void UCapaCodigoComponent::PulsoGlitch(float Duracion)
{
	GlitchDuracion = FMath::Max(Duracion, 0.01f);
	GlitchRestante = GlitchDuracion;
}

void UCapaCodigoComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	const float DeltaReal = static_cast<float>(FApp::GetDeltaTime());
	TiempoReal += DeltaReal;

	if (bActiva && Banda && !Banda->Drenar(GastoPorSegundo * DeltaReal))
	{
		Desactivar();
	}

	const float Objetivo = bActiva ? 1.f : 0.f;
	const float Paso = DeltaReal / DuracionTransicion;
	Transicion = Objetivo > Transicion ? FMath::Min(Transicion + Paso, 1.f) : FMath::Max(Transicion - Paso, 0.f);
	GlitchRestante = FMath::Max(GlitchRestante - DeltaReal, 0.f);

	ActualizarVisual();
}

void UCapaCodigoComponent::ActualizarVisual()
{
	if (!PostProceso)
	{
		return;
	}

	// Glitch: campana que sube y baja durante el pulso.
	const float T = GlitchDuracion > 0.f ? 1.f - GlitchRestante / GlitchDuracion : 1.f;
	const float Glitch = GlitchRestante > 0.f ? IntensidadGlitch * FMath::Sin(T * PI) : 0.f;

	const bool bVisible = Transicion > 0.f || Glitch > 0.f;
	PostProceso->BlendWeight = bVisible ? 1.f : 0.f;

	if (MID && bVisible)
	{
		MID->SetScalarParameterValue(TEXT("Transicion"), FMath::SmoothStep(0.f, 1.f, Transicion));
		MID->SetScalarParameterValue(TEXT("Glitch"), Glitch);
		MID->SetScalarParameterValue(TEXT("Tiempo"), TiempoReal);
	}
}
