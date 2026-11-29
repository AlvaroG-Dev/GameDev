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
#include "Poderes/RuidoComponent.h"
#include "Interaccion/InteraccionComponent.h"
#include "Poderes/CapaCodigoComponent.h"
#include "Movimiento/ParkourComponent.h"
#include "AbilitySystemComponent.h"
#include "Hackeo/HackeoComponent.h"
#include "Poderes/PoderesAbilities.h"
#include "Poderes/PoderesAttributeSet.h"
#include "Poderes/PoderesTags.h"
#include "EngineUtils.h"
#include "Containers/Ticker.h"
#include "Hackeo/HackeableComponent.h"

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
	Ruido = CreateDefaultSubobject<URuidoComponent>(TEXT("Ruido"));
	Interaccion = CreateDefaultSubobject<UInteraccionComponent>(TEXT("Interaccion"));
	CapaCodigo = CreateDefaultSubobject<UCapaCodigoComponent>(TEXT("CapaCodigo"));
	Parkour = CreateDefaultSubobject<UParkourComponent>(TEXT("Parkour"));
	Hackeo = CreateDefaultSubobject<UHackeoComponent>(TEXT("Hackeo"));

	// GAS: ASC en el personaje (un jugador, sin réplica) y atributos de los poderes
	AbilitySystem = CreateDefaultSubobject<UAbilitySystemComponent>(TEXT("AbilitySystem"));
	AbilitySystem->SetIsReplicated(false);
	AtributosPoderes = CreateDefaultSubobject<UPoderesAttributeSet>(TEXT("AtributosPoderes"));
	HabilidadesIniciales = {
		UGA_Desfase::StaticClass(),
		UGA_CapaCodigo::StaticClass(),
		UGA_SaltoFallo::StaticClass(),
		UGA_Hackeo::StaticClass(),
	};
	HackeoAction = TSoftObjectPtr<UInputAction>(FSoftObjectPath(TEXT("/Game/Input/Actions/IA_Hackeo.IA_Hackeo")));
	InteractuarAction = TSoftObjectPtr<UInputAction>(FSoftObjectPath(TEXT("/Game/Input/Actions/IA_Interactuar.IA_Interactuar")));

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

		// Hackeo: mantener para abrir la rueda, soltar para confirmar
		EnhancedInputComponent->BindAction(HackeoActionCargada, ETriggerEvent::Started, this, &AGameDev_MatrixGameCharacter::HackeoPulsado);
		EnhancedInputComponent->BindAction(HackeoActionCargada, ETriggerEvent::Completed, this, &AGameDev_MatrixGameCharacter::HackeoSoltado);
		EnhancedInputComponent->BindAction(HackeoActionCargada, ETriggerEvent::Canceled, this, &AGameDev_MatrixGameCharacter::HackeoSoltado);

		// Interacción normal (F / X)
		EnhancedInputComponent->BindAction(InteractuarActionCargada, ETriggerEvent::Started, this, &AGameDev_MatrixGameCharacter::InteractuarPulsado);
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
	// Con la rueda de hackeo abierta, el ratón o el stick eligen la acción en vez de mover la cámara
	if (Hackeo && Hackeo->IsRuedaAbierta())
	{
		Hackeo->AcumularDireccion(Yaw, -Pitch);
		return;
	}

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
	// Pulsar para entrar o salir. La exclusión con el Desfase la hace GAS:
	// UGA_CapaCodigo cancela las habilidades con la tag Poder.Desfase.
	if (!AbilitySystem)
	{
		return;
	}
	if (AbilitySystem->HasMatchingGameplayTag(PoderesTags::Estado_EnCapa))
	{
		const FGameplayTagContainer TagsCancelar(PoderesTags::Poder_CapaCodigo);
		AbilitySystem->CancelAbilities(&TagsCancelar);
	}
	else
	{
		AbilitySystem->TryActivateAbilityByClass(UGA_CapaCodigo::StaticClass());
	}
}

void AGameDev_MatrixGameCharacter::InteractuarPulsado()
{
	if (Interaccion)
	{
		Interaccion->Interactuar();
	}
}

