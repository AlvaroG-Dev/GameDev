// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "AbilitySystemInterface.h"
#include "Logging/LogMacros.h"
#include "GameDev_MatrixGameCharacter.generated.h"

class USpringArmComponent;
class UCameraComponent;
class UInputAction;
class UInputMappingContext;
class UDesfaseComponent;
class URuidoComponent;
class UInteraccionComponent;
class UCapaCodigoComponent;
class UParkourComponent;
class UHackeoComponent;
class UAbilitySystemComponent;
class UPoderesAttributeSet;
class UGameplayAbility;
struct FInputActionValue;

DECLARE_LOG_CATEGORY_EXTERN(LogTemplateCharacter, Log, All);

/**
 *  A simple player-controllable third person character
 *  Implements a controllable orbiting camera
 */
UCLASS(abstract)
class AGameDev_MatrixGameCharacter : public ACharacter, public IAbilitySystemInterface
{
	GENERATED_BODY()

	/** GAS: componente de habilidades (juego de un jugador, vive en el personaje) */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components", meta = (AllowPrivateAccess = "true"))
	UAbilitySystemComponent* AbilitySystem;

	/** GAS: atributos Ruido y RuidoMax */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components", meta = (AllowPrivateAccess = "true"))
	UPoderesAttributeSet* AtributosPoderes;

	/** Hackeo: apuntado y rueda radial */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components", meta = (AllowPrivateAccess = "true"))
	UHackeoComponent* Hackeo;

	/** Camera boom positioning the camera behind the character */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components", meta = (AllowPrivateAccess = "true"))
	USpringArmComponent* CameraBoom;

	/** Follow camera */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components", meta = (AllowPrivateAccess = "true"))
	UCameraComponent* FollowCamera;

	/** Desfase (tiempo bala) */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components", meta = (AllowPrivateAccess = "true"))
	UDesfaseComponent* Desfase;

	/** Ruido: lo que generan los poderes; al 100 % hay sobrecarga */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components", meta = (AllowPrivateAccess = "true"))
	URuidoComponent* Ruido;

	/** Interacción normal con F */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components", meta = (AllowPrivateAccess = "true"))
	UInteraccionComponent* Interaccion;

	/** Capa Código */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components", meta = (AllowPrivateAccess = "true"))
	UCapaCodigoComponent* CapaCodigo;

	/** Salto de fallo y escalada */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components", meta = (AllowPrivateAccess = "true"))
	UParkourComponent* Parkour;

protected:

	/** Jump Input Action */
	UPROPERTY(EditAnywhere, Category="Input")
	UInputAction* JumpAction;

	/** Move Input Action */
	UPROPERTY(EditAnywhere, Category="Input")
	UInputAction* MoveAction;

	/** Look Input Action */
	UPROPERTY(EditAnywhere, Category="Input")
	UInputAction* LookAction;

	/** Mouse Look Input Action */
	UPROPERTY(EditAnywhere, Category="Input")
	UInputAction* MouseLookAction;

	/** Desfase Input Action (pulsar para activar/desactivar). Si no se asigna se usa IA_Desfase. */
	UPROPERTY(EditAnywhere, Category="Input")
	TSoftObjectPtr<UInputAction> DesfaseAction;

	/** Capa Código Input Action (pulsar para entrar/salir). Si no se asigna se usa IA_CapaCodigo. */
	UPROPERTY(EditAnywhere, Category="Input")
	TSoftObjectPtr<UInputAction> CapaCodigoAction;

	/** Hackeo Input Action (mantener para abrir la rueda, soltar para confirmar). Si no se asigna se usa IA_Hackeo. */
	UPROPERTY(EditAnywhere, Category="Input")
	TSoftObjectPtr<UInputAction> HackeoAction;

	/** Interactuar Input Action (F / X del mando). Si no se asigna se usa IA_Interactuar. */
	UPROPERTY(EditAnywhere, Category="Input")
	TSoftObjectPtr<UInputAction> InteractuarAction;

	/** Habilidades que se conceden al empezar */
	UPROPERTY(EditAnywhere, Category="Poderes")
	TArray<TSubclassOf<UGameplayAbility>> HabilidadesIniciales;

	/** Mapping Context de los poderes (Q / LB Desfase, E / RB capa Código). Si no se asigna se usa IMC_Desfase. */
	UPROPERTY(EditAnywhere, Category="Input")
	TSoftObjectPtr<UInputMappingContext> DesfaseMappingContext;

public:

	/** Constructor */
	AGameDev_MatrixGameCharacter();	

protected:

	/** Initialize input action bindings */
	virtual void SetupPlayerInputComponent(class UInputComponent* PlayerInputComponent) override;

	/** Añade el Mapping Context del Desfase al jugador local */
	virtual void NotifyControllerChanged() override;

