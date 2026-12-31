#pragma once

#include "CoreMinimal.h"
#include "EidolonFighter.h"
#include "EidolonHero.generated.h"

class UCameraComponent;
class USpringArmComponent;

DECLARE_DELEGATE_OneParam(FEidolonAbilityDelegate, int32);

UCLASS()
class AEidolonHero : public AEidolonFighter
{
	GENERATED_BODY()

public:
	AEidolonHero(const FObjectInitializer& ObjectInitializer);
	virtual void Tick(float DeltaSeconds) override;
	virtual void SetupPlayerInputComponent(UInputComponent* Input) override;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;

public:
	void Shake(float Strength) { ShakeLeft = FMath::Max(ShakeLeft, Strength); }
	bool IsSteering() const { return FMath::Abs(Ahead) > 0.1f || FMath::Abs(Across) > 0.1f; }

private:
	void MoveAhead(float Value) { Ahead = Value; }
	void MoveAcross(float Value) { Across = Value; }
	/** The camera turns only while the right mouse button is held. */
	bool IsLooking() const;
	void LookAcross(float Value) { if (IsLooking()) AddControllerYawInput(Value); }
	void LookUpDown(float Value) { if (IsLooking()) AddControllerPitchInput(Value); }
	void Zoom(float Value);
	void UseAbility(int32 Slot);
	void StartJump();
	void RestartFight();
	void Select();
	void SelectNext();

	UPROPERTY() USpringArmComponent* Boom;
	UPROPERTY() UCameraComponent* Camera;
	float Ahead = 0.f, Across = 0.f, ShakeLeft = 0.f;
	/** Seconds until he leaves the ground, while he bends his knees. */
	float JumpIn = 0.f;
	/** Camera distance in centimetres. Only the player's mouse wheel changes it, and it is remembered between sessions. */
	float Distance = 750.f;
};
