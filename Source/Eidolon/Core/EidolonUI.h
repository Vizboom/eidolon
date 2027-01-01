// The game's interface: what is on screen, what the mouse and keys do to it, and the player's own choices. No Unreal types,
// so it can be tested and pictured anywhere (see Tests). The Unreal HUD feeds it and draws what it asks for.
#pragma once

#include "EidolonTalents.h"

#include <string>
#include <vector>

namespace Eidolon
{
namespace Ui
{
	/** sRGB, 0 to 1. */
	struct Colour { float R, G, B, A; };
	/** One thing to draw: a part of UI/Atlas.png, in its pixels, tinted; or a flat colour. */
	struct Quad { float X, Y, W, H, U, V, UW, VH; Colour Tint; bool bPicture; };

	/** What can be given a key. The twelve action buttons start at BindSlot. What came later follows them, so that saved keys keep their places. */
	enum EBind { BindForward, BindBack, BindLeft, BindRight, BindJump, BindTarget, BindMenu, BindTravel, BindRestart, BindRays, BindSlot, BindBag = BindSlot + 12, BindPotion, BindPotion2, BindUse, BindCount };
	constexpr int SlotCount = 12, BarSlots = 6, AbilityCount = 10;
	/** A key, by the name Unreal gives it, with what is held along with it. */
	struct Chord { std::string Key; bool bShift = false, bCtrl = false, bAlt = false; };
	/** The parts of the screen that can be moved. */
	enum EPart { PartBar1, PartBar2, PartSelf, PartFriend, PartTarget, PartCount };
	enum ETab { TabGraphics, TabControls, TabBars, TabCount };
	/** The armory's screens. */
	enum EPane { PaneNone, PaneGear, PaneTalents, PaneStash, PaneWorkshop, PaneQuests };
	/** No piece of gear picked at a station. Otherwise it is where the piece is, as Loot::Progress::Piece has it. */
	constexpr int NoPiece = -1000;
	/** What the armory's screens remember between frames. */
	struct ArmoryState
	{
		int Pane = PaneNone, Page = 0, Kind = 0;
		/** Which kind of gear is being looked for, and which thing in the stash, or -1. */
		int Filter = -1, Picked = -1;
		/** On the workshop screen: the station looked at, and the piece being worked on. */
		int Station = 0, Piece = NoPiece;
		/** The picked piece's own number, to find it again when paying for something has moved it. */
		unsigned PieceSeed = 0;
		bool bTurning = false;
		float LastX = 0;
	};

	struct Options
	{
		/** 0 low to 3 epic. */
		int ViewDistance = 3, Shadows = 3, Textures = 3, Effects = 3, Post = 3, AntiAliasing = 3;
		/** Percentages, and frames a second with 0 for no limit. */
		int Resolution = 100, Brightness = 100, Bloom = 100, FrameCap = 0;
		bool bRays = true, bVSync = false;
		int MouseSpeed = 100, Shake = 100;
		bool bInvert = false;
		int UiScale = 100, ButtonSize = 100, Columns[2] = {6, 6};
		bool bSecondBar = false, bNumbers = true, bTooltips = true;
		/** The ability on each action button, or -1. */
		int Slots[SlotCount];
		/** Two keys for each thing. */
		Chord Keys[BindCount][2];
		/** Where the middle of each part is, as a share of the screen, or below 0 to leave it where it starts. */
		float PartX[PartCount], PartY[PartCount];

		Options();
		void ResetGraphics();
		void ResetControls();
		void ResetLayout();
		/** 0 low to 3 epic, or -1 if set by hand. */
		int Preset() const;
		void SetPreset(int Level);
		std::string Save() const;
		/** Takes what it understands and leaves the rest as it was. */
		void Load(const std::string& Text);
	};

	/** The mouse and keys this frame. */
	struct Input
	{
		float Width = 1920, Height = 1080, Time = 0, Dt = 0;
		float X = -1, Y = -1;
		bool bLeft = false, bRight = false; // held
		bool bShift = false, bCtrl = false, bAlt = false;
		/** Keys that went down this frame, the mouse buttons among them. Only those of Screen::Watched need be looked for. */
		std::vector<std::string> Pressed;
		/** How far the mouse moved, in Unreal's axis units. */
		float MoveX = 0, MoveY = 0;
	};

	/** An enemy in the fight, at the point over its head. Cast is below 0 when it is not casting, and bKick says a kick would stop it. */
	struct Foe { float X, Y, Health, Cast; bool bKick = false; };
	struct Tag { float X, Y; std::string Text; };
	/** A number floating up from a fighter. */
	struct Number { float X, Y, Size, Alpha; Colour Tint; std::string Text; };
	struct Ability { float Left = 0; bool bUsable = true, bTempting = false, bQueued = false; float PressAge = 10, ReadyAge = 10; bool bKnown = true; };