	/** Carga los assets de entrada del Desfase o, si faltan, los crea en memoria */
	void CargarEntradaDesfase();

	UPROPERTY(Transient)
	TObjectPtr<UInputAction> DesfaseActionCargada;

	UPROPERTY(Transient)
	TObjectPtr<UInputMappingContext> DesfaseContextCargado;

	UPROPERTY(Transient)
	TObjectPtr<UInputAction> CapaCodigoActionCargada;

	UPROPERTY(Transient)
	TObjectPtr<UInputAction> HackeoActionCargada;

	UPROPERTY(Transient)
	TObjectPtr<UInputAction> InteractuarActionCargada;

	/** Interacción con F */
	void InteractuarPulsado();

	/** Hackeo: abrir y cerrar la rueda */
	void HackeoPulsado();
	void HackeoSoltado();

	/** GAS */
	virtual void BeginPlay() override;
	virtual void PossessedBy(AController* NewController) override;
	void InicializarHabilidades();
	bool bHabilidadesConcedidas = false;

	/** Called for desfase input */
	void ToggleDesfase();

	/** Called for capa Código input */
	void ToggleCapaCodigo();

	/** Salto de fallo / escalada al aterrizar */
	virtual void Landed(const FHitResult& Hit) override;

	/** Coyote time del parkour */
	virtual void OnMovementModeChanged(EMovementMode PrevMovementMode, uint8 PreviousCustomMode = 0) override;

protected:

	/** Called for movement input */
	void Move(const FInputActionValue& Value);

	/** Called for looking input */
	void Look(const FInputActionValue& Value);

public:

	/** Handles move inputs from either controls or UI interfaces */
	UFUNCTION(BlueprintCallable, Category="Input")
	virtual void DoMove(float Right, float Forward);

	/** Handles look inputs from either controls or UI interfaces */
	UFUNCTION(BlueprintCallable, Category="Input")
	virtual void DoLook(float Yaw, float Pitch);

	/** Handles jump pressed inputs from either controls or UI interfaces */
	UFUNCTION(BlueprintCallable, Category="Input")
	virtual void DoJumpStart();

	/** Handles jump pressed inputs from either controls or UI interfaces */
	UFUNCTION(BlueprintCallable, Category="Input")
	virtual void DoJumpEnd();

public:

	/** Returns CameraBoom subobject **/
	FORCEINLINE class USpringArmComponent* GetCameraBoom() const { return CameraBoom; }

	/** Returns FollowCamera subobject **/
	FORCEINLINE class UCameraComponent* GetFollowCamera() const { return FollowCamera; }

	/** Returns Desfase subobject **/
	FORCEINLINE UDesfaseComponent* GetDesfase() const { return Desfase; }

	FORCEINLINE URuidoComponent* GetRuido() const { return Ruido; }
	FORCEINLINE UInteraccionComponent* GetInteraccion() const { return Interaccion; }
	FORCEINLINE UCapaCodigoComponent* GetCapaCodigo() const { return CapaCodigo; }
	FORCEINLINE UParkourComponent* GetParkour() const { return Parkour; }
	FORCEINLINE UHackeoComponent* GetHackeo() const { return Hackeo; }

	/** Depuración (consola): apunta la cámara al actor cuyo nombre o etiqueta contiene Nombre. */
	UFUNCTION(Exec)
	void DebugMirar(const FString& Nombre);

	/** Depuración (consola): teletransporta al jugador encima del actor indicado. */
	UFUNCTION(Exec)
	void DebugIr(const FString& Nombre);

	/** Depuración: teletransporta a un punto del mundo. */
	UFUNCTION(Exec)
	void DebugTeleport(float X, float Y, float Z);

	/** Depuración: apunta la cámara a un punto del mundo. */
	UFUNCTION(Exec)
	void DebugMirarPunto(float X, float Y, float Z);

	/** Depuración: ejecuta un comando de consola tras unos segundos reales ('_' hace de espacio). */
	UFUNCTION(Exec)
	void DebugTras(float Segundos, const FString& Comando);

	/** Depuración: hackea la acción Indice del actor indicado (entra en la capa si hace falta). */
	UFUNCTION(Exec)
	void DebugHackear(const FString& Nombre, int32 Indice);

	/** Depuración: abre la rueda de hackeo sobre un actor con una acción elegida. */
	UFUNCTION(Exec)
	void DebugRueda(const FString& Nombre, int32 Indice);

	/** Depuración: interactúa (como pulsar F). */
	UFUNCTION(Exec)
	void DebugInteractuar();

	/** Depuración: entra o sale de la capa Código. */
	UFUNCTION(Exec)
	void DebugCapa();

	/** IAbilitySystemInterface */
	virtual UAbilitySystemComponent* GetAbilitySystemComponent() const override { return AbilitySystem; }
};

