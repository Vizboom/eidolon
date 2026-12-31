#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Core/EidolonSound.h"
#include "EidolonEffects.generated.h"

class AEidolonFighter;
class UAudioComponent;
class ULineBatchComponent;
class USoundWaveProcedural;

/** Sparks, weapon trails, shockwaves and combat sound. Everything is drawn and synthesised, so it needs no assets. */
UCLASS()
class AEidolonEffects : public AActor
{
	GENERATED_BODY()

public:
	AEidolonEffects();
	virtual void Tick(float DeltaSeconds) override;

	void Play(Eidolon::ESound Sound, float Volume = 1.f);
	/** Sparks thrown along Way. Impact runs from 0 to 1. */
	void Burst(const FVector& Where, const FVector& Way, float Impact, const FLinearColor& Colour);
	void Shockwave(const FVector& Floor, float Radius, const FLinearColor& Colour);
	void Watch(AEidolonFighter* Fighter) { Fighters.Add(Fighter); }

protected:
	virtual void BeginPlay() override;

private:
	struct FSpark { FVector Where, Speed; FLinearColor Colour; float Age, Life, Width; };
	struct FWave { FVector Where; FLinearColor Colour; float Age, Radius; };
	struct FEdge { FVector Tip, Inner; float Age; };
	struct FTrail { TArray<FEdge> Edges; FTransform Last; int32 Swing = -1; };

	void Quad(const FVector& A, const FVector& B, const FVector& C, const FVector& D, const FLinearColor& Colour, float Alpha);
	void StepTrail(AEidolonFighter* Fighter, FTrail& Trail, float Dt);

	UPROPERTY() ULineBatchComponent* Lines;
	UPROPERTY() TArray<UAudioComponent*> Voices;
	UPROPERTY() TArray<USoundWaveProcedural*> Waves;
	UPROPERTY() TArray<AEidolonFighter*> Fighters;
	TArray<FSpark> Sparks;
	TArray<FWave> Shockwaves;
	TArray<FTrail> Trails;
	std::vector<std::vector<short>> Bank;
	Eidolon::Rng Random;
};
