#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "EidolonCastle.generated.h"

class UDirectionalLightComponent;
class UExponentialHeightFogComponent;
class UPointLightComponent;
class USkyLightComponent;
class UStaticMesh;
class UStaticMeshComponent;

enum class EEidolonZone : uint8 { Outdoors, Indoors, Under };

/** Hollowmoor and the undercroft below it: the gardens, the castle and every room in both, put together from the meshes in /Game/Eidolon/Castle. */
UCLASS()
class AEidolonCastle : public AActor
{
	GENERATED_BODY()

public:
	AEidolonCastle();
	virtual void Tick(float DeltaSeconds) override;
	/** Whether its meshes have been brought into the project. */
	static bool IsImported();
	/** What sort of place a spot is in. */
	static EEidolonZone ZoneOf(const FVector& At);
	/** Told apart by how far they reach, as Art/Tools/castle.py sets them. */
	static bool IsTorch(const UPointLightComponent* Light);
	static bool IsChandelier(const UPointLightComponent* Light);
	static bool IsCandle(const UPointLightComponent* Light);
	const TArray<UPointLightComponent*>& GetLights() const { return Lights; }

protected:
	virtual void BeginPlay() override;

private:
	/** The turn and size that put the imported meshes where they belong. */
	FTransform Fit(const TArray<UStaticMesh*>& Meshes) const;
	void Dress(UStaticMeshComponent* Piece, const TCHAR* Variant = TEXT("")) const;
	/** Give the torches nearest the viewer real shadows. Every torch casting them would cost too much. */
	void ShadowNearest(const FVector& At);
	UPROPERTY() UExponentialHeightFogComponent* Haze;
	UPROPERTY() TArray<UPointLightComponent*> Lights;
	UPROPERTY() UDirectionalLightComponent* Sun;
	/** The pieces of the castle, and of the undercroft far below it. Only one is ever in sight. */
	UPROPERTY() TArray<UStaticMeshComponent*> Above;
	UPROPERTY() TArray<UStaticMeshComponent*> Below;
	UPROPERTY() USkyLightComponent* Ambient;
	TArray<float> Power;
	float Dimness = 0.7f;
	float FlickerIn = 0.f;
	float ShadowIn = 0.f;
};
