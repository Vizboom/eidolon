#include "EidolonAtmosphere.h"

#include "Camera/PlayerCameraManager.h"
#include "CollisionQueryParams.h"
#include "Components/DecalComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/PostProcessComponent.h"
#include "Components/StaticMeshComponent.h"
#include "EidolonCastle.h"
#include "EidolonEffects.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInterface.h"
#include "Misc/PackageName.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
	UMaterialInterface* FindLook(const TCHAR* Name)
	{
		const FString Package = FString(TEXT("/Game/Eidolon/Fx/")) + Name;
		return FPackageName::DoesPackageExist(Package) ? LoadObject<UMaterialInterface>(nullptr, *(Package + TEXT(".") + Name)) : nullptr;
	}
	const int32 MostStains = 40;

	/** The grade for outdoors, indoors and underground. */
	struct FGrade { float Exposure, Saturation, Contrast, Vignette, Bloom; FVector Gain; };
	const FGrade Grades[3] = {
		{-0.1f, 0.82f, 1.12f, 0.5f, 0.7f, FVector(0.97f, 0.98f, 1.02f)},
		{0.05f, 0.9f, 1.14f, 0.6f, 0.95f, FVector(1.05f, 0.98f, 0.91f)},
		{0.15f, 0.85f, 1.14f, 0.62f, 1.f, FVector(0.97f, 1.01f, 0.9f)}};
}

AEidolonAtmosphere::AEidolonAtmosphere()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.TickGroup = TG_PostUpdateWork; // after the camera has moved, so that everything faces it
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	Film = CreateDefaultSubobject<UPostProcessComponent>(TEXT("Film"));
	Film->SetupAttachment(RootComponent);
	Film->bUnbound = true;

	static ConstructorHelpers::FObjectFinder<UStaticMesh> BallAt(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	Clouds = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Clouds"));
	Clouds->SetupAttachment(RootComponent);
	Clouds->SetStaticMesh(BallAt.Object);
	Clouds->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Clouds->SetCastShadow(false);
	Clouds->bReceivesDecals = false;
	Clouds->SetRelativeScale3D(FVector(2000.f)); // a kilometre to every side
	Clouds->SetVisibility(false);
}

void AEidolonAtmosphere::BeginPlay()
{
	Super::BeginPlay();
	StainLook = FindLook(TEXT("M_Stain"));
	if (UMaterialInterface* Sky = FindLook(TEXT("M_Clouds"))) Clouds->SetMaterial(0, Sky);

	FPostProcessSettings& S = Film->Settings;
	S.bOverride_AutoExposureMinBrightness = S.bOverride_AutoExposureMaxBrightness = S.bOverride_AutoExposureBias = true;
	S.AutoExposureMinBrightness = S.AutoExposureMaxBrightness = 1.f;
	S.bOverride_BloomIntensity = S.bOverride_BloomThreshold = true;
	S.BloomThreshold = 0.8f;
	S.bOverride_VignetteIntensity = true;
	S.bOverride_ColorSaturation = S.bOverride_ColorContrast = S.bOverride_ColorGain = true;
	S.bOverride_AmbientOcclusionIntensity = S.bOverride_AmbientOcclusionRadius = S.bOverride_AmbientOcclusionQuality = true;
	S.AmbientOcclusionIntensity = 0.8f;
	S.AmbientOcclusionRadius = 120.f;
	S.AmbientOcclusionQuality = 75.f;
	S.bOverride_ScreenSpaceReflectionIntensity = S.bOverride_ScreenSpaceReflectionQuality = S.bOverride_ScreenSpaceReflectionMaxRoughness = true;
	S.ScreenSpaceReflectionIntensity = 100.f;
	S.ScreenSpaceReflectionQuality = 75.f;
	S.ScreenSpaceReflectionMaxRoughness = 0.6f;
	if (UMaterialInterface* Outline = FindLook(TEXT("M_Outline"))) S.WeightedBlendables.Array.Add(FWeightedBlendable(1.f, Outline));
}

