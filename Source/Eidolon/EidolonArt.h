#pragma once

#include "CoreMinimal.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimInstanceProxy.h"
#include "Core/EidolonCore.h"
#include "EidolonArt.generated.h"

class ACharacter;
class UAnimSequence;

/** One clip in the mix. Legs is how much of Weight the lower body follows. */
struct FEidolonLayer { UAnimSequence* Clip = nullptr; float Time = 0.f, Weight = 0.f, Legs = 1.f; };

/** Mixes the layers into a pose, away from the game thread. */
USTRUCT()
struct FEidolonArtProxy : public FAnimInstanceProxy
{
	GENERATED_BODY()

	FEidolonArtProxy() {}
	FEidolonArtProxy(UAnimInstance* Instance) : FAnimInstanceProxy(Instance) {}
	virtual void PreUpdate(UAnimInstance* InAnimInstance, float DeltaSeconds) override;
	virtual bool Evaluate(FPoseContext& Output) override;

	TArray<FEidolonLayer> Layers;
};

/** Plays a character pack's own clips on Eidolon's timing. Finds them by name, so no Blueprint setup is needed. */
UCLASS(Transient, NotBlueprintable)
class UEidolonArt : public UAnimInstance
{
	GENERATED_BODY()

public:
	/** Put the pack named by Key on a character. Returns null, changing nothing, if it is not in the project. */
	static UEidolonArt* Dress(ACharacter* Wearer, const FString& Key, float Height);
	void Drive(float Dt, const Eidolon::Animator& Anim, const Eidolon::Motion& Move);
	bool HasDeath() const { return Death != nullptr; }

	TArray<FEidolonLayer> Layers;

protected:
	virtual FAnimInstanceProxy* CreateAnimInstanceProxy() override { return new FEidolonArtProxy(this); }

private:
	enum EState { Idle, Ahead, Back, Left, Right, Air, StateCount };
	/** One per EState; missing ones are null. */
	UPROPERTY() TArray<UAnimSequence*> States;
	UPROPERTY() TArray<UAnimSequence*> Light;
	UPROPERTY() TArray<UAnimSequence*> Heavy;
	UPROPERTY() UAnimSequence* Death = nullptr;

	float StateWeight[StateCount] = {1.f, 0.f, 0.f, 0.f, 0.f, 0.f};
	float IdleTime = 0.f, Stride = 0.f, DeathTime = 0.f, DeathWeight = 0.f, Contact = 0.35f;
	int32 LastSwing = 0, LightNext = 0, HeavyNext = 0;
	FEidolonLayer Blow, OldBlow;
};
