#include "EidolonGameMode.h"

#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "CollisionQueryParams.h"
#include "EidolonArmory.h"
#include "EidolonAtmosphere.h"
#include "EidolonCastle.h"
#include "EidolonEffects.h"
#include "EidolonFighter.h"
#include "EidolonHall.h"
#include "EidolonHero.h"
#include "EidolonHUD.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "HAL/IConsoleManager.h"
#include "Misc/ConfigCacheIni.h"
#include "RHI.h"

namespace
{
	/** Where T takes you, in order. The first is where the game begins. */
	struct FPlace { const TCHAR* Name; float X, Y, Z, Yaw; };
	// Each is at the way into its room, further from any enemy than he notices you.
	const FPlace Places[] = {
		{TEXT("The King's Gardens"), -16300.f, 0.f, 130.f, 0.f}, {TEXT("The Grand Parterre"), -12750.f, 1200.f, 580.f, -40.f}, {TEXT("The Forecourt"), -5200.f, 0.f, 1530.f, 0.f},
		{TEXT("The Fountain Court"), -1500.f, 0.f, 1530.f, 0.f}, {TEXT("The Great Hall"), 2400.f, 0.f, 1560.f, 0.f}, {TEXT("The Music Room"), 5300.f, 1650.f, 1640.f, 90.f},
		{TEXT("The King's Library"), 4050.f, -2850.f, 1020.f, 0.f}, {TEXT("The Wine Cellar"), 1000.f, -4450.f, 640.f, 180.f}, {TEXT("Throne of the Hollow King"), 8300.f, 0.f, 1800.f, 0.f},
		{TEXT("The Broken Vault"), 10050.f, 4000.f, 170.f, 0.f}, {TEXT("The Undercroft: Settling Hall"), -2650.f, 20000.f, -6480.f, 0.f}, {TEXT("The Undercroft: Charnel Stores"), -700.f, 17900.f, -6600.f, -90.f},
		{TEXT("The Undercroft: Rendering Vats"), -700.f, 22350.f, -6720.f, 90.f}, {TEXT("The Undercroft: Warden Cells"), 2300.f, 20000.f, -7090.f, 0.f}, {TEXT("The Undercroft: The Sump"), 8250.f, 21050.f, -7980.f, 0.f}};
	const int32 GreatHall = 4;
	/** Those of the Places where the loot can be got out: the gate, the fountain court, the wine cellar, the broken vault, and two in the undercroft. */
	const int32 WaysOut[] = {0, 3, 7, 9, 10, 13};
	const TCHAR* const HeroSection = TEXT("Eidolon.Hero");
	/** The armory: the middle of its floor, far from anything in the castle. The dais is there, and the portrait camera looks at it from -X. */
	const FVector Hearth(-60000.f, 0.f, 20000.f);
	const float PortraitAway = 490.f, PortraitHigh = 101.f, PortraitWide = 50.f, DaisHigh = 7.f;
	/** In the order of Eidolon::Loot::EHero: what each holds, and where they stand from the middle of the floor. */
	struct FStand { const TCHAR *Who, *Right, *Left; float X, Y; };
	const FStand HeroStands[] = {{TEXT("Warrior"), TEXT("IronSword"), TEXT(""), 0.f, 0.f}, {TEXT("Paladin"), TEXT("IronHammer"), TEXT("WoodShield"), 280.f, -320.f},
		{TEXT("Priest"), TEXT("PlainStaff"), TEXT(""), 280.f, 320.f}, {TEXT("Mage"), TEXT("CrookedStaff"), TEXT(""), 0.f, -470.f},
		{TEXT("Ranger"), TEXT("WoodArrow"), TEXT("Longbow"), 0.f, 470.f}, {TEXT("Druid"), TEXT("GnarledStaff"), TEXT(""), -260.f, 500.f}};
	/**
	 * The bosses, in the order of Eidolon::Boss: how much bigger than a man, the weapon and how far it reaches from the hand, whether it has no point to thrust with,
	 * where each waits (the floor, from browser/src/maps.js), the way it faces, and the colour of what it casts.
	 */
	struct FLair { float Size; const TCHAR* Weapon; float Reach; bool bBlunt; float X, Y, Floor, Yaw; FLinearColor Magic; };
	const FLair Lairs[] = {
		{1.35f, TEXT("GreatAxe"), 95.f, false, -7900.f, 4400.f, 900.f, -90.f, FLinearColor(0.8f, 0.55f, 0.3f)},
		{1.5f, TEXT("CaskMallet"), 60.f, true, 200.f, -5100.f, 500.f, 180.f, FLinearColor(0.45f, 0.6f, 0.15f)},
		{1.4f, TEXT("BoarSpear"), 130.f, false, 900.f, 1800.f, 1400.f, -155.f, FLinearColor(0.8f, 0.55f, 0.3f)},
		{1.35f, TEXT("CantorStaff"), 95.f, true, 5300.f, 4250.f, 1520.f, -90.f, FLinearColor(0.35f, 0.65f, 1.f)},
		{1.75f, TEXT("KingSword"), 155.f, false, 11900.f, 0.f, 1800.f, 180.f, FLinearColor(0.55f, 0.15f, 0.8f)},
		{1.45f, TEXT("Pitchfork"), 115.f, false, -10900.f, 26100.f, -6400.f, -90.f, FLinearColor(0.45f, 0.6f, 0.15f)},
		{1.6f, TEXT("MeatHook"), 65.f, false, 500.f, 15400.f, -6900.f, 180.f, FLinearColor(0.7f, 0.2f, 0.15f)},
		{1.65f, TEXT("SpikedMaul"), 70.f, true, 5840.f, 20000.f, -7500.f, 180.f, FLinearColor(0.55f, 0.65f, 0.75f)},
		{1.7f, TEXT("GraveStaff"), 85.f, true, 11400.f, 20000.f, -8100.f, 180.f, FLinearColor(0.4f, 1.f, 0.2f)},
		{1.7f, TEXT(""), 0.f, true, 600.f, 24600.f, -7000.f, 180.f, FLinearColor(1.f, 0.75f, 0.2f)}};
	const float HeroYaw = 0.f, WardenYaw = 180.f, PaladinYaw = 0.f;
	const int32 AbilityCount = static_cast<int32>(Eidolon::EAbility::BarCount);
	using Eidolon::Spells::EAura;
	using Eidolon::Spells::ESchool;
	FVector FeetOf(const AEidolonFighter* Who) { return Who->GetActorLocation() - FVector(0.f, 0.f, Who->GetCapsuleComponent()->GetScaledCapsuleHalfHeight() - 2.f); }
	/** The side of his chest that faces whoever is attacking him, where a blow would show. */
	FVector NearSide(const AEidolonFighter* From, const AEidolonFighter* To)
	{
		return To->GetActorLocation() + (From->GetActorLocation() - To->GetActorLocation()).GetSafeNormal2D() * To->GetCapsuleComponent()->GetScaledCapsuleRadius() * 0.8f + FVector(0.f, 0.f, 25.f);
	}
	const FLinearColor Ember(1.f, 0.55f, 0.15f), Blood(0.8f, 0.05f, 0.03f), Gold(1.f, 0.8f, 0.2f);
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
	if (!Paladin)
	{
		bCastle = AEidolonCastle::IsImported();
		Air = World->SpawnActor<AEidolonAtmosphere>(FVector::ZeroVector, FRotator::ZeroRotator, Always);
		if (bCastle)
		{
			AEidolonCastle* Castle = World->SpawnActor<AEidolonCastle>(FVector::ZeroVector, FRotator::ZeroRotator, Always);
			if (Air) Air->Watch(Castle);
			StartAt(0);
		}
		else
		{
			World->SpawnActor<AEidolonHall>(FVector::ZeroVector, FRotator::ZeroRotator, Always);
			UE_LOG(LogTemp, Error, TEXT("Eidolon: the castle has not been imported, so this is the plain hall"));
		}
		// The castle has its own enemies, where the maps put them. The plain hall has a warden and two guards.
		if (!bCastle)
		{
			Warden = World->SpawnActor<AEidolonWarden>(WardenStart, FRotator(0.f, WardenYaw, 0.f), Always);
			for (float Side : {-1.f, 1.f})
			{
				AEidolonGuard* Guard = World->SpawnActor<AEidolonGuard>(FVector(GuardStart.X, GuardStart.Y * Side, GuardStart.Z), FRotator(0.f, WardenYaw, 0.f), Always);
				if (!Guard) continue;
				Guard->Anim.Random.State = static_cast<unsigned>(FMath::Rand()) + 1u; // so that they do not move as one
				Guards.Add(Guard);
			}
		}
		FString Kept;
		if (GConfig->GetString(HeroSection, TEXT("Progress"), Kept, GGameUserSettingsIni)) Career.Load(std::string(TCHAR_TO_ANSI(*Kept)));
		Chance.State = static_cast<unsigned>(FMath::Rand()) + 1u;
		if (bCastle) for (int32 Way : WaysOut) Exits.Add(FVector(Places[Way].X, Places[Way].Y, Places[Way].Z));
		else Exits.Add(HeroStart);
		Paladin = World->SpawnActor<AEidolonPaladin>(PaladinStart, FRotator(0.f, PaladinYaw, 0.f), Always);
		if (bCastle) { SpawnBosses(); SpawnMobs(); }
		Furnish();
	}
	if (!Effects)
	{
		Effects = World->SpawnActor<AEidolonEffects>(FVector::ZeroVector, FRotator::ZeroRotator, Always);
		if (Warden) Effects->Watch(Warden);
		for (AEidolonGuard* Guard : Guards) Effects->Watch(Guard);
		for (int32 i = 0; i < Bosses.Num(); ++i) Effects->Watch(Bosses[i], Homes[i].Magic);
		for (AEidolonBoss* Mob : Mobs) Effects->Watch(Mob);
		Effects->Watch(Paladin, Gold);
		if (Air) Air->Borrow(Effects);
	}
	Hero = World->SpawnActor<AEidolonHero>(HeroStart, FRotator(0.f, HeroYaw, 0.f), Always);
	Effects->Watch(Hero);
	// Friends slip past each other, so that he never blocks the way.
	Hero->GetCapsuleComponent()->IgnoreActorWhenMoving(Paladin, true);
	Paladin->GetCapsuleComponent()->IgnoreActorWhenMoving(Hero, true);
	StartBattle();
	UE_LOG(LogTemp, Display, TEXT("Eidolon: ray tracing %s"), GRHISupportsRayTracing ? TEXT("available") : TEXT("not available"));
	Note(TEXT("at the start"));
	NoteIn = 5.f;
	GoHome();
	return Hero;
}

