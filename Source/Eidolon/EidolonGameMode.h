#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "Core/EidolonCore.h"
#include "Core/EidolonLoot.h"
#include "Core/EidolonUI.h"
#include "EidolonGameMode.generated.h"

class ACameraActor;
class AEidolonArmory;
class AEidolonAtmosphere;
class AEidolonBoss;
class AEidolonCompanion;
class AEidolonDummy;
class AEidolonEffects;
class AEidolonFighter;
class AEidolonHero;
class AEidolonPaladin;
class AEidolonGuard;
class AEidolonWarden;
class APlayerController;

/** A number that floats up from a fighter. */
struct FEidolonFloater { FVector Where; FString Text; FLinearColor Colour; float Age, Size; };
/** Where a boss waits, which of Eidolon::Boss it is, the colour of what it casts, and how many of Mobs are its helpers. */
struct FEidolonBossHome { int32 Which; FVector At; float Yaw; FLinearColor Magic; int32 Helpers; };
/** Where one of the ordinary enemies stands. bPiece is for one who is not there at first: a piece of a slime, or a helper that a boss has yet to call. */
struct FEidolonPost { FVector At; float Yaw; bool bPiece; };

/** Builds the hall, runs the battle, and passes what happens to the bodies on screen. */
UCLASS()
class AEidolonGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	AEidolonGameMode();
	virtual void Tick(float DeltaSeconds) override;
	virtual APawn* SpawnDefaultPawnFor_Implementation(AController* NewPlayer, AActor* StartSpot) override;

	void UseAbility(int32 Slot);
	void ResetFight();
	/** 0 is the hero, then the enemies, then the paladin, as in Battle.Units. */
	AEidolonFighter* BodyOf(int32 Index) const;
	/** Target the enemy at a point on the screen, or none. With bKeep, a miss changes nothing. */
	void SelectAt(const APlayerController* Player, float X, float Y, bool bKeep);
	/** Target the next enemy, nearest to where the camera looks first. */
	void SelectNext(float ViewYaw);
	/** The paladin follows the hero's jump a beat later. */
	void HeroJumped();
	/** On to the next room of the castle. */
	void Travel();
	/** Ray tracing on or off, to suit the PC. Nothing happens on one that cannot do it. */
	void SetRayTracing(bool bOn, bool bSay);
	/** The player's own brightness and glow, each 1 as designed. */
	void SetLight(float Brightness, float Bloom);
	/** How much of the sparks, smoke and flames to show, from 0 to 3. */
	void SetDetail(int32 Level);
	/** The sound of a button. */
	void Click();

	bool IsTravelNotice() const { return bTravelled; }

	/** The hero's level and money, and the run he is on. */
	const Eidolon::Loot::Progress& GetCareer() const { return Career; }
	const Eidolon::Loot::Run& GetDelve() const { return Delve; }
	/** By its place in the bag. */
	void DropFromBag(int32 Index);
	/** Whether the hero is in the armory, between runs, and whether one of its screens is up. */
	bool IsHome() const { return bHome; }
	bool IsBrowsing() const { return bHome && Pane != 0; }
	/** Which of the armory's screens is up (Eidolon::Ui::EPane). With one up, the chosen hero stands on the dais and the camera looks at them. */
	void Show(int32 Which);
	/** Do what the armory's screens asked, and keep it. */
	void Manage(const Eidolon::Ui::Orders& Do);
	/** Whether there are dummies to practise on, here in the armory. */
	bool IsTraining() const { return bHome && FirstDummy >= 0; }
	/** Which station the hero stands by, with no screen up, or -1. */
	int32 NearStation() const;
	/** Whether the hero stands by the board with the bounties on it. */
	bool NearBoard() const;
	/** Drink whatever is in that place on the belt (0 or 1). */
	void Drink(int32 Slot);
	/** Turn the hero on show, in radians. */
	void TurnFigure(float Radians);
	/** From the armory, out on a run. */
	void SetOut();
	/** The way out nearest the hero. */
	bool NearestExit(FVector& Where) const;
	/** What death last took. */
	const FString& GetLost() const { return Lost; }
	/** For trying the higher levels: type "EidolonLevel 45" in the console. */
	UFUNCTION(Exec) void EidolonLevel(int32 Level);

	Eidolon::Battle Battle;
	/** The heroes standing in the armory, by Eidolon::Loot::EHero. */
	const TArray<AEidolonCompanion*>& GetCompanions() const { return Companions; }
	TArray<FEidolonFloater> Floaters;
	FString Notice;
	float NoticeLeft = 0.f;
	/** Seconds since each ability was pressed and since it came off cooldown, for the ability bar. */
	float PressAge[static_cast<int32>(Eidolon::EAbility::BarCount)], ReadyAge[static_cast<int32>(Eidolon::EAbility::BarCount)];
	/** Whether pressing it now would work, or be a smart move because of a combo. */
	bool IsUsable(int32 Slot) const;
	bool IsTempting(int32 Slot) const;
	/** Where the paladin is in Battle.Units. */
	int32 FriendIndex() const { return Bodies.Num() - 1; }

protected:
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;

