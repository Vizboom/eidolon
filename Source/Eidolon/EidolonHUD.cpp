#include "EidolonHUD.h"

#include "Components/CapsuleComponent.h"
#include "EidolonFighter.h"
#include "EidolonGameMode.h"
#include "EidolonHero.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/Texture2D.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "HAL/IConsoleManager.h"
#include "ImageUtils.h"
#include "InputCoreTypes.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/App.h"
#include "Misc/ConfigCacheIni.h"
#include "Misc/Paths.h"
#include "RHI.h"

#include <algorithm>

namespace
{
	const TCHAR* const UiSection = TEXT("Eidolon.UI");
	/** Every console variable the options change. */
	const TCHAR* const UiCvars[] = {TEXT("sg.ViewDistanceQuality"), TEXT("sg.ShadowQuality"), TEXT("sg.TextureQuality"), TEXT("sg.EffectsQuality"), TEXT("sg.PostProcessQuality"),
		TEXT("sg.AntiAliasingQuality"), TEXT("r.ScreenPercentage"), TEXT("r.VSync"), TEXT("t.MaxFPS"), TEXT("r.RayTracing.ForceAllRayTracingEffects")};
	std::string Plain(const FString& Text) { return std::string(TCHAR_TO_UTF8(*Text)); }
	/** The interface gives colours as they look on screen. */
	FLinearColor Shade(const Eidolon::Ui::Colour& C)
	{
		const auto Byte = [](float V) { return static_cast<uint8>(FMath::Clamp(V, 0.f, 1.f) * 255.f + 0.5f); };
		return FLinearColor(FColor(Byte(C.R), Byte(C.G), Byte(C.B), Byte(C.A)));
	}
}

void AEidolonHUD::BeginPlay()
{
	Super::BeginPlay();
	FString Kept;
	if (GConfig->GetString(UiSection, TEXT("Options"), Kept, GGameUserSettingsIni)) Face.Chosen.Load(Plain(Kept));
	const FString File = FPaths::Combine(FPaths::ProjectDir(), TEXT("UI/Atlas.png"));
	Atlas = FImageUtils::ImportFileAsTexture2D(File);
	if (Atlas)
	{
		Atlas->LODGroup = TEXTUREGROUP_UI; // never shrunk by the texture quality setting
		Atlas->AddressX = Atlas->AddressY = TA_Clamp;
		Atlas->UpdateResource();
	}
	else UE_LOG(LogTemp, Error, TEXT("Eidolon: could not load %s"), *File);
	for (int32& Value : Applied) Value = MIN_int32;
	for (const TCHAR* Name : UiCvars)
	{
		IConsoleVariable* Var = IConsoleManager::Get().FindConsoleVariable(Name);
		Before.Add(Var ? Var->GetString() : FString());
	}
}

void AEidolonHUD::EndPlay(const EEndPlayReason::Type Reason)
{
	Keep();
	// The editor carries these on after play stops, so hand it back as it was.
	for (int32 i = 0; bApplied && i < Before.Num(); ++i)
		if (IConsoleVariable* Var = IConsoleManager::Get().FindConsoleVariable(UiCvars[i])) Var->Set(*Before[i], ECVF_SetByConsole);
	Super::EndPlay(Reason);
}

void AEidolonHUD::Keep()
{
	if (!bUnsaved) return;
	bUnsaved = false;
	GConfig->SetString(UiSection, TEXT("Options"), *FString(UTF8_TO_TCHAR(Face.Chosen.Save().c_str())), GGameUserSettingsIni);
	GConfig->Flush(false, GGameUserSettingsIni);
}

void AEidolonHUD::Listen(APlayerController& Player, Eidolon::Ui::Input& In) const
{
	In.Width = Canvas->ClipX;
	In.Height = Canvas->ClipY;
	In.Time = GetWorld()->GetRealTimeSeconds();
	In.Dt = FMath::Min(static_cast<float>(FApp::GetDeltaTime()), 0.1f); // real time, which goes on while the game waits
	In.X = MouseX;
	In.Y = MouseY;
	In.bLeft = Player.IsInputKeyDown(EKeys::LeftMouseButton);
	In.bRight = Player.IsInputKeyDown(EKeys::RightMouseButton);
	In.bShift = Player.IsInputKeyDown(EKeys::LeftShift) || Player.IsInputKeyDown(EKeys::RightShift);
	In.bCtrl = Player.IsInputKeyDown(EKeys::LeftControl) || Player.IsInputKeyDown(EKeys::RightControl);
	In.bAlt = Player.IsInputKeyDown(EKeys::LeftAlt) || Player.IsInputKeyDown(EKeys::RightAlt);
	for (const std::string& Name : Face.Watched())
		if (Player.WasInputKeyJustPressed(FKey(FName(UTF8_TO_TCHAR(Name.c_str()))))) In.Pressed.push_back(Name);
	Player.GetInputMouseDelta(In.MoveX, In.MoveY);
}

