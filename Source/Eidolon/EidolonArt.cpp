#include "EidolonArt.h"

#include "Animation/AnimSequence.h"
#include "Animation/AnimationPoseData.h"
#include "AssetRegistryModule.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "GameFramework/Character.h"
#include "Misc/ConfigCacheIni.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Modules/ModuleManager.h"

namespace
{
	const float BlendRate = 9.f; // about a tenth of a second to change what the legs are doing
	const float StrideSpeed = 6.f; // metres a second that running clips are taken to be recorded at

	/** Load the clips whose names match the first pattern that finds any, shortest name first. */
	TArray<UAnimSequence*> FindClips(const TArray<FAssetData>& All, const USkeleton* Skeleton, std::initializer_list<const TCHAR*> Patterns, int32 Most)
	{
		static const TCHAR* const Skip[] = {TEXT("*Additive*"), TEXT("*_Add"), TEXT("*_AO*"), TEXT("*AimOffset*"), TEXT("*Recover*"), TEXT("*Pose*"), TEXT("*Trans*"), TEXT("*_To_*"), TEXT("*Turn*")};
		TArray<UAnimSequence*> Found;
		for (const TCHAR* Pattern : Patterns)
		{
			TArray<FAssetData> Hits;
			for (const FAssetData& A : All)
			{
				const FString Name = A.AssetName.ToString();
				bool bUse = Name.MatchesWildcard(Pattern);
				for (const TCHAR* S : Skip) if (Name.MatchesWildcard(S)) bUse = false;
				if (bUse) Hits.Add(A);
			}
			Hits.Sort([](const FAssetData& A, const FAssetData& B) { const FString X = A.AssetName.ToString(), Y = B.AssetName.ToString(); return X.Len() != Y.Len() ? X.Len() < Y.Len() : X < Y; });
			for (const FAssetData& A : Hits)
			{
				UAnimSequence* Clip = Cast<UAnimSequence>(A.GetAsset());
				if (Clip && Clip->GetSkeleton() == Skeleton && !Clip->IsValidAdditive()) Found.Add(Clip);
				if (Found.Num() >= Most) return Found;
			}
			if (Found.Num() > 0) return Found;
		}
		return Found;
	}
	FString NamesOf(const TArray<UAnimSequence*>& Clips)
	{
		FString Text;
		for (const UAnimSequence* C : Clips) Text += C ? FString::Printf(TEXT("%s (%.2fs)  "), *C->GetName(), C->GetPlayLength()) : FString(TEXT("none  "));
		return Text;
	}
}

