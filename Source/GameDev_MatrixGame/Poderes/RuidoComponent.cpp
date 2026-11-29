// Ruido: lo que genera usar los poderes.

#include "Poderes/RuidoComponent.h"
#include "AbilitySystemComponent.h"
#include "AbilitySystemGlobals.h"
#include "GameFramework/Actor.h"
#include "Misc/App.h"
#include "Poderes/CapaCodigoComponent.h"
#include "Poderes/PoderesAttributeSet.h"
#include "Poderes/PoderesTags.h"

URuidoComponent::URuidoComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.TickGroup = TG_PostPhysics;
}

void URuidoComponent::BeginPlay()
{
	Super::BeginPlay();

	ASC = UAbilitySystemGlobals::GetAbilitySystemComponentFromActor(GetOwner());
	if (ASC && ASC->GetSet<UPoderesAttributeSet>())
	{
		ASC->SetNumericAttributeBase(UPoderesAttributeSet::GetRuidoMaxAttribute(), RuidoMax);
		ASC->SetNumericAttributeBase(UPoderesAttributeSet::GetRuidoAttribute(), 0.f);
		HandleCambio = ASC->GetGameplayAttributeValueChangeDelegate(UPoderesAttributeSet::GetRuidoAttribute())
			.AddUObject(this, &URuidoComponent::AlCambiarAtributo);
	}
	else
	{
		UE_LOG(LogTemp, Error, TEXT("RuidoComponent: el dueño no tiene AbilitySystemComponent con UPoderesAttributeSet."));
	}
	TiempoSinGenerar = EsperaDescenso;
}

void URuidoComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (ASC && HandleCambio.IsValid())
	{
		ASC->GetGameplayAttributeValueChangeDelegate(UPoderesAttributeSet::GetRuidoAttribute()).Remove(HandleCambio);
	}
	Super::EndPlay(EndPlayReason);
}

float URuidoComponent::GetRuido() const
{
	return ASC ? ASC->GetNumericAttribute(UPoderesAttributeSet::GetRuidoAttribute()) : 0.f;
}

float URuidoComponent::GetRuidoMax() const
{
	return ASC ? ASC->GetNumericAttribute(UPoderesAttributeSet::GetRuidoMaxAttribute()) : RuidoMax;
}

float URuidoComponent::GetPorcentaje() const
{
	const float Max = GetRuidoMax();
	return Max > 0.f ? GetRuido() / Max : 0.f;
}

float URuidoComponent::GetDistorsion() const
{
	const float Max = GetRuidoMax();
	if (Max <= UmbralDistorsion)
	{
		return 0.f;
	}
	return FMath::Clamp((GetRuido() - UmbralDistorsion) / (Max - UmbralDistorsion), 0.f, 1.f);
}

void URuidoComponent::Generar(float Cantidad)
{
	if (Cantidad > 0.f)
	{
		SetRuido(GetRuido() + Cantidad);
	}
}

void URuidoComponent::SetRuido(float Nuevo)
{
	if (ASC)
	{
		ASC->SetNumericAttributeBase(UPoderesAttributeSet::GetRuidoAttribute(), FMath::Clamp(Nuevo, 0.f, GetRuidoMax()));
	}
}

void URuidoComponent::AlCambiarAtributo(const FOnAttributeChangeData& Datos)
{
	// Cualquier subida (continua o por GameplayEffect) reinicia la espera para bajar.
	if (Datos.NewValue > Datos.OldValue)
	{
		TiempoSinGenerar = 0.f;
	}
	OnRuidoChanged.Broadcast(Datos.NewValue, GetRuidoMax());

	if (Datos.NewValue >= GetRuidoMax() - KINDA_SMALL_NUMBER && !EnSobrecarga())
	{
		EntrarSobrecarga();
	}
}

void URuidoComponent::EntrarSobrecarga()
{
	SobrecargaRestante = DuracionSobrecarga;
	if (ASC)
	{
		ASC->AddLooseGameplayTag(PoderesTags::Estado_Sobrecarga);
		FGameplayTagContainer Cancelar;
		Cancelar.AddTag(PoderesTags::Poder_Desfase);
		Cancelar.AddTag(PoderesTags::Poder_CapaCodigo);
		Cancelar.AddTag(PoderesTags::Poder_Hackeo);
		ASC->CancelAbilities(&Cancelar);
	}
	if (UCapaCodigoComponent* Capa = GetOwner()->FindComponentByClass<UCapaCodigoComponent>())
	{
		Capa->PulsoGlitch(0.9f, 1.f);
	}
	OnSobrecarga.Broadcast();
}

void URuidoComponent::SalirSobrecarga()
{
	SobrecargaRestante = 0.f;
	if (ASC)
	{
		ASC->RemoveLooseGameplayTag(PoderesTags::Estado_Sobrecarga);
	}
}

void URuidoComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	const float DeltaReal = static_cast<float>(FApp::GetDeltaTime());

	if (SobrecargaRestante > 0.f)
	{
		SobrecargaRestante -= DeltaReal;
		if (SobrecargaRestante <= 0.f)
		{
			SalirSobrecarga();
		}
	}

	TiempoSinGenerar += DeltaReal;
	if (TiempoSinGenerar >= EsperaDescenso && GetRuido() > 0.f)
	{
		SetRuido(GetRuido() - DescensoPorSegundo * DeltaReal);
	}

	// Distorsión por Ruido alto (usa el post-proceso de la capa Código).
	if (UCapaCodigoComponent* Capa = GetOwner()->FindComponentByClass<UCapaCodigoComponent>())
	{
		Capa->SetGlitchBase(GetDistorsion() * 0.55f);
	}
}
