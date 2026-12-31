#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "Core/EidolonCore.h"
#include "EidolonGameMode.generated.h"

class AEidolonFighter;
class AEidolonHero;
class AEidolonWarden;

/** A number that floats up from a fighter. */
struct FEidolonFloater { FVector Where; FString Text; FLinearColor Colour; float Age; };

/** Builds the hall, runs the battle, and passes what happens to the bodies on screen. */
UCLASS()
class AEidolonGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	AEidolonGameMode();
	virtual void Tick(float DeltaSeconds) override;
	virtual APawn* SpawnDefaultPawnFor_Implementation(AController* NewPlayer, AActor* StartSpot) override;

	void UseAbility(int32 Slot);
	void ResetFight();

	Eidolon::Battle Battle;
	TArray<FEidolonFloater> Floaters;
	FString Notice;
	float NoticeLeft = 0.f;

private:
	void StartBattle();
	void Happened(const Eidolon::Event& Event);
	AEidolonFighter* BodyOf(int32 Index) const;

	UPROPERTY() AEidolonHero* Hero;
	UPROPERTY() AEidolonWarden* Warden;
};
