#include "EidolonCastle.h"

#include "Components/DirectionalLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/HierarchicalInstancedStaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SkyAtmosphereComponent.h"
#include "Components/SkyLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/TextureCube.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInterface.h"
#include "Misc/PackageName.h"
#include "PhysicsEngine/BodySetup.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
	/** A piece of the castle, and the box it should fill. */
	struct FCastleMesh { const TCHAR* Name; float Low[3], High[3]; };
#include "EidolonCastleData.inl"

	template <class T> T* FindPiece(const FString& Name)
	{
		const FString Package = TEXT("/Game/Eidolon/Castle/") + Name;
		return FPackageName::DoesPackageExist(Package) ? LoadObject<T>(nullptr, *(Package + TEXT(".") + Name)) : nullptr;
	}
	FVector Corner(const float (&At)[3]) { return FVector(At[0], At[1], At[2]); }
}

AEidolonCastle::AEidolonCastle()
{
	PrimaryActorTick.bCanEverTick = true;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));

	// A low sun through thin cloud at the end of the day.
	UDirectionalLightComponent* Sun = CreateDefaultSubobject<UDirectionalLightComponent>(TEXT("Sun"));
	Sun->SetupAttachment(RootComponent);
	Sun->SetMobility(EComponentMobility::Movable);
	Sun->SetRelativeRotation(FVector(34.f, 52.f, -50.f).Rotation());
	Sun->SetIntensity(3.2f);
	Sun->SetLightColor(FLinearColor(1.f, 0.86f, 0.72f));
	Sun->bUsedAsAtmosphereSunLight = true;
	Sun->DynamicShadowDistanceMovableLight = 15000.f;
	USkyAtmosphereComponent* Sky = CreateDefaultSubobject<USkyAtmosphereComponent>(TEXT("Sky"));
	Sky->SetupAttachment(RootComponent);
	UExponentialHeightFogComponent* Haze = CreateDefaultSubobject<UExponentialHeightFogComponent>(TEXT("Haze"));
	Haze->SetupAttachment(RootComponent);
	Haze->FogDensity = 0.009f;
	Haze->FogHeightFalloff = 0.05f;
	Haze->FogInscatteringColor = FLinearColor(0.25f, 0.27f, 0.31f);
	static ConstructorHelpers::FObjectFinder<UTextureCube> Daylight(TEXT("/Engine/MapTemplates/Sky/DaylightAmbientCubemap.DaylightAmbientCubemap"));
	Ambient = CreateDefaultSubobject<USkyLightComponent>(TEXT("Ambient"));
	Ambient->SetupAttachment(RootComponent);
	Ambient->SetMobility(EComponentMobility::Movable);
	Ambient->SourceType = SLS_SpecifiedCubemap;
	Ambient->Cubemap = Daylight.Object;
	Ambient->SetIntensity(0.6f);
}

bool AEidolonCastle::IsImported()
{
	for (const FCastleMesh& One : CastleMeshes)
		if (!FPackageName::DoesPackageExist(FString(TEXT("/Game/Eidolon/Castle/")) + One.Name)) return false;
	return true;
}

FTransform AEidolonCastle::Fit(const TArray<UStaticMesh*>& Meshes) const
{
	// Importers disagree about axes and units, so try every way of turning the pieces and keep the one that fills the boxes they should fill.
	FTransform Best;
	float Least = MAX_flt;
	const FVector Axes[6] = {FVector(1.f, 0.f, 0.f), FVector(-1.f, 0.f, 0.f), FVector(0.f, 1.f, 0.f), FVector(0.f, -1.f, 0.f), FVector(0.f, 0.f, 1.f), FVector(0.f, 0.f, -1.f)};
	for (const FVector& Ahead : Axes)
		for (const FVector& Up : Axes)
		{
			if (FMath::Abs(FVector::DotProduct(Ahead, Up)) > 0.5f) continue;
			const FQuat Turn = FRotationMatrix::MakeFromXZ(Ahead, Up).ToQuat();
			for (const float Size : {1.f, 100.f, 0.01f})
			{
				const FTransform Try(Turn, FVector::ZeroVector, FVector(Size));
				float Off = 0.f;
				for (int32 i = 0; i < Meshes.Num(); ++i)
				{
					const FBox Is = Meshes[i]->GetBoundingBox().TransformBy(Try);
					Off += (Is.Min - Corner(CastleMeshes[i].Low)).Size() + (Is.Max - Corner(CastleMeshes[i].High)).Size();
				}
				if (Off < Least) { Least = Off; Best = Try; }
			}
		}
	UE_LOG(LogTemp, Display, TEXT("Eidolon: castle of %d pieces, turned %s, size %.2f, out by %.0f cm"), Meshes.Num(), *Best.Rotator().ToString(), Best.GetScale3D().X, Least);
	return Best;
}

void AEidolonCastle::Dress(UStaticMeshComponent* Piece) const
{
	const TArray<FName> Slots = Piece->GetMaterialSlotNames();
	for (int32 i = 0; i < Slots.Num(); ++i)
	{
		if (UMaterialInterface* Look = FindPiece<UMaterialInterface>(TEXT("M_") + Slots[i].ToString())) Piece->SetMaterial(i, Look);
		else
		{
			UE_LOG(LogTemp, Error, TEXT("Eidolon: the castle has no material for %s"), *Slots[i].ToString());
		}
	}
}