void AEidolonHUD::Look(AEidolonGameMode& Game, Eidolon::Ui::View& View)
{
	const Eidolon::Fighter &Me = Game.Battle.Units[0], &Friend = Game.Battle.Units[Game.FriendIndex()];
	View.Health = Me.Health;
	View.MaxHealth = Me.Stats.Health;
	View.Rage = Me.Rage;
	View.bAlive = Me.bAlive;
	View.FriendHealth = Friend.Health / Friend.Stats.Health;
	View.bFriendAlive = Friend.bAlive;
	View.bFriendShield = Friend.ShieldT > 0.f;
	const Eidolon::HeroBuild Trained = Eidolon::Loot::BuildFor(Game.GetCareer(), Eidolon::Loot::HeroWarrior);
	for (int32 i = 0; i < Eidolon::Ui::AbilityCount; ++i)
	{
		Eidolon::Ui::Ability& A = View.Abilities[i];
		A.bKnown = Trained.Knows(static_cast<Eidolon::EAbility>(i));
		A.Left = Me.Cooldown[i];
		A.bUsable = Game.IsUsable(i);
		A.bTempting = Game.IsTempting(i);
		A.bQueued = Me.Queued == static_cast<Eidolon::EAbility>(i);
		A.PressAge = Game.PressAge[i];
		A.ReadyAge = Game.ReadyAge[i];
	}

	// A pulse for each blow taken, and a steady throb when near death.
	const float Health = Me.Health / Me.Stats.Health;
	if (Health < LastHealth - 0.005f) Hurt = FMath::Min(1.f, Hurt + (LastHealth - Health) * 5.f);
	LastHealth = Health;
	Hurt = FMath::Max(0.f, Hurt - GetWorld()->GetDeltaSeconds() * 1.8f);
	const float Low = Me.bAlive && Health < 0.35f ? (0.35f - Health) / 0.35f * (0.75f + 0.25f * FMath::Sin(GetWorld()->GetTimeSeconds() * 5.f)) + 0.15f : 0.f;
	View.Hurt = FMath::Min(1.f, FMath::Max(Hurt, Low));

	if (const AEidolonFighter* Body = Friend.bAlive && !Game.IsHome() ? Game.BodyOf(Game.FriendIndex()) : nullptr)
	{
		const FVector Name = Project(Body->GetActorLocation() + FVector(0.f, 0.f, 135.f));
		if (Name.Z > 0.f) View.Friends.push_back({Name.X, Name.Y, "Paladin"});
	}
	const AEidolonFighter* Myself = Game.BodyOf(0);
	const bool bFoes = !Game.IsBrowsing(); // none of it over the armory's screens
	for (const AEidolonCompanion* One : Game.GetCompanions())
	{
		if (Game.IsBrowsing() || !One || !One->HasModel() || One->IsHidden() || !Myself || FVector::Dist2D(One->GetActorLocation(), Myself->GetActorLocation()) > 2500.f) continue;
		const FVector Name = Project(One->GetActorLocation() + FVector(0.f, 0.f, 135.f));
		if (Name.Z > 0.f) View.Friends.push_back({Name.X, Name.Y, Plain(One->GetWho())});
	}

	// The enemy he has picked, or else any that is after him or the paladin.
	int32 Shown = Me.Target;
	for (int32 i = 1; bFoes && i < Game.FriendIndex(); ++i)
	{
		const Eidolon::Fighter& One = Game.Battle.Units[i];
		const AEidolonFighter* Body = Game.BodyOf(i);
		if (!One.bAlive || !One.bEngaged || !Body) continue;
		if (Shown <= 0) Shown = i;
		const FVector Over = Project(Body->GetActorLocation() + FVector(0.f, 0.f, Body->GetCapsuleComponent()->GetScaledCapsuleHalfHeight() + 15.f));
		if (Over.Z > 0.f) View.Foes.push_back({Over.X, Over.Y, One.Health / One.Stats.Health, One.Cast ? FMath::Min(1.f, One.CastT / One.Cast->Cast) : -1.f, One.Cast && One.Cast->Interruptible()});
	}
	if (bFoes && Shown > 0 && Game.BodyOf(Shown))
	{
		const Eidolon::Fighter& Foe = Game.Battle.Units[Shown];
		View.TargetName = Plain(Game.BodyOf(Shown)->Title);
		View.TargetHealth = Foe.Health / Foe.Stats.Health;
		if (Foe.Cast)
		{
			View.Cast = FMath::Min(1.f, Foe.CastT / Foe.Cast->Cast);
			View.CastName = Foe.Cast->Name;
			View.bKick = Foe.Cast->Interruptible();
		}
	}
	if (const AEidolonFighter* Body = bFoes && Me.Target > 0 && Game.Battle.Units[Me.Target].bAlive ? Game.BodyOf(Me.Target) : nullptr)
	{
		const float Rise = Body->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
		const FVector Middle = Body->GetActorLocation(), Top = Project(Middle + FVector(0.f, 0.f, Rise + 15.f)), Foot = Project(Middle - FVector(0.f, 0.f, Rise));
		if (Top.Z > 0.f && Foot.Z > 0.f)
		{
			View.bMark = true;
			View.MarkX = (Top.X + Foot.X) / 2.f;
			View.MarkTop = Top.Y;
			View.MarkBottom = Foot.Y;
		}
	}
	for (const FEidolonFloater& F : Game.Floaters)
	{
		// Numbers land big and settle, then drift away.
		const float Settle = 1.f + 0.9f * FMath::Square(FMath::Max(0.f, 1.f - F.Age / 0.16f));
		const FVector At = Project(F.Where + FVector(0.f, 0.f, FMath::Max(0.f, F.Age - 0.12f) * 100.f));
		if (At.Z <= 0.f) continue;
		const FColor Tint = F.Colour.ToFColor(true);
		View.Numbers.push_back({At.X, At.Y, F.Size * Settle * 0.75f, 1.f - FMath::Square(F.Age / 1.1f), {Tint.R / 255.f, Tint.G / 255.f, Tint.B / 255.f, 1.f}, Plain(F.Text)});
	}
	if (Game.NoticeLeft > 0.f) View.Notice = Plain(Game.Notice);
	View.bGoodNews = Game.IsTravelNotice();
	View.bRaysSupported = GRHISupportsRayTracing;
	LookAtLoot(Game, View);
	LookAtHome(Game, View);
	View.Build = std::string("Built ") + __DATE__ " " __TIME__; // tells an old build from a new one
}

