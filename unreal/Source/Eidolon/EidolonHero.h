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

	void Shake(float Strength) { ShakeLeft = FMath::Max(ShakeLeft, Strength); }
	bool IsSteering() const { return FMath::Abs(Ahead) > 0.1f || FMath::Abs(Across) > 0.1f; }

private:
	void MoveAhead(float Value) { Ahead = Value; }
	void MoveAcross(float Value) { Across = Value; }
	void Zoom(float Value);
	void UseAbility(int32 Slot);
	void RestartFight();

	UPROPERTY() USpringArmComponent* Boom;
	UPROPERTY() UCameraComponent* Camera;
	float Ahead = 0.f, Across = 0.f, ShakeLeft = 0.f, Distance = 620.f;
};
