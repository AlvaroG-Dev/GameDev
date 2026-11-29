// HUD del prototipo, dibujado con Canvas (sin UMG).

#include "UI/DesfaseHUD.h"
#include "Desfase/DesfaseComponent.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/Font.h"
#include "EngineUtils.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Golpe/GolpeSubsystem.h"
#include "Hackeo/HackeableComponent.h"
#include "Hackeo/HackeoComponent.h"
#include "Hackeo/ObjetosHackeables.h"
#include "Interaccion/InteraccionComponent.h"
#include "Misc/App.h"
#include "Poderes/CapaCodigoComponent.h"
#include "Poderes/RuidoComponent.h"

static UFont* FuenteMedia() { return GEngine ? GEngine->GetMediumFont() : nullptr; }
static UFont* FuenteGrande() { return GEngine ? GEngine->GetLargeFont() : nullptr; }

static FString FormatearDinero(int32 Cantidad)
{
	FString S = FString::FromInt(Cantidad);
	for (int32 I = S.Len() - 3; I > 0; I -= 3)
	{
		S.InsertAt(I, TEXT("."));
	}
	return S + TEXT(" €");
}

void ADesfaseHUD::Texto(const FString& Cadena, const FLinearColor& Color, float X, float Y, UFont* Fuente, float EscalaTexto, bool bCentrado)
{
	if (bCentrado)
	{
		float W = 0.f, H = 0.f;
		GetTextSize(Cadena, W, H, Fuente, EscalaTexto);
		X -= W * 0.5f;
	}
	DrawText(Cadena, FLinearColor(0.f, 0.f, 0.f, 0.7f * Color.A), X + 1.5f, Y + 1.5f, Fuente, EscalaTexto);
	DrawText(Cadena, Color, X, Y, Fuente, EscalaTexto);
}

void ADesfaseHUD::DrawHUD()
{
	Super::DrawHUD();
	if (!Canvas || !PlayerOwner)
	{
		return;
	}

	TiempoReal += static_cast<float>(FApp::GetDeltaTime());
	Escala = Canvas->ClipY / 1080.f;
	Centro = FVector2D(Canvas->ClipX * 0.5f, Canvas->ClipY * 0.5f);

	const APawn* Pawn = PlayerOwner->GetPawn();
	const UGolpeSubsystem* Golpe = GetWorld()->GetSubsystem<UGolpeSubsystem>();
	if (Golpe)
	{
		DibujarGolpe(Golpe);
	}
	if (!Pawn)
	{
		return;
	}

	const UDesfaseComponent* Desfase = Pawn->FindComponentByClass<UDesfaseComponent>();
	const UCapaCodigoComponent* Capa = Pawn->FindComponentByClass<UCapaCodigoComponent>();
	const bool bDesfase = Desfase && Desfase->IsDesfaseActivo();
	const bool bCapa = Capa && Capa->IsActiva();

	DibujarEstados(bCapa, bDesfase);
	DibujarRuido(Pawn->FindComponentByClass<URuidoComponent>(), bCapa || bDesfase);
	DibujarCajeros();

	if (const UHackeoComponent* Hackeo = Pawn->FindComponentByClass<UHackeoComponent>())
	{
		DibujarHackeo(Hackeo);
		if (Hackeo->IsRuedaAbierta())
		{
			return;
		}
	}
	DibujarInteraccion();
}

void ADesfaseHUD::DibujarRuido(const URuidoComponent* Ruido, bool bMostrar)
{
	if (!Ruido)
	{
		return;
	}
	const float Pct = Ruido->GetPorcentaje();
	const bool bSobrecarga = Ruido->EnSobrecarga();
	if (!bMostrar && Pct < 0.005f && !bSobrecarga)
	{
		return;
	}

	// Arco fino alrededor de la mira: fondo tenue y relleno de cian a magenta.
	const float R = RadioRuido * Escala;
	const int32 Segmentos = 48;
	const float Inicio = PI * 0.75f;            // abajo a la izquierda
	const float Recorrido = PI * 1.5f;          // 270°
	const FLinearColor Color = bSobrecarga
		? (FMath::Fmod(TiempoReal, 0.3f) > 0.15f ? ColorMagenta : FLinearColor::White)
		: FLinearColor::LerpUsingHSV(ColorCian, ColorMagenta, FMath::Clamp((Pct - 0.3f) / 0.6f, 0.f, 1.f));

	for (int32 I = 0; I < Segmentos; ++I)
	{
		const float T0 = static_cast<float>(I) / Segmentos;
		const float T1 = static_cast<float>(I + 1) / Segmentos;
		const float A0 = Inicio + Recorrido * T0;
		const float A1 = Inicio + Recorrido * T1;
		const FVector2D P0 = Centro + FVector2D(FMath::Cos(A0), FMath::Sin(A0)) * R;
		const FVector2D P1 = Centro + FVector2D(FMath::Cos(A1), FMath::Sin(A1)) * R;
		const bool bLleno = bSobrecarga || T1 <= Pct;
		DrawLine(P0.X, P0.Y, P1.X, P1.Y, bLleno ? Color : FLinearColor(1.f, 1.f, 1.f, 0.12f), bLleno ? 3.f : 1.5f);
	}

	if (bSobrecarga)
	{
		Texto(TEXT("SOBRECARGA"), ColorMagenta, Centro.X, Centro.Y + R + 10.f * Escala, FuenteGrande(), 1.2f * Escala, true);
	}
	else if (Pct >= 0.7f)
	{
		Texto(TEXT("RUIDO ALTO"), Color, Centro.X, Centro.Y + R + 10.f * Escala, FuenteMedia(), Escala, true);
	}
}