	/** Loot lying on the floor, at the point above it. */
	struct Spoils { float X, Y; bool bThings; };

	/** What the practice dummies have counted. */
	struct Practice
	{
		bool bShown = false, bRunning = false;
		float PerSecond = 0, Total = 0, Seconds = 0, Before = 0;
		struct Share { int Kind; float Amount; };
		/** Most first. Kind is as DamageMeter::By has it. */
		std::vector<Share> By;
	};

	/** What the game has to show. */
	struct View
	{
		Ability Abilities[AbilityCount];
		float Health = 1, MaxHealth = 1, Rage = 0;
		bool bAlive = true;
		float FriendHealth = 1;
		bool bFriendAlive = true, bFriendShield = false;
		/** No target if the name is empty; no cast if Cast is below 0. */
		std::string TargetName, CastName;
		float TargetHealth = 1, Cast = -1;
		bool bKick = false;
		/** How many needless blows he is still smarting from, and for how long. */
		int Battered = 0;
		float BatteredLeft = 0;
		std::vector<Foe> Foes;
		std::vector<Tag> Friends;
		std::vector<Number> Numbers;
		/** The brackets round the target. */
		bool bMark = false;
		float MarkX = 0, MarkTop = 0, MarkBottom = 0;
		std::string Notice, Build;
		bool bGoodNews = false;
		/** How red the edges of the screen are, 0 to 1. */
		float Hurt = 0;
		bool bRaysSupported = true;

		/** The hero's level, and how far towards the next, 0 to 1. */
		int Level = 1;
		float Xp = 0;
		/** Money carried and at risk, and money safely banked, in copper. */
		long long Purse = 0, Bank = 0;
		/** What is kept between runs, and whether the hero is in the armory, looking at it. */
		const Loot::Progress* Career = nullptr;
		/** The run he is on, for how the bounties are coming along. */
		const Loot::Run* Delve = nullptr;
		bool bArmory = false;
		/** What is in the bag, the slots it has, and what another costs, or 0 if none can be bought. */
		std::vector<Loot::Thing> Bag;
		int Capacity = 12;
		long long SlotPrice = 0;
		std::vector<Spoils> Loot;
		/** The nearest way out. Off the screen, ExitSide says which way to turn: -1 left, 1 right, 0 when it is at ExitX, ExitY. */
		bool bExit = false;
		float ExitX = 0, ExitY = 0, ExitMetres = 0;
		int ExitSide = 0;
		/** How far through getting out, 0 to 1, or below 0 when not. */
		float Leaving = -1;
		/** What death took, to say under the notice of it. */
		std::string Lost;
		/** The potions to hand, by item or -1, how many of each, and what is left of the wait between them, in seconds. */
		int Potion[Loot::BeltSlots] = {-1, -1}, PotionsLeft[Loot::BeltSlots] = {0, 0};
		float PotionWait = 0;
		/** What is left of each potion's good, in seconds, by EPotion. */
		float Boon[Eidolon::PotionCount] = {};
		/** In the armory: there are dummies to fight, what they have counted, and the built station he stands by, or -1. */
		bool bTraining = false;
		Practice Dummies;
		int NearStation = -1;
		/** Whether he stands by the board with the bounties on it. */
		bool bNearBoard = false;
	};

	/** What the player asked for this frame. */
	struct Orders
	{
		std::vector<int> Use; // abilities
		bool bJump = false, bNextTarget = false, bTravel = false, bRestart = false;
		/** Put down something in the bag, by its place there, or -1. Buy another slot. */
		int BagDrop = -1;
		bool bBuySlot = false;
		/** Drink the potion in this place on the belt, or -1. */
		int Drink = -1;
		/** In the armory: wear a thing from the stash in a place, take a place's thing off, sell a thing (and all of its kind), sell all treasure. */
		int Wear = -1, WearPlace = -1, TakeOff = -1, Sell = -1;
		bool bSellStack = false, bSellTreasure = false;
		/** Learn a talent, forget them all, look at another hero, go out on a run. */
		int Learn = -1, PickHero = -1;
		/** At the stations: build one; make a piece for a slot; raise, enchant or set the gem in the piece at Piece; break a stored thing down;
		    sew a bag; weave a cloak or hat; brew a potion, or put it on or off the belt. */
		int Unlock = -1, Make = -1, Raise = NoPiece, Piece = NoPiece, Enchant = -1, Gem = -1, Break = -1, WeaveSlot = -1, WeaveShape = -1, Brew = -1, Belt = -1;
		bool bSewBag = false;
		/** On the board: take a bounty, give one up, or be paid for one, or for Loot::TheStory. */
		int TakeQuest = -1, DropQuest = -1, ClaimQuest = NoPiece;
		bool bForget = false, bSetOut = false;
		/** Radians to turn the hero on show. */
		float Turn = 0;
		/** A click on the world. A right click keeps the target if there is nothing there. */
		bool bSelect = false, bSelectKeeps = false;
		float SelectX = 0, SelectY = 0;
		/** The options changed, so apply and save them. */
		bool bChanged = false;
		bool bClicked = false; // a button was pressed, for a sound
	};

