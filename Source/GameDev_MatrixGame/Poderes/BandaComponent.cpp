// Banda: el recurso que comparten los poderes.

#include "Poderes/BandaComponent.h"
#include "AbilitySystemComponent.h"
#include "AbilitySystemGlobals.h"
#include "Misc/App.h"
#include "Poderes/PoderesAttributeSet.h"

UBandaComponent::UBandaComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	// Los poderes gastan en su tick; la recarga va después.
	PrimaryComponentTick.TickGroup = TG_PostPhysics;
}

void UBandaComponent::BeginPlay()
{
	Super::BeginPlay();

	ASC = UAbilitySystemGlobals::GetAbilitySystemComponentFromActor(GetOwner());
	if (ASC && ASC->GetSet<UPoderesAttributeSet>())
	{
		ASC->SetNumericAttributeBase(UPoderesAttributeSet::GetBandaMaxAttribute(), BandaMax);
		ASC->SetNumericAttributeBase(UPoderesAttributeSet::GetBandaAttribute(), BandaMax);
		HandleCambio = ASC->GetGameplayAttributeValueChangeDelegate(UPoderesAttributeSet::GetBandaAttribute())
			.AddUObject(this, &UBandaComponent::AlCambiarAtributo);
	}
	else
	{
		UE_LOG(LogTemp, Error, TEXT("BandaComponent: el dueño no tiene AbilitySystemComponent con UPoderesAttributeSet."));
	}

	TiempoSinGastar = EsperaRecarga;
	OnBandaChanged.Broadcast(GetBanda(), GetBandaMax());
}

void UBandaComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (ASC && HandleCambio.IsValid())
	{
		ASC->GetGameplayAttributeValueChangeDelegate(UPoderesAttributeSet::GetBandaAttribute()).Remove(HandleCambio);
	}
	Super::EndPlay(EndPlayReason);
}

float UBandaComponent::GetBanda() const
{
	return ASC ? ASC->GetNumericAttribute(UPoderesAttributeSet::GetBandaAttribute()) : 0.f;
}

float UBandaComponent::GetBandaMax() const
{
	return ASC ? ASC->GetNumericAttribute(UPoderesAttributeSet::GetBandaMaxAttribute()) : BandaMax;
}

float UBandaComponent::GetPorcentaje() const
{
	const float Max = GetBandaMax();
	return Max > 0.f ? GetBanda() / Max : 0.f;
}

bool UBandaComponent::Consumir(float Cantidad)
{
	if (Cantidad <= 0.f)
	{
		return true;
	}
	if (GetBanda() < Cantidad)
	{
		return false;
	}
	TiempoSinGastar = 0.f;
	SetBanda(GetBanda() - Cantidad);
	return true;
}

bool UBandaComponent::Drenar(float Cantidad)
{
	if (Cantidad > 0.f)
	{
		TiempoSinGastar = 0.f;
		SetBanda(GetBanda() - Cantidad);
	}
	return GetBanda() > 0.f;
}

void UBandaComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	const float DeltaReal = static_cast<float>(FApp::GetDeltaTime());
	TiempoSinGastar += DeltaReal;
	if (TiempoSinGastar >= EsperaRecarga && GetBanda() < GetBandaMax())
	{
		SetBanda(GetBanda() + RecargaPorSegundo * DeltaReal);
	}
}

void UBandaComponent::SetBanda(float Nueva)
{
	if (ASC)
	{
		ASC->SetNumericAttributeBase(UPoderesAttributeSet::GetBandaAttribute(), FMath::Clamp(Nueva, 0.f, GetBandaMax()));
	}
}

void UBandaComponent::AlCambiarAtributo(const FOnAttributeChangeData& Datos)
{
	OnBandaChanged.Broadcast(Datos.NewValue, GetBandaMax());
}