void AEidolonGameMode::Furnish()
{
	static_assert(UE_ARRAY_COUNT(HeroStands) == Eidolon::Loot::HeroCount, "a place for each hero");
	UWorld* World = GetWorld();
	FActorSpawnParameters Always;
	Always.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	Armory = World->SpawnActor<AEidolonArmory>(Hearth, FRotator::ZeroRotator, Always);
	Portrait = World->SpawnActor<ACameraActor>(Hearth + FVector(-PortraitAway, 0.f, PortraitHigh), FRotator::ZeroRotator, Always);
	if (Portrait) Portrait->GetCameraComponent()->bConstrainAspectRatio = false; // no black bars
	for (int32 i = 0; i < AEidolonArmory::DummyCount; ++i)
	{
		const FVector At = Hearth + AEidolonArmory::DummyAt(i) + FVector(0.f, 0.f, 95.f);
		const FRotator Facing(0.f, (Hearth + FVector(-450.f, 0.f, 95.f) - At).Rotation().Yaw, 0.f);
		if (AEidolonDummy* Dummy = World->SpawnActor<AEidolonDummy>(At, Facing, Always)) Dummies.Add(Dummy);
	}
	// The last has been knocked about until there is little left of it, for the blows that only finish.
	if (Dummies.Num() == AEidolonArmory::DummyCount) Dummies.Last()->Title = TEXT("Battered Dummy");
	ShowDummies();
	for (const FStand& One : HeroStands)
	{
		// Each looks towards the middle of the room's near end, where the hero comes in.
		// The warrior is the one walking about, so their second self waits out of sight under the floor until wanted on the dais.
		const FVector At = Hearth + FVector(One.X, One.Y, &One == HeroStands ? -403.f : 97.f);
		const FTransform Where(FRotator(0.f, (Hearth + FVector(-450.f, 0.f, 97.f) - At).Rotation().Yaw, 0.f), At);
		AEidolonCompanion* Figure = World->SpawnActorDeferred<AEidolonCompanion>(AEidolonCompanion::StaticClass(), Where, nullptr, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
		if (Figure)
		{
			Figure->Become(One.Who, One.Right, One.Left);
			Figure->FinishSpawning(Where);
		}
		Companions.Add(Figure); // in its place even if it could not be made
		Stands.Add(Where);
	}
}

void AEidolonGameMode::Arrange()
{
	for (int32 i = 0; i < Companions.Num() && i < Stands.Num(); ++i)
	{
		AEidolonCompanion* Figure = Companions[i];
		if (!IsValid(Figure)) continue;
		const bool bShown = Pane != 0 && i == Career.Hero;
		const FRotator Facing = bShown ? FRotator(0.f, 180.f, 0.f) : Stands[i].Rotator();
		Figure->SetActorHiddenInGame(i == Eidolon::Loot::HeroWarrior && !bShown);
		Figure->bStill = bShown;
		Figure->WantYaw = Facing.Yaw;
		Figure->GetCharacterMovement()->StopMovementImmediately();
		Figure->SetActorLocationAndRotation(bShown ? Hearth + FVector(0.f, 0.f, DaisHigh + 95.f) : Stands[i].GetLocation(), Facing, false, nullptr, ETeleportType::TeleportPhysics);
		if (Hero) Figure->GetCapsuleComponent()->IgnoreActorWhenMoving(Hero, bShown);
		if (Hero) Hero->GetCapsuleComponent()->IgnoreActorWhenMoving(Figure, bShown);
	}
}

void AEidolonGameMode::Dress()
{
	if (Hero) Hero->Wear(Eidolon::Loot::HeroWarrior, Career.Worn[Eidolon::Loot::HeroWarrior]);
	if (Paladin) Paladin->Wear(Eidolon::Loot::HeroPaladin, Career.Worn[Eidolon::Loot::HeroPaladin]); // for looks: only the warrior's counts
	for (int32 i = 0; i < Companions.Num() && i < Eidolon::Loot::HeroCount; ++i)
		if (IsValid(Companions[i])) Companions[i]->Wear(i, Career.Worn[i]);
}

void AEidolonGameMode::GoHome()
{
	if (!Hero) return;
	bHome = true;
	Pane = 0;
	Delve = Eidolon::Loot::Run();
	if (Career.Offers.empty()) Career.FillBoard();
	Hero->SetActorHiddenInGame(false);
	Hero->ResetBody(Hearth + FVector(-560.f, 0.f, 97.f), 0.f);
	if (AController* Player = Hero->GetController()) Player->SetControlRotation(FRotator(-8.f, 0.f, 0.f));
	CullIn = 0.f;
	if (Armory) Armory->Show(Career.Built);
	ShowDummies();
	Arrange();
	Dress();
}

void AEidolonGameMode::Show(int32 Which)
{
	if (!bHome) Which = 0;
	if (Which == Pane || !Hero) return;
	const bool bWas = Pane != 0, bNow = Which != 0;
	Pane = Which;
	if (bWas == bNow) return;
	PaneFor = 0.f;
	if (bNow) Rest();
	Hero->GetCharacterMovement()->StopMovementImmediately();
	Hero->SetActorHiddenInGame(bNow);
	Arrange();
	if (APlayerController* Player = Cast<APlayerController>(Hero->GetController()))
	{
		AActor* To = bNow && Portrait ? static_cast<AActor*>(Portrait) : static_cast<AActor*>(Hero);
		Player->SetViewTargetWithBlend(To, 0.35f);
	}
}

void AEidolonGameMode::Frame()
{
	APlayerController* Player = Hero ? Cast<APlayerController>(Hero->GetController()) : nullptr;
	if (!Player || !Portrait) return;
	int32 Wide = 0, High = 0;
	Player->GetViewportSize(Wide, High);
	FVector2D Head, Foot;
	if (Wide <= 0 || High <= 0 || !Player->ProjectWorldLocationToScreen(Hearth + FVector(0.f, 0.f, 185.f), Head) || !Player->ProjectWorldLocationToScreen(Hearth, Foot)) return;
	// The interface is laid out for 1920 by 1080 and shrunk to fit. A man on the dais is to stand as tall in it as he does at that size with the camera as it starts.
	const float Shrunk = FMath::Min(Wide / 1920.f, High / 1080.f), Want = 185.f / PortraitAway * 960.f / FMath::Tan(FMath::DegreesToRadians(PortraitWide / 2.f)) * Shrunk, Got = Foot.Y - Head.Y;
	if (Got < 20.f || FMath::Abs(Got / Want - 1.f) < 0.01f) return;
	UCameraComponent* Lens = Portrait->GetCameraComponent();
	const float Spread = FMath::Tan(FMath::DegreesToRadians(Lens->FieldOfView / 2.f)) * Got / Want;
	Lens->SetFieldOfView(FMath::Clamp(FMath::RadiansToDegrees(FMath::Atan(Spread)) * 2.f, 20.f, 110.f));
}

void AEidolonGameMode::TurnFigure(float Radians)
{
	AEidolonCompanion* Figure = Companions.IsValidIndex(Career.Hero) ? Companions[Career.Hero] : nullptr;
	if (Pane == 0 || !IsValid(Figure)) return;
	// Dragging to the right brings their front round to the right.
	const float Yaw = Figure->GetActorRotation().Yaw - FMath::RadiansToDegrees(Radians);
	Figure->WantYaw = Yaw;
	Figure->SetActorRotation(FRotator(0.f, Yaw, 0.f));
}

void AEidolonGameMode::Manage(const Eidolon::Ui::Orders& Do)
{
	const int32 Who = Career.Hero;
	if (!Eidolon::Ui::Apply(Career, Do, Chance)) return;
	KeepCareer(true);
	if (!bHome) return;
	if (Career.Hero != Who) Arrange();
	if (Armory) Armory->Show(Career.Built);
	Dress();
	// Newly built dummies join at once, and a change of gear or talents tells on the next blow.
	if ((FirstDummy >= 0) != Career.Built[Eidolon::Loot::StationDummies])
	{
		ShowDummies();
		StartBattle();
	}
	else if (!Battle.Units.empty())
	{
		Battle.Build = Eidolon::Loot::BuildFor(Career, Eidolon::Loot::HeroWarrior);
		Battle.Arm();
	}
}

void AEidolonGameMode::ShowDummies()
{
	for (AEidolonDummy* Dummy : Dummies) Dummy->SetDormant(!Career.Built[Eidolon::Loot::StationDummies]);
}

void AEidolonGameMode::Rest()
{
	Floaters.Empty();
	if (FirstDummy < 0 || Battle.Units.empty()) return;
	Eidolon::Fighter& Me = Battle.Units[0];
	Me.Target = -1;
	Me.bAuto = false;
	Me.Pending = Me.Queued = Eidolon::EAbility::Count;
	Me.BlowT = -1.f;
	for (int32 i = 0; i < Dummies.Num(); ++i)
	{
		Battle.Units[FirstDummy + i].bEngaged = false;
		Dummies[i]->SetOutlined(false);
	}
	Hero->bFighting = Hero->bAlert = false;
}

void AEidolonGameMode::Practise(float Dt)
{
	// The paladin is far off in the castle, and takes no part in this.
	Battle.Units[FriendIndex()].bAlive = false;
	const auto Place_ = [this](int32 Index)
	{
		const FVector At = BodyOf(Index)->GetActorLocation();
		Battle.Units[Index].X = At.X / 100.f;
		Battle.Units[Index].Y = At.Y / 100.f;
		Battle.Units[Index].Z = At.Z / 100.f;
	};
	Place_(0);
	for (int32 i = 0; i < Dummies.Num(); ++i) Place_(FirstDummy + i);
	Eidolon::Fighter& Me = Battle.Units[0];
	Me.Dir = FMath::DegreesToRadians(Hero->WantYaw);
	Battle.Step(Dt);
	if (!Hero->IsSteering()) Hero->WantYaw = FMath::RadiansToDegrees(Me.Dir);
	Hero->bFighting = Battle.InCombat();
	Hero->bAlert = Me.Target >= 0;
	for (int32 i = 0; i < Dummies.Num(); ++i) Dummies[i]->SetOutlined(Me.Target == FirstDummy + i);
	WatchCooldowns(Dt);
}

int32 AEidolonGameMode::NearStation() const
{
	if (!bHome || Pane != 0 || !Hero) return -1;
	const FVector Here = Hero->GetActorLocation() - Hearth;
	int32 Near = -1;
	float Best = 240.f;
	for (int32 i = 0; i < Eidolon::Loot::StationCount; ++i)
	{
		// Once the dummies are up they are for hitting, not for reading about.
		if (i == Eidolon::Loot::StationDummies && Career.Built[i]) continue;
		const float Away = FVector::Dist2D(Here, AEidolonArmory::StationAt(i));
		if (Away < Best) { Best = Away; Near = i; }
	}
	return Near;
}

bool AEidolonGameMode::NearBoard() const
{
	return bHome && Pane == 0 && Hero && FVector::Dist2D(Hero->GetActorLocation() - Hearth, AEidolonArmory::BoardAt()) < 240.f;
}

void AEidolonGameMode::Drink(int32 Slot)
{
	if (!CanFight() || !Hero || Battle.Units.empty() || Slot < 0 || Slot >= Eidolon::Loot::BeltSlots) return;
	const int32 Item = Career.Belt[Slot];
	if (Item < 0) return;
	// Out on a run it is used up. At the dummies it is only a taste, so long as there is one to hand.
	if ((bHome ? Career.Count(Item) : Eidolon::Loot::Carried(Delve, Item)) == 0) { Notice = TEXT("None left"); NoticeLeft = 1.2f; bTravelled = false; return; }
	if (const char* Why = Battle.Drink(Item - Eidolon::Loot::FirstPotion)) { Notice = ANSI_TO_TCHAR(Why); NoticeLeft = 1.2f; bTravelled = false; return; }
	if (!bHome) Eidolon::Loot::Use(Delve, Item);
	Effects->Play(Eidolon::ESound::Combo, 0.6f);
	Float(Hero, ANSI_TO_TCHAR(Eidolon::Loot::Item(Item).Name), Gold, 1.2f, 190.f);
}

void AEidolonGameMode::SetOut()
{
	if (!bHome || !Hero || !Eidolon::Loot::CanGoOut(Career.Hero)) return;
	Show(0);
	// Straight to the hero: a blend would sweep half a kilometre across the castle.
	if (APlayerController* Player = Cast<APlayerController>(Hero->GetController())) Player->SetViewTargetWithBlend(Hero, 0.f);
	bHome = false;
	Delve = Eidolon::Loot::SetOut(Career); // with the bag, or the potions on the belt
	BeginAgain(0); // everyone back to their places, with the hero's training and gear as they are now
	CullIn = 0.f;
	if (AController* Player = Hero->GetController()) Player->SetControlRotation(FRotator(-12.f, HeroYaw, 0.f));
	Announce(Places[0].Name, 3.f, true);
}

void AEidolonGameMode::Linger(float Dt)
{
	// Should he somehow get out of the room, there is only a long way down.
	if (Hero->GetActorLocation().Z < Hearth.Z - 500.f) Hero->ResetBody(Hearth + FVector(-560.f, 0.f, 97.f), 0.f);
	Dress(); // those not yet ready when he came in are dressed as soon as they are
	PaneFor += Dt;
	if (Pane != 0 && PaneFor > 0.5f) Frame(); // once the camera has arrived
	Cull(Dt);
	Glances();
}

void AEidolonGameMode::SpawnBosses()
{
	static_assert(UE_ARRAY_COUNT(Lairs) == 10, "one lair for each boss in Core/Bosses.inl");
	for (int32 i = 0; i < Eidolon::BossCount() && i < static_cast<int32>(UE_ARRAY_COUNT(Lairs)); ++i)
	{
		const bool bBuilt = !(Lairs[i].Floor < -3000.f && Lairs[i].X < -3760.f); // Mudgett waits outside the drains, where no castle is built yet
		if (!bBuilt) continue;
		if (!AEidolonBoss::IsImported(i))
		{
			UE_LOG(LogTemp, Warning, TEXT("Eidolon: %s has no model yet, so is not here"), ANSI_TO_TCHAR(Eidolon::Boss(i).Title));
			continue;
		}
		const FLair& Lair = Lairs[i];
		const FTransform Where(FRotator(0.f, Lair.Yaw, 0.f), FVector(Lair.X, Lair.Y, Lair.Floor + 100.f * Lair.Size + 80.f));
		AEidolonBoss* Boss = GetWorld()->SpawnActorDeferred<AEidolonBoss>(AEidolonBoss::StaticClass(), Where, nullptr, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
		if (!Boss) continue;
		Boss->Become(i, Lair.Size, Lair.Weapon, Lair.Reach, Lair.bBlunt);
		Boss->FinishSpawning(Where);
		Bosses.Add(Boss);
		Homes.Add({i, Where.GetLocation(), Lair.Yaw, Lair.Magic, 0});

		bool bModels = true;
		for (const Eidolon::Helpers& Help : Eidolon::Boss(i).Help) bModels = bModels && (!Help.Mob || AEidolonBoss::IsMobImported(Eidolon::FindMob(Help.Mob)));
		if (!bModels) { UE_LOG(LogTemp, Warning, TEXT("Eidolon: %s is alone, because his helpers have not been imported"), ANSI_TO_TCHAR(Eidolon::Boss(i).Title)); continue; }
		// The battle decides who they are and where they stand.
		Eidolon::Battle Plan;
		Plan.Reset(0.f, 0.f, 0.f);
		const int32 First = Mobs.Num();
		bool bAll = true;
		for (size_t u = static_cast<size_t>(Plan.AddBoss(i, Lair.X / 100.f, Lair.Y / 100.f, FMath::DegreesToRadians(Lair.Yaw))) + 1; bAll && u < Plan.Units.size(); ++u) bAll = PlaceMob(Plan.Units[u], Lair.Floor);
		while (!bAll && Mobs.Num() > First) { Mobs.Pop()->Destroy(); Posts.Pop(); } // all of them or none, so that bodies and battle agree
		Homes.Last().Helpers = Mobs.Num() - First;
	}
}

bool AEidolonGameMode::PlaceMob(const Eidolon::Fighter& Unit, float Floor)
{
	const Eidolon::MobDef& Mob = Eidolon::Mob(Unit.Mob);
	const bool bLow = Mob.Style == Eidolon::EStyle::Beast || FString(ANSI_TO_TCHAR(Mob.Model)) == TEXT("Curdle"); // a dog or a slime
	FEidolonPost Post;
	Post.At = FVector(Unit.X * 100.f, Unit.Y * 100.f, Floor + (bLow ? Mob.Stats.Radius * 100.f : 110.f));
	Post.Yaw = FMath::RadiansToDegrees(Unit.Dir);
	Post.bPiece = Unit.bDormant;
	const FTransform Where(FRotator(0.f, Post.Yaw, 0.f), Post.At);
	AEidolonBoss* Body = GetWorld()->SpawnActorDeferred<AEidolonBoss>(AEidolonBoss::StaticClass(), Where, nullptr, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
	if (!Body) { UE_LOG(LogTemp, Error, TEXT("Eidolon: could not make a %s"), ANSI_TO_TCHAR(Mob.Id)); return false; }
	Body->BecomeMob(Unit.Mob);
	Body->FinishSpawning(Where);
	if (Post.bPiece) Body->SetDormant(true);
	Mobs.Add(Body);
	Posts.Add(Post);
	return true;
}

void AEidolonGameMode::SpawnMobs()
{
	// The battle decides what each enemy breaks into, so it is asked first who there will be.
	Eidolon::Battle Plan;
	Plan.Reset(0.f, 0.f, 0.f);
	TSet<FString> Lacking;
	for (int32 i = 0; i < Eidolon::SpotCount(); ++i)
	{
		const Eidolon::MobSpot& Spot = Eidolon::Spot(i);
		const int32 Which = Eidolon::FindMob(Spot.Mob);
		if (Which < 0) continue;
		if (!AEidolonBoss::IsMobImported(Which)) { Lacking.Add(ANSI_TO_TCHAR(Eidolon::Mob(Which).Model)); continue; }
		Stations.Add(i);
		const size_t First = Plan.Units.size();
		Plan.AddMob(Which, Spot.X, Spot.Y, FMath::DegreesToRadians(Spot.Yaw), Spot.Pack);
		for (size_t u = First; u < Plan.Units.size(); ++u)
		{
			if (!PlaceMob(Plan.Units[u], Spot.Z * 100.f)) { Stations.Pop(); return; }
		}
	}
	for (const FString& Model : Lacking) UE_LOG(LogTemp, Warning, TEXT("Eidolon: %s has not been imported, so whoever wears it is not here"), *Model);
}

void AEidolonGameMode::Cull(float Dt)
{
	if ((CullIn -= Dt) > 0.f || !Hero) return;
	CullIn = 0.4f;
	const FVector Here = Hero->GetActorLocation();
	for (int32 i = 0; i < Bodies.Num(); ++i)
	{
		AEidolonFighter* Body = Bodies[i];
		if (!Mobs.Contains(Body) || Body->IsDormant()) continue;
		const Eidolon::Fighter& One = Battle.Units[i];
		const FVector Gap = Body->GetActorLocation() - Here;
		const bool bNear = One.bEngaged || (Gap.Size2D() < 4000.f && FMath::Abs(Gap.Z) < 1500.f);
		Body->SetActorHiddenInGame(!One.bEngaged && (Gap.Size2D() > 9000.f || FMath::Abs(Gap.Z) > 4000.f));
		Body->SetActorTickInterval(bNear ? 0.f : 0.1f);
		Body->GetCharacterMovement()->SetComponentTickEnabled(bNear);
	}
}

void AEidolonGameMode::Glances()
{
	const auto Eyes = [](const AActor* Who) { return Who->GetActorLocation() + FVector(0.f, 0.f, 60.f); };
	// The hero and the paladin look to their enemy. Enemies look to whoever they are after, or watch the hero come near.
	for (int32 i = 0; i < Bodies.Num(); ++i)
	{
		const Eidolon::Fighter& One = Battle.Units[i];
		AEidolonFighter* Seen = One.Target > 0 || (!One.bAlly && One.Target == 0) ? BodyOf(One.Target) : nullptr;
		if (Seen && !Battle.Units[One.Target].bAlive) Seen = nullptr;
		if (!Seen && !One.bAlly && FVector::DistSquared(Bodies[i]->GetActorLocation(), Hero->GetActorLocation()) < FMath::Square(1400.f)) Seen = Hero;
		if (Seen && Seen != Bodies[i]) Bodies[i]->Watch(Eyes(Seen));
		else Bodies[i]->WatchNothing();
	}
	// The others look up when he stops by them.
	for (AEidolonCompanion* Companion : Companions)
	{
		if (!IsValid(Companion)) continue;
		if (Companion->bStill) { Companion->WatchNothing(); continue; } // on show: the head stays put while the body is turned
		if (FVector::DistSquared(Companion->GetActorLocation(), Hero->GetActorLocation()) < FMath::Square(600.f)) Companion->Watch(Eyes(Hero));
		else Companion->WatchNothing();
	}
}

void AEidolonGameMode::Announce(const FString& Text, float Seconds, bool bGood)
{
	Notice = Text;
	NoticeLeft = Seconds;
	bTravelled = bGood; // gold for good news, red for bad
}

void AEidolonGameMode::StartAt(int32 Index)
{
	Place = Index;
	HeroStart = FVector(Places[Index].X, Places[Index].Y, Places[Index].Z);
	PaladinStart = HeroStart + FVector(-60.f, -200.f, 0.f);
}

void AEidolonGameMode::Travel()
{
	if (!bCastle || bHome || !Hero || Hero->bFallen) return;
	if (Battle.InCombat()) { Notice = TEXT("Not while you are fighting"); NoticeLeft = 1.5f; bTravelled = false; return; }
	if (!Abandon(1)) return;
	GoTo((Place + 1) % UE_ARRAY_COUNT(Places));
}

void AEidolonGameMode::GoTo(int32 Index)
{
	Place = Index;
	const FPlace& To = Places[Index];
	Hero->GetCharacterMovement()->StopMovementImmediately();
	Hero->SetActorLocation(FVector(To.X, To.Y, To.Z), false, nullptr, ETeleportType::TeleportPhysics);
	Hero->WantYaw = To.Yaw;
	Hero->SetActorRotation(FRotator(0.f, To.Yaw, 0.f));
	if (AController* Player = Hero->GetController()) Player->SetControlRotation(FRotator(-12.f, To.Yaw, 0.f));
	BringPaladin();
	Notice = To.Name;
	bTravelled = true;
	NoticeLeft = 3.f;
}

void AEidolonGameMode::BringPaladin()
{
	// From where the hero stands towards his left shoulder, stopping at anything in the way.
	Paladin->GetCharacterMovement()->StopMovementImmediately();
	Paladin->SetActorLocation(Hero->GetActorLocation() + FVector(0.f, 0.f, 5.f), false, nullptr, ETeleportType::TeleportPhysics);
	Paladin->SetActorLocation(Paladin->GetActorLocation() - Hero->GetActorRightVector() * 170.f - Hero->GetActorForwardVector() * 60.f, true, nullptr, ETeleportType::TeleportPhysics);
	ApartFor = 0.f;
}

void AEidolonGameMode::SetRayTracing(bool bOn, bool bSay)
{
	IConsoleVariable* Force = IConsoleManager::Get().FindConsoleVariable(TEXT("r.RayTracing.ForceAllRayTracingEffects"));
	const bool bCan = GRHISupportsRayTracing && Force;
	if (bCan) Force->Set(bOn ? -1 : 0, ECVF_SetByConsole); // -1 leaves each effect as the config has it
	// Without rays, light still bounces off whatever is on the screen.
	if (IConsoleVariable* Bounce = IConsoleManager::Get().FindConsoleVariable(TEXT("r.SSGI.Enable"))) Bounce->Set(bCan && bOn ? 0 : 1, ECVF_SetByConsole);
	if (!bSay) return;
	bTravelled = false;
	NoticeLeft = 2.5f;
	Notice = !bCan ? TEXT("Ray tracing is not available on this PC") : bOn ? TEXT("Ray tracing on") : TEXT("Ray tracing off");
}

void AEidolonGameMode::SetDetail(int32 Level) { if (Effects) Effects->SetQuality(Level); }
void AEidolonGameMode::SetLight(float Brightness, float Bloom) { if (Air) Air->Prefer(Brightness, Bloom); }
void AEidolonGameMode::Click() { if (Effects) Effects->Play(Eidolon::ESound::Ready, 0.3f); }

void AEidolonGameMode::StartBattle()
{
	Battle.Random.State = static_cast<unsigned>(FMath::Rand()) + 1u;
	Battle.Build = Eidolon::Loot::BuildFor(Career, Eidolon::Loot::HeroWarrior);
	Battle.FoeLevel = Career.Level; // they keep pace with him
	Battle.Reset(HeroStart.X / 100.f, HeroStart.Y / 100.f, FMath::DegreesToRadians(HeroYaw));
	if (Warden) Battle.AddWarden(WardenStart.X / 100.f, WardenStart.Y / 100.f, FMath::DegreesToRadians(WardenYaw));
	for (int32 i = 0; i < Guards.Num(); ++i) Battle.AddGuard(GuardStart.X / 100.f, GuardStart.Y * (i ? 1.f : -1.f) / 100.f, FMath::DegreesToRadians(WardenYaw), 1);
	int32 Post = 0;
	for (const FEidolonBossHome& Home : Homes)
	{
		const int32 Id = Battle.AddBoss(Home.Which, Home.At.X / 100.f, Home.At.Y / 100.f, FMath::DegreesToRadians(Home.Yaw), Home.Helpers > 0);
		Battle.Units[Id].Z = Home.At.Z / 100.f;
		for (size_t u = static_cast<size_t>(Id) + 1; u < Battle.Units.size() && Post < Posts.Num(); ++u) Battle.Units[u].Z = Posts[Post++].At.Z / 100.f;
	}
	for (int32 Station : Stations)
	{
		const Eidolon::MobSpot& Spot = Eidolon::Spot(Station);
		const size_t First = Battle.Units.size();
		Battle.AddMob(Eidolon::FindMob(Spot.Mob), Spot.X, Spot.Y, FMath::DegreesToRadians(Spot.Yaw), Spot.Pack);
		for (size_t u = First; u < Battle.Units.size() && Post < Posts.Num(); ++u) Battle.Units[u].Z = Posts[Post++].At.Z / 100.f;
	}
	Bodies.Reset();
	Bodies.Add(Hero);
	if (Warden) Bodies.Add(Warden);
	for (AEidolonGuard* Guard : Guards) Bodies.Add(Guard);
	int32 Placed = 0;
	for (int32 i = 0; i < Bosses.Num(); ++i)
	{
		Bodies.Add(Bosses[i]);
		for (int32 k = 0; k < Homes[i].Helpers; ++k) Bodies.Add(Mobs[Placed++]);
	}
	while (Placed < Mobs.Num()) Bodies.Add(Mobs[Placed++]);
	FirstDummy = -1;
	if (Career.Built[Eidolon::Loot::StationDummies] && Dummies.Num() > 0)
	{
		FirstDummy = Bodies.Num();
		for (int32 i = 0; i < Dummies.Num(); ++i)
		{
			const FVector At = Dummies[i]->GetActorLocation();
			const int32 Id = Battle.AddDummy(At.X / 100.f, At.Y / 100.f, Dummies.Num() > 2 && i == Dummies.Num() - 1 ? 0.15f : 1.f);
			Battle.Units[Id].Z = At.Z / 100.f;
			Bodies.Add(Dummies[i]);
		}
	}
	Bodies.Add(Paladin);
	Battle.AddPaladin(PaladinStart.X / 100.f, PaladinStart.Y / 100.f, FMath::DegreesToRadians(PaladinYaw)); // last, as FriendIndex has it
	for (int32 i = 0; i < AbilityCount; ++i) { PressAge[i] = ReadyAge[i] = 99.f; bCooling[i] = bWasTempting[i] = false; }
	Battle.OnEvent = [this](const Eidolon::Event& Event) { Happened(Event); };
	// Nobody notices or shoots at anyone through a wall.
	Battle.CanSee = [this](const Eidolon::Fighter& From, const Eidolon::Fighter& To)
	{
		FCollisionQueryParams Query;
		return !GetWorld()->LineTraceTestByChannel(FVector(From.X, From.Y, From.Z + 0.5f) * 100.f, FVector(To.X, To.Y, To.Z + 0.5f) * 100.f, ECC_Visibility, Query);
	};
}

void AEidolonGameMode::ResetFight()
{
	if (bHome || !Hero || !Paladin || Battle.Units.empty()) return;
	if (!Battle.Units[0].bAlive)
	{
		// Home to the armory, with everything in the castle back in its place.
		BeginAgain(0);
		GoHome();
		return;
	}
	if (!Abandon(2)) return;
	// Back to the nearest of the places T goes to, rather than all the way through the gardens. None of them is near enough to an enemy to start the fight again.
	const FVector Here = Hero->GetActorLocation();
	int32 Near = GreatHall;
	for (int32 i = 0; i < static_cast<int32>(UE_ARRAY_COUNT(Places)); ++i)
		if (FVector::DistSquared(Here, FVector(Places[i].X, Places[i].Y, Places[i].Z)) < FVector::DistSquared(Here, FVector(Places[Near].X, Places[Near].Y, Places[Near].Z))) Near = i;
	BeginAgain(Near);
}

void AEidolonGameMode::BeginAgain(int32 At)
{
	if (bCastle) StartAt(At);
	Delve.Piles.clear();
	Delve.Leaving = 0.f;
	Delve.StartOver();
	Lost.Empty();
	Hero->ResetBody(HeroStart, HeroYaw);
	if (Warden) Warden->ResetBody(WardenStart, WardenYaw);
	for (int32 i = 0; i < Guards.Num(); ++i) Guards[i]->ResetBody(FVector(GuardStart.X, GuardStart.Y * (i ? 1.f : -1.f), GuardStart.Z), WardenYaw);
	Paladin->ResetBody(PaladinStart, PaladinYaw);
	for (int32 i = 0; i < Bosses.Num(); ++i) Bosses[i]->ResetBody(Homes[i].At, Homes[i].Yaw);
	for (int32 i = 0; i < Mobs.Num(); ++i)
	{
		Mobs[i]->SetDormant(false);
		Mobs[i]->ResetBody(Posts[i].At, Posts[i].Yaw);
		if (Posts[i].bPiece) Mobs[i]->SetDormant(true);
	}
	CullIn = 1.f;
	for (AEidolonFighter* Body : Bodies) Body->HideWarning();
	Floaters.Empty();
	if (Air) Air->ClearStains();
	NoticeLeft = 0.f;
	StartBattle();
}

AEidolonFighter* AEidolonGameMode::BodyOf(int32 Index) const
{
	return Bodies.IsValidIndex(Index) ? Bodies[Index] : nullptr;
}

void AEidolonGameMode::UseAbility(int32 Slot)
{
	if (!CanFight() || !Hero || Battle.Units.empty()) return;
	PressAge[Slot] = 0.f;
	if (const char* Why = Battle.Press(static_cast<Eidolon::EAbility>(Slot))) { Notice = ANSI_TO_TCHAR(Why); NoticeLeft = 1.2f; }
}

void AEidolonGameMode::SelectAt(const APlayerController* Player, float X, float Y, bool bKeep)
{
	if (!CanFight() || !Player || Battle.Units.size() < 2) return;
	int32 Found = -1;
	float Closest = 0.f;
	FVector View;
	FRotator Facing;
	Player->GetPlayerViewPoint(View, Facing);
	for (int32 i = 1; BodyOf(i); ++i)
	{
		if (Battle.Units[i].bAlly || !Battle.Units[i].bAlive || BodyOf(i)->IsHidden()) continue;
		// Clicking anywhere on the body will do, measured on screen from the floor to over its head. Of two, the nearer.
		const FVector Middle = BodyOf(i)->GetActorLocation();
		const float Half = BodyOf(i)->GetCapsuleComponent()->GetScaledCapsuleHalfHeight(), Away = FVector::DistSquared(View, Middle);
		FVector2D Top, Foot;
		if (!Player->ProjectWorldLocationToScreen(Middle + FVector(0.f, 0.f, Half + 15.f), Top) || !Player->ProjectWorldLocationToScreen(Middle - FVector(0.f, 0.f, Half), Foot)) continue;
		if (Y > Top.Y && Y < Foot.Y && FMath::Abs(X - (Top.X + Foot.X) / 2.f) < (Foot.Y - Top.Y) * 0.35f && (Found < 0 || Away < Closest)) { Found = i; Closest = Away; }
	}
	if (Found < 0 && bKeep) return;
	const int32 Before = Battle.Units[0].Target;
	Battle.Select(Found);
	if (Found > 0 && Found != Before) Effects->Play(Eidolon::ESound::Ready, 0.35f);
}

void AEidolonGameMode::SelectNext(float ViewYaw)
{
	if (!CanFight() || !Hero || Battle.Units.size() < 2) return;
	const int32 Before = Battle.Units[0].Target;
	Battle.SelectNext(FMath::DegreesToRadians(ViewYaw));
	if (Battle.Units[0].Target < 0) { Notice = TEXT("No enemy near enough"); NoticeLeft = 1.2f; }
	else if (Battle.Units[0].Target != Before) Effects->Play(Eidolon::ESound::Ready, 0.35f);
}

void AEidolonGameMode::Note(const TCHAR* When) const
{
	UE_LOG(LogTemp, Display, TEXT("Eidolon: %d enemies and pieces of enemies are placed %s"), Mobs.Num(), When);
	for (int32 i = 0; i < Bodies.Num(); ++i)
	{
		const AEidolonFighter* Body = BodyOf(i);
		if (Body && Mobs.Contains(Body)) continue; // far too many to list
		const FString Name = i == 0 ? FString(TEXT("hero")) : Body ? Body->Title : FString(TEXT("someone"));
		if (Body)
		{
			UE_LOG(LogTemp, Display, TEXT("Eidolon: %s %s at %s, %s, %.0f health"), *Name, When, *Body->GetActorLocation().ToString(), Body->HasModel() ? TEXT("own model") : Body->IsWearingArt() ? TEXT("pack model") : TEXT("plain shapes"), Battle.Units[i].Health);
		}
		else
		{
			UE_LOG(LogTemp, Error, TEXT("Eidolon: %s %s is missing"), *Name, When);
		}
	}
}

void AEidolonGameMode::EndPlay(const EEndPlayReason::Type Reason)
{
	// Shutting the game mid-run does not cost the potions taken from the stash.
	if (!bHome && Career.Stashed())
	{
		Eidolon::Loot::Abandon(Delve);
		Career.Stash.insert(Career.Stash.end(), Delve.Bag.begin(), Delve.Bag.end());
		Delve.Bag.clear();
	}
	KeepCareer(true);
	Super::EndPlay(Reason);
}

void AEidolonGameMode::KeepCareer(bool bNow)
{
	if (!Paladin) return; // nothing has been loaded yet, so there is nothing to write over it with
	GConfig->SetString(HeroSection, TEXT("Progress"), *FString(ANSI_TO_TCHAR(Career.Save().c_str())), GGameUserSettingsIni);
	if (bNow) GConfig->Flush(false, GGameUserSettingsIni);
}

void AEidolonGameMode::Reward(int32 Index)
{
	const Eidolon::Fighter& One = Battle.Units[Index];
	const AEidolonFighter* Body = BodyOf(Index);
	// What breaks out of a slime or comes when called carries nothing of its own, and the dead earn nothing.
	if (!Body || One.Parent >= 0 || !Battle.Units[0].bAlive) return;
	const bool bBoss = Body == Warden || Bosses.Contains(Body);
	Eidolon::Loot::Foe Killed;
	Killed.bBoss = bBoss;
	const int32 Lair = Bosses.IndexOfByKey(Body);
	if (Lair != INDEX_NONE) Killed.Boss = Homes[Lair].Which;
	Killed.Mob = One.Mob;
	Killed.Model = Lair != INDEX_NONE ? Eidolon::Boss(Homes[Lair].Which).Model : Body == Warden ? "Warden" : One.Mob >= 0 ? Eidolon::Mob(One.Mob).Model : "Guard";
	Eidolon::Loot::Pile Drop = Eidolon::Loot::Roll(Career, Killed, Chance);
	const FVector At = Body->GetActorLocation();
	Drop.X = At.X / 100.f;
	Drop.Y = At.Y / 100.f;
	Drop.Z = (At.Z - Body->GetCapsuleComponent()->GetScaledCapsuleHalfHeight()) / 100.f;
	if (Drop.Coins > 0 || !Drop.Items.empty()) Delve.Piles.push_back(Drop);

	const int32 Before = Career.Level;
	if (Career.GainXp(Eidolon::Loot::XpForKill(Career.Level, bBoss)) > 0)
	{
		FString News = FString::Printf(TEXT("Level %d!"), Career.Level);
		if (Before < Eidolon::Loot::ExtraFrom && Career.Level >= Eidolon::Loot::ExtraFrom) News += TEXT("  More of your bag can now be bought with gold.");
		else if (Eidolon::Loot::Tier(Before) != Eidolon::Loot::Tier(Career.Level)) News += TEXT("  Your bag is bigger, and enemies carry more.");
		if (NoticeLeft > 0.f && bTravelled) News = Notice + TEXT("   ") + News; // after a boss's last words, say
		Announce(News, 5.f, true);
		Effects->Play(Eidolon::ESound::Combo, 1.f);
		KeepCareer(true);
	}
	else KeepCareer(false);

	Delve.Caught = Battle.Units[0].Caught;
	const std::vector<std::string> Done = Eidolon::Loot::Slew(Delve, Career, Killed);
	if (Done.empty()) return;
	FString News;
	for (const std::string& One_ : Done) News += (News.IsEmpty() ? TEXT("") : TEXT("   ")) + FString(ANSI_TO_TCHAR(One_.c_str()));
	if (NoticeLeft > 0.f && bTravelled) News = Notice + TEXT("   ") + News;
	Announce(News, 6.f, true);
	Effects->Play(Eidolon::ESound::Combo, 1.f);
	KeepCareer(true);
}

void AEidolonGameMode::LoseRun()
{
	const Eidolon::Loot::Haul Gone = Eidolon::Loot::Lose(Delve, Career);
	Lost.Empty();
	if (Gone.Items > 0 || Gone.Coins > 0)
		Lost = FString::Printf(TEXT("What you carried is lost: %d in the bag and %s. What you wear is still yours."), Gone.Items, ANSI_TO_TCHAR(Eidolon::Loot::Money(Gone.Coins).c_str()));
	KeepCareer(true);
}

bool AEidolonGameMode::Abandon(int32 What)
{
	if (!Delve.Gathered()) return true;
	if (Abandoning == What && AbandonLeft > 0.f)
	{
		AbandonLeft = 0.f;
		Eidolon::Loot::Abandon(Delve);
		return true;
	}
	Abandoning = What;
	AbandonLeft = 3.f;
	Announce(TEXT("You are carrying loot. Press again to leave it behind."), 3.f, false);
	return false;
}

void AEidolonGameMode::Scavenge(float Dt)
{
	AbandonLeft = FMath::Max(0.f, AbandonLeft - Dt);
	const Eidolon::Fighter& Me = Battle.Units[0];
	const FVector At = Hero->GetActorLocation();
	const float Half = Hero->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
	if (Me.bAlive)
	{
		const Eidolon::Loot::Took Got = Eidolon::Loot::Gather(Delve, Career, At.X / 100.f, At.Y / 100.f, (At.Z - Half) / 100.f);
		if (Got.Coins > 0) Float(Hero, FString::Printf(TEXT("+%s"), ANSI_TO_TCHAR(Eidolon::Loot::Money(Got.Coins).c_str())), Gold, 1.3f, 110.f);
		for (const Eidolon::Loot::Thing& Found : Got.Items) Float(Hero, ANSI_TO_TCHAR(Eidolon::Loot::NameOf(Found).c_str()), Gold, 1.1f, 150.f);
		if (Got.Coins > 0 || !Got.Items.empty()) Effects->Play(Eidolon::ESound::Ready, 0.4f);
		if (Got.bFull && !bFullSaid) Announce(TEXT("Your bag is full"), 2.f, false);
		bFullSaid = Got.bFull;
	}

	bool bAtExit = false;
	BeaconIn -= Dt;
	for (const FVector& Way : Exits)
	{
		const float Away = FVector::Dist2D(At, Way);
		bAtExit |= Away < Eidolon::Loot::ExitReach * 100.f && FMath::Abs(At.Z - Way.Z) < 250.f;
		// A ring of green light on the floor marks each one.
		if (BeaconIn <= 0.f && Away < 4000.f) Effects->Shockwave(Way - FVector(0.f, 0.f, Half - 6.f), Eidolon::Loot::ExitReach * 100.f, FLinearColor(0.25f, 1.f, 0.35f));
	}
	if (BeaconIn <= 0.f) BeaconIn = 1.2f;

	Delve.Caught = Me.Caught;
	if (Eidolon::Loot::Leave(Delve, Dt, bAtExit, Battle.InCombat(), Me.bAlive) != Eidolon::Loot::EOut::Out) return;
	const Eidolon::Loot::Haul Out = Eidolon::Loot::Extract(Delve, Career);
	KeepCareer(true);
	// The run is over. Everything that was in the way goes back to its place, and he goes home.
	BeginAgain(0);
	GoHome();
	FString News = FString::Printf(TEXT("You got out!  %s banked and %d in %s."), ANSI_TO_TCHAR(Eidolon::Loot::Money(Out.Coins).c_str()), Out.Items - Out.Sold, Career.Stashed() ? TEXT("the stash") : TEXT("your bag"));
	if (Out.Sold > 0) News += FString::Printf(TEXT("  %d would not fit, and sold for %s."), Out.Sold, ANSI_TO_TCHAR(Eidolon::Loot::Money(Out.SoldFor).c_str()));
	for (const std::string& Met : Out.Met) News += FString::Printf(TEXT("  %s is done."), ANSI_TO_TCHAR(Met.c_str()));
	Announce(News, Out.Met.empty() ? 7.f : 9.f, true);
	Effects->Play(Eidolon::ESound::Slain, 0.8f);
}

bool AEidolonGameMode::NearestExit(FVector& Where) const
{
	if (!Hero || Exits.Num() == 0) return false;
	const FVector Here = Hero->GetActorLocation();
	Where = Exits[0];
	for (const FVector& Way : Exits) if (FVector::DistSquared(Here, Way) < FVector::DistSquared(Here, Where)) Where = Way;
	return true;
}

void AEidolonGameMode::DropFromBag(int32 Index)
{
	if (!Hero || Battle.Units.empty() || !Battle.Units[0].bAlive) return;
	const FVector At = Hero->GetActorLocation();
	Eidolon::Loot::PutDown(Delve, Index, At.X / 100.f, At.Y / 100.f, (At.Z - Hero->GetCapsuleComponent()->GetScaledCapsuleHalfHeight()) / 100.f);
}

void AEidolonGameMode::EidolonLevel(int32 Level)
{
	Career.Level = FMath::Clamp(Level, 1, Eidolon::Loot::MaxLevel);
	Career.Xp = 0;
	KeepCareer(true);
	Announce(FString::Printf(TEXT("Level %d"), Career.Level), 3.f, true);
}

void AEidolonGameMode::HeroJumped()
{
	if (Paladin) Paladin->StartJump(0.08f + 0.08f * FMath::FRand());
}

void AEidolonGameMode::Walk(int32 Index)
{
	const Eidolon::Fighter& Unit = Battle.Units[Index];
	if (Unit.WantX != 0.f || Unit.WantY != 0.f) BodyOf(Index)->AddMovementInput(FVector(Unit.WantX, Unit.WantY, 0.f));
}

void AEidolonGameMode::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (!Hero || !Paladin || static_cast<int32>(Battle.Units.size()) != Bodies.Num() || Bodies.Num() < 2) return;
	const float Dt = FMath::Min(DeltaSeconds, 0.05f);

	if (bHome)
	{
		Linger(Dt);
		if (FirstDummy >= 0) Practise(Dt);
		NoticeLeft -= DeltaSeconds;
		for (FEidolonFloater& F : Floaters) F.Age += DeltaSeconds;
		Floaters.RemoveAll([](const FEidolonFloater& F) { return F.Age > 1.1f; });
		return;
	}
	if (bCastle)
	{
		// Out of the world, or so far from the paladin that he has lost his way.
		if (Hero->GetActorLocation().Z < -9500.f) GoTo(Place);
		const FVector Gap = Hero->GetActorLocation() - Paladin->GetActorLocation();
		const bool bApart = !Paladin->bFallen && !Hero->bFallen && (Gap.Size2D() > 1800.f || FMath::Abs(Gap.Z) > 450.f);
		ApartFor = bApart ? ApartFor + Dt : 0.f;
		if (ApartFor > 1.f && Hero->GetCharacterMovement()->IsMovingOnGround()) BringPaladin();
	}

	// Unreal owns where everyone stands; the battle decides everything else.
	for (int32 i = 0; i < Bodies.Num(); ++i)
	{
		const FVector At = BodyOf(i)->GetActorLocation();
		Battle.Units[i].X = At.X / 100.f;
		Battle.Units[i].Y = At.Y / 100.f;
		Battle.Units[i].Z = At.Z / 100.f;
	}
	Eidolon::Fighter& Me = Battle.Units[0];
	Me.Dir = FMath::DegreesToRadians(Hero->WantYaw);
	Battle.Step(Dt);

	if (!Hero->IsSteering()) Hero->WantYaw = FMath::RadiansToDegrees(Me.Dir);
	for (int32 i = 1; i < Bodies.Num(); ++i)
	{
		Walk(i);
		const Eidolon::Fighter& One = Battle.Units[i];
		if (One.bAlly) continue;
		const bool bWalking = One.WantX != 0.f || One.WantY != 0.f;
		Bodies[i]->WantYaw = FMath::RadiansToDegrees(bWalking ? FMath::Atan2(One.WantY, One.WantX) : One.Dir);
		Bodies[i]->bFighting = One.bEngaged;
		if (One.Cast && One.bAlive && Effects && Effects->CanDraw()) Casting(i, Dt);
		else if (One.Cast && One.bAlive) // without the sheet of pictures, plain strips on the floor
		{
			const bool bThere = One.Cast->Kind() == Eidolon::EShape::Spot;
			Bodies[i]->ShowWarning(One.Cast->Kind(), bThere ? FVector(One.SpotX, One.SpotY, 0.f) * 100.f : Bodies[i]->GetActorLocation(), FMath::RadiansToDegrees(One.CastDir), One.Cast->Range, One.CastT / One.Cast->Cast);
		}
		else
		{
			Loosed.Remove(i);
			if (!Effects || !Effects->CanDraw()) Bodies[i]->HideWarning();
		}
		if (One.bEnraged && One.bAlive && Effects) Effects->Stage.Aura(EAura::Enraged, AEidolonEffects::At(FeetOf(Bodies[i])), Bodies[i]->GetCapsuleComponent()->GetScaledCapsuleHalfHeight() * 2.f, Dt);
	}
	Auras(Dt);
	Hero->bFighting = Battle.InCombat();
	Hero->bAlert = Me.Target >= 0;
	const Eidolon::Fighter& Friend = Battle.Units[FriendIndex()];
	Paladin->WantYaw = FMath::RadiansToDegrees(Friend.Dir);
	Paladin->bFighting = Hero->bFighting;
	Paladin->bAlert = Hero->bAlert;
	for (int32 i = 1; i < Bodies.Num(); ++i) Bodies[i]->SetOutlined(Me.Target == i && Battle.Units[i].bAlive);

	Cull(Dt);
	Glances();
	if (NoteIn > 0.f && (NoteIn -= DeltaSeconds) <= 0.f) Note(TEXT("after five seconds"));
	WatchCooldowns(Dt);
	NoticeLeft -= DeltaSeconds;
	for (FEidolonFloater& F : Floaters) F.Age += DeltaSeconds;
	Floaters.RemoveAll([](const FEidolonFloater& F) { return F.Age > 1.1f; });
	Scavenge(Dt); // last, because getting out starts the battle afresh
}

void AEidolonGameMode::Casting(int32 Index, float Dt)
{
	const Eidolon::Fighter& One = Battle.Units[Index];
	const AEidolonFighter* Body = BodyOf(Index);
	if (FVector::DistSquared(Body->GetActorLocation(), Hero->GetActorLocation()) > FMath::Square(5000.f)) return;
	const Eidolon::EShape Kind = One.Cast->Kind();
	const ESchool School = Eidolon::Spells::SchoolOf(*One.Cast);
	const float K = One.CastT / One.Cast->Cast, Left = One.Cast->Cast - One.CastT;
	const FVector Feet = FeetOf(Body), From = Body->Focus();
	const auto At = [](const FVector& V) { return AEidolonEffects::At(V); };
	Effects->Stage.Gather(School, At(From), At(Feet), K, Body->GetCapsuleComponent()->GetScaledCapsuleHalfHeight() / 95.f, Dt);
	const FVector Spot(One.SpotX * 100.f, One.SpotY * 100.f, Feet.Z);
	Effects->Stage.Warn(Kind, School, At(Kind == Eidolon::EShape::Spot ? Spot : Feet), One.CastDir, One.Cast->Range * 100.f, K);

	// What is thrown leaves early, to arrive as the casting ends.
	if (Loosed.Contains(Index)) return;
	if (Kind == Eidolon::EShape::Bolt && One.CastTarget >= 0 && One.CastTarget < Bodies.Num())
	{
		const FVector Mark = NearSide(Body, BodyOf(One.CastTarget));
		if (Left > AEidolonEffects::Flight(From, Mark)) return;
		Effects->Stage.Throw(School, At(From), At(Mark), 0.f, Left, 1.4f, 0.f, Index, true);
		Loosed.Add(Index);
	}
	else if (Kind == Eidolon::EShape::Spot && Left <= 0.6f)
	{
		if (Body->Anim.bArcher) // a flight of arrows
			for (int32 i = 0; i < 9; ++i)
			{
				const FVector Down = Spot + FVector(FMath::FRandRange(-0.7f, 0.7f), FMath::FRandRange(-0.7f, 0.7f), 0.f) * One.Cast->Range * 100.f;
				Effects->Stage.Throw(School, At(Down + (From - Spot).GetSafeNormal2D() * 260.f + FVector(0.f, 0.f, 900.f)), At(Down), Left * 0.6f * i / 9.f, Left * 0.4f, 1.f, 0.f, Index, true);
			}
		else Effects->Stage.Throw(School, At(From), At(Spot), 0.f, Left, 1.3f, 220.f, Index, true);
		Loosed.Add(Index);
	}
}

void AEidolonGameMode::Auras(float Dt)
{
	if (!Effects || !Hero) return;
	const Eidolon::Fighter& Me = Battle.Units[0];
	const auto On = [&](const AEidolonFighter* Who, EAura Kind) { Effects->Stage.Aura(Kind, AEidolonEffects::At(FeetOf(Who)), Who->GetCapsuleComponent()->GetScaledCapsuleHalfHeight() * 2.f, Dt); };
	if (Me.bAlive)
	{
		if (Me.FuryT > 0.f) On(Hero, EAura::Fury);
		if (Me.StoneT > 0.f) On(Hero, EAura::Stoneskin);
		if (Me.QuickT > 0.f) On(Hero, EAura::Quicksilver);
		if (Me.WhetT > 0.f) On(Hero, EAura::Whetstone);
		if (Me.RecklessT > 0.f) On(Hero, EAura::Reckless);
		if (Me.LastStandT > 0.f) On(Hero, EAura::LastStand);
		if (Me.StormT > 0.f) On(Hero, EAura::Storm);
		if (Me.Battered > 1) On(Hero, EAura::Battered);
	}
	if (!bHome && Paladin && Battle.Units[FriendIndex()].bAlive && Battle.Units[FriendIndex()].ShieldT > 0.f) On(Paladin, EAura::Shield);
}

const Eidolon::Fighter* AEidolonGameMode::Goal() const
{
	const Eidolon::Fighter& Me = Battle.Units[0];
	const int32 Index = Me.Target > 0 && Battle.Units[Me.Target].bAlive ? Me.Target : Battle.NearestFoe(Me, 32.f);
	return Index > 0 ? &Battle.Units[Index] : nullptr;
}

bool AEidolonGameMode::IsUsable(int32 Slot) const
{
	const Eidolon::AbilityDef& A = Eidolon::GetAbility(static_cast<Eidolon::EAbility>(Slot));
	const Eidolon::Fighter& Me = Battle.Units[0];
	const Eidolon::Fighter* Foe = Goal();
	return Me.bAlive && Battle.Build.Knows(static_cast<Eidolon::EAbility>(Slot)) && Me.Cooldown[Slot] <= 0.f && Me.Rage >= A.Cost && (A.Below <= 0.f || (Foe && Foe->Health / Foe->Stats.Health <= A.Below));
}

bool AEidolonGameMode::IsTempting(int32 Slot) const
{
	const Eidolon::Fighter* Foe = Goal();
	if (!Foe || !IsUsable(Slot)) return false;
	switch (static_cast<Eidolon::EAbility>(Slot))
	{
	case Eidolon::EAbility::Heroic: return Foe->ExposedT > 0.f;
	case Eidolon::EAbility::Execute: return true;
	case Eidolon::EAbility::Pummel: return Foe->Cast && Foe->Cast->Interruptible();
	default: return false;
	}
}

void AEidolonGameMode::WatchCooldowns(float Dt)
{
	for (int32 i = 0; i < AbilityCount; ++i)
	{
		PressAge[i] += Dt;
		ReadyAge[i] += Dt;
		const bool bNow = Battle.Units[0].Cooldown[i] > 0.f, bTempting = IsTempting(i);
		if (bCooling[i] && !bNow)
		{
			ReadyAge[i] = 0.f;
			if (Eidolon::GetAbility(static_cast<Eidolon::EAbility>(i)).Cooldown > 5.f) Effects->Play(Eidolon::ESound::Ready, 0.5f);
		}
		if (bTempting && !bWasTempting[i]) { ReadyAge[i] = 0.f; Effects->Play(Eidolon::ESound::Combo, 0.6f); }
		bCooling[i] = bNow;
		bWasTempting[i] = bTempting;
	}
}

void AEidolonGameMode::Float(const AEidolonFighter* Over, const FString& Text, const FLinearColor& Colour, float Size, float Height)
{
	FEidolonFloater F;
	F.Where = Over->GetActorLocation() + FVector(FMath::FRandRange(-35.f, 35.f), FMath::FRandRange(-35.f, 35.f), Height);
	F.Text = Text; F.Colour = Colour; F.Age = 0.f; F.Size = Size;
	Floaters.Add(F);
}

void AEidolonGameMode::Happened(const Eidolon::Event& Event)
{
	AEidolonFighter *From = BodyOf(Event.Source), *To = BodyOf(Event.Target);
	if (!From || !Effects) return;
	const FVector Floor = From->GetActorLocation() - FVector(0.f, 0.f, From->GetCapsuleComponent()->GetScaledCapsuleHalfHeight() - 6.f);
	const int32 BossIndex = Bosses.IndexOfByKey(From);
	switch (Event.Type)
	{
	case Eidolon::EEvent::Swing:
	{
		From->SwingImpact = From == Warden || BossIndex != INDEX_NONE ? 0.45f : From == Paladin ? 0.15f : 0.f;
		From->Anim.Strike("", false, Battle.Units[Event.Source].Haste);
		const Eidolon::Fighter& Swinger = Battle.Units[Event.Source];
		if (!Swinger.bAlly && Swinger.Reach > 0.f && To) // an arrow, or a mote of whatever he casts, to arrive as the blow lands
		{
			const FVector Muzzle = From->Focus(), Mark = NearSide(From, To);
			const float Takes = FMath::Min(AEidolonEffects::Flight(Muzzle, Mark), FMath::Max(0.1f, Swinger.BlowT));
			Effects->Stage.Throw(From->Anim.bArcher ? ESchool::Steel : Eidolon::Spells::SchoolOf(Swinger), AEidolonEffects::At(Muzzle), AEidolonEffects::At(Mark), FMath::Max(0.f, Swinger.BlowT - Takes), Takes, 0.7f, 0.f, Event.Source, true);
		}
		break;
	}
	case Eidolon::EEvent::Ability:
	{
		const Eidolon::AbilityDef& A = Eidolon::GetAbility(Event.Ability);
		From->SwingImpact = A.Impact;
		if (Event.Ability == Eidolon::EAbility::Charge) { From->Anim.WindUp("overhead", 0.4f); Effects->Play(Eidolon::ESound::Rush, 0.8f); }
		else From->Anim.StrikeAbility(A.Id, A.Wind, Battle.Units[Event.Source].Haste);
		if (!A.bAround) From->WantYaw = FMath::RadiansToDegrees(Battle.Units[Event.Source].Dir);
		Effects->Stage.Act(Event.Ability, AEidolonEffects::At(Floor), Battle.Units[Event.Source].Dir, AEidolonEffects::At(To ? FeetOf(To) : Floor));
		if (Event.Ability == Eidolon::EAbility::Recklessness) { From->Flash(FLinearColor(1.5f, 0.15f, 0.05f)); Effects->Play(Eidolon::ESound::Blaze, 0.8f); Float(From, TEXT("RECKLESS"), FLinearColor(1.f, 0.35f, 0.2f), 1.3f, 190.f); }
		if (Event.Ability == Eidolon::EAbility::LastStand) { From->Flash(FLinearColor(1.4f, 1.f, 0.35f)); Effects->Play(Eidolon::ESound::Toll, 1.f); Float(From, TEXT("LAST STAND"), Gold, 1.3f, 190.f); }
		if (Event.Ability == Eidolon::EAbility::Dawn || Event.Ability == Eidolon::EAbility::Reckoning) Effects->Play(Eidolon::ESound::Toll, 0.35f);
		if (Event.Ability == Eidolon::EAbility::Reckoning && To) Float(To, TEXT("TAUNTED"), Gold, 1.5f, 190.f);
		break;
	}
	case Eidolon::EEvent::CastStart:
	{
		const bool bBrute = From->Anim.Style == Eidolon::EStyle::Brute;
		const char* WindUp = Event.Cast && !FCStringAnsi::Strcmp(Event.Cast->Name, "Shield Bash") ? "bash" : "";
		if (From->IsHound()) { WindUp = "overhead"; Effects->Play(Eidolon::ESound::Growl, 0.8f); }
		if (!*WindUp) switch (Event.Cast->Kind())
		{
		case Eidolon::EShape::Cone: WindUp = bBrute ? "haul" : "cleave"; break;
		case Eidolon::EShape::Ring: WindUp = "stomp"; break;
		case Eidolon::EShape::Spot:
		case Eidolon::EShape::Bolt:
		case Eidolon::EShape::Mend: WindUp = "lift"; break;
		case Eidolon::EShape::Raid: WindUp = "roar"; break;
		case Eidolon::EShape::Call:
			WindUp = "roar";
			Announce(FString::Printf(TEXT("%s:   \"%s!\""), *From->Title, ANSI_TO_TCHAR(Event.Cast->Name)), 3.f, false);
			break;
		default: WindUp = bBrute ? "slam" : "overhead"; break;
		}
		From->SwingImpact = From == Warden || BossIndex != INDEX_NONE ? 0.9f : 0.5f;
		From->Anim.WindUp(WindUp, Event.Cast->Cast);
		Effects->Play(Eidolon::ESound::Warn, From == Warden || BossIndex != INDEX_NONE ? 0.6f : 0.35f);
		if (Event.Cast && Eidolon::Spells::Colours(Eidolon::Spells::SchoolOf(*Event.Cast)).Circle != Eidolon::Spells::LookCount) Effects->Play(Eidolon::ESound::Gather, 0.5f);
		break;
	}
	case Eidolon::EEvent::CastDone:
		From->Anim.Strike();
		if (Event.Cast && Event.Cast->Kind() != Eidolon::EShape::Call && !Battle.Units[Event.Source].bAlly)
		{
			const ESchool School = Eidolon::Spells::SchoolOf(*Event.Cast);
			const Eidolon::Fighter& Caster = Battle.Units[Event.Source];
			const float Range = Event.Cast->Range * 100.f;
			const auto At = [](const FVector& V) { return AEidolonEffects::At(V); };
			float Loud = 0.8f;
			switch (Event.Cast->Kind())
			{
			case Eidolon::EShape::Cone: Effects->Stage.Sweep(School, At(Floor), Caster.CastDir, Range); break;
			case Eidolon::EShape::Ring: Effects->Stage.Erupt(School, At(Floor), Range); Loud = 1.f; break;
			case Eidolon::EShape::Spot: Effects->Stage.Erupt(School, At(FVector(Caster.SpotX * 100.f, Caster.SpotY * 100.f, Floor.Z)), Range); break;
			case Eidolon::EShape::Raid: Effects->Stage.Roar(School, At(Floor), 1400.f); Loud = 1.f; break;
			case Eidolon::EShape::Mend: if (To) Effects->Stage.Mend(At(FeetOf(To)), To->GetCapsuleComponent()->GetScaledCapsuleHalfHeight() * 2.f); Loud = 0.5f; break;
			case Eidolon::EShape::Bolt: if (To) Effects->Stage.Struck(School, At(NearSide(From, To)), At(From->GetActorLocation() - To->GetActorLocation()), 0.8f); break;
			case Eidolon::EShape::Blow: if (To) { Effects->Stage.Struck(School, At(NearSide(From, To)), At(To->GetActorLocation() - From->GetActorLocation()), BossIndex == INDEX_NONE ? 0.6f : 1.f); Effects->Shockwave(FeetOf(To), BossIndex == INDEX_NONE ? 150.f : 260.f, Ember); } break;
			}
			Effects->Play(Eidolon::Spells::SoundOf(School), Loud);
			if (Event.Cast->Kind() == Eidolon::EShape::Ring && Hero) Hero->Shake(0.5f * FMath::Clamp(1.f - FVector::Dist(Hero->GetActorLocation(), From->GetActorLocation()) / 2000.f, 0.f, 1.f));
		}
		break;
	case Eidolon::EEvent::CastStop:
		From->Anim.CancelWindUp();
		Effects->Stage.Douse(Event.Source);
		if (Event.Cast && Battle.Units[Event.Source].bAlive) Effects->Stage.Fizzle(Eidolon::Spells::SchoolOf(*Event.Cast), AEidolonEffects::At(From->Focus()));
		break;
	case Eidolon::EEvent::Interrupt:
		if (!bHome && Event.Source == 0) Eidolon::Loot::Kicked(Delve, Career);
		if (To) { Float(To, TEXT("INTERRUPTED"), FLinearColor(0.4f, 0.85f, 1.f), 2.f, 190.f); Effects->Play(Eidolon::ESound::Combo, 1.f); }
		break;
	case Eidolon::EEvent::Dash: From->DashTo(FVector(Event.X, Event.Y, 0.f) * 100.f); break;
	case Eidolon::EEvent::Death:
		if (!To) break;
		To->bFallen = true;
		if (Air)
		{
			Air->Stain(To->GetActorLocation(), To == Warden || Bosses.Contains(To) ? 150.f : 95.f, To);
			Air->Puff(To->GetActorLocation() - FVector(0.f, 0.f, To->GetCapsuleComponent()->GetScaledCapsuleHalfHeight()), 150.f);
		}
		To->GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Pawn, ECR_Ignore); // lies on the floor, but can be walked over
		To->HideWarning();
		if (To->IsHound()) Effects->Play(Eidolon::ESound::Yelp, 0.7f);
		if (Bosses.Contains(To))
		{
			const Eidolon::BossDef& Slain = Eidolon::Boss(Homes[Bosses.IndexOfByKey(To)].Which);
			Announce(FString::Printf(TEXT("%s falls.   \"%s\""), ANSI_TO_TCHAR(Slain.Title), ANSI_TO_TCHAR(Slain.Die)), 6.f, true);
		}
		if (To == Warden) Announce(TEXT("The Undercroft Warden falls."), 4.f, true);
		if (To == Warden || Bosses.Contains(To))
		{
			Effects->Play(Eidolon::ESound::Slain);
			Effects->Shockwave(FeetOf(To), 600.f, Gold);
			Effects->Stage.Erupt(ESchool::Holy, AEidolonEffects::At(FeetOf(To)), 420.f);
			Effects->Stage.Roar(ESchool::Grave, AEidolonEffects::At(FeetOf(To)), 700.f); // all he had taken, let go
		}
		else if (Event.Target > 0 && !Battle.Units[Event.Target].bAlly) Effects->Play(Eidolon::ESound::Slain, 0.45f);
		if (Event.Target == 0) LoseRun();
		else if (Event.Target > 0 && !Battle.Units[Event.Target].bAlly) Reward(Event.Target);
		break;
	case Eidolon::EEvent::Hit: if (To) Landed(Event, From, To); break;
	case Eidolon::EEvent::Engage:
		if (BossIndex != INDEX_NONE)
		{
			const Eidolon::BossDef& Pulled = Eidolon::Boss(Homes[BossIndex].Which);
			Announce(FString::Printf(TEXT("%s:   \"%s\""), ANSI_TO_TCHAR(Pulled.Title), ANSI_TO_TCHAR(Pulled.Pull)), 4.5f, false);
		}
		else if (From->IsHound()) Effects->Play(Eidolon::ESound::Bark, 0.7f);
		break;
	case Eidolon::EEvent::Spawn: // something has broken out of what was just killed, or has come when called
		if (To)
		{
			const float Half = To->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
			const FVector At(Event.X * 100.f, Event.Y * 100.f, From->GetActorLocation().Z - From->GetCapsuleComponent()->GetScaledCapsuleHalfHeight() + Half + 5.f);
			To->SetDormant(false);
			To->ResetBody(At, From->GetActorRotation().Yaw);
			if (Battle.Units[Event.Target].CallBelow > 0.f) { if (Air) Air->Puff(At - FVector(0.f, 0.f, Half), 110.f); break; }
			Effects->Stage.Struck(ESchool::Filth, AEidolonEffects::At(At), AEidolonEffects::At(FVector::UpVector), 0.7f);
			Effects->Play(Eidolon::ESound::Splat, 0.5f);
		}
		break;
	case Eidolon::EEvent::Recall: // his master has gone back to where he waits
		if (To) { To->HideWarning(); To->SetDormant(true); }
		break;
	case Eidolon::EEvent::Enrage:
		Announce(From->Title + TEXT(" is enraged!"), 3.f, false);
		From->Flash(FLinearColor(2.f, 0.1f, 0.05f));
		Effects->Stage.Erupt(ESchool::Blood, AEidolonEffects::At(Floor), 260.f);
		Effects->Shockwave(Floor, 450.f, Blood);
		Effects->Play(Eidolon::ESound::Warn, 0.8f);
		break;
	}
}

void AEidolonGameMode::Landed(const Eidolon::Event& Event, AEidolonFighter* From, AEidolonFighter* To)
{
	// Basic swings stay modest so that abilities stand out against them.
	const bool bAbility = Event.Ability != Eidolon::EAbility::Count;
	if (Event.Amount < 0.f) { Float(To, FString::Printf(TEXT("+%d"), FMath::RoundToInt(-Event.Amount)), FLinearColor(0.35f, 1.f, 0.4f), 1.6f); return; } // a mending
	const bool bBig = From == Warden || Bosses.Contains(From) || (Mobs.Contains(From) && From->Anim.Scale > 1.2f), bHeavy = bBig && Event.Cast && (Event.Cast->Kind() == Eidolon::EShape::Blow || Event.Cast->Kind() == Eidolon::EShape::Cone || Event.Cast->Kind() == Eidolon::EShape::Ring);
	const float Impact = FMath::Min(1.f, (bAbility ? Eidolon::GetAbility(Event.Ability).Impact : bHeavy ? 0.9f : Event.Cast ? 0.55f : bBig ? 0.4f : 0.15f) + (Event.bCrit ? 0.2f : 0.f));
	const FString Number = FString::Printf(TEXT("%d%s"), FMath::RoundToInt(Event.Amount), Event.bCrit ? TEXT("!") : TEXT(""));
	if (Event.bBleed) { Float(To, Number, Blood, 1.f); return; }

	if (To == Hero && Event.Cast && !Event.Cast->Interruptible() && Battle.Units[0].Battered > 1) Float(To, FString::Printf(TEXT("BATTERED x%d"), Battle.Units[0].Battered), FLinearColor(1.f, 0.2f, 0.1f), 1.3f, 170.f);

	const FVector Way = To->GetActorLocation() - From->GetActorLocation();
	// The core measures angles to the left, Unreal to the right.
	const float Relative = -FMath::DegreesToRadians(FMath::FindDeltaAngleDegrees(To->GetActorRotation().Yaw, Way.Rotation().Yaw));
	To->Anim.Flinch(Relative, (1.4f + Impact * 4.6f) / FMath::Max(1.f, To->Anim.Scale));
	const float Stop = 0.025f + Impact * Impact * 0.12f;
	From->Anim.Bite(Stop);
	To->Anim.Freeze(Stop);
	if (Impact > 0.3f && !To->bFallen) To->Push(Way, Impact * (To == Warden ? 520.f : 420.f / FMath::Max(1.f, To->Anim.Scale)));
	if (Impact > 0.4f) Hero->Shake(Impact * (From == Hero || To == Hero ? 0.2f : 0.07f));

	const FVector Edge = To->GetActorLocation() - Way.GetSafeNormal2D() * To->GetCapsuleComponent()->GetScaledCapsuleRadius() * 0.7f + FVector(0.f, 0.f, 25.f);
	const Eidolon::Fighter& Striker = Battle.Units[Event.Source];
	if (bAbility) Effects->Stage.Land(Event.Ability, AEidolonEffects::At(Edge), AEidolonEffects::At(Way), AEidolonEffects::At(FeetOf(To)), Event.bCrit);
	else if (!Event.Cast && Striker.Reach > 0.f && !From->Anim.bArcher) Effects->Stage.Struck(Eidolon::Spells::SchoolOf(Striker), AEidolonEffects::At(Edge), AEidolonEffects::At(-Way), 0.3f);
	else Effects->Burst(Edge, Way, Impact, To == Hero ? Blood : Event.bCrit ? Gold : Ember);
	To->Flash(Event.bCrit ? FLinearColor(1.4f, 1.f, 0.4f) : To == Hero ? FLinearColor(0.9f, 0.05f, 0.02f) : FLinearColor(0.7f, 0.55f, 0.45f));
	if (Air && !Dummies.Contains(To)) // straw does not bleed
	{
		Air->Splash(Edge, Way, Impact);
		if (Impact > 0.35f) Air->Stain(Edge + Way.GetSafeNormal2D() * 70.f, 25.f + Impact * 55.f, To);
	}
	if (Impact > 0.7f && Event.Ability != Eidolon::EAbility::Execute) Effects->Shockwave(FeetOf(Event.Ability == Eidolon::EAbility::Whirlwind ? From : To), Event.Ability == Eidolon::EAbility::Whirlwind ? 600.f : 200.f + Impact * 180.f, Ember);
	Eidolon::ESound Sound = Eidolon::ESound::Hit;
	if (To == Hero) Sound = Eidolon::ESound::Hurt;
	else if (Event.Ability == Eidolon::EAbility::Pummel) Sound = Eidolon::ESound::Kick;
	else if (Event.Ability == Eidolon::EAbility::Execute) Sound = Eidolon::ESound::Finisher;
	else if (bAbility) Sound = Eidolon::ESound::Crunch;
	Effects->Play(Sound, (0.5f + 0.5f * Impact) * (From == Paladin || To == Paladin ? 0.5f : 1.f)); // your own blows stand out

	const FLinearColor Colour = To == Hero ? FLinearColor(1.f, 0.25f, 0.2f) : Event.bCrit ? Gold : bAbility ? FLinearColor(1.f, 0.9f, 0.65f) : FLinearColor(0.85f, 0.85f, 0.85f);
	if (From == Paladin) Float(To, Number, FLinearColor(0.75f, 0.7f, 0.5f), 0.9f + Impact * 0.6f);
	else if (To == Paladin) Float(To, Number, FLinearColor(1.f, 0.5f, 0.3f), 0.9f + Impact * 0.8f);
	else Float(To, Number, Colour, 1.1f + Impact * 1.7f);
}
