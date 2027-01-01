#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Core/EidolonLoot.h"
#include "EidolonArmory.generated.h"

class UMaterialInterface;
class UStaticMesh;
class UStaticMeshComponent;

/** The room the heroes come back to between runs. It stands on its own high above the castle, and what has been built shows in it. */
UCLASS()
class AEidolonArmory : public AActor
{
	GENERATED_BODY()

public:
	AEidolonArmory();
	/** Put out what has been built, by the rank of each of Eidolon::Loot::EUpgrade. */
	void Show(const int* Ranks);

protected:
	virtual void BeginPlay() override;

private:
	/** A shape, by its middle and size in centimetres from the middle of the floor. With a Rank, it is only there once upgrade Which has reached it. */
	void Block(UStaticMesh* Kind, const FVector& Centre, const FVector& Size, uint32 Colour, bool bSolid = false, int32 Which = -1, int32 Rank = 0, const FRotator& Turn = FRotator(0.f, 0.f, 0.f));
	void Lamp(const FVector& Where, float Intensity, const FLinearColor& Colour, bool bShadows);
	UPROPERTY() UMaterialInterface* Paint;
	UPROPERTY() UStaticMesh* Cube;
	UPROPERTY() UStaticMesh* Tube;
	UPROPERTY() UStaticMesh* Ball;
	UPROPERTY() TArray<UStaticMeshComponent*> Blocks;
	TArray<FLinearColor> Colours;
	/** For each block, the upgrade it belongs to and the rank that brings it out, or -1 and 0. */
	TArray<int32> Belongs, Ranked;
	int32 Lamps = 0;
};