void AEidolonHUD::LookAtHome(AEidolonGameMode& Game, Eidolon::Ui::View& View)
{
	const Eidolon::Loot::Progress& Career = Game.GetCareer();
	const Eidolon::Fighter& Me = Game.Battle.Units[0];
	for (int32 i = 0; i < Eidolon::Loot::BeltSlots; ++i)
	{
		View.Potion[i] = Career.Belt[i];
		// At home, what is kept; out on a run, what is in the bag.
		View.PotionsLeft[i] = Career.Belt[i] < 0 ? 0 : Game.IsHome() ? Career.Count(Career.Belt[i]) : Eidolon::Loot::Carried(Game.GetDelve(), Career.Belt[i]);
	}
	View.PotionWait = Me.PotionWait;
	View.Battered = Me.Battered;
	View.BatteredLeft = Me.BatteredT;
	View.Boon[Eidolon::PotionFury] = Me.FuryT;
	View.Boon[Eidolon::PotionStoneskin] = Me.StoneT;
	View.Boon[Eidolon::PotionQuicksilver] = Me.QuickT;
	View.Boon[Eidolon::PotionWhetstone] = Me.WhetT;
	View.NearStation = Game.NearStation();
	View.bNearBoard = Game.NearBoard();
	View.bTraining = Game.IsTraining();
	if (!View.bTraining) return;
	const Eidolon::DamageMeter& Meter = Game.Battle.Meter;
	View.Dummies.bShown = Meter.Total > 0.f;
	View.Dummies.bRunning = Meter.bRunning;
	View.Dummies.PerSecond = Meter.PerSecond();
	View.Dummies.Total = Meter.Total;
	View.Dummies.Seconds = Meter.Seconds;
	View.Dummies.Before = Meter.Before;
	for (int32 Kind = 0; Kind < Eidolon::DamageMeter::Kinds; ++Kind)
		if (Meter.By[Kind] > 0.f) View.Dummies.By.push_back({Kind, Meter.By[Kind]});
	std::sort(View.Dummies.By.begin(), View.Dummies.By.end(), [](const Eidolon::Ui::Practice::Share& A, const Eidolon::Ui::Practice::Share& B) { return A.Amount > B.Amount; });
}

