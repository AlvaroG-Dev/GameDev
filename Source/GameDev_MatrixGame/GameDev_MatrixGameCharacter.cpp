// Copyright Epic Games, Inc. All Rights Reserved.

#include "GameDev_MatrixGameCharacter.h"
#include "Engine/LocalPlayer.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "GameFramework/Controller.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "InputActionValue.h"
#include "GameDev_MatrixGame.h"
#include "Desfase/DesfaseComponent.h"
#include "InputAction.h"
#include "InputMappingContext.h"
#include "InputCoreTypes.h"
#include "Poderes/BandaComponent.h"
#include "Poderes/CapaCodigoComponent.h"
#include "Movimiento/ParkourComponent.h"

AGameDev_MatrixGameCharacter::AGameDev_MatrixGameCharacter()
{
	// Set size for collision capsule
	GetCapsuleComponent()->InitCapsuleSize(42.f, 96.0f);
		
	// Don't rotate when the controller rotates. Let that just affect the camera.
	bUseControllerRotationPitch = false;
	bUseControllerRotationYaw = false;
	bUseControllerRotationRoll = false;

	// Configure character movement
	GetCharacterMovement()->bOrientRotationToMovement = true;
	GetCharacterMovement()->RotationRate = FRotator(0.0f, 500.0f, 0.0f);

	// Note: For faster iteration times these variables, and many more, can be tweaked in the Character Blueprint
	// instead of recompiling to adjust them
	GetCharacterMovement()->JumpZVelocity = 500.f;
	GetCharacterMovement()->AirControl = 0.35f;
	GetCharacterMovement()->MaxWalkSpeed = 500.f;
	GetCharacterMovement()->MinAnalogWalkSpeed = 20.f;
	GetCharacterMovement()->BrakingDecelerationWalking = 2000.f;
	GetCharacterMovement()->BrakingDecelerationFalling = 1500.0f;

	// Create a camera boom (pulls in towards the player if there is a collision)
	CameraBoom = CreateDefaultSubobject<USpringArmComponent>(TEXT("CameraBoom"));
	CameraBoom->SetupAttachment(RootComponent);
	CameraBoom->TargetArmLength = 400.0f;
	CameraBoom->bUsePawnControlRotation = true;

	// Create a follow camera
	FollowCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("FollowCamera"));
	FollowCamera->SetupAttachment(CameraBoom, USpringArmComponent::SocketName);
	FollowCamera->bUsePawnControlRotation = false;

	// Desfase (tiempo bala)
	Desfase = CreateDefaultSubobject<UDesfaseComponent>(TEXT("Desfase"));

	// Poderes y movimiento
	Banda = CreateDefaultSubobject<UBandaComponent>(TEXT("Banda"));
	CapaCodigo = CreateDefaultSubobject<UCapaCodigoComponent>(TEXT("CapaCodigo"));
	Parkour = CreateDefaultSubobject<UParkourComponent>(TEXT("Parkour"));

	// Assets de entrada de los poderes (creados en /Game/Input)
	DesfaseAction = TSoftObjectPtr<UInputAction>(FSoftObjectPath(TEXT("/Game/Input/Actions/IA_Desfase.IA_Desfase")));
	CapaCodigoAction = TSoftObjectPtr<UInputAction>(FSoftObjectPath(TEXT("/Game/Input/Actions/IA_CapaCodigo.IA_CapaCodigo")));
	DesfaseMappingContext = TSoftObjectPtr<UInputMappingContext>(FSoftObjectPath(TEXT("/Game/Input/IMC_Desfase.IMC_Desfase")));

	// Note: The skeletal mesh and anim blueprint references on the Mesh component (inherited from Character) 
	// are set in the derived blueprint asset named ThirdPersonCharacter (to avoid direct content references in C++)
}

