#include "EidolonModel.h"

#include "Components/StaticMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/Actor.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "Misc/PackageName.h"
#include "ProceduralMeshComponent.h"

namespace
{
	/** One piece of one shape of gear on one hero: what moves with one bone and is one colour. Vertices are from that bone's joint.
	    A weapon's hero is -1, its side is the sort of weapon (Loot::WeaponsOf), and its vertices are from the hand. */
	struct WearSection { int hero, slot, variant, side, zone, bone, firstVertex, vertexCount, firstTriangle, triangleCount; };
#include "Core/GearMeshes.inl"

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
	/** Put something in a hand. */
	UStaticMeshComponent* Hold(AActor* Wearer, USceneComponent* Hand, const FString& Folder, const FString& Name)
	{
		UStaticMesh* Thing = FindAsset<UStaticMesh>(Folder, Name);
		if (!Thing) return nullptr;
		UStaticMeshComponent* Held = NewObject<UStaticMeshComponent>(Wearer);
		Held->SetStaticMesh(Thing);
		Held->SetupAttachment(Hand);
		// It is modelled round the hand that holds it, so its middle lies towards its point, or towards the face of a shield.
		// A bow curves back from the hand, though, and rather more of a staff is below it than above.
		const FBoxSphereBounds Box = Thing->GetBounds();
		FVector Middle = Box.Origin;
		if (Name.EndsWith(TEXT("Staff")))
		{
			const FVector Along = NearestAxis(Box.BoxExtent);
			Middle = Along * -FVector::DotProduct(Box.Origin, Along);
		}
		else if (Name == TEXT("Longbow")) Middle = Middle * -1.f;
		Held->SetRelativeRotation(Straighten(NearestAxis(Middle), FVector(0.f, 0.f, 1.f)));
		Held->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		const TArray<FName> Slots = Held->GetMaterialSlotNames();
		UMaterialInterface* Painted = FindAsset<UMaterialInterface>(Folder, TEXT("M_") + Name); // a few have pictures of their own
		for (int32 i = 0; i < Slots.Num(); ++i)
		{
			if (Painted)
			{
				Held->SetMaterial(i, Painted);
				continue;
			}
			FString Kind = i == 0 ? TEXT("Iron") : TEXT("Leather");
			for (const TCHAR* Known : {TEXT("Iron"), TEXT("Leather"), TEXT("Wood"), TEXT("Bone")}) if (Slots[i].ToString().StartsWith(Known)) Kind = Known;
			if (UMaterialInterface* Look = FindAsset<UMaterialInterface>(Folder, TEXT("M_") + Kind)) Held->SetMaterial(i, Look);
		}
		Held->RegisterComponent();
		return Held;
	}
	/** One section of gear as a mesh. Place turns its corners, in the game's metres, into the component's space. */
	template <class F> UProceduralMeshComponent* Build(AActor* Wearer, const WearSection& Part, const F& Place)
	{
		TArray<FVector> Points;
		TArray<Eidolon::Vec> Metres;
		for (int32 v = 0; v < Part.vertexCount; ++v)
		{
			const short* At = &GWearVerts[(Part.firstVertex + v) * 3]; // tenths of a millimetre
			Metres.Add(Eidolon::Vec(At[0] * 0.0001f, At[1] * 0.0001f, At[2] * 0.0001f));
			Points.Add(Place(Metres.Last()));
		}
		// Every triangle is drawn from both sides, as these are thin shells. Corners are kept apart so that edges stay sharp.
		TArray<FVector> Faces;
		for (int32 t = 0; t < Part.triangleCount; ++t)
		{
			const unsigned short* Of = &GWearTris[(Part.firstTriangle + t) * 3];
			Faces.Add(FVector::CrossProduct(Points[Of[2]] - Points[Of[0]], Points[Of[1]] - Points[Of[0]]).GetSafeNormal()); // the way Unreal sees this winding from
		}
		TArray<TArray<int32>> Touching;
		Touching.SetNum(Points.Num());
		for (int32 t = 0; t < Part.triangleCount; ++t)
			for (int32 c = 0; c < 3; ++c) Touching[GWearTris[(Part.firstTriangle + t) * 3 + c]].Add(t);
		TArray<FVector> Vertices, Normals;
		TArray<FVector2D> Uvs;
		TArray<FProcMeshTangent> Tangents;
		TArray<int32> Triangles;
		for (int32 Back = 0; Back < 2; ++Back)
			for (int32 t = 0; t < Part.triangleCount; ++t)
			{
				const unsigned short* Of = &GWearTris[(Part.firstTriangle + t) * 3];
				const int32 First = Vertices.Num();
				// Whatever it is made of is laid on from the side it mostly faces.
				const Eidolon::Vec A = Metres[Of[1]] - Metres[Of[0]], B = Metres[Of[2]] - Metres[Of[0]];
				const float X = FMath::Abs(A.Y * B.Z - A.Z * B.Y), Y = FMath::Abs(A.Z * B.X - A.X * B.Z), Z = FMath::Abs(A.X * B.Y - A.Y * B.X);
				const int32 Side = X >= Y && X >= Z ? 0 : Y >= Z ? 1 : 2;
				const FVector Along = (Place(Side == 0 ? Eidolon::Vec(0.f, 0.f, 1.f) : Eidolon::Vec(1.f, 0.f, 0.f)) - Place(Eidolon::Vec(0.f, 0.f, 0.f))).GetSafeNormal();
				for (int32 c = 0; c < 3; ++c)
				{
					FVector Normal = FVector::ZeroVector;
					for (const int32 Near : Touching[Of[c]]) if (FVector::DotProduct(Faces[Near], Faces[t]) > 0.57f) Normal += Faces[Near];
					Vertices.Add(Points[Of[c]]);
					Normals.Add(Normal.GetSafeNormal() * (Back ? -1.f : 1.f));
					const Eidolon::Vec& At = Metres[Of[c]];
					Uvs.Add(FVector2D(Side == 0 ? At.Z : At.X, Side == 1 ? At.Z : At.Y));
					Tangents.Add(FProcMeshTangent(Along, false));
				}
				Triangles.Add(First);
				Triangles.Add(First + (Back ? 2 : 1));
				Triangles.Add(First + (Back ? 1 : 2));
			}
		UProceduralMeshComponent* Made = NewObject<UProceduralMeshComponent>(Wearer);
		Made->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Made->bReceivesDecals = false;
		Made->CreateMeshSection_LinearColor(0, Vertices, Triangles, Normals, Uvs, TArray<FLinearColor>(), Tangents, false);
		return Made;
	}
}

