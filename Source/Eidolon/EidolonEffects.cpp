#include "EidolonEffects.h"

#include "Camera/PlayerCameraManager.h"
#include "Components/AudioComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/PointLightComponent.h"
#include "EidolonFighter.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInterface.h"
#include "Misc/PackageName.h"
#include "ProceduralMeshComponent.h"
#include "Sound/SoundWaveProcedural.h"

#include <algorithm>

namespace
{
	const int32 VoiceCount = 14, Variations = 3, LightCount = 6;
	/** How many pictures are in a patch, and the most patches of light and of smoke. */
	const int32 PatchSize = 128, Patches[2] = {26, 12};
	const float TrailLife = 0.16f;
	UMaterialInterface* FindSheet(const TCHAR* Name)
	{
		const FString Package = FString(TEXT("/Game/Eidolon/Fx/")) + Name;
		return FPackageName::DoesPackageExist(Package) ? LoadObject<UMaterialInterface>(nullptr, *(Package + TEXT(".") + Name)) : nullptr;
	}
}

AEidolonEffects::AEidolonEffects()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.TickGroup = TG_PostUpdateWork; // after everyone has moved, and the camera with them, so that everything faces it
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	for (int32 i = 0; i < 2; ++i)
	{
		UProceduralMeshComponent* Sheet = CreateDefaultSubobject<UProceduralMeshComponent>(i ? TEXT("Dark") : TEXT("Bright"));
		Sheet->SetupAttachment(RootComponent);
		Sheet->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Sheet->SetCastShadow(false);
		Sheet->bReceivesDecals = false;
		Sheet->SetTranslucentSortPriority(i ? 0 : 1); // light shines through smoke
		Sheets.Add(Sheet);
	}
	for (int32 i = 0; i < LightCount; ++i)
	{
		UPointLightComponent* Light = CreateDefaultSubobject<UPointLightComponent>(*FString::Printf(TEXT("Light%d"), i));
		Light->SetupAttachment(RootComponent);
		Light->bUseInverseSquaredFalloff = false; // as the castle's are
		Light->LightFalloffExponent = 3.f;
		Light->SetCastShadows(false);
		Light->SetIntensity(0.f);
		Light->SetVisibility(false);
		Lights.Add(Light);
	}
	Ambient.Most = 1800;
}

void AEidolonEffects::BeginPlay()
{
	Super::BeginPlay();
	UMaterialInterface* Looks[2] = {FindSheet(TEXT("M_SpellLight")), FindSheet(TEXT("M_SpellSmoke"))};
	bCanDraw = Looks[0] && Looks[1];
	for (int32 Which = 0; bCanDraw && Which < 2; ++Which)
	{
		// All the patches are made now, empty, because making one later would rebuild the rest.
		TArray<FVector> Corners, Normals;
		TArray<FVector2D> Zero;
		TArray<FColor> Paint;
		TArray<int32> Sides;
		Corners.Init(FVector::ZeroVector, PatchSize * 4);
		Normals.Init(FVector::UpVector, PatchSize * 4);
		Zero.Init(FVector2D::ZeroVector, PatchSize * 4);
		Paint.Init(FColor(0, 0, 0, 0), PatchSize * 4);
		for (int32 i = 0; i < PatchSize; ++i) Sides.Append({i * 4, i * 4 + 1, i * 4 + 2, i * 4, i * 4 + 2, i * 4 + 3});
		for (int32 n = 0; n < Patches[Which]; ++n)
		{
			Sheets[Which]->CreateMeshSection(n, Corners, Sides, Normals, Zero, Zero, Zero, Zero, Paint, TArray<FProcMeshTangent>(), false);
			Sheets[Which]->SetMaterial(n, Looks[Which]);
			Sheets[Which]->SetMeshSectionVisible(n, false);
		}
	}
	Random.State = static_cast<unsigned>(FMath::Rand()) + 1u;
	for (int32 i = 0; i < static_cast<int32>(Eidolon::ESound::Count) * Variations; ++i) Bank.push_back(Eidolon::MakeSound(static_cast<Eidolon::ESound>(i / Variations), Random));
	for (int32 i = 0; i < VoiceCount; ++i)
	{
		// Each voice runs all the time, silent until samples are queued.
		USoundWaveProcedural* Wave = NewObject<USoundWaveProcedural>(this);
		Wave->SetSampleRate(Eidolon::SoundRate);
		Wave->NumChannels = 1;
		Wave->Duration = INDEFINITELY_LOOPING_DURATION;
		Wave->SoundGroup = SOUNDGROUP_Effects;
		Wave->bLooping = false;
		UAudioComponent* Voice = NewObject<UAudioComponent>(this);
		Voice->bAutoDestroy = false;
		Voice->bAllowSpatialization = false;
		Voice->bIsUISound = true; // heard in the menus too, while the game waits
		Voice->SetSound(Wave);
		Voice->RegisterComponent();
		Voice->Play();
		Waves.Add(Wave);
		Voices.Add(Voice);
	}
}

