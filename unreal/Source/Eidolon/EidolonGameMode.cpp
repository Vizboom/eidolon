#include "EidolonGameMode.h"

#include "Components/CapsuleComponent.h"
#include "EidolonHall.h"
#include "EidolonHero.h"
#include "EidolonHUD.h"
#include "Engine/World.h"
#include "GameFramework/Controller.h"

namespace
{
	const FVector HeroStart(-1200.f, 0.f, 100.f), WardenStart(500.f, 0.f, 140.f);
	const float HeroYaw = 0.f, WardenYaw = 180.f;
}

AEidolonGameMode::AEidolonGameMode()
{
	PrimaryActorTick.bCanEverTick = true;
	DefaultPawnClass = AEidolonHero::StaticClass();
	HUDClass = AEidolonHUD::StaticClass();
}

APawn* AEidolonGameMode::SpawnDefaultPawnFor_Implementation(AController* NewPlayer, AActor* StartSpot)
{
	// The project opens on the engine's empty map, so everything in it is made here before the hero appears.
	UWorld* World = GetWorld();
	FActorSpawnParameters Always;
	Always.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	if (!Warden)
	{
		World->SpawnActor<AEidolonHall>(FVector::ZeroVector, FRotator::ZeroRotator, Always);
		Warden = World->SpawnActor<AEidolonWarden>(WardenStart, FRotator(0.f, WardenYaw, 0.f), Always);
	}
	Always.Instigator = GetInstigator();
	Hero = World->SpawnActor<AEidolonHero>(HeroStart, FRotator(0.f, HeroYaw, 0.f), Always);
	StartBattle();
	return Hero;
}

void AEidolonGameMode::StartBattle()
{
	Battle.Random.State = static_cast<unsigned>(FMath::Rand()) + 1u;
	Battle.Reset(HeroStart.X / 100.f, HeroStart.Y / 100.f, FMath::DegreesToRadians(HeroYaw));
	Battle.AddWarden(WardenStart.X / 100.f, WardenStart.Y / 100.f, FMath::DegreesToRadians(WardenYaw));
	Battle.OnEvent = [this](const Eidolon::Event& Event) { Happened(Event); };
}

void AEidolonGameMode::ResetFight()
{
	if (!Hero || !Warden) return;
	Hero->ResetBody(HeroStart, HeroYaw);
	Warden->ResetBody(WardenStart, WardenYaw);
	Warden->ShowWarning(false);
	Floaters.Empty();
	NoticeLeft = 0.f;
	StartBattle();
}

AEidolonFighter* AEidolonGameMode::BodyOf(int32 Index) const
{
	if (Index == 0) return Hero;
	return Index == 1 ? Warden : nullptr;
}

void AEidolonGameMode::UseAbility(int32 Slot)
{
	if (!Hero || Battle.Units.empty()) return;
	if (const char* Why = Battle.Use(static_cast<Eidolon::EAbility>(Slot))) { Notice = ANSI_TO_TCHAR(Why); NoticeLeft = 1.2f; }
}