UEidolonModel* UEidolonModel::Dress(AActor* Wearer, USceneComponent* Body, USceneComponent* Hand, const FString& Name, const FString& Weapon, const FString& Shield)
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
	Model->Dog = Eidolon::HoundNamed(TCHAR_TO_ANSI(*Name));
	if (!Model->Dog) Model->Bones = Eidolon::RigNamed(TCHAR_TO_ANSI(*Name));
	if (!Model->Bones || !Model->Measure())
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
	Model->bReceivesDecals = false; // or blood on the floor would paint his boots
	if (UMaterialInterface* Look = FindAsset<UMaterialInterface>(Folder, TEXT("M_") + Name)) Model->Skin = Model->CreateDynamicMaterialInstance(0, Look);
	Model->RegisterComponent();
	Model->StartAgain();
	if (Model->Dog) return Model; // it has no hands

	UStaticMeshComponent* Held = Hold(Wearer, Hand, Folder, Weapon);
	Model->OwnWeapon = Held;
	if (!Shield.IsEmpty())
	{
		Model->ShieldHand = NewObject<USceneComponent>(Wearer);
		Model->ShieldHand->SetupAttachment(Body);
		Model->ShieldHand->RegisterComponent();
		UStaticMeshComponent* OnArm = Hold(Wearer, Model->ShieldHand, Folder, Shield);
		// An archer's weapon is the bow on her arm; what is in her other hand is an arrow.
		if (Shield == TEXT("Longbow")) Model->OwnWeapon = OnArm;
		if (UStaticMesh* String = Shield == TEXT("Longbow") ? FindAsset<UStaticMesh>(Folder, TEXT("BowString")) : nullptr)
		{
			for (UStaticMeshComponent** Half : {&Model->StringUp, &Model->StringDown})
			{
				*Half = NewObject<UStaticMeshComponent>(Wearer);
				(*Half)->SetStaticMesh(String);
				(*Half)->SetupAttachment(Body);
				(*Half)->SetCollisionEnabled(ECollisionEnabled::NoCollision);
				if (UMaterialInterface* Look = FindAsset<UMaterialInterface>(Folder, TEXT("M_Leather"))) (*Half)->SetMaterial(0, Look);
				(*Half)->RegisterComponent();
			}
		}
	}
	return Model;
}