private:
	void StartBattle();
	/** Everyone back to their places, with the hero at one of the places T goes to. */
	void BeginAgain(int32 At);
	/** XP and whatever he carried, for an enemy just killed. */
	void Reward(int32 Index);
	void LoseRun();
	/** Pick up what is underfoot, and see whether he is getting out. */
	void Scavenge(float Dt);
	/** Out on a run, or at the dummies with no screen up. */
	bool CanFight() const { return !bHome || (Pane == 0 && FirstDummy >= 0); }
	/** A frame of hitting the dummies. */
	void Practise(float Dt);
	/** Stand the dummies up once they are built. */
	void ShowDummies();
	/** Let go of whatever he was hitting at home. */
	void Rest();
	/** True if there is nothing to lose by going, or this is the second time of asking. */
	bool Abandon(int32 What);
	void KeepCareer(bool bNow);
	Eidolon::Loot::Progress Career;
	Eidolon::Loot::Run Delve;
	Eidolon::Rng Chance;
	TArray<FVector> Exits;
	FString Lost;
	int32 Abandoning = 0;
	float AbandonLeft = 0.f, BeaconIn = 0.f;
	bool bFullSaid = false;
	/** Bring the hero home to the armory, after a run or a death. */
	void GoHome();
	/** Make the armory and the heroes who stand in it. */
	void Furnish();
	/** A frame of the time in the armory. */
	void Linger(float Dt);
	/** Stand each hero in their place, or the chosen one on the dais. */
	void Arrange();
	/** Put on every hero what they are to wear. */
	void Dress();
	/** Widen or narrow the portrait camera so that the hero fits between the tabs and the button, whatever the shape of the screen. */
	void Frame();
	bool bHome = false;
	int32 Pane = 0;
	float PaneFor = 0.f;
	UPROPERTY() AEidolonArmory* Armory = nullptr;
	UPROPERTY() ACameraActor* Portrait = nullptr;
	/** Where each hero stands in the armory. */
	TArray<FTransform> Stands;
	/** The enemy an ability would go for: the one picked, or the nearest. */
	const Eidolon::Fighter* Goal() const;
	void StartAt(int32 Index);
	void GoTo(int32 Index);
	void BringPaladin();
	/** Whether the castle is there, or only the plain hall that stands in for it. */
	bool bCastle = false, bTravelled = false;
	int32 Place = 0;
	float ApartFor = 0.f;
	FVector HeroStart = FVector(-1200.f, 0.f, 100.f), PaladinStart = FVector(-1150.f, -220.f, 100.f), WardenStart = FVector(1250.f, 0.f, 140.f), GuardStart = FVector(0.f, 180.f, 100.f);
	void Walk(int32 Index);
	/** Write where everyone is to the log, for the updater's report. */
	void Note(const TCHAR* When) const;
	/** Say something across the top of the screen. */
	void Announce(const FString& Text, float Seconds, bool bGood);
	void SpawnBosses();
	void SpawnMobs();
	/** Make a body for one of the ordinary enemies, as the battle has him, on a floor at this height. */
	bool PlaceMob(const Eidolon::Fighter& Unit, float Floor);
	/** Stops thinking about, or drawing, enemies who are far away. There are a great many. */
	void Cull(float Dt);
	/** Who looks at whom. */
	void Glances();
	/** A frame of someone casting: the power gathering, the warning on the floor, and what he throws. */
	void Casting(int32 Index, float Dt);
	/** A frame of what hangs about the hero and the paladin. */
	void Auras(float Dt);
	/** Who has already thrown what they are casting. */
	TSet<int32> Loosed;
	float CullIn = 2.f;
	float NoteIn = 0.f;
	void WatchCooldowns(float Dt);
	void Landed(const Eidolon::Event& Event, AEidolonFighter* From, AEidolonFighter* To);
	void Float(const AEidolonFighter* Over, const FString& Text, const FLinearColor& Colour, float Size, float Height = 130.f);
	void Happened(const Eidolon::Event& Event);

	UPROPERTY() AEidolonHero* Hero;
	UPROPERTY() AEidolonWarden* Warden;
	UPROPERTY() AEidolonPaladin* Paladin;
	UPROPERTY() TArray<AEidolonGuard*> Guards;
	/** The bosses whose models are in the project, with which of Eidolon::Boss each is and where it waits. */
	UPROPERTY() TArray<AEidolonBoss*> Bosses;
	TArray<FEidolonBossHome> Homes;
	/** The helpers of each boss in turn, then the ordinary enemies and the pieces of slimes, in the order the battle makes them, with where each belongs. */
	UPROPERTY() TArray<AEidolonBoss*> Mobs;
	TArray<FEidolonPost> Posts;
	/** Which of Eidolon::Spot have a model to wear. */
	TArray<int32> Stations;
	/** Everyone in the battle, in the order of Battle.Units. */
	UPROPERTY() TArray<AEidolonFighter*> Bodies;
	UPROPERTY() AEidolonEffects* Effects;
	UPROPERTY() AEidolonAtmosphere* Air;
	UPROPERTY() TArray<AEidolonCompanion*> Companions;
	UPROPERTY() TArray<AEidolonDummy*> Dummies;
	/** Where the first of them is in Battle.Units, or -1 while there are none. */
	int32 FirstDummy = -1;
	bool bCooling[static_cast<int32>(Eidolon::EAbility::BarCount)], bWasTempting[static_cast<int32>(Eidolon::EAbility::BarCount)];
};