void AEidolonAtmosphere::Emit(EKind Kind, const FVector& Where, const FVector& Speed, float Life, float Size, float Grow, float Gravity, float Sway)
{
	if (!Painter) return;
	using namespace Eidolon::Spells;
	// In the order of EKind: picture, colour, brightness, how solid, size against the one asked for, tallness, softness, and whether it hides what is behind it.
	struct FLook { ELook Look; Tint Colour; float Heat, Alpha, Size, Tall, Soft; bool bSmoke; EFace Face; float Spin; };
	static const FLook Looks[] = {
		{Flame, {1.f, 0.36f, 0.07f}, 3.6f, 1.f, 1.25f, 1.6f, 12.f, false, EFace::Upright, 0.f},
		{ELook::Glow, {1.f, 0.34f, 0.07f}, 8.f, 1.f, 1.5f, 1.f, 5.f, false, EFace::Eye, 0.f},
		{Smoke, {0.035f, 0.03f, 0.028f}, 1.f, 0.4f, 1.3f, 1.f, 40.f, true, EFace::Eye, 0.5f},
		{ELook::Glow, {1.f, 0.84f, 0.6f}, 0.5f, 0.5f, 1.3f, 1.f, 30.f, false, EFace::Eye, 0.f},
		{Smoke, {0.055f, 0.075f, 0.045f}, 1.f, 0.3f, 1.3f, 1.f, 180.f, true, EFace::Eye, 0.06f},
		{Streak, {0.5f, 0.75f, 0.9f}, 0.5f, 0.6f, 0.6f, 9.f, 5.f, false, EFace::Along, 0.f},
		{Leaf, {0.1f, 0.08f, 0.02f}, 1.f, 1.f, 0.9f, 1.5f, 5.f, true, EFace::Eye, 2.5f},
		{Glob, {0.13f, 0.003f, 0.002f}, 1.f, 1.f, 1.f, 1.7f, 5.f, true, EFace::Along, 0.f},
		{Smoke, {0.16f, 0.13f, 0.1f}, 1.f, 0.45f, 1.2f, 1.f, 40.f, true, EFace::Eye, 0.6f}};
	const FLook& L = Looks[Kind];
	Mote M;
	M.Where = AEidolonEffects::At(Where); M.Speed = AEidolonEffects::At(Speed);
	M.Life = Life; M.Size = Size * L.Size; M.Grow = Grow * L.Size; M.Gravity = Gravity; M.Sway = Sway;
	M.Look = L.Look; M.Colour = L.Colour; M.Heat = L.Heat; M.Alpha = L.Alpha; M.Tall = L.Tall; M.Soft = L.Soft; M.bSmoke = L.bSmoke; M.Face = L.Face;
	M.Turn = L.Face == EFace::Upright ? FMath::FRandRange(-0.15f, 0.15f) : FMath::FRandRange(0.f, 2.f * PI);
	M.Spin = L.Spin * FMath::FRandRange(-1.f, 1.f);
	Painter->Ambient.Emit(M);
}

void AEidolonAtmosphere::Splash(const FVector& Where, const FVector& Way, float Impact)
{
	const int32 Count = FMath::RoundToInt(3.f + Impact * 22.f);
	for (int32 i = 0; i < Count; ++i)
		Emit(KBlood, Where, (Way.GetSafeNormal() * 0.7f + FMath::VRand() * 0.6f + FVector(0.f, 0.f, 0.3f)) * FMath::FRandRange(100.f, 250.f + Impact * 300.f), FMath::FRandRange(0.25f, 0.55f), FMath::FRandRange(4.f, 7.f + Impact * 8.f), 0.f, 980.f);
}

void AEidolonAtmosphere::Puff(const FVector& Floor, float Radius)
{
	for (int32 i = 0; i < 18; ++i)
	{
		const float A = 2.f * PI * (i + FMath::FRand()) / 18.f;
		const FVector Out(FMath::Cos(A), FMath::Sin(A), 0.f);
		Emit(KCloud, Floor + Out * Radius * 0.35f + FVector(0.f, 0.f, 15.f), Out * Radius * 0.6f + FVector(0.f, 0.f, 40.f), FMath::FRandRange(0.6f, 1.1f), 40.f, 110.f);
	}
}

