#include "EidolonCastle.h"

#include "Components/DirectionalLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/HierarchicalInstancedStaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SkyAtmosphereComponent.h"
#include "Components/SkyLightComponent.h"
#include "Components/SpotLightComponent.h"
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
	const int32 ShadowedTorches = 3;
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
	Haze = CreateDefaultSubobject<UExponentialHeightFogComponent>(TEXT("Haze"));
	Haze->SetupAttachment(RootComponent);
	Haze->FogDensity = 0.009f;
	Haze->FogHeightFalloff = 0.05f;
	Haze->FogInscatteringColor = FLinearColor(0.25f, 0.27f, 0.31f);
	Haze->bEnableVolumetricFog = true; // so that lights have halos
	Haze->VolumetricFogScatteringDistribution = 0.35f;
	Haze->VolumetricFogExtinctionScale = 0.8f;
	Haze->VolumetricFogDistance = 6000.f;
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

EEidolonZone AEidolonCastle::ZoneOf(const FVector& At)
{
	if (At.Z < -3000.f) return EEidolonZone::Under;
	return At.X > 3000.f || (At.X > -900.f && At.Z < 1000.f) ? EEidolonZone::Indoors : EEidolonZone::Outdoors;
}

bool AEidolonCastle::IsTorch(const UPointLightComponent* Light) { return Light->AttenuationRadius > 1040.f && Light->AttenuationRadius < 1300.f; }
bool AEidolonCastle::IsChandelier(const UPointLightComponent* Light) { return FMath::IsNearlyEqual(Light->AttenuationRadius, 2300.f, 1.f); }

void AEidolonCastle::Dress(UStaticMeshComponent* Piece, const TCHAR* Variant) const
{
	const TArray<FName> Slots = Piece->GetMaterialSlotNames();
	for (int32 i = 0; i < Slots.Num(); ++i)
	{
		UMaterialInterface* Look = *Variant ? FindPiece<UMaterialInterface>(TEXT("M_") + Slots[i].ToString() + Variant) : nullptr;
		if (!Look) Look = FindPiece<UMaterialInterface>(TEXT("M_") + Slots[i].ToString());
		if (Look) Piece->SetMaterial(i, Look);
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
			Dress(Bed, TEXT("Wind"));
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
		const bool bWindow = FMath::IsNearlyEqual(L[3], 1600.f, 1.f);
		Light->VolumetricScatteringIntensity = bWindow ? 2.5f : 1.6f;
		Light->RegisterComponent();
		Lights.Add(Light);
		Power.Add(L[4]);
		if (bWindow)
		{
			// A beam slanting in towards the middle of the room, seen in the haze.
			USpotLightComponent* Beam = NewObject<USpotLightComponent>(this);
			Beam->SetMobility(EComponentMobility::Movable);
			Beam->SetupAttachment(RootComponent);
			const float Middle = FMath::Abs(L[1]) > 3000.f ? 3400.f * FMath::Sign(L[1]) : 0.f;
			Beam->SetRelativeLocationAndRotation(FVector(L[0], L[1], L[2]), FRotator(-32.f, Middle > L[1] ? 90.f : -90.f, 0.f));
			Beam->bUseInverseSquaredFalloff = false;
			Beam->LightFalloffExponent = 2.f;
			Beam->InnerConeAngle = 8.f;
			Beam->OuterConeAngle = 20.f;
			Beam->SetAttenuationRadius(1800.f);
			Beam->SetIntensity(2.f);
			Beam->SetLightColor(FLinearColor(L[5], L[6], L[7]));
			Beam->SetCastShadows(false);
			Beam->VolumetricScatteringIntensity = 6.f;
			Beam->MaxDrawDistance = 6000.f;
			Beam->MaxDistanceFadeRange = 1500.f;
			Beam->RegisterComponent();
		}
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
	const EEidolonZone Zone = ZoneOf(At);
	const float Daylight = Zone == EEidolonZone::Under ? 0.22f : Zone == EEidolonZone::Indoors ? 0.28f : 0.9f;
	Dimness += (Daylight - Dimness) * 0.08f;
	Ambient->SetIntensity(Dimness);
	// The sky's picture also lights and shines off things indoors, so warm it there to stop stone and steel looking blue.
	const float Inside = FMath::Clamp((0.9f - Dimness) / 0.62f, 0.f, 1.f);
	Ambient->SetLightColor(FMath::Lerp(FLinearColor::White, Zone == EEidolonZone::Under ? FLinearColor(0.75f, 0.82f, 0.6f) : FLinearColor(1.f, 0.78f, 0.6f), Inside));
	Haze->SetFogDensity(FMath::Lerp(0.009f, Zone == EEidolonZone::Under ? 0.022f : 0.016f, Inside));
	if ((ShadowIn -= 0.04f) <= 0.f)
	{
		ShadowIn = 0.4f;
		ShadowNearest(At);
	}
	const float Now = GetWorld()->GetTimeSeconds();
	for (int32 i = 0; i < Lights.Num(); ++i)
	{
		if (!IsTorch(Lights[i]) || FVector::DistSquared(Lights[i]->GetComponentLocation(), At) > FMath::Square(4000.f)) continue; // daylight and chandeliers hold steady
		Lights[i]->SetIntensity(Power[i] * (0.9f + 0.07f * FMath::Sin(Now * 11.f + i * 3.f) + 0.05f * FMath::Sin(Now * 23.f + i * 1.7f)));
	}
}

void AEidolonCastle::ShadowNearest(const FVector& At)
{
	TArray<UPointLightComponent*> Torches;
	for (UPointLightComponent* Light : Lights)
		if (Light && IsTorch(Light) && FVector::DistSquared(Light->GetComponentLocation(), At) < FMath::Square(2500.f)) Torches.Add(Light);
	Torches.Sort([&At](const UPointLightComponent& A, const UPointLightComponent& B) { return FVector::DistSquared(A.GetComponentLocation(), At) < FVector::DistSquared(B.GetComponentLocation(), At); });
	Torches.SetNum(FMath::Min(Torches.Num(), ShadowedTorches));
	for (UPointLightComponent* Light : Lights)
		if (Light && IsTorch(Light)) Light->SetCastShadows(Torches.Contains(Light)); // does nothing unless it changes
}
