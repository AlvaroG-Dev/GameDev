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
}