	/** Do what the armory's screens asked to what is kept. True if anything changed. */
	bool Apply(Loot::Progress& Career, const Orders& Do, Rng& Random);

	class Screen
	{
	public:
		Options Chosen;

		/** Lay everything out, answer the mouse and keys, and add what is to be drawn to Out. */
		void Frame(const Input& In, const View& Game, std::vector<Quad>& Out, Orders& Do);
		/** A menu is up, or the interface is being moved, so the game should wait. */
		bool IsOpen() const { return bMenu || bArranging; }
		/** The keys that mean something just now. */
		std::vector<std::string> Watched() const;
		/** Whether the pointer was over the interface in the last frame. */
		bool IsOver() const { return bOver; }

		void Open(ETab Which) { bMenu = true; bArranging = false; Tab = Which; Capture = -1; bBag = false; }
		void Arrange() { bArranging = true; bMenu = false; Capture = -1; bBag = false; }
		/** The bag is looked into while the game goes on. */
		bool IsBag() const { return bBag; }
		/** Which of the armory's screens is up. */
		int Pane() const { return Armory.Pane; }
		void ShowPane(int Which) { const int Station = Armory.Station; Armory = ArmoryState(); Armory.Pane = Which; Armory.Station = Station; bBag = false; }
		void Close() { bMenu = bArranging = false; Capture = -1; Held = -1; Dragged = -1; Part = -1; }
		bool IsMenu() const { return bMenu; }
		bool IsArranging() const { return bArranging; }
		/** Waiting for a key: which bind times two, plus which of its keys, or -1. */
		int Capturing() const { return Capture; }
		/** Where things were drawn in the last frame, for the tests. */
		struct Box { float X, Y, W, H; bool Has(float Px, float Py) const { return Px >= X && Py >= Y && Px < X + W && Py < Y + H; } };
		struct Spot { int Id; Box At; };
		/** Ids of the things that can be clicked, for Find. */
		enum EId { IdNone, IdTab = 100, IdPreset = 200, IdSlider = 300, IdToggle = 400, IdKey = 500, IdButton = 600, IdSlot = 700, IdBook = 800, IdShape = 900, IdPart = 1000, IdBag = 1100,
			IdPane = 1200, IdHero = 1210, IdSetOut = 1220, IdWorn = 1230, IdFilter = 1248, IdPrev = 1241, IdNext = 1242, IdForget = 1243, IdSell = 1244, IdSellStack = 1245, IdSellTreasure = 1246, IdKind = 1250, IdTalent = 1300, IdCell = 1400,
			IdStation = 1500, IdUnlock = 1510, IdMake = 1520, IdRaise = 1540, IdBreak = 1541, IdOpenStash = 1542, IdSew = 1543, IdEnchant = 1550, IdGem = 1570, IdWeave = 1590, IdBrew = 1600,
			IdBelt = 1610, IdPick = 1700, IdPickPrev = 1760, IdPickNext = 1761, IdPotion = 1800, IdTakeQuest = 1900, IdDropQuest = 1910, IdClaimQuest = 1920, IdClaimStory = 1930 };
		/** The box of something drawn in the last frame, or nothing of no size. */
		Box Find(int Id) const;

	private:
		bool bMenu = false, bArranging = false, bOver = false, bBag = false;
		ETab Tab = TabGraphics;
		int Capture = -1, Dragged = -1, Held = -1, HeldFrom = -1, Part = -1;
		std::string WaitingModifier, Note;
		float NoteLeft = 0, GrabX = 0, GrabY = 0;
		/** A right button that may turn out to be a click. */
		bool bRightDown = false;
		float RightTime = 0, RightTravel = 0, RightX = 0, RightY = 0;
		std::vector<Spot> Spots;
		ArmoryState Armory;
		/** Which abilities were known last frame, so that one newly learnt can be put on a button. */
		bool bWasKnown[AbilityCount] = {}, bKnownSeen = false;
	};

	/** How a key is written: short for the corner of a button, or in full. */
	std::string KeyLabel(const Chord& C, bool bShort);
}
}