void AEidolonCastle::BeginPlay()
{
	Super::BeginPlay();
	TArray<UStaticMesh*> Meshes;
	for (const FCastleMesh& One : CastleMeshes)
	{
		UStaticMesh* Mesh = FindPiece<UStaticMesh>(One.Name);
		if (!Mesh)
		{
			UE_LOG(LogTemp, Error, TEXT("Eidolon: castle piece %s is missing"), One.Name);
			return;
		}
		Meshes.Add(Mesh);
	}
	const FTransform Place = Fit(Meshes);

	TArray<UHierarchicalInstancedStaticMeshComponent*> Beds;
	for (int32 i = 0; i < Meshes.Num(); ++i)
	{
		const FString Name = CastleMeshes[i].Name;
		if (Name.StartsWith(TEXT("Plant")))
		{
			UHierarchicalInstancedStaticMeshComponent* Bed = NewObject<UHierarchicalInstancedStaticMeshComponent>(this);
			Bed->SetStaticMesh(Meshes[i]);
			Bed->SetupAttachment(RootComponent);
			Bed->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			const bool bSmall = CastleMeshes[i].High[2] < 150.f;
			Bed->SetCastShadow(!bSmall);
			if (bSmall) Bed->SetCullDistances(5000, 7000);
			Dress(Bed);
			Bed->RegisterComponent();
			Beds.Add(Bed);
			continue;
		}
		// People walk on the stones themselves rather than on a simpler shape round them.
		if (UBodySetup* Solid = Meshes[i]->GetBodySetup()) Solid->CollisionTraceFlag = CTF_UseComplexAsSimple;
		UStaticMeshComponent* Piece = NewObject<UStaticMeshComponent>(this);
		Piece->SetStaticMesh(Meshes[i]);
		Piece->SetupAttachment(RootComponent);
		Piece->SetRelativeTransform(Place);
		Piece->SetCollisionProfileName(TEXT("BlockAll"));
		if (Name.EndsWith(TEXT("Props"))) Piece->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore); // only walls stop the camera
		Piece->bCastShadowAsTwoSided = true; // the rooms have only insides, and would let the sun through
		Dress(Piece);
		Piece->RegisterComponent();
	}
	for (const auto& P : CastlePlants)
	{
		const int32 Kind = static_cast<int32>(P[0]);
		if (Beds.IsValidIndex(Kind)) Beds[Kind]->AddInstance(Place * FTransform(FQuat(P[4], P[5], P[6], P[7]), FVector(P[1], P[2], P[3]), FVector(P[8], P[9], P[10])));
	}
	for (const auto& L : CastleLights)
	{
		UPointLightComponent* Light = NewObject<UPointLightComponent>(this);
		Light->SetMobility(EComponentMobility::Movable);
		Light->SetupAttachment(RootComponent);
		Light->SetRelativeLocation(FVector(L[0], L[1], L[2]));
		// Fades evenly to nothing at its reach, which lights a room without burning the wall beside the torch.
		Light->bUseInverseSquaredFalloff = false;
		Light->LightFalloffExponent = 3.f;
		Light->SetAttenuationRadius(L[3]);
		Light->SetIntensity(L[4]);
		Light->SetLightColor(FLinearColor(L[5], L[6], L[7]));
		Light->SetCastShadows(false);
		Light->MaxDrawDistance = 9000.f;
		Light->MaxDistanceFadeRange = 2000.f;
		Light->RegisterComponent();
		Lights.Add(Light);
		Power.Add(L[4]);
	}
}

void AEidolonCastle::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	FlickerIn -= DeltaSeconds;
	const APawn* Viewer = UGameplayStatics::GetPlayerPawn(this, 0);
	if (FlickerIn > 0.f || !Viewer) return;
	FlickerIn = 0.04f;
	// Less daylight reaches indoors, and next to none underground.
	const FVector At = Viewer->GetActorLocation();
	const bool bIndoors = At.X > 3000.f || (At.X > -900.f && At.Z < 1000.f);
	const float Daylight = At.Z < -3000.f ? 0.22f : bIndoors ? 0.28f : 0.9f;
	Dimness += (Daylight - Dimness) * 0.08f;
	Ambient->SetIntensity(Dimness);
	const float Now = GetWorld()->GetTimeSeconds();
	for (int32 i = 0; i < Lights.Num(); ++i)
	{
		if (Lights[i]->AttenuationRadius < 1040.f || Lights[i]->AttenuationRadius > 1300.f || FVector::DistSquared(Lights[i]->GetComponentLocation(), At) > FMath::Square(4000.f)) continue; // daylight and chandeliers hold steady
		Lights[i]->SetIntensity(Power[i] * (0.9f + 0.07f * FMath::Sin(Now * 11.f + i * 3.f) + 0.05f * FMath::Sin(Now * 23.f + i * 1.7f)));
	}
}