void AEidolonAtmosphere::Stain(const FVector& Where, float Radius, const AActor* Ignore)
{
	if (!StainLook) return;
	FHitResult Ground;
	FCollisionQueryParams Query;
	Query.AddIgnoredActor(Ignore);
	if (!GetWorld()->LineTraceSingleByObjectType(Ground, Where, Where - FVector(0.f, 0.f, 500.f), FCollisionObjectQueryParams(ECC_WorldStatic), Query)) return;
	UDecalComponent* Mark = UGameplayStatics::SpawnDecalAtLocation(this, StainLook, FVector(12.f, Radius, Radius), Ground.ImpactPoint, FRotator(-90.f, FMath::FRandRange(0.f, 360.f), 0.f), 60.f);
	if (!Mark) return;
	Stains.Add(Mark);
	if (Stains.Num() > MostStains)
	{
		if (IsValid(Stains[0])) Stains[0]->DestroyComponent();
		Stains.RemoveAt(0);
	}
}

void AEidolonAtmosphere::ClearStains()
{
	for (UDecalComponent* Mark : Stains) if (IsValid(Mark)) Mark->DestroyComponent();
	Stains.Reset();
}

void AEidolonAtmosphere::Burn(const FVector& View, float Dt)
{
	if (!Keep) return;
	const float Now = GetWorld()->GetTimeSeconds();
	for (const UPointLightComponent* Light : Keep->GetLights())
	{
		if (!Light) continue;
		const FVector At = Light->GetComponentLocation();
		const float Far = FVector::DistSquared(At, View);
		if (AEidolonCastle::IsTorch(Light) && Far < FMath::Square(3500.f))
		{
			const FVector Wick = At - FVector(0.f, 0.f, 18.f); // the light hangs just over its flame
			for (int32 i = Due(16.f, Dt); i > 0; --i) Emit(KFlame, Wick + FMath::VRand() * 4.f, FVector(FMath::FRandRange(-9.f, 9.f), FMath::FRandRange(-9.f, 9.f), FMath::FRandRange(45.f, 80.f)), FMath::FRandRange(0.3f, 0.55f), FMath::FRandRange(22.f, 32.f), -40.f);
			for (int32 i = Due(1.6f, Dt); i > 0; --i) Emit(KEmber, Wick, FVector(FMath::FRandRange(-25.f, 25.f), FMath::FRandRange(-25.f, 25.f), FMath::FRandRange(60.f, 130.f)), FMath::FRandRange(0.8f, 1.8f), FMath::FRandRange(2.f, 4.f), 0.f, 0.f, 60.f);
			for (int32 i = Due(2.5f, Dt); i > 0; --i) Emit(KSmoke, Wick + FVector(0.f, 0.f, 35.f), FVector(FMath::FRandRange(-8.f, 8.f), FMath::FRandRange(-8.f, 8.f), FMath::FRandRange(35.f, 55.f)), 2.4f, 18.f, 28.f);
		}
		else if (AEidolonCastle::IsCandle(Light) && Far < FMath::Square(3000.f))
		{
			if (FMath::FRand() < Dt * 12.f) Emit(KFlame, At - FVector(0.f, 0.f, 30.f) + FMath::VRand(), FVector(0.f, 0.f, 8.f), 0.22f, 11.f);
		}
		else if (AEidolonCastle::IsChandelier(Light) && Far < FMath::Square(5000.f))
		{
			// Nine candles round the lower hoop and five round the upper, as Art/Tools/castle.py's source places them.
			for (int32 i = 0; i < 14; ++i)
			{
				const float A = i * 2.f * PI / (i < 9 ? 9.f : 5.f), R = i < 9 ? 170.f : 90.f;
				if (FMath::FRand() < Dt * 9.f) Emit(KFlame, At + FVector(-FMath::Cos(A) * R, FMath::Sin(A) * R, i < 9 ? 30.f : 100.f) + FMath::VRand(), FVector(0.f, 0.f, 8.f), 0.22f + 0.05f * FMath::Sin(Now * 7.f + i), 13.f);
			}
		}
	}
}