void ADesfaseHUD::DibujarEstados(bool bCapa, bool bDesfase)
{
	const float X = 40.f * Escala;
	float Y = Canvas->ClipY - 80.f * Escala;
	if (bDesfase)
	{
		Texto(TEXT("DESFASE"), ColorMagenta, X, Y, FuenteGrande(), 1.4f * Escala);
		Y -= 34.f * Escala;
	}
	if (bCapa)
	{
		Texto(TEXT("CAPA CÓDIGO"), ColorCian, X, Y, FuenteGrande(), 1.4f * Escala);
	}
}

void ADesfaseHUD::DibujarGolpe(const UGolpeSubsystem* Golpe)
{
	UFont* Media = FuenteMedia();
	UFont* Grande = FuenteGrande();

	// Dinero (arriba a la derecha)
	const FString Dinero = FormatearDinero(Golpe->GetDinero());
	float W = 0.f, H = 0.f;
	GetTextSize(Dinero, W, H, Grande, 1.3f * Escala);
	Texto(Dinero, FLinearColor::White, Canvas->ClipX - W - 40.f * Escala, 36.f * Escala, Grande, 1.3f * Escala);

	// Objetivo (arriba a la izquierda)
	if (Golpe->EnCurso())
	{
		Texto(Golpe->GetTitulo().ToString().ToUpper(), ColorCian, 40.f * Escala, 30.f * Escala, Media, Escala);
		Texto(Golpe->GetTextoObjetivo().ToString(), FLinearColor::White, 40.f * Escala, 52.f * Escala, Grande, 1.15f * Escala);
		const int32 Seg = FMath::FloorToInt(Golpe->GetTiempo());
		Texto(FString::Printf(TEXT("%d:%02d"), Seg / 60, Seg % 60), FLinearColor(1.f, 1.f, 1.f, 0.6f), 40.f * Escala, 86.f * Escala, Media, Escala);
	}

	// Detección y alerta (arriba al centro)
	const float Deteccion = Golpe->GetDeteccion();
	if (Golpe->HayAlerta())
	{
		const bool bParpadeo = FMath::Fmod(TiempoReal, 0.8f) > 0.4f;
		Texto(TEXT("ALERTA"), bParpadeo ? FLinearColor(1.f, 0.1f, 0.1f) : FLinearColor(1.f, 0.6f, 0.6f), Centro.X, 28.f * Escala, Grande, 1.6f * Escala, true);
	}
	else if (Deteccion > 0.01f)
	{
		const float Ancho = 220.f * Escala;
		const float X = Centro.X - Ancho * 0.5f;
		const float Y = 40.f * Escala;
		Texto(TEXT("DETECTADO"), FLinearColor(1.f, 0.35f, 0.2f), Centro.X, Y - 26.f * Escala, Media, 1.1f * Escala, true);
		DrawRect(ColorFondo, X, Y, Ancho, 8.f * Escala);
		DrawRect(FLinearColor(1.f, 0.25f, 0.1f), X, Y, Ancho * Deteccion, 8.f * Escala);
	}

	// Pantalla final
	if (Golpe->IsCompletado())
	{
		const FVector2D Tam(620.f * Escala, 230.f * Escala);
		const FVector2D Esq = Centro - Tam * 0.5f;
		DrawRect(FLinearColor(0.01f, 0.02f, 0.03f, 0.85f), Esq.X, Esq.Y, Tam.X, Tam.Y);
		DrawRect(ColorCian, Esq.X, Esq.Y, Tam.X, 3.f * Escala);
		Texto(TEXT("GOLPE COMPLETADO"), ColorCian, Centro.X, Esq.Y + 30.f * Escala, Grande, 1.8f * Escala, true);
		const int32 Seg = FMath::FloorToInt(Golpe->GetTiempo());
		Texto(FString::Printf(TEXT("Dinero: %s"), *FormatearDinero(Golpe->GetDinero())), FLinearColor::White, Centro.X, Esq.Y + 100.f * Escala, Grande, 1.2f * Escala, true);
		Texto(FString::Printf(TEXT("Tiempo: %d:%02d"), Seg / 60, Seg % 60), FLinearColor::White, Centro.X, Esq.Y + 140.f * Escala, Grande, 1.2f * Escala, true);
		Texto(Golpe->HayAlerta() ? TEXT("Con alerta") : TEXT("Sin alerta: limpio"), Golpe->HayAlerta() ? FLinearColor(1.f, 0.4f, 0.4f) : ColorCian, Centro.X, Esq.Y + 182.f * Escala, Media, 1.1f * Escala, true);
	}
}

