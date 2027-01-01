#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Core/EidolonSound.h"
#include "Core/EidolonSpells.h"
#include "EidolonEffects.generated.h"

class AEidolonFighter;
class UAudioComponent;
class UPointLightComponent;
class UProceduralMeshComponent;
class USoundWaveProcedural;

/** Draws what the two stages hold, which is every spell, spark, flame and mote of dust, in two meshes cut from one sheet of pictures. Also weapon trails and combat sound, which is synthesised. */
UCLASS()
class AEidolonEffects : public AActor
{
	GENERATED_BODY()

public:
	AEidolonEffects();
	virtual void Tick(float DeltaSeconds) override;

	/** The fighting, and whatever hangs in the air of the castle. */
	Eidolon::Spells::Stage Stage, Ambient;
	static Eidolon::Spells::Vec At(const FVector& V) { return Eidolon::Spells::Vec(V.X, V.Y, V.Z); }
	static Eidolon::Spells::Tint Dye(const FLinearColor& C) { return {C.R, C.G, C.B}; }
	/** Whether the sheet has been imported. Without it there are only sounds. */
	bool CanDraw() const { return bCanDraw; }
	/** 0 to 3, as the effects setting has it. */
	void SetQuality(int32 Level);

	void Play(Eidolon::ESound Sound, float Volume = 1.f);
	/** Sparks thrown along Way. Impact runs from 0 to 1. */
	void Burst(const FVector& Where, const FVector& Way, float Impact, const FLinearColor& Colour) { Stage.Sparks(At(Where), At(Way), Impact, Dye(Colour)); }
	void Shockwave(const FVector& Floor, float Radius, const FLinearColor& Colour) { Stage.Wave(At(Floor), Radius, Dye(Colour)); }
	/** How long something thrown takes to cross this far. */
	static float Flight(const FVector& From, const FVector& To) { return FMath::Clamp(FVector::Dist(From, To) / 2200.f, 0.1f, 0.7f); }
	/** Edge is the colour a hard swing leaves in the air. */
	void Watch(AEidolonFighter* Fighter, const FLinearColor& Edge = FLinearColor(1.f, 0.5f, 0.12f)) { Fighters.Add(Fighter); Edges.Add(Edge); }

protected:
	virtual void BeginPlay() override;

private:
	struct FEdge { FVector Tip, Inner; float Age; };
	struct FTrail { TArray<FEdge> Edges; FTransform Last; int32 Swing = -1; };

	void StepTrail(AEidolonFighter* Fighter, FTrail& Trail, const FLinearColor& Edge, float Dt);
	/** Fill one mesh from the first Count of these. */
	void Fill(int32 Which, const std::vector<Eidolon::Spells::Quad>& Quads);

	/** One that adds light and one that hides what is behind it, each in patches of so many pictures, so that only those in use are sent. */
	UPROPERTY() TArray<UProceduralMeshComponent*> Sheets;
	int32 Shown[2] = {0, 0};
	UPROPERTY() TArray<UPointLightComponent*> Lights;
	UPROPERTY() TArray<UAudioComponent*> Voices;
	UPROPERTY() TArray<USoundWaveProcedural*> Waves;
	UPROPERTY() TArray<AEidolonFighter*> Fighters;
	TArray<FLinearColor> Edges;
	TArray<FTrail> Trails;
	bool bCanDraw = false;
	std::vector<std::vector<short>> Bank;
	std::vector<Eidolon::Spells::Quad> Bright, Dark, MoreBright, MoreDark;
	std::vector<Eidolon::Spells::Lamp> Lamps, MoreLamps;
	Eidolon::Rng Random;
};