void AEidolonGameMode::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (!Hero || !Warden || Battle.Units.size() < 2) return;
	const float Dt = FMath::Min(DeltaSeconds, 0.05f);

	// Unreal owns where everyone stands; the battle decides everything else.
	for (int32 i = 0; i < 2; ++i)
	{
		const FVector At = BodyOf(i)->GetActorLocation();
		Battle.Units[i].X = At.X / 100.f;
		Battle.Units[i].Y = At.Y / 100.f;
	}
	Eidolon::Fighter& Me = Battle.Units[0];
	Me.Dir = FMath::DegreesToRadians(Hero->WantYaw);
	Battle.Step(Dt);

	if (!Hero->IsSteering()) Hero->WantYaw = FMath::RadiansToDegrees(Me.Dir);
	const Eidolon::Fighter& Foe = Battle.Units[1];
	const bool bWalking = Foe.WantX != 0.f || Foe.WantY != 0.f;
	if (bWalking) Warden->AddMovementInput(FVector(Foe.WantX, Foe.WantY, 0.f));
	Warden->WantYaw = FMath::RadiansToDegrees(bWalking ? FMath::Atan2(Foe.WantY, Foe.WantX) : Foe.Dir);
	Hero->bFighting = Battle.InCombat();
	Warden->bFighting = Foe.bEngaged;
	Warden->ShowWarning(Foe.Cast && Foe.Cast->bCone, FMath::RadiansToDegrees(Foe.CastDir), Foe.Cast ? Foe.Cast->Range : 0.f, Foe.Cast ? Foe.CastT / Foe.Cast->Cast : 0.f);

	NoticeLeft -= DeltaSeconds;
	for (FEidolonFloater& F : Floaters) F.Age += DeltaSeconds;
	Floaters.RemoveAll([](const FEidolonFloater& F) { return F.Age > 1.1f; });
}

void AEidolonGameMode::Happened(const Eidolon::Event& Event)
{
	AEidolonFighter *From = BodyOf(Event.Source), *To = BodyOf(Event.Target);
	if (!From) return;
	switch (Event.Type)
	{
	case Eidolon::EEvent::Swing: From->Anim.Strike(); break;
	case Eidolon::EEvent::Ability:
		From->Anim.StrikeAbility(Eidolon::GetAbility(Event.Ability).Id);
		if (!Eidolon::GetAbility(Event.Ability).bAround) From->WantYaw = FMath::RadiansToDegrees(Battle.Units[0].Dir);
		break;
	case Eidolon::EEvent::CastStart: From->Anim.WindUp(Event.Cast->bCone ? "haul" : "slam", Event.Cast->Cast); break;
	case Eidolon::EEvent::CastDone: From->Anim.Strike(); break;
	case Eidolon::EEvent::CastStop: From->Anim.CancelWindUp(); break;
	case Eidolon::EEvent::Dash: From->DashTo(FVector(Event.X, Event.Y, 0.f) * 100.f); break;
	case Eidolon::EEvent::Death:
		if (To) { To->bFallen = true; To->GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Pawn, ECR_Ignore); } // lies on the floor, but can be walked over
		break;
	case Eidolon::EEvent::Hit:
	{
		if (!To) break;
		const bool bHeavy = From == Warden || Event.Amount > Battle.Units[0].Stats.Power;
		const FVector Way = To->GetActorLocation() - From->GetActorLocation();
		// The core measures angles to the left, Unreal to the right.
		const float Relative = -FMath::DegreesToRadians(FMath::FindDeltaAngleDegrees(To->GetActorRotation().Yaw, Way.Rotation().Yaw));
		To->Anim.Flinch(Relative, (bHeavy ? 3.4f : 1.9f) * (Event.bCrit ? 1.5f : 1.f) / FMath::Square(FMath::Max(1.f, To->Anim.Scale)));
		const float Stop = (bHeavy ? 0.075f : 0.04f) + (Event.bCrit ? 0.035f : 0.f);
		From->Anim.Bite(Stop);
		To->Anim.Freeze(Stop * 0.7f);
		if (Hero) Hero->Shake((bHeavy ? 0.16f : 0.07f) + (Event.bCrit ? 0.08f : 0.f));
		const FLinearColor Colour = To == Hero ? FLinearColor(1.f, 0.25f, 0.2f) : Event.bCrit ? FLinearColor(1.f, 0.8f, 0.2f) : FLinearColor::White;
		Floaters.Add({To->GetActorLocation() + FVector(FMath::FRandRange(-30.f, 30.f), FMath::FRandRange(-30.f, 30.f), 130.f), FString::Printf(TEXT("%d%s"), FMath::RoundToInt(Event.Amount), Event.bCrit ? TEXT("!") : TEXT("")), Colour, 0.f});
		break;
	}
	}
}
