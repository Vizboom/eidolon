#include "EidolonEffects.h"

#include "Components/AudioComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/LineBatchComponent.h"
#include "EidolonFighter.h"
#include "Sound/SoundWaveProcedural.h"

namespace
{
	const int32 VoiceCount = 14, Variations = 3;
	const float TrailLife = 0.16f;
}

AEidolonEffects::AEidolonEffects()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.TickGroup = TG_PostPhysics; // after everyone has moved
	Lines = CreateDefaultSubobject<ULineBatchComponent>(TEXT("Lines"));
	RootComponent = Lines;
}

void AEidolonEffects::BeginPlay()
{
	Super::BeginPlay();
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

void AEidolonEffects::Burst(const FVector& Where, const FVector& Way, float Impact, const FLinearColor& Colour)
{
	const int32 Count = FMath::RoundToInt(6.f + Impact * 34.f);
	for (int32 i = 0; i < Count; ++i)
	{
		FSpark S;
		S.Where = Where;
		S.Speed = (Way.GetSafeNormal() * 0.8f + FMath::VRand() + FVector(0.f, 0.f, 0.35f)) * FMath::FRandRange(150.f, 380.f + Impact * 520.f);
		S.Colour = Colour;
		S.Age = 0.f;
		S.Life = FMath::FRandRange(0.15f, 0.3f + Impact * 0.3f);
		S.Width = 1.5f + Impact * 3.f;
		Sparks.Add(S);
	}
}

void AEidolonEffects::Shockwave(const FVector& Floor, float Radius, const FLinearColor& Colour)
{
	FWave W;
	W.Where = Floor; W.Colour = Colour; W.Age = 0.f; W.Radius = Radius;
	Shockwaves.Add(W);
}

void AEidolonEffects::Shot(const FVector& From, const FVector& To, const FLinearColor& Colour, float Delay, float Width)
{
	Shots.Add({From, To, Colour, Delay, 0.f, Flight(From, To), Width});
}

void AEidolonEffects::Quad(const FVector& A, const FVector& B, const FVector& C, const FVector& D, const FLinearColor& Colour, float Alpha)
{
	FColor Shade = Colour.ToFColor(true);
	Shade.A = static_cast<uint8>(FMath::Clamp(Alpha, 0.f, 1.f) * 255.f);
	const TArray<FVector> Corners = {A, B, C, D};
	const TArray<int32> Sides = {0, 1, 2, 0, 2, 3, 2, 1, 0, 3, 2, 0}; // seen from both sides
	Lines->DrawMesh(Corners, Sides, Shade, SDPG_World, 1.f);
}

void AEidolonEffects::StepTrail(AEidolonFighter* Fighter, FTrail& Trail, float Dt)
{
	for (FEdge& E : Trail.Edges) E.Age += Dt;
	Trail.Edges.RemoveAll([](const FEdge& E) { return E.Age > TrailLife; });
	const Eidolon::Animator& Anim = Fighter->Anim;
	const FTransform Now = Fighter->GetHand()->GetComponentTransform();
	const bool bCutting = Anim.Phase() > 0 && !Fighter->IsWearingArt() && Anim.LastMove() != "kick" && Anim.LastMove() != "club" && Anim.LastMove() != "bash" && Anim.LastMove() != "roar"; // a pack's own weapon moves differently from the hidden one
	if (bCutting)
	{
		if (Trail.Swing != Anim.SwingCount()) { Trail.Swing = Anim.SwingCount(); Trail.Edges.Reset(); Trail.Last = Now; }
		const int32 Steps = 5; // fill in between frames, or a fast blade leaves a jagged trail
		for (int32 i = 1; i <= Steps; ++i)
		{
			const float K = float(i) / Steps;
			FTransform At = Now;
			At.SetLocation(FMath::Lerp(Trail.Last.GetLocation(), Now.GetLocation(), K));
			At.SetRotation(FQuat::Slerp(Trail.Last.GetRotation(), Now.GetRotation(), K));
			FEdge E;
			E.Tip = At.TransformPosition(FVector(Fighter->WeaponReach, 0.f, 0.f));
			E.Inner = At.TransformPosition(FVector(Fighter->WeaponReach * (0.72f - 0.32f * Fighter->SwingImpact), 0.f, 0.f));
			E.Age = (1.f - K) * Dt;
			Trail.Edges.Add(E);
		}
	}
	Trail.Last = Now;
	const FLinearColor Colour = FMath::Lerp(FLinearColor(0.75f, 0.8f, 0.9f), FLinearColor(1.f, 0.5f, 0.12f), Fighter->SwingImpact);
	for (int32 i = 1; i < Trail.Edges.Num(); ++i)
	{
		const FEdge &A = Trail.Edges[i - 1], &B = Trail.Edges[i];
		const float Fade = 1.f - B.Age / TrailLife;
		Quad(A.Tip, B.Tip, B.Inner, A.Inner, Colour, Fade * Fade * (0.16f + 0.45f * Fighter->SwingImpact));
	}
}

void AEidolonEffects::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	const float Dt = FMath::Min(DeltaSeconds, 0.05f);
	Lines->Flush(); // redrawn from scratch each frame so that it can fade

	Trails.SetNum(Fighters.Num());
	for (int32 i = 0; i < Fighters.Num(); ++i)
	{
		AEidolonFighter* F = Fighters[i];
		if (!F) continue;
		StepTrail(F, Trails[i], Dt);
		if (F->Anim.TakeWhoosh()) Play(F->Anim.LastMove() == "whirl" ? Eidolon::ESound::Whirl : F->SwingImpact > 0.4f ? Eidolon::ESound::HeavyWhoosh : Eidolon::ESound::Whoosh, 0.35f + 0.5f * F->SwingImpact);
		if (F->Anim.TakeFootfall()) Play(Eidolon::ESound::Step, F->Anim.Scale > 1.1f ? 0.5f : 0.22f);
	}

	for (FSpark& S : Sparks)
	{
		S.Age += Dt;
		S.Speed.Z -= 900.f * Dt;
		S.Where += S.Speed * Dt;
		const float Fade = FMath::Clamp(1.f - S.Age / S.Life, 0.f, 1.f);
		Lines->DrawLine(S.Where, S.Where - S.Speed * 0.035f, S.Colour * (0.3f + 1.4f * Fade), SDPG_World, S.Width * Fade, 1.f);
	}
	Sparks.RemoveAll([](const FSpark& S) { return S.Age >= S.Life; });

	for (FShot& S : Shots)
	{
		if (S.Delay > 0.f) { S.Delay -= Dt; continue; }
		S.Age += Dt;
		const float K = FMath::Clamp(S.Age / S.Life, 0.f, 1.f);
		const FVector Head = FMath::Lerp(S.From, S.To, K), Tail = FMath::Lerp(S.From, S.To, FMath::Max(0.f, K - 0.3f));
		Lines->DrawLine(Tail, Head, S.Colour, SDPG_World, S.Width, 1.f);
		Lines->DrawLine(FMath::Lerp(Tail, Head, 0.6f), Head, S.Colour * 2.5f, SDPG_World, S.Width * 1.8f, 1.f);
	}
	Shots.RemoveAll([](const FShot& S) { return S.Delay <= 0.f && S.Age >= S.Life; });

	for (FWave& W : Shockwaves)
	{
		W.Age += Dt;
		const float K = FMath::Clamp(W.Age / 0.4f, 0.f, 1.f), Out = W.Radius * (1.f - FMath::Pow(1.f - K, 3.f)), In = FMath::Max(0.f, Out - W.Radius * 0.22f * (1.f - K));
		const int32 Parts = 40;
		for (int32 i = 0; i < Parts; ++i)
		{
			const float A = 2.f * PI * i / Parts, B = 2.f * PI * (i + 1) / Parts;
			const FVector Da(FMath::Cos(A), FMath::Sin(A), 0.f), Db(FMath::Cos(B), FMath::Sin(B), 0.f);
			Quad(W.Where + Da * Out, W.Where + Db * Out, W.Where + Db * In, W.Where + Da * In, W.Colour, 0.6f * FMath::Square(1.f - K));
		}
	}
	Shockwaves.RemoveAll([](const FWave& W) { return W.Age >= 0.4f; });
}
