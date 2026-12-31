// The game's interface: what is on screen, what the mouse and keys do to it, and the player's own choices. No Unreal types,
// so it can be tested and pictured anywhere (see Tests). The Unreal HUD feeds it and draws what it asks for.
#pragma once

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
	enum EBind { BindForward, BindBack, BindLeft, BindRight, BindJump, BindTarget, BindMenu, BindTravel, BindRestart, BindRays, BindSlot, BindBag = BindSlot + 12, BindHeal, BindCount };
	constexpr int SlotCount = 12, BarSlots = 6, AbilityCount = 6;
	/** A key, by the name Unreal gives it, with what is held along with it. */
	struct Chord { std::string Key; bool bShift = false, bCtrl = false, bAlt = false; };
	/** The parts of the screen that can be moved. */
	enum EPart { PartBar1, PartBar2, PartSelf, PartFriend, PartTarget, PartCount };
	enum ETab { TabGraphics, TabControls, TabBars, TabCount };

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

	/** An enemy in the fight, at the point over its head. Cast is below 0 when it is not casting. */
	struct Foe { float X, Y, Health, Cast; };
	struct Tag { float X, Y; std::string Text; };
	/** A number floating up from a fighter. */
	struct Number { float X, Y, Size, Alpha; Colour Tint; std::string Text; };
	struct Ability { float Left = 0; bool bUsable = true, bTempting = false, bQueued = false; float PressAge = 10, ReadyAge = 10; };

	/** Loot lying on the floor, at the point above it. */
	struct Spoils { float X, Y; bool bThings; };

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
		/** Loot::Item ids in the bag, the slots it has, and what another costs, or 0 if none can be bought. */
		std::vector<int> Bag;
		int Capacity = 12;
		long long SlotPrice = 0;
		std::vector<Spoils> Loot;
		/** The nearest way out. Off the screen, ExitSide says which way to turn: -1 left, 1 right, 0 when it is at ExitX, ExitY. */
		bool bExit = false;
		float ExitX = 0, ExitY = 0, ExitMetres = 0;
		int ExitSide = 0;
		/** How far through getting out, 0 to 1, or below 0 when not. */
		float Leaving = -1;
		/** Seconds until another bandage or draught can be used. */
		float HealWait = 0;
		/** What death took, to say under the notice of it. */
		std::string Lost;
	};

	/** What the player asked for this frame. */
	struct Orders
	{
		std::vector<int> Use; // abilities
		bool bJump = false, bNextTarget = false, bTravel = false, bRestart = false;
		/** Use or put down something in the bag, by its place there, or -1. Buy another slot. Use whichever supply suits best. */
		int BagUse = -1, BagDrop = -1;
		bool bBuySlot = false, bHeal = false;
		/** A click on the world. A right click keeps the target if there is nothing there. */
		bool bSelect = false, bSelectKeeps = false;
		float SelectX = 0, SelectY = 0;
		/** The options changed, so apply and save them. */
		bool bChanged = false;
		bool bClicked = false; // a button was pressed, for a sound
	};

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
		void Close() { bMenu = bArranging = false; Capture = -1; Held = -1; Dragged = -1; Part = -1; }
		bool IsMenu() const { return bMenu; }
		bool IsArranging() const { return bArranging; }
		/** Waiting for a key: which bind times two, plus which of its keys, or -1. */
		int Capturing() const { return Capture; }
		/** Where things were drawn in the last frame, for the tests. */
		struct Box { float X, Y, W, H; bool Has(float Px, float Py) const { return Px >= X && Py >= Y && Px < X + W && Py < Y + H; } };
		struct Spot { int Id; Box At; };
		/** Ids of the things that can be clicked, for Find. */
		enum EId { IdNone, IdTab = 100, IdPreset = 200, IdSlider = 300, IdToggle = 400, IdKey = 500, IdButton = 600, IdSlot = 700, IdBook = 800, IdShape = 900, IdPart = 1000, IdBag = 1100 };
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
	};

	/** How a key is written: short for the corner of a button, or in full. */
	std::string KeyLabel(const Chord& C, bool bShort);
}
}