void AEidolonHUD::LookAtLoot(AEidolonGameMode& Game, Eidolon::Ui::View& View)
{
	const Eidolon::Loot::Progress& Career = Game.GetCareer();
	const Eidolon::Loot::Run& Delve = Game.GetDelve();
	View.Level = Career.Level;
	View.Xp = Career.Level >= Eidolon::Loot::MaxLevel ? 1.f : static_cast<float>(Career.Xp) / Eidolon::Loot::XpToNext(Career.Level);
	View.Purse = Delve.Purse;
	View.Bank = Career.Bank;
	View.Bag = Delve.Bag;
	View.Capacity = Career.Capacity();
	View.SlotPrice = Career.SlotPrice();
	View.Career = &Career;
	View.Delve = &Delve;
	View.bArmory = Game.IsHome();
	View.Leaving = Delve.Leaving > 0.f ? Delve.Leaving / Eidolon::Loot::LeaveTime : -1.f;
	View.Lost = Plain(Game.GetLost());

	const APlayerController* Player = GetOwningPlayerController();
	const AEidolonFighter* Myself = Game.BodyOf(0);
	if (!Player || !Myself || Game.IsHome()) return; // nothing lies about at home, and there is no way out to show
	const FVector Here = Myself->GetActorLocation();
	for (const Eidolon::Loot::Pile& Drop : Delve.Piles)
	{
		const FVector Lying(Drop.X * 100.f, Drop.Y * 100.f, Drop.Z * 100.f);
		if (FVector::Dist2D(Here, Lying) > 4000.f || FMath::Abs(Here.Z - Lying.Z) > 600.f) continue;
		const FVector At = Project(Lying + FVector(0.f, 0.f, 40.f));
		if (At.Z > 0.f) View.Loot.push_back({At.X, At.Y, !Drop.Items.empty()});
	}
	FVector Way;
	if (!Game.NearestExit(Way)) return;
	View.ExitMetres = FVector::Dist2D(Here, Way) / 100.f;
	const FVector At = Project(Way - FVector(0.f, 0.f, 40.f));
	const bool bSeen = At.Z > 0.f && At.X > 0.f && At.X < Canvas->ClipX && At.Y > 0.f && At.Y < Canvas->ClipY;
	View.ExitX = At.X;
	View.ExitY = At.Y;
	if (!bSeen)
	{
		FVector Eye;
		FRotator Facing;
		Player->GetPlayerViewPoint(Eye, Facing);
		View.ExitSide = FMath::FindDeltaAngleDegrees(Facing.Yaw, (Way - Eye).Rotation().Yaw) < 0.f ? -1 : 1;
	}
	// Pointed to when there is something to get out with, and otherwise only shown when it is in sight and near.
	View.bExit = Delve.Carrying() || Delve.Kills > 0 || (bSeen && View.ExitMetres < 40.f && View.ExitMetres > Eidolon::Loot::ExitReach);
}

void AEidolonHUD::Apply(AEidolonGameMode& Game, APlayerController& Player, bool bSayRays)
{
	const Eidolon::Ui::Options& O = Face.Chosen;
	int32 Next = 0;
	const auto Set = [&](const TCHAR* Name, int32 Value)
	{
		int32& Was = Applied[Next++];
		if (Was == Value) return;
		Was = Value;
		Player.ConsoleCommand(FString::Printf(TEXT("%s %d"), Name, Value));
	};
	Set(TEXT("sg.ViewDistanceQuality"), O.ViewDistance);
	Set(TEXT("sg.ShadowQuality"), O.Shadows);
	Set(TEXT("sg.TextureQuality"), O.Textures);
	Set(TEXT("sg.EffectsQuality"), O.Effects);
	Game.SetDetail(O.Effects);
	Set(TEXT("sg.PostProcessQuality"), O.Post);
	Set(TEXT("sg.AntiAliasingQuality"), O.AntiAliasing);
	Set(TEXT("r.ScreenPercentage"), O.Resolution);
	Set(TEXT("r.VSync"), O.bVSync ? 1 : 0);
	Set(TEXT("t.MaxFPS"), O.FrameCap);
	int32& Rays = Applied[9];
	if (Rays != (O.bRays ? 1 : 0))
	{
		Rays = O.bRays ? 1 : 0;
		Game.SetRayTracing(O.bRays, bSayRays);
	}
	int32& Light = Applied[10];
	if (Light != O.Brightness * 1000 + O.Bloom)
	{
		Light = O.Brightness * 1000 + O.Bloom;
		Game.SetLight(O.Brightness / 100.f, O.Bloom / 100.f);
	}
}

