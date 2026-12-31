#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "Core/EidolonCore.h"
#include "EidolonFighter.generated.h"

class UEidolonArt;
class UEidolonModel;
class UStaticMesh;
class UStaticMeshComponent;
class UMaterialInterface;

/** A body made of joints that Eidolon's animator drives. The shapes are stand-ins until there are real models. */
UCLASS(Abstract)
class AEidolonFighter : public ACharacter
{
	GENERATED_BODY()

public:
	AEidolonFighter(const FObjectInitializer& ObjectInitializer);
	virtual void Tick(float DeltaSeconds) override;

	Eidolon::Animator Anim;
	/** Direction the body is turning towards, in degrees of world yaw. */
	float WantYaw = 0.f;
	bool bFighting = false;
	/** Has picked an enemy, so stands ready even before the first blow. */
	bool bAlert = false;
	bool bFallen = false;
	/** What to call it on screen. */
	FString Title;
	/** How weighty the current blow is, 0 to 1. Drives its trail and sound. */
	float SwingImpact = 0.f;
	/** From the hand to the end of the weapon, for its trail, in centimetres before Size is applied. */
	float WeaponReach = 142.f;
	bool HasModel() const { return Model != nullptr; }
	bool IsWearingArt() const { return Art != nullptr; }
	/** Shove the body along Way, in centimetres a second. */
	void Push(const FVector& Way, float Speed);
	/** Light up for an instant on being hit. */
	void Flash(const FLinearColor& Colour) { FlashColour = Colour; FlashLeft = 1.f; }
	/** Whether to draw a line round him. */
	void SetOutlined(bool bOn);
	/** Where the weapon was built, for effects. */
	USceneComponent* GetHand() const { return Hand; }

	/** Bend the knees and jump, a moment from now if After is more than 0. False if he can't. */
	bool StartJump(float After = 0.f);
	void DashTo(const FVector& Where);
	bool IsDashing() const { return DashLeft > 0.f; }
	void ResetBody(const FVector& Where, float Yaw);

protected:
	virtual void BeginPlay() override;
	/** Lay out the joints. Heights are in metres before Size is applied. */
	void Skeleton(float HipHeight, float LegSpread, const FVector& Shoulder, const FVector& HeadAt, const FVector& HandAt, float Size);
	/** Add a shape. Centre, Size and Turn use the browser game's axes: x to the left, y up, z forward, in metres and radians. */
	void Shape(USceneComponent* Joint, UStaticMesh* Kind, const FVector& Centre, const FVector& Size, uint32 Colour, const FVector& Turn = FVector::ZeroVector);

	/** Which of Eidolon's own characters to wear if it has been imported, and what it holds. Comes before any pack. */
	FString ModelName, WeaponName, ShieldName;
	/** Which free character pack to wear if it is in the project: a key in the [Eidolon.Art] section of DefaultGame.ini. */
	FString ArtKey;
	/** Height to fit the pack's model to, in centimetres. */
	float ArtHeight = 200.f;

	UPROPERTY() UEidolonArt* Art;
	UPROPERTY() UEidolonModel* Model;
	UPROPERTY() USceneComponent* Body;
	UPROPERTY() USceneComponent* Rig;
	UPROPERTY() USceneComponent* Torso;
	UPROPERTY() USceneComponent* Head;
	UPROPERTY() USceneComponent* ArmR;
	UPROPERTY() USceneComponent* ArmL;
	UPROPERTY() USceneComponent* Hand;
	UPROPERTY() USceneComponent* LegR;
	UPROPERTY() USceneComponent* LegL;
	UPROPERTY() UStaticMesh* Cube;
	UPROPERTY() UStaticMesh* Ball;
	UPROPERTY() UStaticMesh* Tube;
	UPROPERTY() UStaticMesh* Spike;
	UPROPERTY() UMaterialInterface* Paint;
	UPROPERTY() TArray<UStaticMeshComponent*> Shapes;

private:
	void ApplyPose(const Eidolon::BodyPose& Pose);
	bool HoldsWithBothHands() const;
	TArray<FLinearColor> Colours;
	FLinearColor FlashColour = FLinearColor::Black;
	float FlashLeft = 0.f;
	bool bOutlined = false;
	float Hip = 94.f, YawSpeed = 0.f, Fall = 0.f, DashLeft = 0.f;
	/** Seconds until he starts to gather for a jump, and until he leaves the ground. */
	float JumpAfter = 0.f, JumpIn = 0.f;
	FVector DashGoal = FVector::ZeroVector, LastVelocity = FVector::ZeroVector, Lean = FVector::ZeroVector;
};

/** The paladin, with a hammer and shield. He fights beside the hero as the tank; Battle::Escort does his thinking. */
UCLASS()
class AEidolonPaladin : public AEidolonFighter
{
	GENERATED_BODY()

public:
	AEidolonPaladin(const FObjectInitializer& ObjectInitializer);
};

/** The priest, mage, druid or ranger. For now they stand about at the garden gates to be looked at, and take no part in fights. */
UCLASS()
class AEidolonCompanion : public AEidolonFighter
{
	GENERATED_BODY()

public:
	AEidolonCompanion(const FObjectInitializer& ObjectInitializer);
	/** Before BeginPlay: which model to wear and what it holds. */
	void Become(const FString& Who, const FString& Right, const FString& Left);
	const FString& GetWho() const { return ModelName; }
	virtual void Tick(float DeltaSeconds) override;

protected:
	virtual void BeginPlay() override;

private:
	/** The ranger practises her aim: seconds until she next raises or lowers her bow. */
	float Practice = 4.f;
};

/** A man of the castle guard, with a sword and a round shield. Battle::AddGuard has the numbers. */
UCLASS()
class AEidolonGuard : public AEidolonFighter
{
	GENERATED_BODY()

public:
	AEidolonGuard(const FObjectInitializer& ObjectInitializer);
};

/** The Undercroft warden: big, slow and holding a cleaver. */
UCLASS()
class AEidolonWarden : public AEidolonFighter
{
	GENERATED_BODY()

public:
	AEidolonWarden(const FObjectInitializer& ObjectInitializer);
	/** Show where a wide attack will land. Progress runs from 0 to 1. */
	void ShowWarning(bool bShow, float Yaw = 0.f, float Range = 0.f, float Progress = 0.f);

protected:
	virtual void BeginPlay() override;

private:
	UPROPERTY() USceneComponent* Warning;
	UPROPERTY() USceneComponent* WarningFill;
	UPROPERTY() TArray<UStaticMeshComponent*> WarningParts;
};
