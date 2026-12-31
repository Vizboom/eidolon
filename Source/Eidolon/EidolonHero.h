#pragma once

#include "CoreMinimal.h"
#include "EidolonFighter.h"
#include "EidolonHero.generated.h"

class UCameraComponent;
class USpringArmComponent;

UCLASS()
class AEidolonHero : public AEidolonFighter
{
	GENERATED_BODY()

public:
	AEidolonHero(const FObjectInitializer& ObjectInitializer);
	virtual void Tick(float DeltaSeconds) override;
	virtual void SetupPlayerInputComponent(UInputComponent* Input) override;
	/** Jump, and the paladin with him. */
	void Leap();

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;

public:
	void Shake(float Strength) { ShakeLeft = FMath::Max(ShakeLeft, Strength); }
	bool IsSteering() const { return FMath::Abs(Ahead) > 0.1f || FMath::Abs(Across) > 0.1f; }

private:
	/** Read the movement keys, which are the player's to choose. */
	void Steer();
	/** The camera turns only while the right mouse button is held. */
	bool IsLooking() const;
	void LookAcross(float Value);
	void LookUpDown(float Value);
	void Zoom(float Value);

	UPROPERTY() USpringArmComponent* Boom;
	UPROPERTY() UCameraComponent* Camera;
	float Ahead = 0.f, Across = 0.f, ShakeLeft = 0.f;
	/** Camera distance in centimetres. Only the player's mouse wheel changes it, and it is remembered between sessions. */
	float Distance = 750.f;
};
