// Generador de ciudad greybox para el prototipo (hito H1).

#include "Greybox/GreyboxCityGenerator.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/CollisionProfile.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Hackeo/ObjetosHackeables.h"
#include "Materials/MaterialInterface.h"
#include "UObject/ConstructorHelpers.h"

namespace GreyboxCity
{
	// Contenedor marítimo de 20 pies (cm)
	static const FVector TamContenedor(606.f, 244.f, 259.f);
	// Barrera / bordillo alto
	static const FVector TamBarrera(300.f, 60.f, 90.f);
	// Jardinera
	static const FVector TamJardinera(180.f, 180.f, 70.f);
}

AGreyboxCityGenerator::AGreyboxCityGenerator()
{
	PrimaryActorTick.bCanEverTick = false;

	Raiz = CreateDefaultSubobject<USceneComponent>(TEXT("Raiz"));
	Raiz->SetMobility(EComponentMobility::Static);
	RootComponent = Raiz;

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CuboFinder(TEXT("/Engine/BasicShapes/Cube.Cube"));
	Cubo = CuboFinder.Object;

	static ConstructorHelpers::FObjectFinder<UMaterialInterface> MatGris(TEXT("/Game/LevelPrototyping/Materials/MI_PrototypeGrid_Gray.MI_PrototypeGrid_Gray"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> MatGris2(TEXT("/Game/LevelPrototyping/Materials/MI_PrototypeGrid_Gray_02.MI_PrototypeGrid_Gray_02"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> MatOscuro(TEXT("/Game/LevelPrototyping/Materials/MI_PrototypeGrid_TopDark.MI_PrototypeGrid_TopDark"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> MatColor(TEXT("/Game/LevelPrototyping/Materials/MI_DefaultColorway.MI_DefaultColorway"));

	MaterialCalle = MatOscuro.Object;
	MaterialAcera = MatGris2.Object;
	MaterialEdificio = MatGris.Object;
	MaterialObstaculo = MatColor.Object;

	Calles = CrearISM(TEXT("Calles"));
	Aceras = CrearISM(TEXT("Aceras"));
	Edificios = CrearISM(TEXT("Edificios"));
	Obstaculos = CrearISM(TEXT("Obstaculos"));
	Hackeables = CrearISM(TEXT("Hackeables"));
	Hackeables->SetRenderCustomDepth(true);
	Hackeables->SetCustomDepthStencilValue(1);

	ClaseContenedor = AContenedorHackeable::StaticClass();
	ClasePersiana = APuertaHackeable::StaticClass();
	ClaseElevador = AElevadorObra::StaticClass();
	ClaseCoche = ACocheAparcado::StaticClass();
}

UInstancedStaticMeshComponent* AGreyboxCityGenerator::CrearISM(const TCHAR* Nombre)
{
	UInstancedStaticMeshComponent* ISM = CreateDefaultSubobject<UInstancedStaticMeshComponent>(Nombre);
	ISM->SetupAttachment(Raiz);
	ISM->SetStaticMesh(Cubo);
	ISM->SetCollisionProfileName(UCollisionProfile::BlockAll_ProfileName);
	ISM->SetMobility(EComponentMobility::Static);
	// TODO: sin navegación por ahora (el H1 no tiene IA). En UE 5.6 regenerar instancias con la navegación
	// activa dispara un ensure de bounds sin cachear; cuando haga falta navmesh, activarla tras generar.
	ISM->SetCanEverAffectNavigation(false);
	return ISM;
}

void AGreyboxCityGenerator::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	Generar();
}

void AGreyboxCityGenerator::Regenerar()
{
	Generar();
}

void AGreyboxCityGenerator::BeginPlay()
{
	Super::BeginPlay();
	CrearHackeables();
}

void AGreyboxCityGenerator::CrearHackeables()
{
	// En juego, la vista previa instanciada se sustituye por actores hackeables de verdad.
	Hackeables->ClearInstances();
	Hackeables->SetVisibility(false);
	Hackeables->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	const FTransform& Mundo = GetActorTransform();
	FActorSpawnParameters Params;
	Params.Owner = this;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

	auto Crear = [&](const TSubclassOf<AActor>& Clase, const TArray<FTransform>& Puntos)
	{
		if (!Clase)
		{
			return;
		}
		for (const FTransform& Local : Puntos)
		{
			const FTransform T = Local * Mundo;
			AActor* Nuevo = GetWorld()->SpawnActorDeferred<AActor>(Clase, FTransform(T.GetRotation(), T.GetLocation()), this, nullptr, Params.SpawnCollisionHandlingOverride);
			if (APuertaHackeable* Persiana = Cast<APuertaHackeable>(Nuevo))
			{
				// Persiana de tienda: cerrada con llave.
				Persiana->Tipo = ETipoPuerta::Persiana;
				Persiana->Ancho = 300.f;
				Persiana->Alto = 280.f;
			}
			if (Nuevo)
			{
				Nuevo->FinishSpawning(FTransform(T.GetRotation(), T.GetLocation()));
			}
		}
	};
	Crear(ClaseContenedor, PuntosContenedor);
	Crear(ClasePersiana, PuntosPersiana);
	Crear(ClaseElevador, PuntosElevador);
	Crear(ClaseCoche, PuntosCoche);
}

bool AGreyboxCityGenerator::EsTramoGolpe(int32 Columna, int32 Tramo) const
{
	// Tramo de calle en dirección -Y desde el cruce de salida (ver GetPuntoSalida).
	return bDespejarZonaGolpe && Columna == ManzanasX / 2 && Tramo == ManzanasY / 2 - 1;
}

float AGreyboxCityGenerator::GetTamanoTotal() const
{
	return ManzanasX * TamanoManzana + (ManzanasX + 1) * AnchoCalle;
}

FVector AGreyboxCityGenerator::GetPuntoSalida() const
{
	// Centro del cruce más cercano al centro de la ciudad (los cruces se dejan despejados).
	const float TotalX = ManzanasX * TamanoManzana + (ManzanasX + 1) * AnchoCalle;
	const float TotalY = ManzanasY * TamanoManzana + (ManzanasY + 1) * AnchoCalle;
	const int32 I = ManzanasX / 2;
	const int32 J = ManzanasY / 2;
	const FVector Local(
		-TotalX * 0.5f + I * (TamanoManzana + AnchoCalle) + AnchoCalle * 0.5f,
		-TotalY * 0.5f + J * (TamanoManzana + AnchoCalle) + AnchoCalle * 0.5f,
		0.f);
	return GetActorTransform().TransformPosition(Local);
}

void AGreyboxCityGenerator::AddCaja(UInstancedStaticMeshComponent* ISM, const FVector& Centro, const FVector& Tam, const FRotator& Rot)
{
	// El cubo básico mide 100 uu de lado con el pivote en el centro.
	ISM->AddInstance(FTransform(Rot, Centro, Tam / 100.f));
}

void AGreyboxCityGenerator::AddCajaSobre(UInstancedStaticMeshComponent* ISM, const FVector& Base, const FVector& Tam, float Yaw)
{
	AddCaja(ISM, Base + FVector(0.f, 0.f, Tam.Z * 0.5f), Tam, FRotator(0.f, Yaw, 0.f));
}

void AGreyboxCityGenerator::Generar()
{
	if (!Cubo)
	{
		return;
	}

	UInstancedStaticMeshComponent* Todos[] = { Calles, Aceras, Edificios, Obstaculos, Hackeables };
	for (UInstancedStaticMeshComponent* ISM : Todos)
	{
		ISM->ClearInstances();
		ISM->SetStaticMesh(Cubo);
	}
	Calles->SetMaterial(0, MaterialCalle);
	Aceras->SetMaterial(0, MaterialAcera);
	Edificios->SetMaterial(0, MaterialEdificio);
	Obstaculos->SetMaterial(0, MaterialObstaculo);
	Hackeables->SetMaterial(0, MaterialObstaculo);

	// Hackeables: CustomDepth + stencil para que la capa Código los resalte.
	Hackeables->SetRenderCustomDepth(bMarcarHackeables);
	Hackeables->SetCustomDepthStencilValue(StencilHackeable);

	FRandomStream Rng(Semilla);
	RngHackeables = FRandomStream(Semilla * 7919 + 17);
	PuntosContenedor.Reset();
	PuntosPersiana.Reset();
	PuntosElevador.Reset();
	PuntosCoche.Reset();

	const float TotalX = ManzanasX * TamanoManzana + (ManzanasX + 1) * AnchoCalle;
	const float TotalY = ManzanasY * TamanoManzana + (ManzanasY + 1) * AnchoCalle;
	Esquina = FVector2D(-TotalX * 0.5f, -TotalY * 0.5f);
	const float Paso = TamanoManzana + AnchoCalle;

	// Suelo de calle (cara superior en Z = 0), con margen alrededor.
	AddCaja(Calles, FVector(0.f, 0.f, -50.f), FVector(TotalX + 4000.f, TotalY + 4000.f, 100.f));

	// Manzanas
	for (int32 I = 0; I < ManzanasX; ++I)
	{
		for (int32 J = 0; J < ManzanasY; ++J)
		{
			GenerarManzana(Rng, Esquina + FVector2D(AnchoCalle + I * Paso, AnchoCalle + J * Paso));
		}
	}

	// Calles en dirección Y (columnas) y en dirección X (filas), tramo a tramo entre cruces.
	for (int32 I = 0; I <= ManzanasX; ++I)
	{
		const float X = Esquina.X + I * Paso + AnchoCalle * 0.5f;
		for (int32 J = 0; J < ManzanasY; ++J)
		{
			const float Y = Esquina.Y + AnchoCalle + J * Paso;
			if (EsTramoGolpe(I, J))
			{
				continue; // la zona del golpe se monta a mano
			}
			GenerarTramoCalle(Rng, FVector2D(X, Y), FVector2D(0.f, 1.f), TamanoManzana);
		}
	}
	for (int32 J = 0; J <= ManzanasY; ++J)
	{
		const float Y = Esquina.Y + J * Paso + AnchoCalle * 0.5f;
		for (int32 I = 0; I < ManzanasX; ++I)
		{
			const float X = Esquina.X + AnchoCalle + I * Paso;
			GenerarTramoCalle(Rng, FVector2D(X, Y), FVector2D(1.f, 0.f), TamanoManzana);
		}
	}

	for (int32 P = 0; P < NumPasarelas; ++P)
	{
		GenerarPasarela(Rng);
	}

}

void AGreyboxCityGenerator::GenerarManzana(FRandomStream& Rng, const FVector2D& Origen)
{
	const float B = TamanoManzana;
	const float Base = AlturaAcera;

	// Acera: losa elevada que cubre toda la manzana.
	if (AlturaAcera > 0.f)
	{
		AddCaja(Aceras, FVector(Origen.X + B * 0.5f, Origen.Y + B * 0.5f, AlturaAcera * 0.5f), FVector(B, B, AlturaAcera));
	}

	// Farolas (solo decorado) en las esquinas de la acera, con el brazo hacia el cruce.
	if (bFarolas)
	{
		for (const float SX : { 0.f, 1.f })
		{
			for (const float SY : { 0.f, 1.f })
			{
				if (RngHackeables.FRand() >= ProbFarola)
				{
					continue;
				}
				const FVector2D Esq = Origen + FVector2D(SX * B, SY * B);
				const FVector2D Dentro(SX > 0.f ? -1.f : 1.f, SY > 0.f ? -1.f : 1.f);
				const FVector2D Pie = Esq + Dentro * 70.f;
				const FVector2D Fuera = (-Dentro).GetSafeNormal();
				const float Yaw = FMath::RadiansToDegrees(FMath::Atan2(Fuera.Y, Fuera.X));
				AddCajaSobre(Obstaculos, FVector(Pie, AlturaAcera), FVector(25.f, 25.f, AlturaFarola));
				AddCajaSobre(Obstaculos, FVector(Pie + Fuera * 80.f, AlturaAcera + AlturaFarola - 20.f), FVector(170.f, 14.f, 14.f), Yaw);
				AddCajaSobre(Obstaculos, FVector(Pie + Fuera * 160.f, AlturaAcera + AlturaFarola - 35.f), FVector(50.f, 30.f, 18.f), Yaw);
			}
		}
	}

	const float Interior = B - 2.f * AnchoAcera;
	if (Interior <= 100.f)
	{
		return;
	}
	const FVector2D Ini = Origen + FVector2D(AnchoAcera, AnchoAcera);

	// Cortes de parcelas en cada eje, con proporciones algo aleatorias.
	auto Cortes = [&](int32 N)
	{
		TArray<float> Pesos;
		float Suma = 0.f;
		for (int32 K = 0; K < N; ++K)
		{
			Pesos.Add(Rng.FRandRange(0.7f, 1.3f));
			Suma += Pesos.Last();
		}
		TArray<float> C;
		C.Add(0.f);
		float Acum = 0.f;
		for (int32 K = 0; K < N; ++K)
		{
			Acum += Pesos[K] / Suma * Interior;
			C.Add(Acum);
		}
		return C;
	};
	auto Callejones = [&](int32 N)
	{
		// Separación en cada corte; los bordes exteriores van pegados a la acera.
		TArray<float> G;
		for (int32 K = 0; K <= N; ++K)
		{
			G.Add((K == 0 || K == N) ? 0.f : Rng.FRandRange(CallejonMin, FMath::Max(CallejonMin, CallejonMax)));
		}
		return G;
	};

	const int32 PMin = FMath::Min(ParcelasMin, ParcelasMax);
	const int32 PMax = FMath::Max(ParcelasMin, ParcelasMax);
	const int32 NX = Rng.RandRange(PMin, PMax);
	const int32 NY = Rng.RandRange(PMin, PMax);
	const TArray<float> CX = Cortes(NX);
	const TArray<float> CY = Cortes(NY);
	const TArray<float> GX = Callejones(NX);
	const TArray<float> GY = Callejones(NY);

	auto MinX = [&](int32 X) { return Ini.X + CX[X] + GX[X] * 0.5f; };
	auto MaxX = [&](int32 X) { return Ini.X + CX[X + 1] - GX[X + 1] * 0.5f; };
	auto MinY = [&](int32 Y) { return Ini.Y + CY[Y] + GY[Y] * 0.5f; };
	auto MaxY = [&](int32 Y) { return Ini.Y + CY[Y + 1] - GY[Y + 1] * 0.5f; };

	const float HMin = FMath::Min(AlturaMin, AlturaMax);
	const float HMax = FMath::Max(AlturaMin, AlturaMax);
	const float HBajoMax = FMath::Clamp(AlturaTejadoBajoMax, HMin, HMax);

	TArray<float> Alturas;
	TArray<bool> Bajo;
	Alturas.SetNum(NX * NY);
	Bajo.SetNum(NX * NY);
	auto Idx = [NX](int32 X, int32 Y) { return Y * NX + X; };

	for (int32 Y = 0; Y < NY; ++Y)
	{
		for (int32 X = 0; X < NX; ++X)
		{
			const bool bBajo = Rng.FRand() < ProbTejadoBajo;
			Bajo[Idx(X, Y)] = bBajo;
			// Los altos tienen una distribución sesgada hacia alturas medias, con alguna torre.
			const float T = FMath::Pow(Rng.FRand(), 1.6f);
			Alturas[Idx(X, Y)] = bBajo ? Rng.FRandRange(HMin, HBajoMax) : FMath::Lerp(HBajoMax, HMax, T);
		}
	}

	// Tejados bajos vecinos: se igualan casi a la misma altura y se unen con tablones.
	auto Conectar = [&](int32 XA, int32 YA, int32 XB, int32 YB)
	{
		const int32 A = Idx(XA, YA);
		const int32 Bi = Idx(XB, YB);
		if (!Bajo[A] || !Bajo[Bi])
		{
			return;
		}
		Alturas[Bi] = FMath::Clamp(Alturas[Bi], Alturas[A] - DesnivelMaxConectado, Alturas[A] + DesnivelMaxConectado);
		const float Z = Base + FMath::Min(Alturas[A], Alturas[Bi]);
		const float AnchoTablon = Rng.FRandRange(150.f, 260.f);

		if (XB != XA)
		{
			// Hueco en X entre MaxX(XA) y MinX(XB)
			const float X0 = MaxX(XA) - 60.f;
			const float X1 = MinX(XB) + 60.f;
			const float Y0 = FMath::Max(MinY(YA), MinY(YB)) + AnchoTablon;
			const float Y1 = FMath::Min(MaxY(YA), MaxY(YB)) - AnchoTablon;
			const float Yc = Y1 > Y0 ? Rng.FRandRange(Y0, Y1) : (Y0 + Y1) * 0.5f;
			AddCajaSobre(Obstaculos, FVector((X0 + X1) * 0.5f, Yc, Z), FVector(X1 - X0, AnchoTablon, 20.f));
		}
		else
		{
			const float Y0 = MaxY(YA) - 60.f;
			const float Y1 = MinY(YB) + 60.f;
			const float X0 = FMath::Max(MinX(XA), MinX(XB)) + AnchoTablon;
			const float X1 = FMath::Min(MaxX(XA), MaxX(XB)) - AnchoTablon;
			const float Xc = X1 > X0 ? Rng.FRandRange(X0, X1) : (X0 + X1) * 0.5f;
			AddCajaSobre(Obstaculos, FVector(Xc, (Y0 + Y1) * 0.5f, Z), FVector(AnchoTablon, Y1 - Y0, 20.f));
		}
	};
	for (int32 Y = 0; Y < NY; ++Y)
	{
		for (int32 X = 0; X < NX; ++X)
		{
			if (X + 1 < NX) { Conectar(X, Y, X + 1, Y); }
			if (Y + 1 < NY) { Conectar(X, Y, X, Y + 1); }
		}
	}

	// Edificios y detalles de tejado
	for (int32 Y = 0; Y < NY; ++Y)
	{
		for (int32 X = 0; X < NX; ++X)
		{
			const float H = Alturas[Idx(X, Y)];
			const FVector2D Min(MinX(X), MinY(Y));
			const FVector2D Max(MaxX(X), MaxY(Y));
			const FVector2D Tam = Max - Min;
			const FVector2D Centro = (Min + Max) * 0.5f;
			AddCajaSobre(Edificios, FVector(Centro, Base), FVector(Tam.X, Tam.Y, H));

			// Persiana hackeable en el bajo de una fachada que da a la calle.
			if (RngHackeables.FRand() < ProbPersiana)
			{
				TArray<TPair<FVector2D, float>> Fachadas; // punto en la fachada y yaw hacia fuera
				if (X == 0) { Fachadas.Add({ FVector2D(Min.X, Centro.Y), 180.f }); }
				if (X == NX - 1) { Fachadas.Add({ FVector2D(Max.X, Centro.Y), 0.f }); }
				if (Y == 0) { Fachadas.Add({ FVector2D(Centro.X, Min.Y), -90.f }); }
				if (Y == NY - 1) { Fachadas.Add({ FVector2D(Centro.X, Max.Y), 90.f }); }
				if (Fachadas.Num() > 0)
				{
					const TPair<FVector2D, float>& F = Fachadas[RngHackeables.RandRange(0, Fachadas.Num() - 1)];
					PuntosPersiana.Add(FTransform(FRotator(0.f, F.Value, 0.f), FVector(F.Key, Base)));
					const FVector2D Fuera(FMath::Cos(FMath::DegreesToRadians(F.Value)), FMath::Sin(FMath::DegreesToRadians(F.Value)));
					AddCajaSobre(Hackeables, FVector(F.Key + Fuera * 7.5f, Base), FVector(15.f, 300.f, 280.f), F.Value);
				}
			}

			if (Rng.FRand() < ProbDetallesTejado)
			{
				const int32 N = Rng.RandRange(1, 3);
				for (int32 K = 0; K < N; ++K)
				{
					const FVector T(Rng.FRandRange(100.f, 260.f), Rng.FRandRange(100.f, 260.f), Rng.FRandRange(60.f, 170.f));
					const float MX = FMath::Max(0.f, Tam.X * 0.5f - T.X * 0.5f - 150.f);
					const float MY = FMath::Max(0.f, Tam.Y * 0.5f - T.Y * 0.5f - 150.f);
					const FVector P(Centro.X + Rng.FRandRange(-MX, MX), Centro.Y + Rng.FRandRange(-MY, MY), Base + H);
					AddCajaSobre(Obstaculos, P, T);
				}
			}
		}
	}

	// Elevador de obra en la acera, delante de un edificio bajo del perímetro (Subir lleva al tejado).
	if (AnchoAcera >= 300.f && RngHackeables.FRand() < ProbElevador)
	{
		TArray<TPair<FVector2D, float>> Sitios; // centro de la plataforma y yaw hacia la calle
		const float Fuera = 200.f;
		for (int32 Y = 0; Y < NY; ++Y)
		{
			for (int32 X = 0; X < NX; ++X)
			{
				if (!Bajo[Idx(X, Y)]) { continue; }
				const FVector2D C((MinX(X) + MaxX(X)) * 0.5f, (MinY(Y) + MaxY(Y)) * 0.5f);
				if (X == 0) { Sitios.Add({ FVector2D(MinX(X) - Fuera, C.Y), 180.f }); }
				if (X == NX - 1) { Sitios.Add({ FVector2D(MaxX(X) + Fuera, C.Y), 0.f }); }
				if (Y == 0) { Sitios.Add({ FVector2D(C.X, MinY(Y) - Fuera), -90.f }); }
				if (Y == NY - 1) { Sitios.Add({ FVector2D(C.X, MaxY(Y) + Fuera), 90.f }); }
			}
		}
		if (Sitios.Num() > 0)
		{
			const TPair<FVector2D, float>& S = Sitios[RngHackeables.RandRange(0, Sitios.Num() - 1)];
			const float Tope = Base + 100.f;
			PuntosElevador.Add(FTransform(FRotator(0.f, S.Value, 0.f), FVector(S.Key, Base)));
			AddCajaSobre(Hackeables, FVector(S.Key, Tope - 30.f), FVector(300.f, 300.f, 30.f), S.Value);
		}
	}

	// Escalera de incendios (rampa pegada a la fachada) hasta un tejado bajo del perímetro.
	if (AnchoAcera >= 200.f && Rng.FRand() < 0.8f)
	{
		struct FCandidato { int32 X; int32 Y; int32 Lado; };
		TArray<FCandidato> Candidatos;
		for (int32 Y = 0; Y < NY; ++Y)
		{
			for (int32 X = 0; X < NX; ++X)
			{
				if (!Bajo[Idx(X, Y)]) { continue; }
				if (X == 0) { Candidatos.Add({ X, Y, 0 }); }
				if (X == NX - 1) { Candidatos.Add({ X, Y, 1 }); }
				if (Y == 0) { Candidatos.Add({ X, Y, 2 }); }
				if (Y == NY - 1) { Candidatos.Add({ X, Y, 3 }); }
			}
		}
		if (Candidatos.Num() > 0)
		{
			const FCandidato C = Candidatos[Rng.RandRange(0, Candidatos.Num() - 1)];
			const float H = Alturas[Idx(C.X, C.Y)];
			const float AnchoRampa = FMath::Min(220.f, AnchoAcera - 40.f);

			// Fachada: línea donde va la rampa (en la acera, pegada a la pared) y dirección a lo largo.
			FVector2D PuntoFachada;
			FVector2D Dir;
			float LongFachada;
			if (C.Lado <= 1)
			{
				const float FX = C.Lado == 0 ? MinX(C.X) - AnchoRampa * 0.5f : MaxX(C.X) + AnchoRampa * 0.5f;
				PuntoFachada = FVector2D(FX, (MinY(C.Y) + MaxY(C.Y)) * 0.5f);
				Dir = FVector2D(0.f, Rng.FRand() < 0.5f ? 1.f : -1.f);
				LongFachada = B - 2.f * AnchoAcera;
			}
			else
			{
				const float FY = C.Lado == 2 ? MinY(C.Y) - AnchoRampa * 0.5f : MaxY(C.Y) + AnchoRampa * 0.5f;
				PuntoFachada = FVector2D((MinX(C.X) + MaxX(C.X)) * 0.5f, FY);
				Dir = FVector2D(Rng.FRand() < 0.5f ? 1.f : -1.f, 0.f);
				LongFachada = B - 2.f * AnchoAcera;
			}

			// Ángulo mínimo de 30º; más empinada si no cabe en la fachada de la manzana.
			const float AnguloMin = FMath::DegreesToRadians(30.f);
			const float AnguloCabe = FMath::Atan2(H, LongFachada * 0.6f);
			const float Angulo = FMath::Max(AnguloMin, AnguloCabe);
			const float Recorrido = H / FMath::Tan(Angulo);
			const float Largo = H / FMath::Sin(Angulo);

			// La parte alta de la rampa termina en el centro de la fachada de la parcela.
			const FVector2D CentroRampa = PuntoFachada - Dir * (Recorrido * 0.5f);
			const float Yaw = FMath::RadiansToDegrees(FMath::Atan2(Dir.Y, Dir.X));
			AddCaja(Obstaculos, FVector(CentroRampa, Base + H * 0.5f - 10.f), FVector(Largo, AnchoRampa, 20.f),
				FRotator(FMath::RadiansToDegrees(Angulo), Yaw, 0.f));
			// Descansillo arriba
			AddCajaSobre(Obstaculos, FVector(PuntoFachada + Dir * 100.f, Base + H - 20.f), FVector(AnchoRampa, AnchoRampa, 20.f), Yaw);
		}
	}
}

void AGreyboxCityGenerator::GenerarTramoCalle(FRandomStream& Rng, const FVector2D& Inicio, const FVector2D& Dir, float Longitud)
{
	using namespace GreyboxCity;

	const FVector2D Lat(-Dir.Y, Dir.X);
	const float MedioAncho = AnchoCalle * 0.5f;
	const float YawCalle = FMath::RadiansToDegrees(FMath::Atan2(Dir.Y, Dir.X));
	TArray<FVector2D> Ocupado;

	auto Libre = [&](const FVector2D& P, float Radio)
	{
		for (const FVector2D& O : Ocupado)
		{
			if (FVector2D::DistSquared(O, P) < Radio * Radio)
			{
				return false;
			}
		}
		return true;
	};
	auto PuntoEn = [&](float T, float Lado) { return Inicio + Dir * T + Lat * Lado; };

	// Contenedores, a veces apilados y con una rampa para subir.
	if (Rng.FRand() < ProbContenedores)
	{
		const int32 N = Rng.RandRange(1, 2);
		for (int32 K = 0; K < N; ++K)
		{
			const bool bRampa = Rng.FRand() < ProbRampa;
			const float Angulo = FMath::DegreesToRadians(20.f);
			const float Recorrido = TamContenedor.Z / FMath::Tan(Angulo);
			const float Margen = TamContenedor.X * 0.5f + (bRampa ? Recorrido : 0.f) + 200.f;
			if (Longitud - Margen <= Margen)
			{
				continue;
			}

			const float Lado = (K == 0 ? 1.f : -1.f) * (MedioAncho - TamContenedor.Y * 0.5f - Rng.FRandRange(80.f, 250.f));
			const float T = Rng.FRandRange(Margen, Longitud - Margen);
			const FVector2D P = PuntoEn(T, Lado);
			if (!Libre(P, 900.f))
			{
				continue;
			}
			Ocupado.Add(P);

			const bool bHackeable = RngHackeables.FRand() < ProbContenedorHackeable;
			UInstancedStaticMeshComponent* DestinoContenedor = bHackeable ? Hackeables.Get() : Obstaculos.Get();
			AddCajaSobre(DestinoContenedor, FVector(P, 0.f), TamContenedor, YawCalle);
			if (bHackeable)
			{
				// El actor del contenedor tiene el origen en su centro.
				PuntosContenedor.Add(FTransform(FRotator(0.f, YawCalle, 0.f), FVector(P, TamContenedor.Z * 0.5f)));
			}
			if (Rng.FRand() < ProbApilar)
			{
				const FVector2D P2 = P + Dir * Rng.FRandRange(-60.f, 60.f);
				const float Yaw2 = YawCalle + Rng.FRandRange(-6.f, 6.f);
				AddCajaSobre(DestinoContenedor, FVector(P2, TamContenedor.Z), TamContenedor, Yaw2);
				if (bHackeable)
				{
					PuntosContenedor.Add(FTransform(FRotator(0.f, Yaw2, 0.f), FVector(P2, TamContenedor.Z * 1.5f)));
				}
			}
			if (bRampa)
			{
				// Rampa apoyada en un extremo del contenedor, subiendo hacia él.
				const float Sentido = Rng.FRand() < 0.5f ? 1.f : -1.f;
				const FVector2D Extremo = P + Dir * Sentido * (TamContenedor.X * 0.5f);
				const FVector2D CentroRampa = Extremo + Dir * Sentido * (Recorrido * 0.5f);
				const float Largo = TamContenedor.Z / FMath::Sin(Angulo);
				const float YawRampa = YawCalle + (Sentido > 0.f ? 180.f : 0.f);
				AddCaja(Obstaculos, FVector(CentroRampa, TamContenedor.Z * 0.5f - 10.f), FVector(Largo, TamContenedor.Y, 20.f),
					FRotator(FMath::RadiansToDegrees(Angulo), YawRampa, 0.f));
				Ocupado.Add(CentroRampa);
			}
		}
	}

	// Coche aparcado junto al bordillo (hackeable).
	if (RngHackeables.FRand() < ProbCoche && Longitud > 1600.f)
	{
		const float T = RngHackeables.FRandRange(700.f, Longitud - 700.f);
		const float Lado = (RngHackeables.FRand() < 0.5f ? 1.f : -1.f) * (MedioAncho - 160.f);
		const FVector2D P = PuntoEn(T, Lado);
		if (Libre(P, 700.f))
		{
			Ocupado.Add(P);
			const float Yaw = YawCalle + (RngHackeables.FRand() < 0.5f ? 0.f : 180.f);
			// El actor del coche tiene el origen en el centro del chasis (55 cm sobre el suelo).
			PuntosCoche.Add(FTransform(FRotator(0.f, Yaw, 0.f), FVector(P, 55.f)));
			AddCajaSobre(Hackeables, FVector(P, 0.f), FVector(450.f, 190.f, 140.f), Yaw);
		}
	}

	// Bordillos altos / barreras y jardineras
	if (Rng.FRand() < ProbBordillos)
	{
		const int32 N = Rng.RandRange(2, 4);
		for (int32 K = 0; K < N; ++K)
		{
			const float T = Rng.FRandRange(400.f, Longitud - 400.f);
			const bool bJardinera = Rng.FRand() < 0.35f;
			const FVector Tam = bJardinera ? TamJardinera : TamBarrera;
			const float Lado = Rng.FRandRange(-MedioAncho + 200.f, MedioAncho - 200.f);
			const FVector2D P = PuntoEn(T, Lado);
			if (!Libre(P, 500.f))
			{
				continue;
			}
			Ocupado.Add(P);
			const float Yaw = YawCalle + (Rng.FRand() < 0.7f ? 0.f : 90.f);
			AddCajaSobre(Obstaculos, FVector(P, 0.f), Tam, Yaw);
		}
	}
}

void AGreyboxCityGenerator::GenerarPasarela(FRandomStream& Rng)
{
	// Solo calles interiores (con edificios a ambos lados).
	const bool bColumna = Rng.FRand() < 0.5f;
	const int32 NCalles = bColumna ? ManzanasX : ManzanasY;
	const int32 NTramos = bColumna ? ManzanasY : ManzanasX;
	if (NCalles < 2 || NTramos < 1)
	{
		return;
	}

	const float Paso = TamanoManzana + AnchoCalle;
	const int32 Calle = Rng.RandRange(1, NCalles - 1);
	const int32 Tramo = Rng.RandRange(0, NTramos - 1);
	if (bColumna && EsTramoGolpe(Calle, Tramo))
	{
		return;
	}
	const float Along = AnchoCalle + Tramo * Paso + Rng.FRandRange(0.3f, 0.7f) * TamanoManzana;
	const float Cross = Calle * Paso + AnchoCalle * 0.5f;

	// Dir: a lo largo de la calle; Lat: cruzando la calle.
	const FVector2D Dir = bColumna ? FVector2D(0.f, 1.f) : FVector2D(1.f, 0.f);
	const FVector2D Lat(-Dir.Y, Dir.X);
	const FVector2D Centro = bColumna ? FVector2D(Esquina.X + Cross, Esquina.Y + Along) : FVector2D(Esquina.X + Along, Esquina.Y + Cross);

	const float Luz = AnchoCalle + 2.f * AnchoAcera;
	const float AnchoTablero = 300.f;
	const float Z = AlturaPasarela;
	const float YawLat = FMath::RadiansToDegrees(FMath::Atan2(Lat.Y, Lat.X));

	// Tablero y barandillas (solo sobre la calzada, para dejar libre el acceso desde la acera)
	AddCajaSobre(Obstaculos, FVector(Centro, Z - 25.f), FVector(Luz, AnchoTablero, 25.f), YawLat);
	for (const float S : { -1.f, 1.f })
	{
		const FVector2D P = Centro + Dir * S * (AnchoTablero * 0.5f - 5.f);
		AddCajaSobre(Obstaculos, FVector(P, Z), FVector(AnchoCalle, 10.f, 100.f), YawLat);
	}

	// Pilares en el borde de las aceras
	for (const float SL : { -1.f, 1.f })
	{
		for (const float SD : { -1.f, 1.f })
		{
			const FVector2D P = Centro + Lat * SL * (AnchoCalle * 0.5f + 40.f) + Dir * SD * (AnchoTablero * 0.5f - 30.f);
			AddCajaSobre(Obstaculos, FVector(P, AlturaAcera), FVector(40.f, 40.f, Z - 25.f - AlturaAcera), 0.f);
		}
	}

	// Rampa de acceso por la acera de un lado, subiendo hasta el tablero.
	const float SLado = Rng.FRand() < 0.5f ? 1.f : -1.f;
	const float Angulo = FMath::DegreesToRadians(28.f);
	const float Subida = Z - AlturaAcera;
	const float Recorrido = Subida / FMath::Tan(Angulo);
	const float Largo = Subida / FMath::Sin(Angulo);
	const float SSentido = Rng.FRand() < 0.5f ? 1.f : -1.f;
	const FVector2D ExtremoTablero = Centro + Lat * SLado * (AnchoCalle * 0.5f + AnchoAcera * 0.5f) + Dir * SSentido * (AnchoTablero * 0.5f);
	const FVector2D CentroRampa = ExtremoTablero + Dir * SSentido * (Recorrido * 0.5f);
	const float YawDir = FMath::RadiansToDegrees(FMath::Atan2(Dir.Y, Dir.X)) + (SSentido > 0.f ? 180.f : 0.f);
	AddCaja(Obstaculos, FVector(CentroRampa, AlturaAcera + Subida * 0.5f - 10.f), FVector(Largo, FMath::Min(220.f, AnchoAcera - 40.f), 20.f),
		FRotator(FMath::RadiansToDegrees(Angulo), YawDir, 0.f));
}