UEidolonArt* UEidolonArt::Dress(ACharacter* Wearer, const FString& Key, float Height)
{
	const TCHAR* Section = TEXT("Eidolon.Art");
	FString Folder;
	if (Key.IsEmpty() || !GConfig->GetString(Section, *Key, Folder, GGameIni) || Folder.IsEmpty()) return nullptr;

	IAssetRegistry& Registry = FModuleManager::LoadModuleChecked<FAssetRegistryModule>(TEXT("AssetRegistry")).Get();
	TArray<FString> Paths;
	Paths.Add(Folder);
	Registry.ScanPathsSynchronous(Paths);
	TArray<FAssetData> All, Bodies, Clips;
	Registry.GetAssetsByPath(FName(*Folder), All, true);
	for (const FAssetData& A : All)
	{
		if (A.AssetClass == USkeletalMesh::StaticClass()->GetFName()) Bodies.Add(A);
		else if (A.AssetClass == UAnimSequence::StaticClass()->GetFName()) Clips.Add(A);
	}

	// The main model has the hero's name; anything else in the folder is a skin or a prop.
	FString Hero = FPaths::GetCleanFilename(Folder);
	Hero.RemoveFromStart(TEXT("Paragon"));
	USkeletalMesh* Model = nullptr;
	for (const FAssetData& A : Bodies) if (A.AssetName.ToString().Equals(Hero, ESearchCase::IgnoreCase)) Model = Cast<USkeletalMesh>(A.GetAsset());
	for (const FAssetData& A : Bodies) if (!Model && A.AssetName.ToString().Contains(Hero)) Model = Cast<USkeletalMesh>(A.GetAsset());

	FString Report = FString::Printf(TEXT("%s: %s\nmodels %d, clips %d, using %s\n"), *Key, *Folder, Bodies.Num(), Clips.Num(), Model ? *Model->GetName() : TEXT("the plain shapes"));
	UEidolonArt* Art = nullptr;
	if (Model && Model->GetSkeleton())
	{
		const USkeleton* Bones = Model->GetSkeleton();
		const auto One = [&Clips, Bones](std::initializer_list<const TCHAR*> Patterns) { const TArray<UAnimSequence*> F = FindClips(Clips, Bones, Patterns, 1); return F.Num() ? F[0] : nullptr; };
		UAnimSequence* Rest = One({TEXT("Idle"), TEXT("Idle_*"), TEXT("*Idle*")});
		if (Rest)
		{
			USkeletalMeshComponent* Mesh = Wearer->GetMesh();
			const float Tall = Model->GetImportedBounds().BoxExtent.Z * 2.f;
			Mesh->SetAnimInstanceClass(UEidolonArt::StaticClass());
			Mesh->SetSkeletalMesh(Model);
			Mesh->SetRelativeLocation(FVector(0.f, 0.f, -Wearer->GetCapsuleComponent()->GetUnscaledCapsuleHalfHeight()));
			Mesh->SetRelativeScale3D(FVector(Tall > 1.f ? FMath::Clamp(Height / Tall, 0.6f, 1.6f) : 1.f));
			Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			Mesh->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;
			Mesh->AddTickPrerequisiteActor(Wearer);
			Art = Cast<UEidolonArt>(Mesh->GetAnimInstance());
			Report += FString::Printf(TEXT("model height %.0f cm\n"), Tall);
		}
		if (Art)
		{
			Art->States = {Rest,
				One({TEXT("Jog_Fwd"), TEXT("Jog*Fwd*"), TEXT("Run*Fwd*"), TEXT("*Jog*F*"), TEXT("*Run*"), TEXT("*Walk*")}),
				One({TEXT("Jog_Bwd"), TEXT("Jog*Bwd*"), TEXT("Jog*Back*"), TEXT("Run*Bwd*"), TEXT("*Run*Back*")}),
				One({TEXT("Jog_Left"), TEXT("Jog*Left*"), TEXT("Run*Left*")}),
				One({TEXT("Jog_Right"), TEXT("Jog*Right*"), TEXT("Run*Right*")}),
				One({TEXT("Jump*Apex*"), TEXT("Jump*Loop*"), TEXT("*Jump*Air*"), TEXT("*Fall*Loop*")})};
			Art->Light = FindClips(Clips, Bones, {TEXT("*Primary*Attack*Slow*"), TEXT("*Attack*Primary*Slow*"), TEXT("*Primary*Attack*"), TEXT("*Attack*Primary*"), TEXT("*Primary*"), TEXT("*Melee*"), TEXT("*Attack*"), TEXT("*Swing*")}, 4);
			Art->Heavy = FindClips(Clips, Bones, {TEXT("*Ability*Smash*"), TEXT("*Ability*Slam*"), TEXT("*Ground*Smash*"), TEXT("Ability_RMB*"), TEXT("*Ability_Q*"), TEXT("*Ability_E*"), TEXT("*Ability*")}, 2);
			Art->Death = One({TEXT("Death"), TEXT("Death*Fwd*"), TEXT("Death*"), TEXT("*Death*"), TEXT("*Die*")});
			GConfig->GetFloat(Section, *(Key + TEXT("Contact")), Art->Contact, GGameIni);
			Wearer->GetMesh()->SetHiddenInGame(false);
			Report += TEXT("idle, ahead, back, left, right, air: ") + NamesOf(Art->States) + TEXT("\nattacks: ") + NamesOf(Art->Light) + TEXT("\nheavy: ") + NamesOf(Art->Heavy) + TEXT("\ndeath: ") + (Art->Death ? Art->Death->GetName() : FString(TEXT("none"))) + TEXT("\n");
		}
	}
	Report += TEXT("everything in the pack:\n");
	for (const FAssetData& A : Bodies) Report += TEXT("  model ") + A.ObjectPath.ToString() + TEXT("\n");
	for (const FAssetData& A : Clips) Report += TEXT("  clip ") + A.AssetName.ToString() + TEXT("\n");
	FFileHelper::SaveStringToFile(Report, *(FPaths::ProjectSavedDir() / FString::Printf(TEXT("EidolonArt-%s.txt"), *Key)));
	return Art;
}