void AEidolonHUD::Obey(AEidolonGameMode& Game, APlayerController& Player, const Eidolon::Ui::Orders& Do)
{
	AEidolonHero* Hero = Cast<AEidolonHero>(Player.GetPawn());
	for (const int Ability : Do.Use) Game.UseAbility(Ability);
	if (Do.bJump && Hero) Hero->Leap();
	if (Do.Drink >= 0) Game.Drink(Do.Drink);
	if (Do.bNextTarget) Game.SelectNext(Player.GetControlRotation().Yaw);
	if (Do.bTravel) Game.Travel();
	if (Do.bRestart) Game.ResetFight();
	if (Do.BagDrop >= 0) Game.DropFromBag(Do.BagDrop);
	Game.Manage(Do);
	if (Do.Turn != 0.f) Game.TurnFigure(Do.Turn);
	if (Do.bSetOut) Game.SetOut();
	Game.Show(Face.Pane());
	if (Do.bSelect) Game.SelectAt(&Player, Do.SelectX, Do.SelectY, Do.bSelectKeeps);
	if (Do.bClicked) Game.Click();
	if (Do.bChanged)
	{
		bUnsaved = true;
		Apply(Game, Player, !Face.IsOpen());
	}
}

void AEidolonHUD::DrawHUD()
{
	Super::DrawHUD();
	AEidolonGameMode* Game = GetWorld()->GetAuthGameMode<AEidolonGameMode>();
	APlayerController* Player = GetOwningPlayerController();
	if (!Game || !Player || !Canvas || Game->Battle.Units.size() < 2 || !Game->BodyOf(Game->FriendIndex())) return;
	if (!Atlas)
	{
		DrawText(TEXT("The interface pictures (UI/Atlas.png) are missing. Run the updater again."), FLinearColor(1.f, 0.f, 0.f), 40.f, 40.f, GEngine->GetMediumFont());
		return;
	}
	if (!bApplied)
	{
		Apply(*Game, *Player, false);
		bApplied = true;
	}

	float X, Y;
	if (Player->GetMousePosition(X, Y))
	{
		MouseX = X;
		MouseY = Y;
	}
	Eidolon::Ui::Input In;
	Listen(*Player, In);
	Eidolon::Ui::View View;
	Look(*Game, View);
	std::vector<Eidolon::Ui::Quad> Quads;
	Quads.reserve(3000);
	Eidolon::Ui::Orders Do;
	Face.Frame(In, View, Quads, Do);

	const float Wide = Atlas->GetSizeX(), High = Atlas->GetSizeY();
	for (const Eidolon::Ui::Quad& Q : Quads)
	{
		if (Q.bPicture) DrawTexture(Atlas, Q.X, Q.Y, Q.W, Q.H, Q.U / Wide, Q.V / High, Q.UW / Wide, Q.VH / High, Shade(Q.Tint), BLEND_Translucent);
		else DrawRect(Shade(Q.Tint), Q.X, Q.Y, Q.W, Q.H);
	}
	Obey(*Game, *Player, Do);

	// The game waits while a window is up, and the pointer stays in sight while things are dragged.
	if (Face.IsOpen() != bWasOpen)
	{
		bWasOpen = Face.IsOpen();
		UGameplayStatics::SetGamePaused(this, bWasOpen);
	}
	// The armory's screens also keep the pointer in sight, so that the hero can be dragged round.
	const bool bWantFree = bWasOpen || Game->IsBrowsing();
	// Changed only with the buttons up, since changing it lets go of the mouse.
	if (bPointerFree != bWantFree && !In.bLeft && !In.bRight)
	{
		bPointerFree = bWantFree;
		FInputModeGameAndUI Mode;
		Mode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
		Mode.SetHideCursorDuringCapture(!bPointerFree);
		Player->SetInputMode(Mode);
	}
	if (bUnsaved && !In.bLeft) Keep(); // not at every step of a slider's way
}