void AEidolonEffects::SetQuality(int32 Level)
{
	const float Share[4] = {0.3f, 0.55f, 0.8f, 1.f};
	Stage.Detail = Ambient.Detail = Share[FMath::Clamp(Level, 0, 3)];
}

void AEidolonEffects::Play(Eidolon::ESound Sound, float Volume)
{
	const size_t Index = static_cast<size_t>(static_cast<int32>(Sound) * Variations + FMath::RandRange(0, Variations - 1));
	if (Waves.Num() == 0 || Index >= Bank.size() || Volume <= 0.f) return;
	USoundWaveProcedural* Wave = nullptr;
	for (USoundWaveProcedural* W : Waves) if (W && W->GetAvailableAudioByteCount() <= 0) { Wave = W; break; }
	if (!Wave) return; // every voice is busy, so nobody would miss it
	std::vector<short> Samples = Bank[Index];
	for (short& S : Samples) S = static_cast<short>(S * FMath::Min(1.f, Volume));
	Wave->QueueAudio(reinterpret_cast<const uint8*>(Samples.data()), static_cast<int32>(Samples.size() * sizeof(short)));
}

void AEidolonEffects::StepTrail(AEidolonFighter* Fighter, FTrail& Trail, const FLinearColor& Edge, float Dt)
{
	for (FEdge& E : Trail.Edges) E.Age += Dt;
	Trail.Edges.RemoveAll([](const FEdge& E) { return E.Age > TrailLife; });
	const Eidolon::Animator& Anim = Fighter->Anim;
	const FTransform Now = Fighter->GetHand()->GetComponentTransform();
	const bool bCutting = Anim.Phase() > 0 && !Fighter->IsHound() && !Fighter->IsWearingArt() && Anim.LastMove() != "kick" && Anim.LastMove() != "club" && Anim.LastMove() != "bash" && Anim.LastMove() != "roar"; // a pack's own weapon moves differently from the hidden one
	if (bCutting)
	{
		if (Trail.Swing != Anim.SwingCount()) { Trail.Swing = Anim.SwingCount(); Trail.Edges.Reset(); Trail.Last = Now; }
		const int32 Steps = 5; // fill in between frames, or a fast blade leaves a jagged trail
		for (int32 i = 1; i <= Steps; ++i)
		{
			const float K = float(i) / Steps;
			FTransform Blade = Now;
			Blade.SetLocation(FMath::Lerp(Trail.Last.GetLocation(), Now.GetLocation(), K));
			Blade.SetRotation(FQuat::Slerp(Trail.Last.GetRotation(), Now.GetRotation(), K));
			FEdge E;
			E.Tip = Blade.TransformPosition(FVector(Fighter->WeaponReach, 0.f, 0.f));
			E.Inner = Blade.TransformPosition(FVector(Fighter->WeaponReach * (0.72f - 0.32f * Fighter->SwingImpact), 0.f, 0.f));
			E.Age = (1.f - K) * Dt;
			Trail.Edges.Add(E);
		}
	}
	Trail.Last = Now;
	const FLinearColor Colour = FMath::Lerp(FLinearColor(0.75f, 0.8f, 0.9f), Edge, FMath::Min(1.f, Fighter->SwingImpact * 1.6f));
	for (int32 i = 1; i < Trail.Edges.Num(); ++i)
	{
		const FEdge &A = Trail.Edges[i - 1], &B = Trail.Edges[i];
		const float Fade = 1.f - B.Age / TrailLife;
		Stage.Show(Eidolon::Spells::Stage::Strip(At(A.Tip), At(B.Tip), At(B.Inner), At(A.Inner), Dye(Colour), Fade * Fade * (0.35f + 0.65f * Fighter->SwingImpact), 0.7f + 1.8f * Fighter->SwingImpact, 6.f));
	}
}

