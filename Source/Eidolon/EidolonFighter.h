#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "Core/EidolonCore.h"
#include "Core/EidolonLoot.h"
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
	// Unreal deletes whatever falls out of the world, and the game counts on everyone staying. Send them back to where they started.
	virtual void FellOutOfWorld(const class UDamageType& Why) override { GoBack(); }
	virtual void OutsideWorldBounds() override { GoBack(); }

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
	/** Goes on four legs. */
	bool IsHound() const { return Anim.Style == Eidolon::EStyle::Beast; }
	/** True once for each footfall. */
	bool TakeFootfall();
	/** Show the gear one hero wears, if he has a model to put it on. */
	void Wear(int32 Who, const Eidolon::Loot::Thing* Worn);
	bool IsWearingArt() const { return Art != nullptr; }
	/** Show where a wide attack will land: a wedge ahead of him, or a circle about Centre. Progress runs from 0 to 1. Does nothing for those without BuildWarning. */
	void ShowWarning(Eidolon::EShape Shape, const FVector& Centre, float Yaw, float Range, float Progress);
	void HideWarning();
	/** Shove the body along Way, in centimetres a second. */
	void Push(const FVector& Way, float Speed);
	/** Turn the head towards a point, as far as a neck goes, or face forward again. */
	void Watch(const FVector& Point) { Watched = Point; bWatching = true; }
	void WatchNothing() { bWatching = false; }
	/** Light up for an instant on being hit. */
	void Flash(const FLinearColor& Colour) { FlashColour = Colour; FlashLeft = 1.f; }
	/** Whether to draw a line round him. */
	void SetOutlined(bool bOn);
	/** Out of the fight and out of the world, for what has not yet broken out of its parent. */
	void SetDormant(bool bDormant);
	bool IsDormant() const { return bAsleep; }
	/** Where the weapon was built, for effects. */
	USceneComponent* GetHand() const { return Hand; }
	/** Where his power gathers: near the end of what he holds. */
	virtual FVector Focus() const;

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

	/** For the constructor of anyone with wide attacks. What shows them on the floor is made the first time it is needed. */
	void BuildWarning() { bCanWarn = true; }
	FLinearColor FlashColour = FLinearColor::Black;
	float FlashLeft = 0.f;
	/** Where he was put, to be returned to if he ever leaves the world. */
	FVector Home = FVector::ZeroVector;
	void GoBack();
	/** 0 standing, 1 flat on the floor. */
	float Fall = 0.f;

private:
	void ApplyPose(const Eidolon::BodyPose& Pose);
	bool HoldsWithBothHands() const;
	void MakeWarning();
	TArray<FLinearColor> Colours;
	bool bOutlined = false, bCanWarn = false, bAsleep = false;
	/** Frames posed so far. After the first few, one that nobody can see is left as he is. */
	int32 Posed = 0;
	FVector Watched = FVector::ZeroVector;
	bool bWatching = false;
	/** How far the head is turned to the left for what he watches, in radians. */
	float HeadTurn = 0.f;
	float Hip = 94.f, YawSpeed = 0.f, DashLeft = 0.f;
	/** The wedge and the circle drawn on the floor, each with a part that grows as the blow gets nearer. */
	UPROPERTY() USceneComponent* Wedge = nullptr;
	UPROPERTY() USceneComponent* WedgeFill = nullptr;
	UPROPERTY() USceneComponent* Circle = nullptr;
	UPROPERTY() USceneComponent* CircleFill = nullptr;
	UPROPERTY() TArray<UStaticMeshComponent*> WedgeParts;
	UPROPERTY() TArray<UStaticMeshComponent*> CircleParts;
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

/** One of the six heroes as they stand about the armory. */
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
	/** On show, and so standing easy rather than practising. */
	bool bStill = false;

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
};

/** A stuffed dummy on a post, in the armory. Battle::AddDummy has it stand and take whatever it is given. */
UCLASS()
class AEidolonDummy : public AEidolonFighter
{
	GENERATED_BODY()

public:
	AEidolonDummy(const FObjectInitializer& ObjectInitializer);
	virtual void Tick(float DeltaSeconds) override;

protected:
	virtual void BeginPlay() override;
};

/** A boss of Hollowmoor or the Undercroft, or with BecomeMob one of the ordinary enemies. Core/Bosses.inl and Core/Mobs.inl have their numbers and attacks. */
UCLASS()
class AEidolonBoss : public AEidolonFighter
{
	GENERATED_BODY()

public:
	AEidolonBoss(const FObjectInitializer& ObjectInitializer);
	/** Before BeginPlay: which of Eidolon::Boss this is, how much bigger than a man, and what it holds and how far that reaches. */
	void Become(int32 Which, float Size, const FString& Weapon, float Reach, bool bBlunt);
	/** Whether the model of Eidolon::Boss number Which has been imported. */
	static bool IsImported(int32 Which);
	/** Before BeginPlay: which of Eidolon::Mob this is. */
	void BecomeMob(int32 Which);
	static bool IsMobImported(int32 Which);
	virtual FVector Focus() const override;
	virtual void Tick(float DeltaSeconds) override;

protected:
	virtual void BeginPlay() override;

private:
	/** The Curdle has no bones. It is one heap, which is squashed and stretched. */
	UPROPERTY() UStaticMeshComponent* Heap = nullptr;
	UPROPERTY() UMaterialInstanceDynamic* HeapSkin = nullptr;
	FString HeapName;
	float Size = 1.f, Rear = 0.f, Lurch = 0.f;
	/** What colours the heap. White leaves it as it was painted. */
	FLinearColor Tint = FLinearColor::White;
};
