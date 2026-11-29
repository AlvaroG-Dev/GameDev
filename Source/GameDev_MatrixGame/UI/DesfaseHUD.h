// HUD sencillo del H1, dibujado con Canvas (sin UMG).

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "DesfaseHUD.generated.h"

/**
 * Barra de Banda abajo a la izquierda y los textos "DESFASE" / "CAPA CÓDIGO" mientras están activos.
 */
UCLASS()
class ADesfaseHUD : public AHUD
{
	GENERATED_BODY()

public:
	virtual void DrawHUD() override;

private:
	/** Retícula del objeto apuntado y rueda radial de hackeo. */
	void DibujarHackeo(const class UHackeoComponent* Hackeo, float Escala);

public:

protected:
	/** Margen respecto a la esquina inferior izquierda, en píxeles a 1080p. */
	UPROPERTY(EditAnywhere, Category="HUD")
	FVector2D Margen = FVector2D(40.f, 40.f);

	/** Tamaño de la barra en píxeles a 1080p. */
	UPROPERTY(EditAnywhere, Category="HUD")
	FVector2D TamanoBarra = FVector2D(320.f, 14.f);

	UPROPERTY(EditAnywhere, Category="HUD")
	FLinearColor ColorLleno = FLinearColor(0.f, 0.9f, 1.f, 1.f);

	UPROPERTY(EditAnywhere, Category="HUD")
	FLinearColor ColorRecargando = FLinearColor(0.f, 0.45f, 0.55f, 1.f);

	UPROPERTY(EditAnywhere, Category="HUD")
	FLinearColor ColorActivo = FLinearColor(1.f, 0.f, 0.85f, 1.f);

	UPROPERTY(EditAnywhere, Category="HUD")
	FLinearColor ColorCapaCodigo = FLinearColor(0.f, 0.95f, 1.f, 1.f);

	UPROPERTY(EditAnywhere, Category="HUD")
	FLinearColor ColorFondo =FLinearColor(0.f, 0.f, 0.f, 0.55f);
};