void UEidolonArt::Drive(float Dt, const Eidolon::Animator& Anim, const Eidolon::Motion& Move)
{
	// Which way the legs are going. A missing sideways or backward clip falls back to running ahead.
	int32 Want = Idle;
	if (Move.Air > 0.5f && States[Air]) Want = Air;
	else if (Move.Speed > 0.3f)
	{
		Want = FMath::Abs(Move.Side) > FMath::Abs(Move.Forward) * 1.2f ? (Move.Side > 0.f ? Left : Right) : (Move.Forward < 0.f ? Back : Ahead);
		if (!States[Want]) Want = States[Ahead] ? Ahead : Idle;
	}
	IdleTime += Dt;
	const UAnimSequence* Running = States[Want == Idle || Want == Air ? Ahead : Want];
	if (Running) Stride = FMath::Frac(Stride + Dt * FMath::Clamp(Move.Speed / StrideSpeed, 0.3f, 1.8f) / FMath::Max(0.1f, Running->GetPlayLength()));

	Layers.Reset();
	float Sum = 0.f;
	for (int32 i = 0; i < StateCount; ++i)
	{
		StateWeight[i] = FMath::FInterpConstantTo(StateWeight[i], i == Want ? 1.f : 0.f, Dt, BlendRate);
		if (!States[i] || StateWeight[i] <= 0.f) continue;
		Sum += StateWeight[i];
		FEidolonLayer L;
		const float Length = FMath::Max(0.1f, States[i]->GetPlayLength());
		L.Clip = States[i];
		L.Time = i == Idle || i == Air ? FMath::Fmod(IdleTime, Length) : Stride * Length;
		L.Weight = StateWeight[i] / Sum; // each layer covers the ones before, so this comes out as an even mix
		Layers.Add(L);
	}

	// Blows run on the combat clock, so the clip connects when the damage does and pauses with the hit-stop.
	if (Anim.SwingCount() != LastSwing)
	{
		LastSwing = Anim.SwingCount();
		const std::string& Name = Anim.LastMove();
		const bool bBig = Anim.IsHolding() || Name == "whirl" || Name == "slam" || Name == "overhead";
		const bool bHeavy = Heavy.Num() > 0 && (bBig || Light.Num() == 0);
		TArray<UAnimSequence*>& Set = bHeavy ? Heavy : Light;
		int32& Next = bHeavy ? HeavyNext : LightNext;
		OldBlow = Blow;
		Blow = FEidolonLayer();
		if (Set.Num() > 0) Blow.Clip = Set[Next++ % Set.Num()];
	}
	const float Position = Anim.ClipPosition(Contact);
	const bool bOn = Anim.IsSwinging() && Position < 0.85f;
	if (Blow.Clip && Anim.IsSwinging()) Blow.Time = Position * Blow.Clip->GetPlayLength();
	Blow.Weight = FMath::FInterpConstantTo(Blow.Weight, bOn ? 1.f : 0.f, Dt, bOn ? 12.f : 5.f);
	OldBlow.Weight = FMath::FInterpConstantTo(OldBlow.Weight, 0.f, Dt, 8.f);
	const float Planted = 1.f - FMath::Clamp(Move.Speed / 2.f, 0.f, 1.f); // keep running through a swing
	for (FEidolonLayer* L : {&OldBlow, &Blow}) if (L->Clip && L->Weight > 0.f) { L->Legs = Planted; Layers.Add(*L); }

	DeathTime = Move.bAlive ? 0.f : DeathTime + Dt;
	DeathWeight = Move.bAlive ? 0.f : FMath::Min(1.f, DeathWeight + Dt * 7.f);
	if (Death && DeathWeight > 0.f)
	{
		FEidolonLayer L;
		L.Clip = Death; L.Time = FMath::Min(DeathTime, Death->GetPlayLength() - 0.02f); L.Weight = DeathWeight;
		Layers.Add(L);
	}
}

void FEidolonArtProxy::PreUpdate(UAnimInstance* InAnimInstance, float DeltaSeconds)
{
	FAnimInstanceProxy::PreUpdate(InAnimInstance, DeltaSeconds);
	Layers = CastChecked<UEidolonArt>(InAnimInstance)->Layers;
}

bool FEidolonArtProxy::Evaluate(FPoseContext& Output)
{
	Output.ResetToRefPose();
	if (Layers.Num() == 0) return true;

	// Everything from the first spine bone up counts as the upper body. Parents always come before children.
	const FBoneContainer& Bones = Output.Pose.GetBoneContainer();
	TArray<bool> Upper;
	Upper.SetNumZeroed(Output.Pose.GetNumBones());
	for (const FCompactPoseBoneIndex Bone : Output.Pose.ForEachBoneIndex())
	{
		const FCompactPoseBoneIndex Parent = Output.Pose.GetParentBoneIndex(Bone);
		const FName Name = Bones.GetReferenceSkeleton().GetBoneName(Bones.MakeMeshPoseIndex(Bone).GetInt());
		Upper[Bone.GetInt()] = (Parent.GetInt() >= 0 && Upper[Parent.GetInt()]) || Name.ToString().StartsWith(TEXT("spine"));
	}
	for (const FEidolonLayer& L : Layers)
	{
		FPoseContext Layer(Output);
		Layer.ResetToRefPose();
		FAnimationPoseData Data(Layer);
		L.Clip->GetAnimationPose(Data, FAnimExtractContext(L.Time));
		for (const FCompactPoseBoneIndex Bone : Output.Pose.ForEachBoneIndex())
		{
			FTransform From = Layer.Pose[Bone];
			if (Bone.GetInt() == 0) From.SetTranslation(FVector(0.f, 0.f, From.GetTranslation().Z)); // the game moves the character, not the clip
			Output.Pose[Bone].BlendWith(From, L.Weight * (Upper[Bone.GetInt()] ? 1.f : L.Legs));
		}
	}
	return true;
}