void AEidolonAtmosphere::Drift(const FVector& Feet, const FVector& View, float Dt)
{
	const EEidolonZone Zone = AEidolonCastle::ZoneOf(Feet);
	const auto Near = [&](float Reach, float Low, float High) { return FVector(View.X + FMath::FRandRange(-Reach, Reach), View.Y + FMath::FRandRange(-Reach, Reach), Feet.Z + FMath::FRandRange(Low, High)); };
	if (Zone != EEidolonZone::Outdoors)
		for (int32 i = Due(28.f, Dt); i > 0; --i) Emit(KDust, Near(900.f, -40.f, 420.f), FMath::VRand() * 9.f, 7.f, FMath::FRandRange(1.5f, 3.f), 0.f, 0.f, 12.f);
	if (Zone == EEidolonZone::Under)
	{
		for (int32 i = Due(7.f, Dt); i > 0; --i) Emit(KMist, Near(1500.f, -80.f, 0.f), FVector(FMath::FRandRange(-25.f, 25.f), FMath::FRandRange(-25.f, 25.f), 2.f), 9.f, FMath::FRandRange(260.f, 420.f), 10.f);
		for (int32 i = Due(5.f, Dt); i > 0; --i) Emit(KDrip, Near(800.f, 380.f, 520.f), FVector(0.f, 0.f, -60.f), 0.85f, 3.f, 0.f, 980.f);
	}
	if (Zone == EEidolonZone::Outdoors)
		for (int32 i = Due(9.f, Dt); i > 0; --i) Emit(KLeaf, Near(1400.f, 150.f, 650.f), FVector(FMath::FRandRange(20.f, 90.f), FMath::FRandRange(-30.f, 60.f), FMath::FRandRange(-75.f, -45.f)), 7.f, FMath::FRandRange(7.f, 12.f), 0.f, 0.f, 90.f);
}

void AEidolonAtmosphere::Grade(const FVector& Feet, float Dt)
{
	const int32 Zone = static_cast<int32>(AEidolonCastle::ZoneOf(Feet));
	float Total = 0.f;
	for (int32 i = 0; i < 3; ++i) Total += Mix[i] = FMath::FInterpConstantTo(Mix[i], i == Zone ? 1.f : 0.f, Dt, 1.2f);
	if (Total <= 0.f) return;
	FGrade G = {0.f, 0.f, 0.f, 0.f, 0.f, FVector::ZeroVector};
	for (int32 i = 0; i < 3; ++i)
	{
		const float K = Mix[i] / Total;
		G.Exposure += Grades[i].Exposure * K; G.Saturation += Grades[i].Saturation * K; G.Contrast += Grades[i].Contrast * K;
		G.Vignette += Grades[i].Vignette * K; G.Bloom += Grades[i].Bloom * K; G.Gain += Grades[i].Gain * K;
	}
	FPostProcessSettings& S = Film->Settings;
	Exposure = G.Exposure;
	Glow = G.Bloom;
	S.AutoExposureBias = Exposure + Brighter;
	S.ColorSaturation = FVector4(G.Saturation, G.Saturation, G.Saturation, 1.f);
	S.ColorContrast = FVector4(G.Contrast, G.Contrast, G.Contrast, 1.f);
	S.ColorGain = FVector4(G.Gain.X, G.Gain.Y, G.Gain.Z, 1.f);
	S.VignetteIntensity = G.Vignette;
	S.BloomIntensity = Glow * Glowier;
}

void AEidolonAtmosphere::Prefer(float Brightness, float Bloom)
{
	Brighter = FMath::Log2(FMath::Max(Brightness, 0.1f)); // exposure counts in doublings
	Glowier = Bloom;
	Film->Settings.AutoExposureBias = Exposure + Brighter;
	Film->Settings.BloomIntensity = Glow * Glowier;
}

void AEidolonAtmosphere::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	const float Dt = FMath::Min(DeltaSeconds, 0.05f);
	const APawn* Player = UGameplayStatics::GetPlayerPawn(this, 0);
	const APlayerCameraManager* Eye = UGameplayStatics::GetPlayerCameraManager(this, 0);
	if (!Player || !Eye) return;
	const FVector View = Eye->GetCameraLocation(), Feet = Player->GetActorLocation() - FVector(0.f, 0.f, 95.f);
	Grade(Player->GetActorLocation(), Dt);
	Clouds->SetWorldLocation(View);
	const UMaterialInterface* Sky = Clouds->GetMaterial(0);
	Clouds->SetVisibility(Keep && Sky && Sky->GetName() == TEXT("M_Clouds"));
	if (Keep)
	{
		Burn(View, Dt);
		Drift(Feet, View, Dt);
	}
}
