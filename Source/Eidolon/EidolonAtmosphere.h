#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "EidolonAtmosphere.generated.h"

class AEidolonCastle;
class UDecalComponent;
class UInstancedStaticMeshComponent;
class UMaterialInterface;
class UPostProcessComponent;
class UStaticMeshComponent;

/** The look of the picture and everything that hangs in the air: colour grade, flames, smoke, dust, mist, drips, leaves, blood and the outline round the target.
    Its materials are made by Content/Python/eidolon_import.py. Whatever is missing is simply not drawn. */
UCLASS()
class AEidolonAtmosphere : public AActor
{
	GENERATED_BODY()

public:
	AEidolonAtmosphere();
	virtual void Tick(float DeltaSeconds) override;

	void Watch(AEidolonCastle* Castle) { Keep = Castle; }
	/** The player's own brightness and glow round lights, each 1 as designed. Takes effect at once, even while the game waits. */
	void Prefer(float Brightness, float Bloom);
	/** Blood thrown along Way. Impact runs from 0 to 1. */
	void Splash(const FVector& Where, const FVector& Way, float Impact);
	/** Dust kicked up round a spot on the floor. */
	void Puff(const FVector& Floor, float Radius);
	/** A mark left on the floor under Where. */
	void Stain(const FVector& Where, float Radius, const AActor* Ignore);
	void ClearStains();

protected:
	virtual void BeginPlay() override;

private:
	enum EKind { KFlame, KEmber, KSmoke, KDust, KMist, KDrip, KLeaf, KBlood, KCloud, KindCount };
	struct FMote { FVector Where, Speed; float Age = 0.f, Life = 0.f, Size = 0.f, Grow = 0.f, Gravity = 0.f, Sway = 0.f; };
	struct FSwarm { TArray<FMote> Motes; int32 Next = 0; };

	void Emit(EKind Kind, const FVector& Where, const FVector& Speed, float Life, float Size, float Grow = 0.f, float Gravity = 0.f, float Sway = 0.f);
	void Burn(const FVector& View, float Dt);
	void Drift(const FVector& Feet, const FVector& View, float Dt);
	void Grade(const FVector& Feet, float Dt);
	/** How many to make this frame, at so many a second. */
	static int32 Due(float Rate, float Dt) { return FMath::FloorToInt(Rate * Dt + FMath::FRand()); }

	UPROPERTY() UPostProcessComponent* Film;
	/** The room's own exposure and bloom, and what the player adds to them. */
	float Exposure = 0.f, Glow = 0.8f, Brighter = 0.f, Glowier = 1.f;
	/** A great ball of cloud round the camera, over the castle. */
	UPROPERTY() UStaticMeshComponent* Clouds;
	UPROPERTY() TArray<UInstancedStaticMeshComponent*> Sprites;
	UPROPERTY() TArray<UDecalComponent*> Stains;
	UPROPERTY() UMaterialInterface* StainLook;
	UPROPERTY() AEidolonCastle* Keep;
	FSwarm Swarms[KindCount];
	/** How much of each place the picture is graded for: outdoors, indoors, underground. */
	float Mix[3] = {1.f, 0.f, 0.f};
};
