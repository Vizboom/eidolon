#pragma once

#include "CoreMinimal.h"
#include "Components/PoseableMeshComponent.h"
#include "Core/EidolonHound.h"
#include "Core/EidolonLoot.h"
#include "Core/EidolonRig.h"
#include "EidolonModel.generated.h"

class AActor;
class UMaterialInstanceDynamic;
class UMaterialInterface;
class UProceduralMeshComponent;
class UStaticMeshComponent;

/** One of Eidolon's own characters, posed bone by bone from the combat animator. */
UCLASS()
class UEidolonModel : public UPoseableMeshComponent
{
	GENERATED_BODY()

public:
	/** Put the model called Name, from /Game/Eidolon/Name, on Body with Weapon in Hand, and Shield, if it has one, on the left arm. Returns null, changing nothing, if it has not been imported. */
	static UEidolonModel* Dress(AActor* Wearer, USceneComponent* Body, USceneComponent* Hand, const FString& Name, const FString& Weapon, const FString& Shield = FString());
	/** Pose every bone, and move Hand to where the weapon is held. */
	void Pose(const Eidolon::BodyPose& Now, float Dt = 0.f);
	/** Whether it goes on four legs. Then it is moved by Run, and not by Pose. */
	bool IsHound() const { return Gait.IsValid(); }
	/** Move a dog's whole body on by Dt. Look is how far its head is turned to the left, and bLeap is for the middle of a bound. */
	void Run(float Dt, const Eidolon::Motion& Move, const Eidolon::Animator& Anim, const Eidolon::BodyPose& Blow, float Look, bool bLeap);
	bool TakeFootfall() { return Gait.IsValid() && Gait->TakeFootfall(); }
	/** Stand a dog up afresh. */
	void StartAgain() { if (Dog) Gait = MakeUnique<Eidolon::HoundGait>(*Dog); }
	/** Put on the gear of Eidolon::Loot::Progress::Worn for one hero, which has to be the one this model is of. Only a change costs anything. */
	void Wear(int32 Hero, const Eidolon::Loot::Thing* Worn);
	/** Light the whole body by this much, for a hit. */
	void Glow(const FLinearColor& Colour);

private:
	bool Measure();
	/** Put Count bones, called Names, where Ats and Turns say. Keeps the last pose if any of it is not a number. */
	void Place(const Eidolon::Vec* Ats, const Eidolon::Quat* Turns, const char* const* Names, int32 Count);
	/** Stretch the two halves of a bow's string from her fingers to the ends of the bow. */
	void DrawString();
	FVector ToModel(const Eidolon::Vec& V) const { return (Left * V.X + Up * V.Y + Ahead * V.Z) * Unit; }

	UPROPERTY() UMaterialInstanceDynamic* Skin = nullptr;
	UPROPERTY() USceneComponent* WeaponHand = nullptr;
	UPROPERTY() USceneComponent* ShieldHand = nullptr;
	UPROPERTY() UStaticMeshComponent* StringUp = nullptr;
	UPROPERTY() UStaticMeshComponent* StringDown = nullptr;
	/** The weapon the model came with, hidden while he carries one of his own. */
	UPROPERTY() UStaticMeshComponent* OwnWeapon = nullptr;
	/** The pieces of what is worn, and the bone each moves with. */
	UPROPERTY() TArray<UProceduralMeshComponent*> Gear;
	TArray<int32> GearBones;
	/** Metal, cloth and leather, glowing stones and wood, each able to be any colour. */
	UPROPERTY() TArray<UMaterialInterface*> GearPaints;
	Eidolon::Loot::Thing Wearing[Eidolon::Loot::WornCount];
	const Eidolon::RigBind* Bones = &Eidolon::WarriorRig;
	/** Only for a dog, which uses these in place of Bones. */
	const Eidolon::DogBind* Dog = nullptr;
	TUniquePtr<Eidolon::HoundGait> Gait;
	/** The game's axes and metre as they came out of the import. */
	FVector Left = FVector::ZeroVector, Up = FVector::ZeroVector, Ahead = FVector::ZeroVector, Origin = FVector::ZeroVector;
	float Unit = 100.f, Mirror = 1.f;
	bool bSaidBroken = false;
	Eidolon::RigMemory Memory;
	TArray<FQuat> BindTurn;
	TArray<FVector> BindScale;
};