void AGameDev_MatrixGameCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	// Set up action bindings
	if (UEnhancedInputComponent* EnhancedInputComponent = Cast<UEnhancedInputComponent>(PlayerInputComponent)) {
		
		// Jumping
		// (pasa por DoJumpStart para la escalada y el salto de fallo)
		EnhancedInputComponent->BindAction(JumpAction, ETriggerEvent::Started, this, &AGameDev_MatrixGameCharacter::DoJumpStart);
		EnhancedInputComponent->BindAction(JumpAction, ETriggerEvent::Completed, this, &AGameDev_MatrixGameCharacter::DoJumpEnd);

		// Moving
		EnhancedInputComponent->BindAction(MoveAction, ETriggerEvent::Triggered, this, &AGameDev_MatrixGameCharacter::Move);
		EnhancedInputComponent->BindAction(MouseLookAction, ETriggerEvent::Triggered, this, &AGameDev_MatrixGameCharacter::Look);

		// Looking
		EnhancedInputComponent->BindAction(LookAction, ETriggerEvent::Triggered, this, &AGameDev_MatrixGameCharacter::Look);

		// Desfase: pulsar para activar / desactivar
		CargarEntradaDesfase();
		EnhancedInputComponent->BindAction(DesfaseActionCargada, ETriggerEvent::Started, this, &AGameDev_MatrixGameCharacter::ToggleDesfase);

		// Capa Código: pulsar para entrar / salir
		EnhancedInputComponent->BindAction(CapaCodigoActionCargada, ETriggerEvent::Started, this, &AGameDev_MatrixGameCharacter::ToggleCapaCodigo);
	}
	else
	{
		UE_LOG(LogGameDev_MatrixGame, Error, TEXT("'%s' Failed to find an Enhanced Input component! This template is built to use the Enhanced Input system. If you intend to use the legacy system, then you will need to update this C++ file."), *GetNameSafe(this));
	}
}

void AGameDev_MatrixGameCharacter::Move(const FInputActionValue& Value)
{
	// input is a Vector2D
	FVector2D MovementVector = Value.Get<FVector2D>();

	// route the input
	DoMove(MovementVector.X, MovementVector.Y);
}

void AGameDev_MatrixGameCharacter::Look(const FInputActionValue& Value)
{
	// input is a Vector2D
	FVector2D LookAxisVector = Value.Get<FVector2D>();

	// route the input
	DoLook(LookAxisVector.X, LookAxisVector.Y);
}

void AGameDev_MatrixGameCharacter::DoMove(float Right, float Forward)
{
	// Durante la escalada la cápsula se mueve sola
	if (Parkour && Parkour->EstaEscalando())
	{
		return;
	}

	if (GetController() != nullptr)
	{
		// find out which way is forward
		const FRotator Rotation = GetController()->GetControlRotation();
		const FRotator YawRotation(0, Rotation.Yaw, 0);

		// get forward vector
		const FVector ForwardDirection = FRotationMatrix(YawRotation).GetUnitAxis(EAxis::X);

		// get right vector 
		const FVector RightDirection = FRotationMatrix(YawRotation).GetUnitAxis(EAxis::Y);

		// add movement 
		AddMovementInput(ForwardDirection, Forward);
		AddMovementInput(RightDirection, Right);
	}
}

void AGameDev_MatrixGameCharacter::DoLook(float Yaw, float Pitch)
{
	if (GetController() != nullptr)
	{
		// add yaw and pitch input to controller
		AddControllerYawInput(Yaw);
		AddControllerPitchInput(Pitch);
	}
}

void AGameDev_MatrixGameCharacter::DoJumpStart()
{
	// Escalada, coyote time o salto de fallo; si no, salto normal
	if (Parkour && Parkour->AlPulsarSalto())
	{
		return;
	}
	Jump();
}

void AGameDev_MatrixGameCharacter::Landed(const FHitResult& Hit)
{
	Super::Landed(Hit);
	if (Parkour)
	{
		Parkour->AlAterrizar();
	}
}

