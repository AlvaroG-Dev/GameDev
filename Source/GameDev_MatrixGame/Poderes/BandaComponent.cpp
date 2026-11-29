// Banda: el recurso que comparten los poderes.

#include "Poderes/BandaComponent.h"
#include "Misc/App.h"

UBandaComponent::UBandaComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	// Los poderes gastan en su tick; la recarga va después.
	PrimaryComponentTick.TickGroup = TG_PostPhysics;
}

void UBandaComponent::BeginPlay()
{
	Super::BeginPlay();
	Banda = BandaMax;
	TiempoSinGastar = EsperaRecarga;
	OnBandaChanged.Broadcast(Banda, BandaMax);
}

bool UBandaComponent::Consumir(float Cantidad)
{
	if (Cantidad <= 0.f)
	{
		return true;
	}
	if (Banda < Cantidad)
	{
		return false;
	}
	TiempoSinGastar = 0.f;
	SetBanda(Banda - Cantidad);
	return true;
}

bool UBandaComponent::Drenar(float Cantidad)
{
	if (Cantidad > 0.f)
	{
		TiempoSinGastar = 0.f;
		SetBanda(Banda - Cantidad);
	}
	return Banda > 0.f;
}

void UBandaComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	const float DeltaReal = static_cast<float>(FApp::GetDeltaTime());
	TiempoSinGastar += DeltaReal;
	if (TiempoSinGastar >= EsperaRecarga && Banda < BandaMax)
	{
		SetBanda(Banda + RecargaPorSegundo * DeltaReal);
	}
}

void UBandaComponent::SetBanda(float Nueva)
{
	Nueva = FMath::Clamp(Nueva, 0.f, BandaMax);
	if (Nueva != Banda)
	{
		Banda = Nueva;
		OnBandaChanged.Broadcast(Banda, BandaMax);
	}
}