void AEidolonEffects::Fill(int32 Which, const std::vector<Eidolon::Spells::Quad>& Quads)
{
	UProceduralMeshComponent* Sheet = Sheets[Which];
	// Smoke comes furthest first, so if there is too much it is the furthest that goes.
	const int32 Room = Patches[Which] * PatchSize, Count = static_cast<int32>(Quads.size()), Skip = Which == 1 ? FMath::Max(0, Count - Room) : 0;
	const int32 Wanted = FMath::DivideAndRoundUp(FMath::Min(Count, Room), PatchSize);
	TArray<FVector> Corners;
	TArray<FVector2D> Cut, Heat;
	TArray<FColor> Paint;
	const TArray<FVector> Same;
	const TArray<FVector2D> None;
	Corners.Reserve(PatchSize * 4); Cut.Reserve(PatchSize * 4); Heat.Reserve(PatchSize * 4); Paint.Reserve(PatchSize * 4);
	const auto Byte = [](float V) { return static_cast<uint8>(FMath::Clamp(V, 0.f, 1.f) * 255.f + 0.5f); };
	for (int32 n = 0; n < Wanted; ++n)
	{
		Corners.Reset(); Cut.Reset(); Heat.Reset(); Paint.Reset();
		for (int32 i = 0; i < PatchSize; ++i)
		{
			const int32 At_ = Skip + n * PatchSize + i;
			if (At_ >= Count || At_ >= Skip + Room)
			{
				// What is left of the patch is folded away where it cannot be seen.
				const FVector Last = Corners.Last();
				for (int32 c = 0; c < 4; ++c) { Corners.Add(Last); Cut.Add(FVector2D::ZeroVector); Heat.Add(FVector2D::ZeroVector); Paint.Add(FColor(0, 0, 0, 0)); }
				continue;
			}
			const Eidolon::Spells::Quad& Q = Quads[static_cast<size_t>(At_)];
			for (const Eidolon::Spells::Vec& P : Q.P) Corners.Add(FVector(P.X, P.Y, P.Z));
			Cut.Add(FVector2D(Q.U0, Q.V0)); Cut.Add(FVector2D(Q.U1, Q.V0)); Cut.Add(FVector2D(Q.U1, Q.V1)); Cut.Add(FVector2D(Q.U0, Q.V1));
			const FColor Shade(Byte(Q.Colour.R), Byte(Q.Colour.G), Byte(Q.Colour.B), Byte(Q.Alpha));
			for (int32 c = 0; c < 4; ++c) { Heat.Add(FVector2D(Q.Heat, FMath::Max(1.f, Q.Soft))); Paint.Add(Shade); }
		}
		Sheet->UpdateMeshSection(n, Corners, Same, Cut, Heat, None, None, Paint, TArray<FProcMeshTangent>());
	}
	for (int32 n = FMath::Min(Shown[Which], Wanted); n < FMath::Max(Shown[Which], Wanted); ++n) Sheet->SetMeshSectionVisible(n, n < Wanted);
	Shown[Which] = Wanted;
}

void AEidolonEffects::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	const float Dt = FMath::Min(DeltaSeconds, 0.05f);

	Trails.SetNum(Fighters.Num());
	for (int32 i = 0; i < Fighters.Num(); ++i)
	{
		AEidolonFighter* F = Fighters[i];
		if (!F || F->IsHidden()) continue;
		StepTrail(F, Trails[i], Edges[i], Dt);
		if (F->Anim.TakeWhoosh()) Play(F->IsHound() ? Eidolon::ESound::Bark : F->Anim.LastMove() == "whirl" ? Eidolon::ESound::Whirl : F->SwingImpact > 0.4f ? Eidolon::ESound::HeavyWhoosh : Eidolon::ESound::Whoosh, 0.35f + 0.5f * F->SwingImpact);
		if (F->TakeFootfall()) Play(Eidolon::ESound::Step, F->IsHound() ? 0.1f : F->Anim.Scale > 1.1f ? 0.5f : 0.22f);
	}

	Stage.Step(Dt);
	Ambient.Step(Dt);
	const APlayerCameraManager* Camera = UGameplayStatics::GetPlayerCameraManager(this, 0);
	if (!Camera || !bCanDraw) { Stage.Clear(); Ambient.Clear(); return; }
	const Eidolon::Spells::Vec Eye = At(Camera->GetCameraLocation()), Ahead = At(Camera->GetCameraRotation().Vector());
	Stage.Draw(Eye, Ahead, Bright, Dark, Lamps);
	Ambient.Draw(Eye, Ahead, MoreBright, MoreDark, MoreLamps);
	Bright.insert(Bright.end(), MoreBright.begin(), MoreBright.end());
	// Two lots already in order make one.
	const auto Further = [&Eye](const Eidolon::Spells::Quad& A, const Eidolon::Spells::Quad& B)
	{
		const Eidolon::Spells::Vec P = (A.P[0] + A.P[2]) * 0.5f - Eye, Q = (B.P[0] + B.P[2]) * 0.5f - Eye;
		return P.X * P.X + P.Y * P.Y + P.Z * P.Z > Q.X * Q.X + Q.Y * Q.Y + Q.Z * Q.Z;
	};
	const std::ptrdiff_t Middle = static_cast<std::ptrdiff_t>(Dark.size());
	Dark.insert(Dark.end(), MoreDark.begin(), MoreDark.end());
	std::inplace_merge(Dark.begin(), Dark.begin() + Middle, Dark.end(), Further);
	Fill(0, Bright);
	Fill(1, Dark);

	for (int32 i = 0; i < Lights.Num(); ++i)
	{
		const bool bOn = i < static_cast<int32>(Lamps.size()) && Lamps[static_cast<size_t>(i)].Power > 60.f;
		if (bOn)
		{
			const Eidolon::Spells::Lamp& L = Lamps[static_cast<size_t>(i)];
			Lights[i]->SetWorldLocation(FVector(L.At.X, L.At.Y, L.At.Z));
			Lights[i]->SetLightColor(FLinearColor(L.Colour.R, L.Colour.G, L.Colour.B));
			Lights[i]->SetAttenuationRadius(L.Reach);
			Lights[i]->SetIntensity(L.Power / 2600.f);
		}
		if (Lights[i]->IsVisible() != bOn) Lights[i]->SetVisibility(bOn);
	}
}
