// HUD sencillo del H1, dibujado con Canvas (sin UMG).

#include "UI/DesfaseHUD.h"
#include "Desfase/DesfaseComponent.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/Font.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Poderes/BandaComponent.h"
#include "Poderes/CapaCodigoComponent.h"
#include "Hackeo/HackeableComponent.h"
#include "Hackeo/HackeoComponent.h"

void ADesfaseHUD::DrawHUD()
{
	Super::DrawHUD();

	if (!Canvas || !PlayerOwner)
	{
		return;
	}

	const APawn* Pawn = PlayerOwner->GetPawn();
	if (!Pawn)
	{
		return;
	}
	const UBandaComponent* Banda = Pawn->FindComponentByClass<UBandaComponent>();
	const UDesfaseComponent* Desfase = Pawn->FindComponentByClass<UDesfaseComponent>();
	const UCapaCodigoComponent* Capa = Pawn->FindComponentByClass<UCapaCodigoComponent>();
	if (!Banda)
	{
		return;
	}

	const float Escala = Canvas->ClipY / 1080.f;
	const FVector2D Tam = TamanoBarra * Escala;
	const float X = Margen.X * Escala;
	const float Y = Canvas->ClipY - Margen.Y * Escala - Tam.Y;
	const float Borde = 2.f * Escala;

	const float Pct = Banda->GetPorcentaje();
	const bool bDesfase = Desfase && Desfase->IsDesfaseActivo();
	const bool bCapa = Capa && Capa->IsActiva();

	FLinearColor Color = ColorRecargando;
	if (bDesfase || bCapa)
	{
		Color = ColorActivo;
	}
	else if (Pct >= 0.999f)
	{
		Color = ColorLleno;
	}

	// Fondo con borde
	DrawRect(ColorFondo, X - Borde, Y - Borde, Tam.X + 2.f * Borde, Tam.Y + 2.f * Borde);
	// Relleno
	DrawRect(Color, X, Y, Tam.X * Pct, Tam.Y);

	UFont* Fuente = GEngine ? GEngine->GetMediumFont() : nullptr;
	DrawText(TEXT("BANDA"), FLinearColor(1.f, 1.f, 1.f, 0.8f), X, Y - 22.f * Escala, Fuente, Escala);

	// Estados activos, apilados encima de la barra
	UFont* FuenteGrande = GEngine ? GEngine->GetLargeFont() : nullptr;
	float YTexto = Y - 56.f * Escala;
	if (bDesfase)
	{
		DrawText(TEXT("DESFASE"), ColorActivo, X, YTexto, FuenteGrande, 1.5f * Escala);
		YTexto -= 34.f * Escala;
	}
	if (bCapa)
	{
		DrawText(TEXT("CAPA CÓDIGO"), ColorCapaCodigo, X, YTexto, FuenteGrande, 1.5f * Escala);
	}

	if (const UHackeoComponent* Hackeo = Pawn->FindComponentByClass<UHackeoComponent>())
	{
		DibujarHackeo(Hackeo, Escala);
	}
}

void ADesfaseHUD::DibujarHackeo(const UHackeoComponent* Hackeo, float Escala)
{
	const UHackeableComponent* Objetivo = Hackeo->GetObjetivo();
	if (!Objetivo)
	{
		return;
	}

	UFont* Fuente = GEngine ? GEngine->GetMediumFont() : nullptr;
	UFont* FuenteGrande = GEngine ? GEngine->GetLargeFont() : nullptr;
	const FVector2D Centro(Canvas->ClipX * 0.5f, Canvas->ClipY * 0.5f);

	if (!Hackeo->IsRuedaAbierta())
	{
		// Retícula y nombre del objeto apuntado
		const float R = 10.f * Escala;
		DrawLine(Centro.X - R, Centro.Y, Centro.X + R, Centro.Y, ColorActivo, 2.f);
		DrawLine(Centro.X, Centro.Y - R, Centro.X, Centro.Y + R, ColorActivo, 2.f);
		const FString Texto = FString::Printf(TEXT("%s   [mantén clic dcho. / LT]"), *Objetivo->NombreObjeto.ToString());
		DrawText(Texto, ColorActivo, Centro.X + 24.f * Escala, Centro.Y + 14.f * Escala, Fuente, Escala);
		return;
	}

	// Rueda radial
	const float Radio = 210.f * Escala;
	const float EscalaRueda = Escala * 1.35f;
	const FVector2D TamCaja(210.f * EscalaRueda, 62.f * EscalaRueda);
	DrawText(Objetivo->NombreObjeto.ToString().ToUpper(), ColorCapaCodigo, Centro.X - 70.f * EscalaRueda, Centro.Y - Radio - 70.f * EscalaRueda, FuenteGrande, EscalaRueda);

	const int32 N = FMath::Min(UHackeoComponent::AccionesRueda, Objetivo->Acciones.Num());
	for (int32 I = 0; I < N; ++I)
	{
		const FAccionHackeo& Accion = Objetivo->Acciones[I];
		const float Ang = FMath::DegreesToRadians(UHackeoComponent::GetAnguloAccion(I));
		// En pantalla la Y crece hacia abajo
		const FVector2D Pos = Centro + FVector2D(FMath::Cos(Ang), -FMath::Sin(Ang)) * Radio;
		const FVector2D Esq = Pos - TamCaja * 0.5f;

		const bool bDisponible = Objetivo->PuedeEjecutar(I) && Hackeo->HayBandaPara(I);
		const bool bElegida = Hackeo->GetSeleccion() == I;

		const FLinearColor Fondo = bElegida
			? (bDisponible ? FLinearColor(ColorActivo.R, ColorActivo.G, ColorActivo.B, 0.85f) : FLinearColor(0.3f, 0.3f, 0.3f, 0.85f))
			: FLinearColor(0.02f, 0.03f, 0.05f, 0.75f);
		const FLinearColor ColTexto = bDisponible ? (bElegida ? FLinearColor::White : ColorCapaCodigo) : FLinearColor(0.45f, 0.45f, 0.45f, 1.f);

		DrawRect(Fondo, Esq.X, Esq.Y, TamCaja.X, TamCaja.Y);
		DrawText(Accion.Nombre.ToString(), ColTexto, Esq.X + 12.f * EscalaRueda, Esq.Y + 6.f * EscalaRueda, FuenteGrande, EscalaRueda);
		DrawText(FString::Printf(TEXT("%.0f Banda"), Accion.Coste), ColTexto, Esq.X + 12.f * EscalaRueda, Esq.Y + 36.f * EscalaRueda, Fuente, EscalaRueda);

		if (bElegida)
		{
			DrawLine(Centro.X, Centro.Y, Pos.X, Pos.Y, ColorActivo, 2.f);
		}
	}
}