void UEidolonModel::Wear(int32 Hero, const Eidolon::Loot::Thing* Worn)
{
	using namespace Eidolon::Loot;
	bool bSame = true;
	for (int32 i = 0; i < WornCount; ++i)
		bSame &= Wearing[i].Slot == Worn[i].Slot && Wearing[i].Seed == Worn[i].Seed && Wearing[i].Rarity == Worn[i].Rarity && Wearing[i].Armour == Worn[i].Armour && Wearing[i].Gem == Worn[i].Gem;
	if (bSame) return;
	for (int32 i = 0; i < WornCount; ++i) Wearing[i] = Worn[i];
	for (int32 i = 0; i < Gear.Num(); ++i) if (Gear[i]) Gear[i]->DestroyComponent();
	Gear.Reset();
	GearBones.Reset();
	if (OwnWeapon) OwnWeapon->SetVisibility(!Worn[WornWeapon].IsGear());
	if (GearPaints.Num() == 0)
		for (const TCHAR* Kind : {TEXT("M_GearMetal"), TEXT("M_GearCloth"), TEXT("M_GearGlow"), TEXT("M_GearWood")})
		{
			UMaterialInterface* Look = FindAsset<UMaterialInterface>(TEXT("/Game/Eidolon/Castle"), Kind);
			GearPaints.Add(Look ? Look : LoadObject<UMaterialInterface>(nullptr, TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial")));
		}

	for (int32 Place = 0; Place < WornCount; ++Place)
	{
		const Thing& Piece = Worn[Place];
		if (!Piece.IsGear() || (Place == WornHelm && Worn[WornHat].IsGear())) continue; // a hat goes on instead of a helm, to look at
		const bool bWeapon = Piece.Slot == SlotWeapon;
		const int32 Shape = ShapeOf(Piece), Side = bWeapon ? Piece.Armour : Place == WornTrinket2 ? 1 : 0;
		const Paint Colours = PaintOf(Piece);
		USceneComponent* Holds = bWeapon && Piece.Armour == 2 ? ShieldHand : WeaponHand;
		if (bWeapon && !Holds) continue;
		for (const WearSection& Part : GWearSections)
		{
			if (Part.slot != Piece.Slot || Part.variant != Shape || Part.hero != (bWeapon ? -1 : Hero) || ((bWeapon || Part.slot == SlotTrinket) && Part.side != Side)) continue;
			UProceduralMeshComponent* Made;
			if (bWeapon)
			{
				// A hand's space is Unreal's: its point is ahead along X, its edge up along Z, and it is measured in centimetres.
				Made = Build(GetOwner(), Part, [](const Eidolon::Vec& V) { return FVector(V.Z, -V.X, V.Y) * 100.f; });
				Made->SetupAttachment(Holds);
			}
			else
			{
				Made = Build(GetOwner(), Part, [this](const Eidolon::Vec& V) { return ToModel(V); });
				Made->SetupAttachment(this);
				Made->SetRelativeLocation(Origin + ToModel(Bones->At[Part.bone])); // Pose moves it from here
			}
			static const float Leather[3] = {0.2f, 0.12f, 0.07f};
			const float* Of = Part.zone == 0 ? Colours.Main : Part.zone == 1 ? Colours.Trim : Part.zone == 2 ? Colours.Gem : Leather;
			const int32 Kind = Part.zone == 2 ? 2 : Part.zone == 3 ? 1 : Part.zone == 1 || IsMetal(Piece) ? 0 : bWeapon ? 3 : 1;
			if (UMaterialInstanceDynamic* Look = Made->CreateDynamicMaterialInstance(0, GearPaints[Kind]))
				Look->SetVectorParameterValue(TEXT("Color"), FLinearColor(FColor(FMath::RoundToInt(Of[0] * 255.f), FMath::RoundToInt(Of[1] * 255.f), FMath::RoundToInt(Of[2] * 255.f))));
			Made->RegisterComponent();
			Gear.Add(Made);
			GearBones.Add(bWeapon ? -1 : Part.bone);
		}
	}
}

void UEidolonModel::Glow(const FLinearColor& Colour)
{
	if (Skin) Skin->SetVectorParameterValue(TEXT("Flash"), Colour);
}

bool UEidolonModel::Measure()
{
	const FReferenceSkeleton& Joints = SkeletalMesh->GetRefSkeleton();
	const TArray<FTransform>& Local = Joints.GetRefBonePose();
	TArray<FTransform> Whole;
	for (int32 i = 0; i < Local.Num(); ++i)
	{
		const int32 Parent = Joints.GetParentIndex(i);
		Whole.Add(Parent == INDEX_NONE ? Local[i] : Local[i] * Whole[Parent]);
	}
	TArray<FVector> At;
	BindTurn.Reset();
	BindScale.Reset();
	const int32 Count = Dog ? int32(Eidolon::HoundBoneCount) : int32(Eidolon::BoneCount);
	for (int32 i = 0; i < Count; ++i)
	{
		const int32 Index = Joints.FindBoneIndex(FName(Dog ? Eidolon::HoundBoneNames[i] : Eidolon::BoneNames[i]));
		const bool bRoll = !Dog && (i == Eidolon::BRollL || i == Eidolon::BRollR); // older models have none, and do without
		if (Index == INDEX_NONE && !bRoll) return false;
		if (Index == INDEX_NONE) { At.Add(FVector::ZeroVector); BindTurn.Add(FQuat::Identity); BindScale.Add(FVector(0.f)); continue; }
		At.Add(Whole[Index].GetLocation());
		BindTurn.Add(Whole[Index].GetRotation());
		BindScale.Add(Whole[Index].GetScale3D());
	}
	// Work out the axes and scale from the skeleton itself, so it does not matter how the importer turned it.
	if (Dog)
	{
		const Eidolon::Vec* Stands = Dog->At;
		const FVector Back = At[Eidolon::HRibs] - At[Eidolon::HHips];
		Left = NearestAxis(At[Eidolon::HArmL] - At[Eidolon::HArmR]);
		Up = NearestAxis(At[Eidolon::HThighL] - At[Eidolon::HHindPawL]);
		Ahead = NearestAxis(Back);
		Mirror = FVector::DotProduct(FVector::CrossProduct(Left, Up), Ahead);
		Unit = Back.Size() / Eidolon::Length(Stands[Eidolon::HRibs] - Stands[Eidolon::HHips]);
		Origin = At[Eidolon::HHips] - ToModel(Stands[Eidolon::HHips]);
		return FMath::Abs(Mirror) > 0.5f && Unit > 0.001f;
	}
	const Eidolon::Vec* Bind = Bones->At;
	const FVector Across = At[Eidolon::BArmL] - At[Eidolon::BArmR];
	Left = NearestAxis(Across);
	Up = NearestAxis(At[Eidolon::BHead] - At[Eidolon::BHips]);
	Ahead = NearestAxis(At[Eidolon::BToeL] - At[Eidolon::BFootL] - Up * FVector::DotProduct(At[Eidolon::BToeL] - At[Eidolon::BFootL], Up));
	Mirror = FVector::DotProduct(FVector::CrossProduct(Left, Up), Ahead);
	Unit = Across.Size() / Eidolon::Length(Bind[Eidolon::BArmL] - Bind[Eidolon::BArmR]);
	Origin = At[Eidolon::BHips] - ToModel(Bind[Eidolon::BHips]);
	return FMath::Abs(Mirror) > 0.5f && Unit > 0.001f;
}

void UEidolonModel::Place(const Eidolon::Vec* Ats, const Eidolon::Quat* Turns, const char* const* Names, int32 Count)
{
	// Unreal stops dead if it is asked to draw a bone turned by something that is not a rotation. Keep the last pose instead.
	for (int32 i = 0; i < Count; ++i)
	{
		const Eidolon::Quat& Q = Turns[i];
		const Eidolon::Vec& At = Ats[i];
		if (FMath::IsFinite(Q.X + Q.Y + Q.Z + Q.W) && FMath::IsFinite(At.X + At.Y + At.Z)) continue;
		if (!bSaidBroken) UE_LOG(LogTemp, Error, TEXT("Eidolon: %s was given a broken pose at %s. Please report this."), *SkeletalMesh->GetName(), ANSI_TO_TCHAR(Names[i]));
		bSaidBroken = true;
		return;
	}
	for (int32 i = 0; i < Count; ++i) // parents come before their children
	{
		if (BindScale[i].IsZero()) continue; // the model has no such bone
		const Eidolon::Quat& Q = Turns[i];
		const FVector Axis = (Left * Q.X + Up * Q.Y + Ahead * Q.Z) * Mirror;
		const FQuat Turn(Axis.X, Axis.Y, Axis.Z, Q.W);
		SetBoneTransformByName(FName(Names[i]), FTransform((Turn * BindTurn[i]).GetNormalized(), Origin + ToModel(Ats[i]), BindScale[i]), EBoneSpaces::ComponentSpace);
	}
	RefreshBoneTransforms(nullptr);
}

void UEidolonModel::Run(float Dt, const Eidolon::Motion& Move, const Eidolon::Animator& Anim, const Eidolon::BodyPose& Blow, float Look, bool bLeap)
{
	if (!Gait.IsValid()) return;
	const Eidolon::HoundPose& Now = Gait->Step(Dt, Move, Anim, Blow, Look, bLeap);
	Place(Now.At, Now.Turn, Eidolon::HoundBoneNames, Eidolon::HoundBoneCount);
}

void UEidolonModel::Pose(const Eidolon::BodyPose& Now, float Dt)
{
	Eidolon::RigPose Rig;
	Eidolon::SolveRig(*Bones, Now, Rig, &Memory, Dt);
	Place(Rig.At, Rig.Turn, Eidolon::BoneNames, Eidolon::BoneCount);
	for (int32 i = 0; i < Gear.Num(); ++i)
	{
		const int32 Bone = GearBones[i];
		if (Bone < 0) continue; // a weapon goes with the hand it is in
		const Eidolon::Quat& Q = Rig.Turn[Bone];
		const FVector Axis = (Left * Q.X + Up * Q.Y + Ahead * Q.Z) * Mirror;
		if (Gear[i]) Gear[i]->SetRelativeLocationAndRotation(Origin + ToModel(Rig.At[Bone]), FQuat(Axis.X, Axis.Y, Axis.Z, Q.W).GetNormalized());
	}

	const FTransform& World = GetComponentTransform();
	const auto Bring = [&](USceneComponent* To, const Eidolon::Vec& At, const Eidolon::Quat& Turn)
	{
		if (!To) return;
		const FVector Point = World.TransformVectorNoScale(ToModel(Turn * Eidolon::Vec(0.f, 0.f, 1.f))), Edge = World.TransformVectorNoScale(ToModel(Turn * Eidolon::Vec(0.f, 1.f, 0.f)));
		To->SetWorldLocationAndRotation(World.TransformPosition(Origin + ToModel(At)), FRotationMatrix::MakeFromXZ(Point, Edge).ToQuat());
	};
	Bring(WeaponHand, Rig.WeaponAt, Rig.WeaponTurn);
	Bring(ShieldHand, Rig.ShieldAt, Rig.ShieldTurn);
	DrawString();
}

void UEidolonModel::DrawString()
{
	if (!StringUp || !StringDown || !WeaponHand || !ShieldHand) return;
	const FTransform Bow = ShieldHand->GetComponentTransform();
	const FVector Fingers = WeaponHand->GetComponentTransform().GetLocation();
	for (UStaticMeshComponent* Half : {StringUp, StringDown})
	{
		// The ends of the bow are 76.8 cm above and below her hand and 14.3 cm behind it, as Art/Tools/hero.py made it.
		const FVector Way = Bow.TransformPosition(FVector(-14.3f, 0.f, Half == StringUp ? 76.8f : -76.8f)) - Fingers;
		Half->SetWorldLocationAndRotation(Fingers, FRotationMatrix::MakeFromZ(Way).ToQuat());
		Half->SetWorldScale3D(FVector(1.f, 1.f, Way.Size() / 100.f)); // it is a metre long
	}
}