void AGameDev_MatrixGameCharacter::OnMovementModeChanged(EMovementMode PrevMovementMode, uint8 PreviousCustomMode)
{
	Super::OnMovementModeChanged(PrevMovementMode, PreviousCustomMode);
	if (Parkour)
	{
		Parkour->AlCambiarModoMovimiento();
	}
}

void AGameDev_MatrixGameCharacter::ToggleCapaCodigo()
{
	if (CapaCodigo)
	{
		// Desfase y capa Código son excluyentes: entrar en uno apaga el otro
		// (no se suman gastos de Banda ni se apilan ralentizaciones).
		if (!CapaCodigo->IsActiva() && Desfase && Desfase->IsDesfaseActivo())
		{
			Desfase->DesactivarDesfase();
		}
		CapaCodigo->Alternar();
	}
}

void AGameDev_MatrixGameCharacter::DoJumpEnd()
{
	// signal the character to stop jumping
	StopJumping();
}

void AGameDev_MatrixGameCharacter::CargarEntradaDesfase()
{
	if (!DesfaseActionCargada)
	{
		DesfaseActionCargada = DesfaseAction.LoadSynchronous();
	}
	if (!CapaCodigoActionCargada)
	{
		CapaCodigoActionCargada = CapaCodigoAction.LoadSynchronous();
	}
	if (!DesfaseContextCargado)
	{
		DesfaseContextCargado = DesfaseMappingContext.LoadSynchronous();
	}

	// Si falta algún asset, se crea todo en memoria para que los poderes funcionen igualmente.
	if (!DesfaseActionCargada || !CapaCodigoActionCargada)
	{
		UE_LOG(LogGameDev_MatrixGame, Warning, TEXT("Faltan IA_Desfase / IA_CapaCodigo: se crean en memoria."));
		if (!DesfaseActionCargada)
		{
			DesfaseActionCargada = NewObject<UInputAction>(this, TEXT("IA_Desfase_Runtime"));
			DesfaseActionCargada->ValueType = EInputActionValueType::Boolean;
		}
		if (!CapaCodigoActionCargada)
		{
			CapaCodigoActionCargada = NewObject<UInputAction>(this, TEXT("IA_CapaCodigo_Runtime"));
			CapaCodigoActionCargada->ValueType = EInputActionValueType::Boolean;
		}
		DesfaseContextCargado = nullptr;
	}
	if (!DesfaseContextCargado)
	{
		UE_LOG(LogGameDev_MatrixGame, Warning, TEXT("IMC_Desfase no encontrado: se crea en memoria."));
		DesfaseContextCargado = NewObject<UInputMappingContext>(this, TEXT("IMC_Poderes_Runtime"));
		DesfaseContextCargado->MapKey(DesfaseActionCargada, EKeys::Q);
		DesfaseContextCargado->MapKey(DesfaseActionCargada, EKeys::Gamepad_LeftShoulder);
		DesfaseContextCargado->MapKey(CapaCodigoActionCargada, EKeys::E);
		DesfaseContextCargado->MapKey(CapaCodigoActionCargada, EKeys::Gamepad_RightShoulder);
	}
}

void AGameDev_MatrixGameCharacter::NotifyControllerChanged()
{
	Super::NotifyControllerChanged();

	if (const APlayerController* PC = Cast<APlayerController>(GetController()))
	{
		if (UEnhancedInputLocalPlayerSubsystem* Subsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(PC->GetLocalPlayer()))
		{
			CargarEntradaDesfase();
			if (DesfaseContextCargado && !Subsystem->HasMappingContext(DesfaseContextCargado))
			{
				Subsystem->AddMappingContext(DesfaseContextCargado, 1);
			}
		}
	}
}

void AGameDev_MatrixGameCharacter::ToggleDesfase()
{
	if (Desfase)
	{
		// Excluyente con la capa Código (ver ToggleCapaCodigo)
		if (!Desfase->IsDesfaseActivo() && CapaCodigo && CapaCodigo->IsActiva())
		{
			CapaCodigo->Desactivar();
		}
		Desfase->AlternarDesfase();
	}
}