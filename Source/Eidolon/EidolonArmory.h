#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Core/EidolonLoot.h"
#include "EidolonArmory.generated.h"

class UMaterialInterface;
class UPointLightComponent;
class UStaticMesh;
class UStaticMeshComponent;

/** The room the heroes come back to between runs. It stands on its own high above the castle, and what has been built shows in it. */
UCLASS()
class AEidolonArmory : public AActor
{
	GENERATED_BODY()

public:
	AEidolonArmory();
	/** Put out the stations that have been built, by Eidolon::Loot::EStation, and sheets where the rest will be. */
	void Show(const bool* Built);
	/** Where each station is, and each practice dummy, from the middle of the floor. */
	static FVector StationAt(int32 Which);
	static constexpr int32 DummyCount = 3;
	static FVector DummyAt(int32 Which);
	/** Where to stand to read the board of bounties. */
	static FVector BoardAt() { return FVector(440.f, 0.f, 0.f); }

protected:
	virtual void BeginPlay() override;

private:
	/** A shape, by its middle and size in centimetres from the middle of the floor. With a station, it is only there once that is built, or, as a cover, only until then. */
	void Block(UStaticMesh* Kind, const FVector& Centre, const FVector& Size, uint32 Colour, bool bSolid = false, int32 Which = -1, bool bCover = false, const FRotator& Turn = FRotator(0.f, 0.f, 0.f));
	void Lamp(const FVector& Where, float Intensity, const FLinearColor& Colour, bool bShadows, int32 Which = -1);
	UPROPERTY() UMaterialInterface* Paint;
	UPROPERTY() UStaticMesh* Cube;
	UPROPERTY() UStaticMesh* Tube;
	UPROPERTY() UStaticMesh* Ball;
	UPROPERTY() TArray<UStaticMeshComponent*> Blocks;
	TArray<FLinearColor> Colours;
	/** What each is made of, as Art's materials name it. */
	TArray<const TCHAR*> Stuffs;
	/** For each block, the station it belongs to, or -1; whether it covers the place until that is built; and whether it can be walked into. */
	TArray<int32> Belongs;
	TArray<bool> Covers, Solid;
	/** The lamps that belong to a station, and which. */
	UPROPERTY() TArray<UPointLightComponent*> Lights;
	TArray<int32> LightOf;
	int32 Lamps = 0;
};
