// Objetos hackeables: componente con la lista de acciones.

#include "Hackeo/HackeableComponent.h"
#include "Components/PrimitiveComponent.h"
#include "GameFramework/Actor.h"
#include "Misc/App.h"

UHackeableComponent::UHackeableComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.bStartWithTickEnabled = false;
}

TArray<TWeakObjectPtr<UHackeableComponent>> UHackeableComponent::Registrados;

void UHackeableComponent::BeginPlay()
{
	Super::BeginPlay();
	Registrados.RemoveAll([](const TWeakObjectPtr<UHackeableComponent>& P) { return !P.IsValid(); });
	Registrados.AddUnique(this);
	RefrescarResaltado();
}

void UHackeableComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	Registrados.Remove(this);
	Super::EndPlay(EndPlayReason);
}

void UHackeableComponent::RefrescarResaltado()
{
	AplicarStencil(GlitchRestante > 0.f ? StencilGlitch : (bApuntado ? StencilApuntado : StencilNormal));
}

void UHackeableComponent::AplicarStencil(int32 Valor)
{
	if (AActor* Owner = GetOwner())
	{
		TArray<UPrimitiveComponent*> Primitivas;
		Owner->GetComponents<UPrimitiveComponent>(Primitivas);
		for (UPrimitiveComponent* P : Primitivas)
		{
			if (P && P->IsVisible())
			{
				P->SetRenderCustomDepth(true);
				P->SetCustomDepthStencilValue(Valor);
			}
		}
	}
}

void UHackeableComponent::SetApuntado(bool bNuevo)
{
	if (bApuntado != bNuevo)
	{
		bApuntado = bNuevo;
		RefrescarResaltado();
	}
}

bool UHackeableComponent::PuedeEjecutar(int32 Indice) const
{
	if (!Acciones.IsValidIndex(Indice) || EnfriamientoRestante > 0.f)
	{
		return false;
	}
	const IHackeable* H = Cast<IHackeable>(GetOwner());
	return H && H->PuedeEjecutarAccionHackeo(Acciones[Indice].Id);
}

void UHackeableComponent::Ejecutar(int32 Indice, AActor* Instigador)
{
	if (!PuedeEjecutar(Indice))
	{
		return;
	}
	if (IHackeable* H = Cast<IHackeable>(GetOwner()))
	{
		H->EjecutarAccionHackeo(Acciones[Indice].Id, Instigador);
	}
	GlitchRestante = DuracionGlitch;
	EnfriamientoRestante = Enfriamiento;
	SetComponentTickEnabled(true);
	RefrescarResaltado();
}

void UHackeableComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	const float Dt = static_cast<float>(FApp::GetDeltaTime());
	EnfriamientoRestante = FMath::Max(EnfriamientoRestante - Dt, 0.f);
	if (GlitchRestante > 0.f)
	{
		GlitchRestante -= Dt;
		if (GlitchRestante <= 0.f)
		{
			GlitchRestante = 0.f;
			RefrescarResaltado();
		}
	}
	if (GlitchRestante <= 0.f && EnfriamientoRestante <= 0.f)
	{
		SetComponentTickEnabled(false);
	}
}