void ADesfaseHUD::DibujarInteraccion()
{
	const APawn* Pawn = PlayerOwner ? PlayerOwner->GetPawn() : nullptr;
	const UInteraccionComponent* Interaccion = Pawn ? Pawn->FindComponentByClass<UInteraccionComponent>() : nullptr;
	if (!Interaccion || !Interaccion->GetObjetivo())
	{
		return;
	}
	const FText Aviso = Interaccion->GetTextoAviso();
	if (Aviso.IsEmpty())
	{
		return;
	}
	const bool bUsable = Interaccion->PuedeUsarObjetivo();
	const FString Cadena = bUsable ? FString::Printf(TEXT("[F]  %s"), *Aviso.ToString()) : Aviso.ToString();
	Texto(Cadena, bUsable ? FLinearColor::White : FLinearColor(0.6f, 0.6f, 0.6f), Centro.X, Canvas->ClipY * 0.68f, FuenteGrande(), 1.2f * Escala, true);
}

void ADesfaseHUD::DibujarCajeros()
{
	for (TActorIterator<ACajeroHackeable> It(GetWorld()); It; ++It)
	{
		const float P = It->GetProgreso();
		if (P >= 0.f)
		{
			const float Ancho = 260.f * Escala;
			const float X = Centro.X - Ancho * 0.5f;
			const float Y = Canvas->ClipY * 0.62f;
			Texto(TEXT("Extrayendo dinero..."), ColorCian, Centro.X, Y - 26.f * Escala, FuenteMedia(), 1.1f * Escala, true);
			DrawRect(ColorFondo, X, Y, Ancho, 8.f * Escala);
			DrawRect(ColorCian, X, Y, Ancho * P, 8.f * Escala);
			break;
		}
	}
}

void ADesfaseHUD::DibujarHackeo(const UHackeoComponent* Hackeo)
{
	const UHackeableComponent* Objetivo = Hackeo->GetObjetivo();
	if (!Objetivo)
	{
		return;
	}

	UFont* Media = FuenteMedia();
	UFont* Grande = FuenteGrande();

	if (!Hackeo->IsRuedaAbierta())
	{
		// Nombre del objeto apuntado junto a la mira
		const FString Cadena = FString::Printf(TEXT("%s   [mantén clic dcho. / LT]"), *Objetivo->NombreObjeto.ToString());
		Texto(Cadena, ColorMagenta, Centro.X + (RadioRuido + 14.f) * Escala, Centro.Y - 10.f * Escala, Media, Escala);
		return;
	}

	// Rueda radial
	const float Radio = 210.f * Escala;
	const float E = Escala * 1.35f;
	const FVector2D TamCaja(230.f * E, 62.f * E);
	Texto(Objetivo->NombreObjeto.ToString().ToUpper(), ColorCian, Centro.X, Centro.Y - Radio - 70.f * E, Grande, E, true);

	const float Enfriamiento = Objetivo->GetEnfriamientoRestante();
	const int32 N = FMath::Min(UHackeoComponent::AccionesRueda, Objetivo->Acciones.Num());
	for (int32 I = 0; I < N; ++I)
	{
		const FAccionHackeo& Accion = Objetivo->Acciones[I];
		const float Ang = FMath::DegreesToRadians(UHackeoComponent::GetAnguloAccion(I));
		const FVector2D Pos = Centro + FVector2D(FMath::Cos(Ang), -FMath::Sin(Ang)) * Radio;
		const FVector2D Esq = Pos - TamCaja * 0.5f;

		const bool bDisponible = Objetivo->PuedeEjecutar(I);
		const bool bElegida = Hackeo->GetSeleccion() == I;

		const FLinearColor Fondo = bElegida
			? (bDisponible ? FLinearColor(ColorMagenta.R, ColorMagenta.G, ColorMagenta.B, 0.85f) : FLinearColor(0.3f, 0.3f, 0.3f, 0.85f))
			: ColorFondo;
		const FLinearColor ColTexto = bDisponible ? (bElegida ? FLinearColor::White : ColorCian) : FLinearColor(0.45f, 0.45f, 0.45f, 1.f);

		DrawRect(Fondo, Esq.X, Esq.Y, TamCaja.X, TamCaja.Y);
		DrawText(Accion.Nombre.ToString(), ColTexto, Esq.X + 12.f * E, Esq.Y + 6.f * E, Grande, E);
		const FString Detalle = Enfriamiento > 0.f
			? FString::Printf(TEXT("espera %.0f s"), FMath::CeilToFloat(Enfriamiento))
			: FString::Printf(TEXT("+%.0f ruido"), Accion.Ruido);
		DrawText(Detalle, ColTexto, Esq.X + 12.f * E, Esq.Y + 36.f * E, Media, E);

		if (bElegida)
		{
			DrawLine(Centro.X, Centro.Y, Pos.X, Pos.Y, ColorMagenta, 2.f);
		}
	}
}