void AGameDev_MatrixGameCharacter::HackeoPulsado()
{
	if (Hackeo)
	{
		Hackeo->AbrirRueda();
	}
}

void AGameDev_MatrixGameCharacter::HackeoSoltado()
{
	if (Hackeo)
	{
		Hackeo->CerrarRueda(true);
	}
}

void AGameDev_MatrixGameCharacter::BeginPlay()
{
	Super::BeginPlay();
	InicializarHabilidades();
}

void AGameDev_MatrixGameCharacter::PossessedBy(AController* NewController)
{
	Super::PossessedBy(NewController);
	InicializarHabilidades();
}

void AGameDev_MatrixGameCharacter::InicializarHabilidades()
{
	if (!AbilitySystem)
	{
		return;
	}
	AbilitySystem->InitAbilityActorInfo(this, this);
	if (!bHabilidadesConcedidas)
	{
		bHabilidadesConcedidas = true;
		for (const TSubclassOf<UGameplayAbility>& Clase : HabilidadesIniciales)
		{
			if (Clase)
			{
				AbilitySystem->GiveAbility(FGameplayAbilitySpec(Clase, 1, INDEX_NONE, this));
			}
		}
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
	if (!HackeoActionCargada)
	{
		HackeoActionCargada = HackeoAction.LoadSynchronous();
	}
	if (!InteractuarActionCargada)
	{
		InteractuarActionCargada = InteractuarAction.LoadSynchronous();
	}
	if (!DesfaseContextCargado)
	{
		DesfaseContextCargado = DesfaseMappingContext.LoadSynchronous();
	}

	// Si falta algún asset, se crea todo en memoria para que los poderes funcionen igualmente.
	if (!DesfaseActionCargada || !CapaCodigoActionCargada || !HackeoActionCargada || !InteractuarActionCargada)
	{
		if (!InteractuarActionCargada)
		{
			InteractuarActionCargada = NewObject<UInputAction>(this, TEXT("IA_Interactuar_Runtime"));
			InteractuarActionCargada->ValueType = EInputActionValueType::Boolean;
		}
		if (!HackeoActionCargada)
		{
			HackeoActionCargada = NewObject<UInputAction>(this, TEXT("IA_Hackeo_Runtime"));
			HackeoActionCargada->ValueType = EInputActionValueType::Boolean;
		}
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
		DesfaseContextCargado->MapKey(HackeoActionCargada, EKeys::RightMouseButton);
		DesfaseContextCargado->MapKey(HackeoActionCargada, EKeys::Gamepad_LeftTrigger);
		DesfaseContextCargado->MapKey(InteractuarActionCargada, EKeys::F);
		DesfaseContextCargado->MapKey(InteractuarActionCargada, EKeys::Gamepad_FaceButton_Left);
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
	// Pulsar para activar o desactivar. UGA_Desfase cancela la capa Código (excluyentes).
	if (!AbilitySystem)
	{
		return;
	}
	if (AbilitySystem->HasMatchingGameplayTag(PoderesTags::Estado_EnDesfase))
	{
		const FGameplayTagContainer TagsCancelar(PoderesTags::Poder_Desfase);
		AbilitySystem->CancelAbilities(&TagsCancelar);
	}
	else
	{
		AbilitySystem->TryActivateAbilityByClass(UGA_Desfase::StaticClass());
	}
}

static AActor* BuscarActorDepuracion(UWorld* World, const FString& Nombre)
{
	for (TActorIterator<AActor> It(World); It; ++It)
	{
#if WITH_EDITOR
		if (It->GetActorLabel().Contains(Nombre))
		{
			return *It;
		}
#endif
		if (It->GetName().Contains(Nombre))
		{
			return *It;
		}
	}
	return nullptr;
}

void AGameDev_MatrixGameCharacter::DebugMirar(const FString& Nombre)
{
	AActor* Objetivo = BuscarActorDepuracion(GetWorld(), Nombre);
	AController* C = GetController();
	if (!Objetivo || !C)
	{
		UE_LOG(LogGameDev_MatrixGame, Warning, TEXT("DebugMirar: no se encuentra '%s'"), *Nombre);
		return;
	}
	FVector Origen, Extension;
	Objetivo->GetActorBounds(true, Origen, Extension);
	// La cámara está detrás del pivote del brazo en la dirección de la vista, así que basta con mirar desde el pivote.
	const FVector Pivote = CameraBoom->GetComponentLocation();
	C->SetControlRotation((Origen - Pivote).Rotation());
}

void AGameDev_MatrixGameCharacter::DebugIr(const FString& Nombre)
{
	AActor* Objetivo = BuscarActorDepuracion(GetWorld(), Nombre);
	if (!Objetivo)
	{
		UE_LOG(LogGameDev_MatrixGame, Warning, TEXT("DebugIr: no se encuentra '%s'"), *Nombre);
		return;
	}
	FVector Origen, Extension;
	Objetivo->GetActorBounds(true, Origen, Extension);
	SetActorLocation(FVector(Origen.X, Origen.Y, Origen.Z + Extension.Z + 120.f), false, nullptr, ETeleportType::TeleportPhysics);
}

void AGameDev_MatrixGameCharacter::DebugTeleport(float X, float Y, float Z)
{
	SetActorLocation(FVector(X, Y, Z), false, nullptr, ETeleportType::TeleportPhysics);
}

void AGameDev_MatrixGameCharacter::DebugMirarPunto(float X, float Y, float Z)
{
	if (AController* C = GetController())
	{
		C->SetControlRotation((FVector(X, Y, Z) - CameraBoom->GetComponentLocation()).Rotation());
	}
}

void AGameDev_MatrixGameCharacter::DebugTras(float Segundos, const FString& Comando)
{
	const FString Cmd = Comando.Replace(TEXT("_"), TEXT(" "));
	TWeakObjectPtr<AGameDev_MatrixGameCharacter> Debil(this);
	FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateLambda([Debil, Cmd](float)
	{
		if (AGameDev_MatrixGameCharacter* Yo = Debil.Get())
		{
			if (APlayerController* PC = Cast<APlayerController>(Yo->GetController()))
			{
				PC->ConsoleCommand(Cmd);
			}
		}
		return false;
	}), Segundos);
}

void AGameDev_MatrixGameCharacter::DebugHackear(const FString& Nombre, int32 Indice)
{
	AActor* Objetivo = BuscarActorDepuracion(GetWorld(), Nombre);
	UHackeableComponent* H = Objetivo ? Objetivo->FindComponentByClass<UHackeableComponent>() : nullptr;
	if (!H || !Hackeo || !AbilitySystem)
	{
		UE_LOG(LogGameDev_MatrixGame, Warning, TEXT("DebugHackear: no se encuentra '%s'"), *Nombre);
		return;
	}
	if (!AbilitySystem->HasMatchingGameplayTag(PoderesTags::Estado_EnCapa))
	{
		AbilitySystem->TryActivateAbilityByClass(UGA_CapaCodigo::StaticClass());
	}
	Hackeo->ForzarAccion(H, Indice);
}

void AGameDev_MatrixGameCharacter::DebugInteractuar()
{
	InteractuarPulsado();
}

void AGameDev_MatrixGameCharacter::DebugCapa()
{
	ToggleCapaCodigo();
}
void AGameDev_MatrixGameCharacter::DebugRueda(const FString& Nombre, int32 Indice)
{
	AActor* Objetivo = BuscarActorDepuracion(GetWorld(), Nombre);
	UHackeableComponent* H = Objetivo ? Objetivo->FindComponentByClass<UHackeableComponent>() : nullptr;
	if (H && Hackeo)
	{
		if (AbilitySystem && !AbilitySystem->HasMatchingGameplayTag(PoderesTags::Estado_EnCapa))
		{
			AbilitySystem->TryActivateAbilityByClass(UGA_CapaCodigo::StaticClass());
		}
		Hackeo->DebugAbrirRueda(H, Indice);
	}
}