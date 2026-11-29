// HUD del prototipo, dibujado con Canvas (sin UMG).

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "DesfaseHUD.generated.h"

class UFont;
class UHackeoComponent;
class URuidoComponent;
class UGolpeSubsystem;

/**
 * - Medidor de Ruido: arco fino alrededor de la mira, de cian a magenta (SOBRECARGA al 100 %).
 * - Estados activos: "CAPA CÓDIGO" / "DESFASE".
 * - Golpe: objetivo actual, dinero, detección de cámaras, ALERTA y pantalla final.
 * - Aviso de interacción ("F Abrir") y rueda radial de hackeo.
 */
UCLASS()
class ADesfaseHUD : public AHUD
{
	GENERATED_BODY()

public:
	virtual void DrawHUD() override;

protected:
	UPROPERTY(EditAnywhere, Category="HUD")
	FLinearColor ColorCian = FLinearColor(0.f, 0.95f, 1.f, 1.f);

	UPROPERTY(EditAnywhere, Category="HUD")
	FLinearColor ColorMagenta = FLinearColor(1.f, 0.f, 0.85f, 1.f);

	UPROPERTY(EditAnywhere, Category="HUD")
	FLinearColor ColorFondo = FLinearColor(0.02f, 0.03f, 0.05f, 0.7f);

	/** Radio del arco de Ruido alrededor de la mira (px a 1080p). */
	UPROPERTY(EditAnywhere, Category="HUD")
	float RadioRuido = 30.f;

private:
	void DibujarRuido(const URuidoComponent* Ruido, bool bMostrar);
	void DibujarEstados(bool bCapa, bool bDesfase);
	void DibujarGolpe(const UGolpeSubsystem* Golpe);
	void DibujarInteraccion();
	void DibujarHackeo(const UHackeoComponent* Hackeo);
	void DibujarCajeros();

	/** Texto con sombra. */
	void Texto(const FString& Cadena, const FLinearColor& Color, float X, float Y, UFont* Fuente, float EscalaTexto, bool bCentrado = false);

	float Escala = 1.f;
	FVector2D Centro = FVector2D::ZeroVector;
	float TiempoReal = 0.f;
};
