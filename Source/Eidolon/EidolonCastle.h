#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "EidolonCastle.generated.h"

class UPointLightComponent;
class USkyLightComponent;
class UStaticMesh;
class UStaticMeshComponent;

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

protected:
	virtual void BeginPlay() override;

private:
	/** The turn and size that put the imported meshes where they belong. */
	FTransform Fit(const TArray<UStaticMesh*>& Meshes) const;
	void Dress(UStaticMeshComponent* Piece) const;
	UPROPERTY() TArray<UPointLightComponent*> Lights;
	UPROPERTY() USkyLightComponent* Ambient;
	TArray<float> Power;
	float Dimness = 0.7f;
	float FlickerIn = 0.f;
};
