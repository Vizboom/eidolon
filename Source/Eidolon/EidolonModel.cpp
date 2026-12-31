#include "EidolonModel.h"

#include "Components/StaticMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/Actor.h"
#include "Materials/MaterialInterface.h"
#include "Misc/PackageName.h"

namespace
{
	template <class T> T* FindAsset(const FString& Folder, const FString& Name)
	{
		const FString Package = Folder / Name;
		return FPackageName::DoesPackageExist(Package) ? LoadObject<T>(nullptr, *(Package + TEXT(".") + Name)) : nullptr;
	}
	/** The axis a direction is nearest to. */
	FVector NearestAxis(const FVector& V)
	{
		const FVector A = V.GetAbs();
		if (A.X >= A.Y && A.X >= A.Z) return FVector(V.X < 0.f ? -1.f : 1.f, 0.f, 0.f);
		return A.Y >= A.Z ? FVector(0.f, V.Y < 0.f ? -1.f : 1.f, 0.f) : FVector(0.f, 0.f, V.Z < 0.f ? -1.f : 1.f);
	}
	/** The turn that points a model's own ahead and up along Unreal's X and Z. */
	FQuat Straighten(const FVector& Ahead, const FVector& Up) { return FRotationMatrix::MakeFromXZ(Ahead, Up).ToQuat().Inverse(); }
}

UEidolonModel* UEidolonModel::Dress(AActor* Wearer, USceneComponent* Body, USceneComponent* Hand, const FString& Name, const FString& Weapon)
{
	if (Name.IsEmpty()) return nullptr;
	const FString Folder = FString(TEXT("/Game/Eidolon")) / Name;
	USkeletalMesh* Mesh = FindAsset<USkeletalMesh>(Folder, Name);
	if (!Mesh) return nullptr;
	if (!Mesh->GetSkeleton()) // Unreal stops dead if it is asked to show one of these
	{
		UE_LOG(LogTemp, Error, TEXT("Eidolon: %s was imported without its skeleton. Run the updater again."), *Name);
		return nullptr;
	}

	UEidolonModel* Model = NewObject<UEidolonModel>(Wearer);
	Model->SetSkeletalMesh(Mesh);
	if (!Model->Measure())
	{
		UE_LOG(LogTemp, Error, TEXT("Eidolon: %s does not have the bones the game expects"), *Name);
		return nullptr;
	}
	Model->WeaponHand = Hand;
	Model->SetupAttachment(Body);
	Model->SetRelativeRotation(Straighten(Model->Ahead, Model->Up));
	Model->SetRelativeScale3D(FVector(100.f / Model->Unit));
	Model->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Model->SetBoundsScale(2.f);
	if (UMaterialInterface* Skin = FindAsset<UMaterialInterface>(Folder, TEXT("M_") + Name)) Model->SetMaterial(0, Skin);
	Model->RegisterComponent();

	if (UStaticMesh* Blade = FindAsset<UStaticMesh>(Folder, Weapon))
	{
		UStaticMeshComponent* Held = NewObject<UStaticMeshComponent>(Wearer);
		Held->SetStaticMesh(Blade);
		Held->SetupAttachment(Hand);
		// A weapon is modelled round the hand that holds it, so its middle lies towards its point.
		Held->SetRelativeRotation(Straighten(NearestAxis(Blade->GetBounds().Origin), FVector(0.f, 0.f, 1.f)));
		Held->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		if (UMaterialInterface* Iron = FindAsset<UMaterialInterface>(Folder, TEXT("M_Iron"))) Held->SetMaterial(0, Iron);
		if (UMaterialInterface* Leather = FindAsset<UMaterialInterface>(Folder, TEXT("M_Leather"))) Held->SetMaterial(1, Leather);
		Held->RegisterComponent();
	}
	return Model;
}

bool UEidolonModel::Measure()
{
	const FReferenceSkeleton& Bones = SkeletalMesh->GetRefSkeleton();
	const TArray<FTransform>& Local = Bones.GetRefBonePose();
	TArray<FTransform> Whole;
	for (int32 i = 0; i < Local.Num(); ++i)
	{
		const int32 Parent = Bones.GetParentIndex(i);
		Whole.Add(Parent == INDEX_NONE ? Local[i] : Local[i] * Whole[Parent]);
	}
	TArray<FVector> At;
	BindTurn.Reset();
	BindScale.Reset();
	for (int32 i = 0; i < Eidolon::BoneCount; ++i)
	{
		const int32 Index = Bones.FindBoneIndex(FName(Eidolon::BoneNames[i]));
		if (Index == INDEX_NONE) return false;
		At.Add(Whole[Index].GetLocation());
		BindTurn.Add(Whole[Index].GetRotation());
		BindScale.Add(Whole[Index].GetScale3D());
	}
	// Work out the axes and scale from the skeleton itself, so it does not matter how the importer turned it.
	const Eidolon::Vec* Bind = Eidolon::WarriorRig.At;
	const FVector Across = At[Eidolon::BArmL] - At[Eidolon::BArmR];
	Left = NearestAxis(Across);
	Up = NearestAxis(At[Eidolon::BHead] - At[Eidolon::BHips]);
	Ahead = NearestAxis(At[Eidolon::BToeL] - At[Eidolon::BFootL] - Up * FVector::DotProduct(At[Eidolon::BToeL] - At[Eidolon::BFootL], Up));
	Mirror = FVector::DotProduct(FVector::CrossProduct(Left, Up), Ahead);
	Unit = Across.Size() / Eidolon::Length(Bind[Eidolon::BArmL] - Bind[Eidolon::BArmR]);
	Origin = At[Eidolon::BHips] - ToModel(Bind[Eidolon::BHips]);
	return FMath::Abs(Mirror) > 0.5f && Unit > 0.001f;
}

void UEidolonModel::Pose(const Eidolon::BodyPose& Now, bool bBothHands)
{
	Eidolon::RigPose Rig;
	Eidolon::SolveRig(Eidolon::WarriorRig, Now, bBothHands, Rig);
	for (int32 i = 0; i < Eidolon::BoneCount; ++i) // parents come before their children
	{
		const Eidolon::Quat& Q = Rig.Turn[i];
		const FVector Axis = (Left * Q.X + Up * Q.Y + Ahead * Q.Z) * Mirror;
		const FQuat Turn(Axis.X, Axis.Y, Axis.Z, Q.W);
		SetBoneTransformByName(FName(Eidolon::BoneNames[i]), FTransform(Turn * BindTurn[i], Origin + ToModel(Rig.At[i]), BindScale[i]), EBoneSpaces::ComponentSpace);
	}
	RefreshBoneTransforms(nullptr);

	if (!WeaponHand) return;
	const FTransform& World = GetComponentTransform();
	const FVector Point = World.TransformVectorNoScale(ToModel(Rig.WeaponTurn * Eidolon::Vec(0.f, 0.f, 1.f))), Edge = World.TransformVectorNoScale(ToModel(Rig.WeaponTurn * Eidolon::Vec(0.f, 1.f, 0.f)));
	WeaponHand->SetWorldLocationAndRotation(World.TransformPosition(Origin + ToModel(Rig.WeaponAt)), FRotationMatrix::MakeFromXZ(Point, Edge).ToQuat());
}
