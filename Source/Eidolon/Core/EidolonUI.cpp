#include "EidolonUI.h"
#include "EidolonCore.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>

namespace Eidolon
{
namespace Ui
{
namespace
{
	struct FSprite { short X, Y, W, H; };
	struct FGlyph { short X, Y, W, H, OffX, OffY; float Advance; };
	struct FFace { int Kind; float Size, Cap; FGlyph Glyphs[95]; };
#include "Atlas.inl"
	static_assert(SprIconShockwave - SprIconMortal == AbilityCount - 1, "a picture for each ability, in order");
	static_assert(SprWearHat - SprWearHelm == Loot::SlotKinds - 1, "a picture for each kind of gear, in order");
	static_assert(SprGlyphTrap - SprGlyphHeart == Loot::GlyphCount - 1, "a picture for each talent emblem, in order");
	static_assert(static_cast<int>(EAbility::BarCount) == AbilityCount, "the abilities a player has");
	static_assert(SprItemWhetstone - SprItemSpoon == Loot::PicCount - 1, "a picture for each kind of thing, in order");

	enum EFont { Title, Body, Bold };
	enum EAlign { AlignLeft, AlignCentre, AlignRight };

	Colour Rgb(int Hex, float Alpha = 1.f) { return Colour{((Hex >> 16) & 255) / 255.f, ((Hex >> 8) & 255) / 255.f, (Hex & 255) / 255.f, Alpha}; }
	Colour Fade(Colour C, float By) { C.A *= By; return C; }
	const Colour White = {1, 1, 1, 1}, Ink = Rgb(0xf3e9d6), Dim = Rgb(0xb5a68c), Gold = Rgb(0xe9b95a), Bad = Rgb(0xff7b5c), Black = {0, 0, 0, 1};
	float Limit(float V, float Low, float High) { return V < Low ? Low : V > High ? High : V; }

	const char* const Blurb[AbilityCount] = {
		"A heavy blow that leaves a bleeding wound and lays the enemy open to Heroic Strike.",
		"A great stroke that spends rage. Far stronger on an enemy Mortal Strike has laid open.",
		"Rush an enemy some way off and stun it. Breaks off any spell it is casting.",
		"A fist that interrupts a spell. It glows when there is one to stop.",
		"Strikes every enemy around you at once. Spends rage.",
		"A killing blow for an enemy below a quarter of its health.",
		"For 12 seconds you strike harder and far more often critically. Gives rage.",
		"You become a storm of steel for 4 seconds, striking everything near again and again.",
		"Heals a third of your health at once and turns aside damage for 10 seconds.",
		"A blow to the ground that strikes all around and stuns all but bosses."};

	const char* const BindName[BindSlot] = {"Move forward", "Move back", "Step left", "Step right", "Jump", "Next enemy", "Open options", "Next room", "Start the fight again", "Ray tracing on or off"};
	std::string NameOfBind(int Bind)
	{
		if (Bind == BindBag) return "Open the bag or gear";
		if (Bind == BindPotion) return "Drink first potion";
		if (Bind == BindPotion2) return "Drink second potion";
		if (Bind == BindUse) return "Use a station";
		return Bind < BindSlot ? std::string(BindName[Bind]) : "Action button " + std::to_string(Bind - BindSlot + 1);
	}

	const char* const Modifiers[] = {"LeftShift", "RightShift", "LeftControl", "RightControl", "LeftAlt", "RightAlt"};
	bool IsModifier(const std::string& Key) { for (const char* M : Modifiers) if (Key == M) return true; return false; }

	const char* const Numbers[] = {"Zero", "One", "Two", "Three", "Four", "Five", "Six", "Seven", "Eight", "Nine"};
	/** Keys that can be given to something. Escape and the function keys Unreal's editor takes for itself are left out. */
	std::vector<std::string> Bindable()
	{
		std::vector<std::string> Keys;
		for (char C = 'A'; C <= 'Z'; ++C) Keys.push_back(std::string(1, C));
		for (const char* N : Numbers) { Keys.push_back(N); Keys.push_back(std::string("NumPad") + N); }
		for (const char* K : {"F6", "F7", "F9", "F10", "F12", "SpaceBar", "Tab", "Enter", "BackSpace", "CapsLock", "Insert", "Delete", "Home", "End", "PageUp", "PageDown", "Up", "Down", "Left", "Right",
			"Semicolon", "Equals", "Comma", "Hyphen", "Period", "Slash", "Tilde", "LeftBracket", "Backslash", "RightBracket", "Apostrophe", "Multiply", "Add", "Subtract", "Decimal", "Divide",
			"MiddleMouseButton", "ThumbMouseButton", "ThumbMouseButton2", "MouseScrollUp", "MouseScrollDown"}) Keys.push_back(K);
		for (const char* M : Modifiers) Keys.push_back(M);
		return Keys;
	}

	bool Same(const Chord& A, const Chord& B) { return A.Key == B.Key && A.bShift == B.bShift && A.bCtrl == B.bCtrl && A.bAlt == B.bAlt; }

	/** What a press of Key means: the thing bound to it with exactly what is held, or else to the key alone. -1 if nothing. */
	int Meaning(const Options& O, const std::string& Key, const Input& In)
	{
		const bool Shift = In.bShift && Key.find("Shift") == std::string::npos, Ctrl = In.bCtrl && Key.find("Control") == std::string::npos, Alt = In.bAlt && Key.find("Alt") == std::string::npos;
		for (int Pass = 0; Pass < 2; ++Pass)
		{
			const Chord Want{Key, Pass == 0 && Shift, Pass == 0 && Ctrl, Pass == 0 && Alt};
			for (int i = BindJump; i < BindCount; ++i) // the first four are held, not pressed
				if (i < BindSlot + BarSlots || i >= BindSlot + SlotCount || O.bSecondBar) // a hidden bar's keys are free for what is under them
				for (const Chord& C : O.Keys[i]) if (Same(C, Want)) return i;
		}
		return -1;
	}

	std::string Number2(float V) { char Text[32]; std::snprintf(Text, sizeof Text, V < 9.95f ? "%.1f" : "%.0f", static_cast<double>(V)); return Text; }
	std::string Whole(float V) { return std::to_string(static_cast<int>(V + 0.5f)); }

	/** Adds quads to the list. Sizes given to it are in pixels. */
	struct Painter
	{
		std::vector<Quad>& Out;

		void Rect(float X, float Y, float W, float H, Colour C) { if (W > 0 && H > 0) Out.push_back(Quad{X, Y, W, H, 0, 0, 0, 0, C, false}); }
		void Part(int Sprite, float U, float V, float UW, float VH, float X, float Y, float W, float H, Colour C)
		{
			const FSprite& S = GSprites[Sprite];
			if (W > 0 && H > 0) Out.push_back(Quad{X, Y, W, H, S.X + U, S.Y + V, UW, VH, C, true});
		}
		void Picture(int Sprite, float X, float Y, float W, float H, Colour C = White) { Part(Sprite, 0, 0, GSprites[Sprite].W, GSprites[Sprite].H, X, Y, W, H, C); }
		/** A frame stretched to fit, its corners kept square. Corner is in the atlas, and Scale is how large it is drawn. */
		void Frame(int Sprite, float X, float Y, float W, float H, float Corner, float Scale, Colour C = White)
		{
			const float SW = GSprites[Sprite].W, SH = GSprites[Sprite].H, D = std::min({Corner * Scale, W / 2, H / 2});
			const float Us[4] = {0, Corner, SW - Corner, SW}, Vs[4] = {0, Corner, SH - Corner, SH}, Xs[4] = {X, X + D, X + W - D, X + W}, Ys[4] = {Y, Y + D, Y + H - D, Y + H};
			for (int j = 0; j < 3; ++j) for (int i = 0; i < 3; ++i) Part(Sprite, Us[i], Vs[j], Us[i + 1] - Us[i], Vs[j + 1] - Vs[j], Xs[i], Ys[j], Xs[i + 1] - Xs[i], Ys[j + 1] - Ys[j], C);
		}

		static const FFace& Face(EFont Font, float Px)
		{
			const FFace* Best = nullptr;
			for (const FFace& F : GFaces)
			{
				if (F.Kind != static_cast<int>(Font)) continue;
				// The smallest that is big enough, or else the biggest there is.
				if (!Best || (Best->Size < Px * 0.95f ? F.Size > Best->Size : F.Size >= Px * 0.95f && F.Size < Best->Size)) Best = &F;
			}
			return *Best;
		}
		static float Width(EFont Font, float Px, const std::string& Text)
		{
			const FFace& F = Face(Font, Px);
			float W = 0;
			for (const char C : Text) if (C >= 32 && C < 127) W += F.Glyphs[C - 32].Advance;
			return W * Px / F.Size;
		}
		/** Y is the middle of a capital letter. */
		void Text(EFont Font, float Px, float X, float Y, const std::string& What, Colour C, EAlign Align = AlignLeft, bool bShadow = true)
		{
			const FFace& F = Face(Font, Px);
			const float K = Px / F.Size, Base = std::floor(Y + F.Cap * K / 2 + 0.5f);
			if (Align != AlignLeft) X -= Width(Font, Px, What) * (Align == AlignCentre ? 0.5f : 1.f);
			const float Drop = std::max(1.f, std::floor(Px / 14));
			for (int Pass = bShadow ? 0 : 1; Pass < 2; ++Pass)
			{
				float At = X + (Pass ? 0 : Drop);
				for (const char Ch : What)
				{
					if (Ch < 32 || Ch >= 127) continue;
					const FGlyph& G = F.Glyphs[Ch - 32];
					if (Ch != ' ') Out.push_back(Quad{At + G.OffX * K, Base + G.OffY * K + (Pass ? 0 : Drop), G.W * K, G.H * K, static_cast<float>(G.X), static_cast<float>(G.Y), static_cast<float>(G.W), static_cast<float>(G.H), Pass ? C : Fade(Black, C.A * 0.85f), true});
					At += G.Advance * K;
				}
			}
		}
		/** Words broken to fit Wide. Returns the height used. */
		float Wrapped(EFont Font, float Px, float X, float Y, float Wide, const std::string& What, Colour C, bool bDraw = true)
		{
			std::string Line;
			float Used = 0;
			size_t At = 0;
			while (At <= What.size())
			{
				const size_t End = std::min(What.find(' ', At), What.size());
				const std::string Word = What.substr(At, End - At), Longer = Line.empty() ? Word : Line + " " + Word;
				if (!Line.empty() && Width(Font, Px, Longer) > Wide) { if (bDraw) Text(Font, Px, X, Y + Used, Line, C); Used += Px * 1.25f; Line = Word; }
				else Line = Longer;
				At = End + 1;
			}
			if (bDraw && !Line.empty()) Text(Font, Px, X, Y + Used, Line, C);
			return Used + Px * 1.25f;
		}

		void Bar(float X, float Y, float W, float H, float Fill, Colour C, float S, const std::string& Label = std::string(), float Px = 0)
		{
			Frame(SprBarBack, X, Y, W, H, 12, S * 0.5f);
			const float Inner = 3 * S, Full = (W - 2 * Inner) * Limit(Fill, 0, 1);
			Part(SprBarFill, 4, 1, 8, 30, X + Inner, Y + Inner, Full, H - 2 * Inner, C);
			if (Full > 2 * S && Fill < 0.995f) Rect(X + Inner + Full - S, Y + Inner, 2 * S, H - 2 * Inner, Fade(White, 0.5f));
			Frame(SprBarEdge, X, Y, W, H, 12, S * 0.55f);
			if (!Label.empty()) Text(Bold, Px, X + W / 2, Y + H / 2, Label, Ink, AlignCentre);
		}

		/** Money in its coins, starting at X, or ending there if bFromRight. Returns the width. */
		float Money(float X, float Y, long long Copper, float Px, bool bFromRight, Colour C = Ink)
		{
			const Loot::Coins Split = Loot::Split(Copper);
			const long long Count[3] = {Split.Gold, Split.Silver, Split.Copper};
			const int Coin[3] = {SprCoinGold, SprCoinSilver, SprCoinCopper};
			const bool bNothing = Copper <= 0;
			const float Across = Px * 1.15f, Gap = Px * 0.4f;
			float Wide = 0;
			for (int i = 0; i < 3; ++i) if (Count[i] > 0 || (bNothing && i == 2)) Wide += Width(Bold, Px, std::to_string(Count[i])) + 2 + Across + Gap;
			Wide -= Gap;
			float At = bFromRight ? X - Wide : X;
			for (int i = 0; i < 3; ++i)
			{
				if (Count[i] <= 0 && !(bNothing && i == 2)) continue;
				const std::string Number = std::to_string(Count[i]);
				Text(Bold, Px, At, Y, Number, C);
				At += Width(Bold, Px, Number) + 2;
				Picture(Coin[i], At, Y - Across / 2, Across, Across, Fade(White, C.A));
				At += Across + Gap;
			}
			return Wide;
		}

		/** Darken what is left of a cooldown, like the hand of a clock. Left runs from 1 to 0. */
		void Sweep(float X, float Y, float Size, float Left, Colour C)
		{
			if (Left <= 0) return;
			const int Cells = 28;
			const float Cell = Size / Cells, From = 6.2831853f * (1 - Limit(Left, 0, 1));
			for (int j = 0; j < Cells; ++j)
			{
				int Run = -1;
				for (int i = 0; i <= Cells; ++i)
				{
					bool bDark = false;
					if (i < Cells)
					{
						float A = std::atan2((i + 0.5f) * Cell - Size / 2, Size / 2 - (j + 0.5f) * Cell); // clockwise from the top
						if (A < 0) A += 6.2831853f;
						bDark = A >= From;
					}
					if (bDark && Run < 0) Run = i;
					if (!bDark && Run >= 0) { Rect(X + Run * Cell, Y + j * Cell, (i - Run) * Cell, Cell, C); Run = -1; }
				}
			}
		}
	};

	struct Rect4 { float X, Y, W, H; };
	bool In(const Rect4& R, float X, float Y) { return X >= R.X && Y >= R.Y && X < R.X + R.W && Y < R.Y + R.H; }

	#include "ArmoryUI.inl"

	// ------------------------------------------------------------ the parts of the screen, in units of a 1080 high screen

	int ColumnsOf(const Options& O, int Bar) { const int C = O.Columns[Bar]; return C == 1 || C == 2 || C == 3 ? C : BarSlots; }
	float ButtonOf(const Options& O, float S) { return 64 * S * O.ButtonSize / 100.f; }

	void PartSize(const Options& O, int Which, float S, float& W, float& H)
	{
		if (Which == PartBar1 || Which == PartBar2)
		{
			const int Cols = ColumnsOf(O, Which), Rows = BarSlots / Cols;
			const float B = ButtonOf(O, S), Gap = 6 * S, Pad = 10 * S;
			W = 2 * Pad + Cols * B + (Cols - 1) * Gap; H = 2 * Pad + Rows * B + (Rows - 1) * Gap;
		}
		else if (Which == PartSelf) { W = 440 * S; H = 84 * S; }
		else if (Which == PartFriend) { W = 320 * S; H = 78 * S; }
		else { W = 520 * S; H = 84 * S; }
	}

	Rect4 PartRect(const Options& O, int Which, float S, float ScreenW, float ScreenH)
	{
		float W, H, BarW, BarH, SelfW, SelfH;
		PartSize(O, Which, S, W, H);
		PartSize(O, PartBar1, S, BarW, BarH); PartSize(O, PartSelf, S, SelfW, SelfH);
		float X = (ScreenW - W) / 2, Y = 0;
		if (O.PartX[Which] >= 0) { X = O.PartX[Which] * ScreenW - W / 2; Y = O.PartY[Which] * ScreenH - H / 2; }
		else if (Which == PartBar1) Y = ScreenH - H - 14 * S;
		else if (Which == PartSelf) Y = ScreenH - 14 * S - BarH - 8 * S - H;
		else if (Which == PartBar2) Y = ScreenH - 14 * S - BarH - 8 * S - SelfH - 8 * S - H;
		else if (Which == PartFriend) { X = 16 * S; Y = 16 * S; }
		else Y = 14 * S;
		return Rect4{Limit(X, 0, std::max(0.f, ScreenW - W)), Limit(Y, 0, std::max(0.f, ScreenH - H)), W, H};
	}

	Rect4 SlotRect(const Options& O, const Rect4& Bar, int Which, int Index, float S)
	{
		const int Cols = ColumnsOf(O, Which);
		const float B = ButtonOf(O, S), Gap = 6 * S, Pad = 10 * S;
		return Rect4{Bar.X + Pad + (Index % Cols) * (B + Gap), Bar.Y + Pad + (Index / Cols) * (B + Gap), B, B};
	}

	const char* const PartName[PartCount] = {"Action bar", "Second action bar", "Your health", "Paladin", "Enemy"};
}

// ---------------------------------------------------------------- options

Options::Options() { ResetGraphics(); ResetControls(); ResetLayout(); }

void Options::ResetGraphics()
{
	ViewDistance = Shadows = Textures = Effects = Post = AntiAliasing = 3;
	Resolution = Brightness = Bloom = 100; FrameCap = 0; bRays = true; bVSync = false;
}

void Options::ResetControls()
{
	MouseSpeed = Shake = 100; bInvert = false;
	for (auto& Two : Keys) for (Chord& C : Two) C = Chord();
	Keys[BindBag][0].Key = "B"; Keys[BindBag][1].Key = "I";
	Keys[BindPotion][0].Key = "H"; Keys[BindPotion2][0].Key = "J"; Keys[BindUse][0].Key = "E";
	const char* const First[BindSlot] = {"W", "S", "A", "D", "SpaceBar", "Tab", "O", "T", "R", "G"};
	for (int i = 0; i < BindSlot; ++i) Keys[i][0].Key = First[i];
	const char* const Arrows[4] = {"Up", "Down", "Left", "Right"};
	for (int i = 0; i < 4; ++i) Keys[i][1].Key = Arrows[i];
	for (int i = 0; i < SlotCount; ++i) { Chord& C = Keys[BindSlot + i][0]; C.Key = Numbers[i % BarSlots + 1]; C.bShift = i >= BarSlots; }
}

void Options::ResetLayout()
{
	UiScale = ButtonSize = 100; Columns[0] = Columns[1] = BarSlots; bSecondBar = false; bNumbers = bTooltips = true;
	for (int i = 0; i < SlotCount; ++i) Slots[i] = i < BarSlots ? i : -1;
	for (int i = 0; i < PartCount; ++i) PartX[i] = PartY[i] = -1;
}

int Options::Preset() const
{
	for (int Level = 0; Level < 4; ++Level)
	{
		Options Test = *this;
		Test.SetPreset(Level);
		if (Test.ViewDistance == ViewDistance && Test.Shadows == Shadows && Test.Textures == Textures && Test.Effects == Effects && Test.Post == Post && Test.AntiAliasing == AntiAliasing && Test.Resolution == Resolution && Test.bRays == bRays) return Level;
	}
	return -1;
}

void Options::SetPreset(int Level)
{
	ViewDistance = Shadows = Textures = Effects = Post = AntiAliasing = Level;
	Resolution = Level == 0 ? 70 : Level == 1 ? 85 : 100;
	bRays = Level == 3;
}

namespace
{
	/** Every whole number and switch that is saved, with its name and limits. */
	template <class O, class Fn> void Each(O& Self, Fn&& Visit)
	{
		Visit("view", Self.ViewDistance, 0, 3); Visit("shadows", Self.Shadows, 0, 3); Visit("textures", Self.Textures, 0, 3); Visit("effects", Self.Effects, 0, 3);
		Visit("post", Self.Post, 0, 3); Visit("aa", Self.AntiAliasing, 0, 3); Visit("resolution", Self.Resolution, 50, 100); Visit("brightness", Self.Brightness, 50, 200);
		Visit("bloom", Self.Bloom, 0, 200); Visit("framecap", Self.FrameCap, 0, 240); Visit("mouse", Self.MouseSpeed, 20, 300); Visit("shake", Self.Shake, 0, 100);
		Visit("uiscale", Self.UiScale, 70, 150); Visit("buttons", Self.ButtonSize, 70, 160); Visit("columns1", Self.Columns[0], 1, 6); Visit("columns2", Self.Columns[1], 1, 6);
	}
	template <class O, class Fn> void EachSwitch(O& Self, Fn&& Visit)
	{
		Visit("rays", Self.bRays); Visit("vsync", Self.bVSync); Visit("invert", Self.bInvert); Visit("bar2", Self.bSecondBar); Visit("numbers", Self.bNumbers); Visit("tooltips", Self.bTooltips);
	}
}

std::string Options::Save() const
{
	// name=value; with no new lines, to sit on one line of an ini file.
	std::string Text;
	const auto Add = [&](const std::string& Name, const std::string& Value) { Text += Name + "=" + Value + ";"; };
	Each(*this, [&](const char* Name, int Value, int, int) { Add(Name, std::to_string(Value)); });
	EachSwitch(*this, [&](const char* Name, bool Value) { Add(Name, Value ? "1" : "0"); });
	for (int i = 0; i < SlotCount; ++i) Add("slot" + std::to_string(i), std::to_string(Slots[i]));
	for (int i = 0; i < BindCount; ++i)
		for (int k = 0; k < 2; ++k)
		{
			const Chord& C = Keys[i][k];
			Add("key" + std::to_string(i) + "." + std::to_string(k), C.Key + "|" + std::to_string((C.bShift ? 1 : 0) + (C.bCtrl ? 2 : 0) + (C.bAlt ? 4 : 0)));
		}
	for (int i = 0; i < PartCount; ++i) Add("part" + std::to_string(i), std::to_string(static_cast<int>(std::floor(PartX[i] * 10000 + 0.5f))) + "," + std::to_string(static_cast<int>(std::floor(PartY[i] * 10000 + 0.5f))));
	return Text;
}

void Options::Load(const std::string& Text)
{
	size_t At = 0;
	while (At < Text.size())
	{
		const size_t End = std::min(Text.find(';', At), Text.size()), Equals = Text.find('=', At);
		if (Equals != std::string::npos && Equals < End)
		{
			const std::string Name = Text.substr(At, Equals - At), Value = Text.substr(Equals + 1, End - Equals - 1);
			const int Count = std::atoi(Value.c_str());
			Each(*this, [&](const char* N, int& Into, int Low, int High) { if (Name == N) Into = std::max(Low, std::min(High, Count)); });
			EachSwitch(*this, [&](const char* N, bool& Into) { if (Name == N) Into = Count != 0; });
			for (int i = 0; i < SlotCount; ++i) if (Name == "slot" + std::to_string(i)) Slots[i] = Count >= 0 && Count < AbilityCount ? Count : -1;
			for (int i = 0; i < BindCount; ++i)
				for (int k = 0; k < 2; ++k)
					if (Name == "key" + std::to_string(i) + "." + std::to_string(k))
					{
						const size_t Bar = Value.rfind('|');
						if (Bar == std::string::npos) continue;
						const int Held = std::atoi(Value.c_str() + Bar + 1);
						Keys[i][k] = Chord{Value.substr(0, Bar), (Held & 1) != 0, (Held & 2) != 0, (Held & 4) != 0};
					}
			for (int i = 0; i < PartCount; ++i)
				if (Name == "part" + std::to_string(i) && Value.find(',') != std::string::npos)
				{
					const float X = Count / 10000.f, Y = std::atoi(Value.c_str() + Value.find(',') + 1) / 10000.f;
					PartX[i] = X < 0 || Y < 0 ? -1 : std::min(X, 1.f); PartY[i] = X < 0 || Y < 0 ? -1 : std::min(Y, 1.f);
				}
		}
		At = End + 1;
	}
}

std::string KeyLabel(const Chord& C, bool bShort)
{
	if (C.Key.empty()) return bShort ? "" : "-";
	std::string Key = C.Key;
	for (int i = 0; i < 10; ++i)
	{
		if (C.Key == Numbers[i]) Key = std::to_string(i);
		else if (C.Key == std::string("NumPad") + Numbers[i]) Key = (bShort ? "N" : "Num ") + std::to_string(i);
	}
	const struct { const char *Name, *Full, *Short; } Said[] = {
		{"SpaceBar", "Space", "Spc"}, {"LeftShift", "Left Shift", "LSh"}, {"RightShift", "Right Shift", "RSh"}, {"LeftControl", "Left Ctrl", "LCt"}, {"RightControl", "Right Ctrl", "RCt"},
		{"LeftAlt", "Left Alt", "LAlt"}, {"RightAlt", "Right Alt", "RAlt"}, {"MiddleMouseButton", "Middle mouse", "M3"}, {"ThumbMouseButton", "Mouse 4", "M4"}, {"ThumbMouseButton2", "Mouse 5", "M5"},
		{"MouseScrollUp", "Wheel up", "WhU"}, {"MouseScrollDown", "Wheel down", "WhD"}, {"PageUp", "Page up", "PgU"}, {"PageDown", "Page down", "PgD"}, {"BackSpace", "Backspace", "Bksp"}, {"CapsLock", "Caps Lock", "Caps"},
		{"Semicolon", ";", ";"}, {"Equals", "=", "="}, {"Comma", ",", ","}, {"Hyphen", "-", "-"}, {"Period", ".", "."}, {"Slash", "/", "/"}, {"Tilde", "`", "`"}, {"LeftBracket", "[", "["},
		{"Backslash", "\\", "\\"}, {"RightBracket", "]", "]"}, {"Apostrophe", "'", "'"}};
	for (const auto& One : Said) if (C.Key == One.Name) Key = bShort ? One.Short : One.Full;
	const std::string Before = std::string(C.bCtrl ? (bShort ? "C-" : "Ctrl+") : "") + (C.bAlt ? (bShort ? "A-" : "Alt+") : "") + (C.bShift ? (bShort ? "S-" : "Shift+") : "");
	return Before + Key;
}

std::vector<std::string> Screen::Watched() const
{
	std::vector<std::string> Keys = {"LeftMouseButton", "RightMouseButton", "Escape"};
	const auto Add = [&](const std::string& Key) { if (!Key.empty() && std::find(Keys.begin(), Keys.end(), Key) == Keys.end()) Keys.push_back(Key); };
	if (Capture >= 0) for (const std::string& Key : Bindable()) Add(Key);
	else for (const auto& Two : Chosen.Keys) for (const Chord& C : Two) Add(C.Key);
	return Keys;
}

Screen::Box Screen::Find(int Id) const
{
	for (const Spot& One : Spots) if (One.Id == Id) return One.At;
	return Box{0, 0, 0, 0};
}

bool Apply(Loot::Progress& Career, const Orders& Do, Rng& Random)
{
	bool bDone = false;
	if (Do.PickHero >= 0 && Do.PickHero < Loot::HeroCount && Do.PickHero != Career.Hero) { Career.Hero = Do.PickHero; bDone = true; }
	if (Do.Wear >= 0) bDone = Career.Wear(Do.Wear, Career.Hero, Do.WearPlace) || bDone;
	if (Do.TakeOff >= 0) bDone = Career.TakeOff(Career.Hero, Do.TakeOff) || bDone;
	if (Do.Sell >= 0 && Do.Sell < static_cast<int>(Career.Stash.size()))
	{
		const Loot::Thing Sold = Career.Stash[static_cast<size_t>(Do.Sell)];
		if (Do.bSellStack && !Sold.IsGear())
		{
			for (int i = static_cast<int>(Career.Stash.size()) - 1; i >= 0; --i)
				if (!Career.Stash[static_cast<size_t>(i)].IsGear() && Career.Stash[static_cast<size_t>(i)].Id == Sold.Id) Career.Sell(i);
		}
		else Career.Sell(Do.Sell);
		bDone = true;
	}
	if (Do.bSellTreasure)
		for (int i = static_cast<int>(Career.Stash.size()) - 1; i >= 0; --i)
		{
			const Loot::Thing& T = Career.Stash[static_cast<size_t>(i)];
			if (!T.IsGear() && Loot::Item(T.Id).Kind == Loot::EKind::Treasure) bDone = Career.Sell(i) || bDone;
		}
	if (Do.Learn >= 0) bDone = Loot::Learn(Career, Career.Hero, Do.Learn) || bDone;
	if (Do.bForget) { Loot::ForgetTalents(Career, Career.Hero); bDone = true; }
	if (Do.Unlock >= 0) bDone = Career.Unlock(Do.Unlock) || bDone;
	if (Do.Make >= 0) bDone = Career.Make(Do.Make, Random) || bDone;
	if (Do.Raise != NoPiece) bDone = Career.Raise(Do.Raise) || bDone;
	if (Do.Enchant >= 0) bDone = Career.Enchant(Do.Piece, Do.Enchant) || bDone;
	if (Do.Gem >= 0) bDone = Career.Set(Do.Piece, Do.Gem) || bDone;
	if (Do.Break != NoPiece) bDone = Career.Break(Do.Break) || bDone;
	if (Do.bSewBag) bDone = Career.SewBag() || bDone;
	if (Do.WeaveSlot >= 0) bDone = Career.Weave(Do.WeaveSlot, Do.WeaveShape, Random) || bDone;
	if (Do.Brew >= 0) bDone = Career.Brew(Do.Brew) || bDone;
	if (Do.Belt >= 0) bDone = Career.ToggleBelt(Do.Belt) || bDone;
	if (Do.bBuySlot) bDone = Career.BuySlot() || bDone;
	if (Do.TakeQuest >= 0) bDone = Career.Take(Do.TakeQuest) || bDone;
	if (Do.DropQuest >= 0) bDone = Career.GiveUp(Do.DropQuest) || bDone;
	if (Do.ClaimQuest != NoPiece) bDone = Career.Claim(Do.ClaimQuest) || bDone;
	return bDone;
}

// ---------------------------------------------------------------- a frame

void Screen::Frame(const Input& Now, const View& Game, std::vector<Quad>& Out, Orders& Do)
{
	Painter P{Out};
	Options& O = Chosen;
	const float W = Now.Width, H = Now.Height, Mx = Now.X, My = Now.Y;
	const float S = Limit(H / 1080.f, 0.66f, 2.4f) * O.UiScale / 100.f;
	const auto Pressed = [&](const char* Key) { return std::find(Now.Pressed.begin(), Now.Pressed.end(), Key) != Now.Pressed.end(); };
	bool bLeftClick = Pressed("LeftMouseButton"), bRightClick = Pressed("RightMouseButton");
	const bool bWasOpen = IsOpen();
	Spots.clear();
	bOver = false;
	NoteLeft = std::max(0.f, NoteLeft - Now.Dt);

	const auto Changed = [&] { Do.bChanged = true; };
	const auto Mark = [&](int Id, float X, float Y, float Wide, float High) { Spots.push_back(Spot{Id, Box{X, Y, Wide, High}}); };

	// -------------------------------- keys

	if (Capture >= 0)
	{
		// The next key goes to the box that was clicked. A shift, control or alt alone is taken when it is let go.
		const int Bind = Capture / 2, Which = Capture % 2;
		const auto Give = [&](const Chord& C)
		{
			for (int i = 0; i < BindCount; ++i)
				for (int k = 0; k < 2; ++k)
					if ((i != Bind || k != Which) && Same(O.Keys[i][k], C))
					{
						O.Keys[i][k] = Chord();
						Note = KeyLabel(C, false) + " no longer does \"" + NameOfBind(i) + "\"";
						NoteLeft = 4;
					}
			O.Keys[Bind][Which] = C;
			Capture = -1; WaitingModifier.clear(); Changed();
		};
		if (Pressed("Escape") || bRightClick) { Capture = -1; WaitingModifier.clear(); bRightClick = false; }
		else
		{
			for (const std::string& Key : Now.Pressed)
			{
				if (Key == "LeftMouseButton" || Key == "RightMouseButton") continue;
				if (IsModifier(Key)) { WaitingModifier = Key; continue; }
				Give(Chord{Key, Now.bShift, Now.bCtrl, Now.bAlt});
				break;
			}
			if (Capture >= 0 && !WaitingModifier.empty() && !Now.bShift && !Now.bCtrl && !Now.bAlt) Give(Chord{WaitingModifier, false, false, false});
			if (Capture >= 0 && bLeftClick) { Capture = -1; WaitingModifier.clear(); } // a click elsewhere gives up, and does what it does
		}
	}
	else
	{
		for (const std::string& Key : Now.Pressed)
		{
			if (Key == "LeftMouseButton" || Key == "RightMouseButton") continue;
			if (Key == "Escape") { if (IsOpen()) Close(); else if (Armory.Pane != PaneNone && Game.bArmory) Armory.Pane = PaneNone; else bBag = false; continue; }
			const int Bind = Meaning(O, Key, Now);
			if (Bind == BindMenu) { if (IsOpen()) Close(); else Open(Tab); continue; }
			if (IsOpen() || Bind < 0) continue;
			if (Game.bArmory && Bind == BindBag) { ShowPane(Armory.Pane == PaneGear ? PaneNone : PaneGear); continue; }
			if (Game.bArmory && Bind == BindUse)
			{
				if (Armory.Pane == PaneNone && Game.NearStation >= 0)
				{
					// The stash opens on what is stored, once there is one.
					ShowPane(Game.NearStation == Loot::StationStash && Game.Career && Game.Career->Built[Loot::StationStash] ? PaneStash : PaneWorkshop);
					Armory.Station = Game.NearStation;
				}
				else if (Armory.Pane == PaneNone && Game.bNearBoard) ShowPane(PaneQuests);
				continue;
			}
			// Nothing to fight in the armory but the dummies, and they can be, with no screen up.
			const bool bPractice = Game.bTraining && Armory.Pane == PaneNone && (Bind == BindTarget || Bind == BindPotion || Bind == BindPotion2 || (Bind >= BindSlot && Bind < BindSlot + SlotCount));
			if (Game.bArmory && Bind != BindJump && Bind != BindRays && !bPractice) continue;
			if (Game.bArmory && Armory.Pane != PaneNone && Bind == BindJump) continue;
			if (Bind == BindJump) Do.bJump = true;
			else if (Bind == BindPotion || Bind == BindPotion2) Do.Drink = Bind - BindPotion;
			else if (Bind == BindBag) bBag = !bBag;
			else if (Bind == BindTarget) Do.bNextTarget = true;
			else if (Bind == BindTravel) Do.bTravel = true;
			else if (Bind == BindRestart) Do.bRestart = true;
			else if (Bind == BindRays) { O.bRays = !O.bRays; Changed(); }
			else if (Bind >= BindSlot && Bind < BindSlot + SlotCount)
			{
				const int Slot = Bind - BindSlot, Which = O.Slots[Slot];
				if (Which >= 0) Do.Use.push_back(Which);
			}
		}
	}
	// What the mouse does on opening or closing by key waits until the new screen has been seen.
	if (bWasOpen != IsOpen()) bLeftClick = bRightClick = false;

	// -------------------------------- the screen under any menu

	const bool bPlay = !IsOpen();
	// A newly learnt ability is put on a free button, opening the second bar if it has to.
	for (int i = 0; i < AbilityCount; ++i)
	{
		const bool bKnown = Game.Abilities[i].bKnown;
		if (bKnownSeen && bKnown && !bWasKnown[i] && std::find(O.Slots, O.Slots + SlotCount, i) == O.Slots + SlotCount)
		{
			int* Free_ = std::find(O.Slots, O.Slots + SlotCount, -1);
			if (Free_ != O.Slots + SlotCount) { *Free_ = i; O.bSecondBar = O.bSecondBar || Free_ - O.Slots >= BarSlots; Changed(); }
		}
		bWasKnown[i] = bKnown;
	}
	bKnownSeen = true;
	const bool bHome = Game.bArmory && Game.Career && !bArranging;
	if (!Game.bArmory) Armory = ArmoryState();
	// In the armory the fighting interface is only up to fight the dummies.
	const bool bTrain = bHome && Game.bTraining && Armory.Pane == PaneNone, bFighting = !bHome || bTrain;
	const bool bBars[2] = {bFighting, O.bSecondBar && bFighting};
	Rect4 Parts[PartCount];
	for (int i = 0; i < PartCount; ++i) Parts[i] = PartRect(O, i, S, W, H);

	if (Game.Hurt > 0.01f)
	{
		const int Bands = 16;
		const float Thick = H * 0.011f;
		for (int i = 0; i < Bands; ++i)
		{
			const float K = 1 - static_cast<float>(i) / Bands, In_ = i * Thick;
			const Colour Red{0.55f, 0, 0, Game.Hurt * 0.55f * K * K};
			P.Rect(In_, In_, W - 2 * In_, Thick, Red); P.Rect(In_, H - In_ - Thick, W - 2 * In_, Thick, Red);
			P.Rect(In_, In_ + Thick, Thick, H - 2 * (In_ + Thick), Red); P.Rect(W - In_ - Thick, In_ + Thick, Thick, H - 2 * (In_ + Thick), Red);
		}
	}

	for (const Spoils& One : Game.Loot)
	{
		const float Big = (One.bThings ? 40 : 30) * S, Bob = 3 * S * std::sin(Now.Time * 3 + One.X * 0.05f);
		P.Picture(One.bThings ? SprBag : SprCoinGold, One.X - Big / 2, One.Y - Big + Bob, Big, Big);
	}
	for (const Tag& One : Game.Friends) P.Text(Bold, 17 * S, One.X, One.Y, One.Text, Rgb(0xa9dd93), AlignCentre);
	for (const Foe& One : Game.Foes)
	{
		P.Bar(One.X - 46 * S, One.Y - 14 * S, 92 * S, 12 * S, One.Health, Rgb(0xc0261c), S * 0.6f);
		if (One.Cast < 0) continue;
		// Violet with a boot can be kicked. Orange has to be stepped out of.
		P.Bar(One.X - 46 * S, One.Y - 2 * S, 92 * S, 9 * S, One.Cast, Rgb(One.bKick ? 0xa070ff : 0xff8a26), S * 0.5f);
		if (One.bKick) P.Picture(SprIconPummel, One.X - 70 * S, One.Y - 13 * S, 22 * S, 22 * S);
	}
	if (Game.bMark)
	{
		const Colour Red = Rgb(0xff3a1e, 0.95f);
		const float Tall = Game.MarkBottom - Game.MarkTop, Half = Tall * 0.32f, Long = std::max(8 * S, Tall * 0.13f), Thick = 3 * S;
		for (int i = 0; i < 4; ++i)
		{
			const bool bRight = (i & 1) != 0, bLow = (i & 2) != 0;
			const float CX = Game.MarkX + (bRight ? Half : -Half), CY = bLow ? Game.MarkBottom : Game.MarkTop;
			P.Rect(bRight ? CX - Long : CX, bLow ? CY - Thick : CY, Long, Thick, Red);
			P.Rect(bRight ? CX - Thick : CX, bLow ? CY - Long : CY, Thick, Long, Red);
		}
		const float Bounce = 4 * S * std::sin(Now.Time * 5);
		for (int i = 0; i < 7; ++i) P.Rect(Game.MarkX - (14 - i * 2) * S, Game.MarkTop - 36 * S + Bounce + i * 2 * S, (28 - i * 4) * S, 2 * S + 0.5f, Red);
	}
	if (O.bNumbers) for (const Number& One : Game.Numbers) P.Text(Bold, 22 * S * One.Size, One.X, One.Y, One.Text, Fade(One.Tint, One.Alpha), AlignCentre);

	const auto DrawSelf = [&](const Rect4& R)
	{
		const float K = R.W / 440;
		P.Picture(SprWarrior, R.X, R.Y + 4 * K, 76 * K, 76 * K);
		P.Bar(R.X + 82 * K, R.Y + 12 * K, 354 * K, 34 * K, Game.Health / Game.MaxHealth, Rgb(0x3f9d35), S, Whole(Game.Health) + " / " + Whole(Game.MaxHealth), 18 * S);
		P.Bar(R.X + 82 * K, R.Y + 48 * K, 322 * K, 24 * K, Game.Rage / 100, Rgb(0xb51d12), S, Whole(Game.Rage) + " rage", 15 * S);
		P.Rect(R.X + 84 * K, R.Y + 75 * K, 318 * K, 7 * K, Fade(Black, 0.8f));
		P.Rect(R.X + 85 * K, R.Y + 76 * K, 316 * K * Limit(Game.Xp, 0, 1), 5 * K, Rgb(0x9a6ae0));
		P.Frame(SprPlate, R.X + 44 * K, R.Y + 55 * K, 36 * K, 28 * K, 16, S * 0.45f);
		P.Text(Bold, 15 * S, R.X + 62 * K, R.Y + 69 * K, std::to_string(Game.Level), Gold, AlignCentre);
	};
	const auto DrawFriend = [&](const Rect4& R)
	{
		const float K = R.W / 320;
		if (Game.bFriendShield) P.Picture(SprGlow, R.X + 39 * K - 62 * K, R.Y + 39 * K - 62 * K, 124 * K, 124 * K, Rgb(0xffd060, 0.9f));
		P.Frame(SprPlate, R.X + 30 * K, R.Y + 8 * K, 288 * K, 62 * K, 16, S * 0.8f);
		P.Picture(SprPaladin, R.X, R.Y, 78 * K, 78 * K, Game.bFriendAlive ? White : Rgb(0x6a6a6a));
		P.Text(Title, 24 * S, R.X + 86 * K, R.Y + 27 * K, "Paladin", Game.bFriendShield ? Gold : Ink);
		if (!Game.bFriendAlive) P.Text(Bold, 14 * S, R.X + 304 * K, R.Y + 27 * K, "fallen", Bad, AlignRight);
		else if (Game.bFriendShield) P.Text(Bold, 14 * S, R.X + 304 * K, R.Y + 27 * K, "shield up", Gold, AlignRight);
		P.Bar(R.X + 84 * K, R.Y + 40 * K, 222 * K, 22 * K, Game.FriendHealth, Rgb(0xb0566c), S, Whole(std::ceil(Game.FriendHealth * 100)) + "%", 14 * S);
	};
	const auto DrawTarget = [&](const Rect4& R, const std::string& Name, float Health, const std::string& Spell, float Cast, bool bKick)
	{
		const float K = R.W / 520;
		P.Frame(SprPlate, R.X, R.Y, R.W, 56 * K, 16, S * 0.8f);
		P.Text(Title, 24 * S, R.X + R.W / 2, R.Y + 17 * K, Name, Rgb(0xffd9a0), AlignCentre);
		P.Bar(R.X + 12 * K, R.Y + 29 * K, 496 * K, 20 * K, Health, Rgb(0xb3231a), S, Whole(std::ceil(Health * 100)) + "%", 13 * S);
		if (Cast < 0) return;
		P.Bar(R.X + 80 * K, R.Y + 60 * K, 360 * K, 22 * K, Cast, Rgb(bKick ? 0x8558dd : 0xe07a24), S, Spell, 14 * S);
		if (bKick) P.Picture(SprIconPummel, R.X + 46 * K, R.Y + 56 * K, 30 * K, 30 * K);
	};
	if (bFighting) DrawSelf(Parts[PartSelf]);
	if (!bHome) DrawFriend(Parts[PartFriend]);
	if (bFighting)
	{
		// What is left of each potion, under his own frame.
		const Rect4& Self_ = Parts[PartSelf];
		float X = Self_.X + 8 * S;
		if (Game.Battered > 0)
		{
			const float Beat = 1 + 0.06f * std::sin(Now.Time * 9);
			P.Picture(SprGlyphShield, X + 16 * S * (1 - Beat), Self_.Y + Self_.H + 4 * S + 16 * S * (1 - Beat), 32 * S * Beat, 32 * S * Beat, Rgb(0xff5038));
			P.Text(Bold, 17 * S, X + 31 * S, Self_.Y + Self_.H + 30 * S, "x" + std::to_string(Game.Battered), White, AlignCentre);
			P.Text(Bold, 13 * S, X + 16 * S, Self_.Y + Self_.H + 46 * S, "Battered", Bad, AlignCentre);
			X += 66 * S;
		}
		for (int i = 0; i < PotionCount; ++i)
		{
			if (Game.Boon[i] <= 0) continue;
			P.Picture(SprItemFury + i, X, Self_.Y + Self_.H + 4 * S, 32 * S, 32 * S);
			P.Text(Bold, 13 * S, X + 16 * S, Self_.Y + Self_.H + 44 * S, Whole(std::ceil(Game.Boon[i])), Ink, AlignCentre);
			X += 40 * S;
		}
	}
	// At home the hero and screen tabs are along the top, so the target's frame goes under them.
	if (bFighting && !Game.TargetName.empty())
	{
		Rect4 At = Parts[PartTarget];
		if (bHome) At.Y = std::max(At.Y, 132 * std::min(W / 1920, H / 1080));
		DrawTarget(At, Game.TargetName, Game.TargetHealth, Game.CastName, Game.Cast, Game.bKick);
	}
	else if (bArranging) DrawTarget(Parts[PartTarget], "Enemy", 0.7f, "Spell", 0.5f, true);

	// An action button. Bright when it can be used, and dark under a turning hand while it comes back.
	const auto DrawSlot = [&](const Rect4& R, int Which, const std::string& Key, bool bLive)
	{
		if (Which < 0)
		{
			P.Picture(SprSlotEmpty, R.X, R.Y, R.W, R.H);
			P.Text(Bold, 13 * S, R.X + 7 * S, R.Y + 11 * S, Key, Dim);
			return;
		}
		const Ability& A = Game.Abilities[Which];
		if (!A.bKnown)
		{
			P.Picture(SprIconMortal + Which, R.X + R.W * 0.05f, R.Y + R.W * 0.05f, R.W * 0.9f, R.W * 0.9f, Rgb(0x48444c));
			P.Picture(SprSlot, R.X, R.Y, R.W, R.H, Rgb(0x8a847e));
			P.Picture(SprLock, R.X + R.W * 0.28f, R.Y + R.H * 0.3f, R.W * 0.44f, R.H * 0.44f, Fade(White, 0.8f));
			P.Text(Bold, std::max(11.f, R.W * 0.22f), R.X + R.W * 0.11f, R.Y + R.W * 0.19f, Key, Dim);
			return;
		}
		const float Pop = bLive ? std::max(0.f, 1 - A.PressAge / 0.14f) : 0, Flash = bLive ? std::max(0.f, 1 - A.ReadyAge / 0.45f) : 0, Shrink = Pop * R.W * 0.05f;
		const float X = R.X + Shrink, Y = R.Y + Shrink, B = R.W - 2 * Shrink, Big = B * 128 / 68;
		if (bLive && A.bTempting) P.Picture(SprGlow, X + B / 2 - Big / 2, Y + B / 2 - Big / 2, Big, Big, Rgb(0xffa020, 0.75f + 0.25f * std::sin(Now.Time * 9)));
		else if (bLive && (Flash > 0 || A.bQueued)) P.Picture(SprGlow, X + B / 2 - Big / 2, Y + B / 2 - Big / 2, Big, Big, Rgb(0xfff0c0, std::max(Flash, A.bQueued ? 0.7f : 0.f)));
		const float In_ = B * 0.05f;
		const bool bReady = !bLive || A.bUsable;
		// Grey when something else is in the way. While it comes back, the turning shadow says enough.
		P.Picture(SprIconMortal + Which, X + In_, Y + In_, B - 2 * In_, B - 2 * In_, bReady || A.Left > 0 ? White : Rgb(0x66606a));
		const float Total = GetAbility(static_cast<EAbility>(Which)).Cooldown;
		if (bLive && A.Left > 0 && Total > 0) P.Sweep(X + In_, Y + In_, B - 2 * In_, A.Left / Total, Fade(Black, 0.64f));
		if (Flash > 0) P.Rect(X + In_, Y + In_, B - 2 * In_, B - 2 * In_, Rgb(0xffe8b0, Flash * 0.45f));
		P.Picture(SprSlot, X, Y, B, B, A.bTempting && bLive ? Rgb(0xffd9a0) : White);
		if (bLive && A.Left > 0) P.Text(Bold, B * 0.36f, X + B / 2, Y + B * 0.54f, Number2(A.Left), Ink, AlignCentre);
		P.Text(Bold, std::max(11.f, B * 0.22f), X + B * 0.11f, Y + B * 0.19f, Key, Ink);
	};

	const int First[2] = {0, BarSlots};
	int Under = -1; // the action button under the pointer
	for (int b = 0; b < 2; ++b)
	{
		if (!bBars[b]) continue;
		const Rect4& R = Parts[b];
		P.Frame(SprPlate, R.X, R.Y, R.W, R.H, 16, S * 0.8f);
		for (int i = 0; i < BarSlots; ++i)
		{
			const int Slot = First[b] + i;
			const Rect4 At = SlotRect(O, R, b, i, S);
			if (!bMenu) { Mark(IdSlot + Slot, At.X, At.Y, At.W, At.H); if (In(At, Mx, My)) Under = Slot; }
			DrawSlot(At, Held == O.Slots[Slot] && HeldFrom == Slot && Held >= 0 ? -1 : O.Slots[Slot], KeyLabel(O.Keys[BindSlot + Slot][0], true), bPlay);
		}
	}

	// The way into the options, for the mouse.
	const float Cog = 40 * S;
	const Rect4 Gear{W - 168 * S, H - Cog - 16 * S, 152 * S, Cog};
	Mark(IdButton, Gear.X, Gear.Y, Gear.W, Gear.H);

	if (!Game.Notice.empty() && bPlay && (!bHome || Armory.Pane == PaneNone)) P.Text(Title, 34 * S, W / 2, H * 0.3f, Game.Notice, Game.bGoodNews ? Rgb(0xffdc92) : Bad, AlignCentre);
	if (Game.bExit && bPlay)
	{
		const float Big = 46 * S, Edge = 16 * S;
		const std::string Far = "Way out  " + Whole(Game.ExitMetres) + " m";
		float X = Limit(Game.ExitX, Edge + 70 * S, W - Edge - 70 * S), Y = Limit(Game.ExitY, Edge + 110 * S, H - 190 * S);
		if (Game.ExitSide != 0)
		{
			X = Game.ExitSide < 0 ? Edge + 70 * S : W - Edge - 70 * S;
			Y = H * 0.4f;
		}
		P.Picture(SprExit, X - Big / 2, Y - Big / 2, Big, Big);
		P.Text(Bold, 15 * S, X, Y + Big / 2 + 12 * S, Game.ExitSide < 0 ? "< " + Far : Game.ExitSide > 0 ? Far + " >" : Far, Rgb(0xbdf0a0), AlignCentre);
	}
	if (bPlay && !bHome && Game.bAlive && Game.Career && Game.Delve) QuestTracker(P, *Game.Career, *Game.Delve, W - 14 * S, 132 * S, S);
	if (Game.Leaving >= 0 && bPlay) P.Bar(W / 2 - 200 * S, H * 0.6f, 400 * S, 32 * S, Game.Leaving, Rgb(0x49a83c), S, "Getting out... hold here", 17 * S);
	if (!Game.bAlive && bPlay && !Game.Lost.empty()) P.Text(Bold, 19 * S, W / 2, H * 0.38f + 88 * S, Game.Lost, Bad, AlignCentre);
	if (!Game.bAlive && bPlay)
	{
		P.Text(Title, 64 * S, W / 2, H * 0.38f, "You have died", Rgb(0xff8a64), AlignCentre);
		P.Text(Body, 24 * S, W / 2, H * 0.38f + 52 * S, "Press " + KeyLabel(O.Keys[BindRestart][O.Keys[BindRestart][0].Key.empty() ? 1 : 0], false) + " to return to the armory", Ink, AlignCentre);
	}

	// The potions to hand, beside the action bar.
	const auto DrawPotions = [&]
	{
		const Rect4& Bar_ = Parts[PartBar1];
		const float Side_ = 58 * S;
		int Shown = 0;
		for (int i = 0; i < Loot::BeltSlots; ++i)
		{
			if (Game.Potion[i] < 0) continue;
			const Rect4 R{Bar_.X + Bar_.W + 10 * S + Shown++ * (Side_ + 6 * S), Bar_.Y + (Bar_.H - Side_) / 2, Side_, Side_};
			const bool bAt = In(R, Mx, My), bHas = Game.PotionsLeft[i] > 0;
			Mark(IdPotion + i, R.X, R.Y, R.W, R.H);
			if (bAt) bOver = true;
			P.Picture(SprSlotEmpty, R.X, R.Y, R.W, R.H);
			P.Picture(SprItemSpoon + Loot::Item(Game.Potion[i]).Picture, R.X + 4 * S, R.Y + 4 * S, R.W - 8 * S, R.H - 8 * S, bHas ? White : Rgb(0x58545c));
			if (Game.PotionWait > 0 && bHas) P.Sweep(R.X + 3 * S, R.Y + 3 * S, R.W - 6 * S, Game.PotionWait / PotionEvery, Fade(Black, 0.64f));
			P.Picture(SprSlot, R.X, R.Y, R.W, R.H, bAt ? Rgb(0xffe2a6) : White);
			P.Text(Bold, 13 * S, R.X + 7 * S, R.Y + 11 * S, KeyLabel(O.Keys[BindPotion + i][0], true), Ink);
			P.Text(Bold, 15 * S, R.X + R.W - 7 * S, R.Y + R.H - 11 * S, std::to_string(Game.PotionsLeft[i]), bHas ? Ink : Bad, AlignRight);
			if (bAt && bLeftClick) { bLeftClick = false; Do.Drink = i; Do.bClicked = true; }
		}
	};
	// A click on the world picks an enemy, and so does a right click, though a right drag only turns the camera.
	const auto ClickWorld = [&]
	{
		if (bLeftClick && Under >= 0 && O.Slots[Under] >= 0) { Do.Use.push_back(O.Slots[Under]); bLeftClick = false; }
		if (bLeftClick && !bOver && !IsOpen()) { Do.bSelect = true; Do.bSelectKeeps = false; Do.SelectX = Mx; Do.SelectY = My; }
		if (bRightClick && !bOver) { bRightDown = true; RightTime = RightTravel = 0; RightX = Mx; RightY = My; }
		if (bRightDown)
		{
			RightTime += Now.Dt; RightTravel += std::fabs(Now.MoveX) + std::fabs(Now.MoveY);
			if (!Now.bRight)
			{
				bRightDown = false;
				if (RightTime < 0.18f || (RightTime < 0.6f && RightTravel < 1.2f)) { Do.bSelect = true; Do.bSelectKeeps = true; Do.SelectX = RightX; Do.SelectY = RightY; }
			}
		}
	};
	const auto SlotTip = [&]
	{
		if (!O.bTooltips || Under < 0 || O.Slots[Under] < 0) return;
		const int A = O.Slots[Under];
		const AbilityDef& D = GetAbility(static_cast<EAbility>(A));
		const Box At = Find(IdSlot + Under);
		const float Wide = 340 * S, Text = 17 * S, Body_ = P.Wrapped(Body, Text, 0, 0, Wide - 32 * S, Blurb[A], Ink, false), High = Body_ + 86 * S;
		const float X = Limit(At.X + At.W / 2 - Wide / 2, 0, W - Wide), Y = At.Y - High - 10 * S > 0 ? At.Y - High - 10 * S : At.Y + At.H + 10 * S;
		P.Frame(SprPlate, X, Y, Wide, High, 16, S * 0.8f);
		P.Text(Title, 27 * S, X + 16 * S, Y + 24 * S, D.Name, Gold);
		std::string Facts = D.Cost > 0 ? Whole(D.Cost) + " rage" : D.Gain > 0 ? "Gives " + Whole(D.Gain) + " rage" : "No cost";
		Facts += "  |  " + Whole(D.Cooldown) + " sec cooldown";
		P.Text(Bold, 14 * S, X + 16 * S, Y + 50 * S, Facts, Dim);
		P.Wrapped(Body, Text, X + 16 * S, Y + 74 * S, Wide - 32 * S, Blurb[A], Ink);
	};
	// What the dummies have counted.
	const auto DrawPractice = [&]
	{
		const Practice& D = Game.Dummies;
		const float Wide = 330 * S, X = W - Wide - 14 * S, Y = 132 * S;
		const int Rows = std::min(8, static_cast<int>(D.By.size()));
		const float High = D.bShown ? (150 + Rows * 27) * S : 92 * S;
		P.Frame(SprPlate, X, Y, Wide, High, 16, S * 0.8f);
		if (In(Rect4{X, Y, Wide, High}, Mx, My)) bOver = true;
		P.Text(Title, 25 * S, X + 18 * S, Y + 24 * S, "Practice", Gold);
		if (!D.bShown)
		{
			P.Text(Body, 16 * S, X + 18 * S, Y + 62 * S, "Strike a dummy to start counting.", Dim);
			return;
		}
		P.Text(Bold, 15 * S, X + Wide - 18 * S, Y + 26 * S, D.bRunning ? Whole(D.Seconds) + " s" : "done, " + Whole(D.Seconds) + " s", D.bRunning ? Ink : Dim, AlignRight);
		P.Text(Title, 38 * S, X + 18 * S, Y + 66 * S, Whole(D.PerSecond), Rgb(0xffdc92));
		P.Text(Body, 15 * S, X + 24 * S + Painter::Width(Title, 38 * S, Whole(D.PerSecond)), Y + 70 * S, "damage a second", Dim);
		P.Text(Body, 15 * S, X + 18 * S, Y + 104 * S, Whole(D.Total) + " in all", Ink);
		if (D.Before > 0)
		{
			const float Change = (D.PerSecond - D.Before) / D.Before * 100;
			P.Text(Bold, 15 * S, X + Wide - 18 * S, Y + 104 * S, "last time " + Whole(D.Before) + " (" + (Change >= 0 ? "+" : "-") + Whole(std::fabs(Change)) + "%)", Change >= 0 ? Rgb(0x74d464) : Bad, AlignRight);
		}
		for (int i = 0; i < Rows; ++i)
		{
			const Practice::Share& Dealt = D.By[static_cast<size_t>(i)];
			const float At = Y + (132 + i * 27) * S, Share_ = D.Total > 0 ? Dealt.Amount / D.Total : 0;
			const std::string Name = Dealt.Kind == DamageMeter::Bleeding ? "Bleeding" : Dealt.Kind == static_cast<int>(EAbility::Count) ? "Attacks" : GetAbility(static_cast<EAbility>(Dealt.Kind)).Name;
			P.Rect(X + 14 * S, At - 11 * S, (Wide - 28 * S) * Share_, 23 * S, Rgb(0x8a3a20, 0.75f));
			P.Text(Bold, 14 * S, X + 20 * S, At, Name, Ink);
			P.Text(Bold, 14 * S, X + Wide - 20 * S, At, Whole(Dealt.Amount) + "  " + Whole(Share_ * 100) + "%", Ink, AlignRight);
		}
	};

	if (bPlay)
	{
		const bool bGear = In(Gear, Mx, My);
		P.Frame(bGear ? SprButtonHover : SprButton, Gear.X, Gear.Y, Gear.W, Gear.H, 14, S * 0.7f);
		P.Picture(SprGear, Gear.X + 9 * S, Gear.Y + 7 * S, 26 * S, 26 * S);
		const std::string Key = KeyLabel(O.Keys[BindMenu][0], false);
		P.Text(Bold, 17 * S, Gear.X + 42 * S, Gear.Y + Cog / 2, "Options", Ink);
		P.Text(Bold, 14 * S, Gear.X + Gear.W - 10 * S, Gear.Y + Cog / 2, Key == "-" ? "" : Key, Gold, AlignRight);

		for (int i = 0; i < PartCount; ++i)
			if ((i != PartTarget || !Game.TargetName.empty()) && (i != PartBar2 || O.bSecondBar) && In(Parts[i], Mx, My)) bOver = true;
		bOver = bOver || bGear;

		if (bHome)
		{
			if (bLeftClick && bGear) { Open(Tab); Do.bClicked = true; return; }
			const float M = std::min(W / 1920.f, H / 1080.f);
			Hall Here{P, Armory, Now, Game, Do, Spots, bLeftClick, bRightClick, bOver, M, (W - 1920 * M) / 2, (H - 1080 * M) / 2};
			ArmoryFrame(Here);
			if (Game.NearStation >= 0 && Armory.Pane == PaneNone)
			{
				const std::string Press_ = KeyLabel(O.Keys[BindUse][0], false);
				const bool bBuilt = Game.Career && Game.Career->Built[Game.NearStation];
				P.Text(Title, 27 * S, W / 2, H * 0.7f, "Press " + Press_ + (bBuilt ? " to use the " : " to see the ") + Loot::Station(Game.NearStation).Name, Rgb(0xffe2a6), AlignCentre);
			}
			else if (Game.bNearBoard && Armory.Pane == PaneNone) P.Text(Title, 27 * S, W / 2, H * 0.7f, "Press " + KeyLabel(O.Keys[BindUse][0], false) + " to read the board", Rgb(0xffe2a6), AlignCentre);
			if (!bTrain) { bRightDown = false; return; }
			DrawPotions();
			DrawPractice();
			ClickWorld();
			SlotTip();
			return;
		}

		DrawPotions();

		// Above the options button: the bag, and the money in it.
		const Rect4 Sack{Gear.X, Gear.Y - Cog - 8 * S, Gear.W, Cog};
		const bool bSack = In(Sack, Mx, My);
		bOver = bOver || bSack;
		Mark(IdButton + 7, Sack.X, Sack.Y, Sack.W, Sack.H);
		P.Frame(bBag ? SprButtonOn : bSack ? SprButtonHover : SprButton, Sack.X, Sack.Y, Sack.W, Sack.H, 14, S * 0.7f);
		P.Picture(SprBag, Sack.X + 7 * S, Sack.Y + 5 * S, 30 * S, 30 * S);
		const bool bFull = static_cast<int>(Game.Bag.size()) >= Game.Capacity;
		P.Text(Bold, 17 * S, Sack.X + 42 * S, Sack.Y + Cog / 2, std::to_string(Game.Bag.size()) + " / " + std::to_string(Game.Capacity), bFull ? Bad : Ink);
		const std::string SackKey = KeyLabel(O.Keys[BindBag][0], false);
		P.Text(Bold, 14 * S, Sack.X + Sack.W - 10 * S, Sack.Y + Cog / 2, SackKey == "-" ? "" : SackKey, Gold, AlignRight);
		P.Money(Sack.X + Sack.W - 4 * S, Sack.Y - 18 * S, Game.Purse, 18 * S, true);

		int Cell = -1; // the place in the bag under the pointer
		float BagX = 0, BagY = 0, K = S;
		if (bBag)
		{
			const float PW = 470, PH = 650;
			K = std::min({S, (W - 16) / PW, (H - 16) / PH});
			BagX = std::floor(W - PW * K - 12 * S);
			BagY = std::floor(Limit(Sack.Y - 44 * S - PH * K, 8, H - PH * K - 8));
			const Rect4 Window{BagX, BagY, PW * K, PH * K};
			if (In(Window, Mx, My)) { bOver = true; Under = -1; }
			P.Frame(SprPanel, Window.X, Window.Y, Window.W, Window.H, 48, K * 0.75f);
			const auto At = [&](float X, float Y, float Wide, float High) { return Rect4{BagX + X * K, BagY + Y * K, Wide * K, High * K}; };
			P.Text(Title, 32 * K, BagX + 26 * K, BagY + 34 * K, "Bag", Gold);
			P.Text(Bold, 17 * K, BagX + 200 * K, BagY + 35 * K, "Level " + std::to_string(Game.Level), Ink, AlignCentre);
			const Rect4 Shut = At(PW - 56, 18, 34, 34);
			Mark(IdButton + 9, Shut.X, Shut.Y, Shut.W, Shut.H);
			P.Frame(In(Shut, Mx, My) ? SprButtonHover : SprButton, Shut.X, Shut.Y, Shut.W, Shut.H, 14, K * 0.6f);
			P.Text(Bold, 18 * K, Shut.X + Shut.W / 2, Shut.Y + Shut.H / 2, "x", Ink, AlignCentre);
			P.Bar(BagX + 26 * K, BagY + 58 * K, (PW - 52) * K, 16 * K, Game.Xp, Rgb(0x9a6ae0), K * 0.6f);
			P.Text(Body, 16 * K, BagX + 26 * K, BagY + 94 * K, "Carried, lost if you die", Dim);
			P.Money(BagX + (PW - 26) * K, BagY + 94 * K, Game.Purse, 17 * K, true);
			P.Text(Body, 16 * K, BagX + 26 * K, BagY + 120 * K, "Banked, safe", Dim);
			P.Money(BagX + (PW - 26) * K, BagY + 120 * K, Game.Bank, 17 * K, true);

			for (int i = 0; i < Loot::MostSlots; ++i)
			{
				const Rect4 R = At(19 + (i % 8) * 54.6f, 140 + (i / 8) * 60.f, 50, 50);
				const bool bHas = i < static_cast<int>(Game.Bag.size()), bOpen = bHas || i < Game.Capacity;
				Mark(IdBag + i, R.X, R.Y, R.W, R.H);
				if (In(R, Mx, My)) Cell = i;
				if (!bOpen)
				{
					P.Picture(SprSlotEmpty, R.X, R.Y, R.W, R.H, Rgb(0x55504c));
					P.Picture(SprLock, R.X + R.W * 0.27f, R.Y + R.H * 0.27f, R.W * 0.46f, R.H * 0.46f, Fade(White, 0.55f));
					continue;
				}
				P.Picture(SprSlotEmpty, R.X, R.Y, R.W, R.H);
				if (!bHas) continue;
				DrawThing(P, R, Game.Bag[static_cast<size_t>(i)], K, Cell == i);
			}

			if (Game.SlotPrice > 0)
			{
				const Rect4 Buy = At(95, 578, 280, 38);
				const bool bAt = In(Buy, Mx, My), bCan = Game.Bank >= Game.SlotPrice;
				Mark(IdButton + 8, Buy.X, Buy.Y, Buy.W, Buy.H);
				P.Frame(bAt && bCan ? SprButtonHover : SprButton, Buy.X, Buy.Y, Buy.W, Buy.H, 14, K * 0.7f);
				P.Text(Bold, 16 * K, Buy.X + 20 * K, Buy.Y + Buy.H / 2, "Buy a slot", bCan ? Ink : Dim);
				P.Money(Buy.X + Buy.W - 20 * K, Buy.Y + Buy.H / 2, Game.SlotPrice, 16 * K, true, bCan ? Ink : Bad);
				if (bAt && bLeftClick) { bLeftClick = false; if (bCan) { Do.bBuySlot = true; Do.bClicked = true; } }
			}
			else P.Text(Body, 15 * K, BagX + PW * K / 2, BagY + 600 * K, "Get out alive to keep it all. Right click puts a thing down.", Dim, AlignCentre);

			if (bLeftClick && In(Shut, Mx, My)) { bBag = false; bLeftClick = false; Do.bClicked = true; }
			const bool bThere = Cell >= 0 && Cell < static_cast<int>(Game.Bag.size());
			if (bThere && bRightClick) Do.BagDrop = Cell;
			if (In(Window, Mx, My)) bLeftClick = bRightClick = false;
		}
		if (bLeftClick && bSack) { bBag = !bBag; Do.bClicked = true; bLeftClick = false; }

		if (bLeftClick && bGear) { Open(Tab); Do.bClicked = true; bLeftClick = false; }
		if (Cell >= 0)
		{
			// What the thing under the pointer is, or what the place needs before it can be used.
			const bool bThere = Cell < static_cast<int>(Game.Bag.size());
			if (bThere)
			{
				const Loot::Thing& T = Game.Bag[static_cast<size_t>(Cell)];
				const Loot::Thing* Worn = nullptr;
				if (T.IsGear() && Game.Career && Loot::CanWear(Loot::HeroWarrior, T, Loot::PlaceOf(T.Slot)) && Game.Career->Worn[Loot::HeroWarrior][Loot::PlaceOf(T.Slot)].IsSet()) Worn = &Game.Career->Worn[Loot::HeroWarrior][Loot::PlaceOf(T.Slot)];
				Tip(P, BagX - 330 * K, BagY + 140 * K + (Cell / 8) * 60 * K, W, H, T, Worn, K, "Right click to put it down");
			}
			else if (Cell >= Game.Capacity)
			{
				const float Wide = 300 * K, High = 70 * K;
				const float X = std::max(0.f, BagX - Wide - 6 * K), Y = Limit(BagY + 140 * K + (Cell / 8) * 60 * K, 0, H - High);
				P.Frame(SprPlate, X, Y, Wide, High, 16, K * 0.8f);
				P.Text(Title, 23 * K, X + 14 * K, Y + 23 * K, "Locked", Gold);
				P.Text(Body, 15 * K, X + 14 * K, Y + 50 * K, "Levels, gold from 45, and the loom open more", Ink);
			}
		}
		ClickWorld();
		SlotTip();
		return;
	}
	bRightDown = false;

	// -------------------------------- moving the interface, and dragging abilities

	// What is being carried follows the pointer until the button comes up.
	const auto Drop = [&](int Onto)
	{
		if (Onto >= 0)
		{
			const int Was = O.Slots[Onto];
			// It is taken from wherever else it was, and what it lands on goes back the other way.
			for (int i = 0; i < SlotCount; ++i) if (O.Slots[i] == Held) O.Slots[i] = -1;
			if (HeldFrom >= 0 && HeldFrom != Onto) O.Slots[HeldFrom] = Was;
			O.Slots[Onto] = Held;
			Changed();
		}
		Held = HeldFrom = -1;
	};

	if (bArranging)
	{
		P.Rect(0, 0, W, H, Fade(Black, 0.25f));
		for (int i = 0; i < PartCount; ++i)
		{
			if (i == PartBar2 && !O.bSecondBar) continue;
			const Rect4& R = Parts[i];
			Mark(IdPart + i, R.X, R.Y, R.W, R.H);
			const Colour Line = Part == i ? White : Gold;
			for (float X = R.X; X < R.X + R.W; X += 14 * S) { const float L = std::min(8 * S, R.X + R.W - X); P.Rect(X, R.Y - 2 * S, L, 2 * S, Line); P.Rect(X, R.Y + R.H, L, 2 * S, Line); }
			for (float Y = R.Y; Y < R.Y + R.H; Y += 14 * S) { const float L = std::min(8 * S, R.Y + R.H - Y); P.Rect(R.X - 2 * S, Y, 2 * S, L, Line); P.Rect(R.X + R.W, Y, 2 * S, L, Line); }
			// Named beside it, where it cannot lie across its neighbours.
			const bool bRight = R.X + R.W + 16 * S + Painter::Width(Bold, 15 * S, PartName[i]) < W;
			P.Text(Bold, 15 * S, bRight ? R.X + R.W + 10 * S : R.X - 10 * S, R.Y + R.H / 2, PartName[i], Line, bRight ? AlignLeft : AlignRight);
		}
		const float BW = 660 * S, BX = (W - BW) / 2, BY = H * 0.36f;
		P.Frame(SprPanel, BX, BY, BW, 150 * S, 48, S * 0.6f);
		P.Text(Title, 30 * S, W / 2, BY + 34 * S, "Arrange the screen", Gold, AlignCentre);
		P.Text(Body, 17 * S, W / 2, BY + 66 * S, "Drag a frame to move it. Drag abilities between buttons. Right click empties a button.", Ink, AlignCentre);
		const auto Button = [&](int Id, float X, const char* Label, bool bMain)
		{
			const Rect4 R{X, BY + 90 * S, 200 * S, 42 * S};
			Mark(Id, R.X, R.Y, R.W, R.H);
			const bool bAt = In(R, Mx, My);
			P.Frame(bMain ? SprButtonOn : bAt ? SprButtonHover : SprButton, R.X, R.Y, R.W, R.H, 14, S * 0.7f);
			P.Text(Bold, 18 * S, R.X + R.W / 2, R.Y + R.H / 2, Label, bAt ? White : Ink, AlignCentre);
			if (!(bAt && bLeftClick)) return false;
			bLeftClick = false; Do.bClicked = true;
			return true;
		};
		if (Button(IdButton + 1, W / 2 - 210 * S, "Done", true)) { bArranging = false; bMenu = true; Held = Part = -1; }
		if (Button(IdButton + 2, W / 2 + 10 * S, "Put it all back", false)) { O.ResetLayout(); Changed(); Held = Part = -1; }
		if (bArranging)
		{
			if (bLeftClick)
			{
				if (Under >= 0 && O.Slots[Under] >= 0) { Held = O.Slots[Under]; HeldFrom = Under; }
				else for (int i = 0; i < PartCount; ++i)
					if ((i != PartBar2 || O.bSecondBar) && In(Parts[i], Mx, My)) { Part = i; GrabX = Mx - Parts[i].X; GrabY = My - Parts[i].Y; break; }
			}
			if (bRightClick && Under >= 0) { O.Slots[Under] = -1; Changed(); }
			if (Part >= 0)
			{
				const Rect4& R = Parts[Part];
				O.PartX[Part] = Limit((Mx - GrabX + R.W / 2) / W, 0, 1);
				O.PartY[Part] = Limit((My - GrabY + R.H / 2) / H, 0, 1);
				if (!Now.bLeft) { Part = -1; Changed(); }
			}
		}
		if (Held >= 0)
		{
			const float B = ButtonOf(O, S);
			P.Picture(SprIconMortal + Held, Mx - B / 2, My - B / 2, B, B, Fade(White, 0.85f));
			if (!Now.bLeft) Drop(Under);
		}
		bOver = true;
		return;
	}

	// -------------------------------- the options

	bOver = true;
	P.Rect(0, 0, W, H, Fade(Black, 0.35f));
	const float PW = 1100, PH = 850;
	// The window does not follow the interface size, so that the slider for it stays under the pointer.
	const float M = std::min({Limit(H / 1080.f, 0.66f, 2.4f), (W - 16) / PW, (H - 16) / PH}), PX = std::floor((W - PW * M) / 2), PY = std::floor((H - PH * M) / 2);
	P.Frame(SprPanel, PX, PY, PW * M, PH * M, 48, M);
	P.Text(Title, 46 * M, PX + PW * M / 2, PY + 46 * M, "Options", Rgb(0xffe2a6), AlignCentre);
	P.Picture(SprRule, PX + PW * M / 2 - 210 * M, PY + 72 * M, 420 * M, 16 * M);

	// Everything below is placed in units of the panel.
	const auto Label = [&](float X, float Y, const std::string& Text, Colour C = Ink, float Px = 18, EFont Font = Body, EAlign Align = AlignLeft) { P.Text(Font, Px * M, PX + X * M, PY + Y * M, Text, C, Align); };
	const auto Over = [&](float X, float Y, float Wide, float High) { return In(Rect4{PX + X * M, PY + Y * M, Wide * M, High * M}, Mx, My); };
	const auto Button = [&](int Id, float X, float Y, float Wide, float High, const std::string& Text, bool bOn, float Px = 18)
	{
		Mark(Id, PX + X * M, PY + Y * M, Wide * M, High * M);
		const bool bAt = Over(X, Y, Wide, High);
		P.Frame(bOn ? SprButtonOn : bAt ? SprButtonHover : SprButton, PX + X * M, PY + Y * M, Wide * M, High * M, 14, M * 0.7f);
		Label(X + Wide / 2, Y + High / 2, Text, bOn || bAt ? White : Ink, Px, Bold, AlignCentre);
		if (!(bAt && bLeftClick)) return false;
		bLeftClick = false; Do.bClicked = true;
		return true;
	};
	int Sliders = 0;
	// A slider: its name, the track, then what it is set to.
	const auto Slider = [&](float X, float Y, float Wide, const char* Name, int& Value, int Low, int High, int Step, const std::string& Shown)
	{
		const int Id = Sliders++;
		const float Track = X + 190, Long = Wide - 190 - 86;
		Mark(IdSlider + Id, PX + Track * M, PY + (Y - 14) * M, Long * M, 28 * M);
		if (bLeftClick && Over(Track - 12, Y - 16, Long + 24, 32)) { Dragged = Id; bLeftClick = false; }
		if (Dragged == Id && Now.bLeft)
		{
			const float K = Limit((Mx - (PX + Track * M)) / (Long * M), 0, 1);
			const int New = std::min(High, Low + static_cast<int>(K * (High - Low) / Step + 0.5f) * Step);
			if (New != Value) { Value = New; Changed(); }
		}
		const float K = Limit(static_cast<float>(Value - Low) / (High - Low), 0, 1);
		Label(X, Y, Name);
		P.Frame(SprBarBack, PX + Track * M, PY + (Y - 5) * M, Long * M, 10 * M, 12, M * 0.4f);
		P.Part(SprBarFill, 4, 1, 8, 30, PX + (Track + 2) * M, PY + (Y - 3) * M, (Long - 4) * K * M, 6 * M, Rgb(0xd09a3c));
		P.Picture(SprKnob, PX + (Track + Long * K - 13) * M, PY + (Y - 13) * M, 26 * M, 26 * M, Dragged == Id || Over(Track, Y - 14, Long, 28) ? White : Rgb(0xd8d0c4));
		Label(X + Wide, Y, Shown, Gold, 17, Bold, AlignRight);
	};
	int Toggles = 0;
	const auto Toggle = [&](float X, float Y, const char* Name, bool& Value, const char* Instead = nullptr)
	{
		const int Id = Toggles++;
		Label(X, Y, Name);
		if (Instead) { Label(X + 190, Y, Instead, Dim, 16); return; }
		if (Button(IdToggle + Id, X + 190, Y - 17, 92, 34, Value ? "On" : "Off", Value, 16)) { Value = !Value; Changed(); }
	};
	if (!Now.bLeft) Dragged = -1;

	const char* const TabName[TabCount] = {"Graphics", "Controls", "Action bars"};
	const ETab Showing = Tab;
	for (int i = 0; i < TabCount; ++i)
		if (Button(IdTab + i, PW / 2 - 315 + i * 215, 96, 200, 42, TabName[i], Tab == i, 20)) { Tab = static_cast<ETab>(i); Capture = -1; }

	const char* const Level[4] = {"Low", "Medium", "High", "Epic"};
	if (Showing == TabGraphics)
	{
		Label(60, 182, "Quality", Gold, 26, Title);
		const int Preset = O.Preset();
		for (int i = 0; i < 4; ++i)
			if (Button(IdPreset + i, 250 + i * 150, 164, 136, 38, Level[i], Preset == i)) { O.SetPreset(i); Changed(); }
		if (Preset < 0) Label(866, 183, "Your own", Dim, 17);

		const float L = 60, R = 580, Wide = 460;
		Slider(L, 250, Wide, "Resolution scale", O.Resolution, 50, 100, 5, std::to_string(O.Resolution) + "%");
		Slider(L, 296, Wide, "View distance", O.ViewDistance, 0, 3, 1, Level[O.ViewDistance]);
		Slider(L, 342, Wide, "Shadows", O.Shadows, 0, 3, 1, Level[O.Shadows]);
		Slider(L, 388, Wide, "Textures", O.Textures, 0, 3, 1, Level[O.Textures]);
		Slider(L, 434, Wide, "Effects", O.Effects, 0, 3, 1, Level[O.Effects]);
		Slider(L, 480, Wide, "Post-processing", O.Post, 0, 3, 1, Level[O.Post]);
		Slider(L, 526, Wide, "Anti-aliasing", O.AntiAliasing, 0, 3, 1, Level[O.AntiAliasing]);

		Slider(R, 250, Wide, "Brightness", O.Brightness, 50, 200, 5, std::to_string(O.Brightness) + "%");
		Slider(R, 296, Wide, "Glow round lights", O.Bloom, 0, 200, 10, std::to_string(O.Bloom) + "%");
		Slider(R, 342, Wide, "Frame rate limit", O.FrameCap, 0, 240, 30, O.FrameCap ? std::to_string(O.FrameCap) : std::string("None"));
		Toggle(R, 392, "Ray tracing", O.bRays, Game.bRaysSupported ? nullptr : "This PC cannot");
		Toggle(R, 440, "V-sync", O.bVSync);
		Label(L, 592, "Changes show at once behind this window.", Dim, 16);
		Label(L, 620, "If the game runs slowly, lower the resolution scale first, then turn ray tracing off.", Dim, 16);
	}
	else if (Showing == TabControls)
	{
		Label(60, 172, "Click a box and press a key. Right click a box to clear it. Both mouse buttons pick an enemy; hold the right one and drag to look about.", Dim, 16);
		const auto Row = [&](int Bind, float X, float Y, const std::string& Name)
		{
			Label(X, Y, Name, Ink, 17);
			for (int k = 0; k < 2; ++k)
			{
				const float BX = X + 210 + k * 134;
				const bool bAsking = Capture == Bind * 2 + k;
				if (bRightClick && Over(BX, Y - 15, 128, 30)) { O.Keys[Bind][k] = Chord(); bRightClick = false; Changed(); }
				const bool bStart = bLeftClick && Over(BX, Y - 15, 128, 30);
				Button(IdKey + Bind * 2 + k, BX, Y - 15, 128, 30, bAsking ? "Press a key" : KeyLabel(O.Keys[Bind][k], false), bAsking, 15);
				if (bStart) { Capture = Bind * 2 + k; WaitingModifier.clear(); }
			}
		};
		for (int i = 0; i < BindSlot; ++i) Row(i, 48, 210 + i * 36.f, BindName[i]);
		for (int i = 0; i < SlotCount; ++i) Row(BindSlot + i, 580, 210 + i * 36.f, "Action button " + std::to_string(i + 1));
		for (int i = BindBag; i < BindCount; ++i) Row(i, 580, 210 + (SlotCount + i - BindBag) * 36.f, NameOfBind(i));
		Slider(48, 600, 476, "Mouse speed", O.MouseSpeed, 20, 300, 10, std::to_string(O.MouseSpeed) + "%");
		Slider(48, 640, 476, "Screen shake", O.Shake, 0, 100, 10, std::to_string(O.Shake) + "%");
		Toggle(48, 682, "Invert mouse", O.bInvert);
		if (NoteLeft > 0) Label(PW / 2, 706, Note, Bad, 16, Bold, AlignCentre);
	}
	else
	{
		// The abilities, to drag from. The one under the pointer is explained below them.
		int Looking = -1;
		for (int i = 0; i < AbilityCount; ++i)
		{
			const float X = 48 + (i % 5) * 202.f, Y = 156 + (i / 5) * 148.f;
			const AbilityDef& D = GetAbility(static_cast<EAbility>(i));
			const bool bKnown = Game.Abilities[i].bKnown;
			P.Frame(SprPlate, PX + X * M, PY + Y * M, 196 * M, 142 * M, 16, M * 0.7f);
			Mark(IdBook + i, PX + (X + 62) * M, PY + (Y + 10) * M, 72 * M, 72 * M);
			P.Picture(SprIconMortal + i, PX + (X + 66) * M, PY + (Y + 14) * M, 64 * M, 64 * M, bKnown ? White : Rgb(0x58545c));
			P.Picture(SprSlot, PX + (X + 62) * M, PY + (Y + 10) * M, 72 * M, 72 * M);
			if (!bKnown) P.Picture(SprLock, PX + (X + 83) * M, PY + (Y + 32) * M, 30 * M, 30 * M);
			Label(X + 98, Y + 100, D.Name, bKnown ? Gold : Dim, 19, Title, AlignCentre);
			Label(X + 98, Y + 124, !bKnown ? std::string("Learnt in training") : (D.Cost > 0 ? Whole(D.Cost) + " rage, " : D.Gain > 0 ? "+" + Whole(D.Gain) + " rage, " : std::string()) + Whole(D.Cooldown) + " sec", Dim, 13, Bold, AlignCentre);
			if (Over(X, Y, 196, 142)) Looking = i;
			if (bKnown && bLeftClick && Over(X + 62, Y + 10, 72, 72)) { Held = i; HeldFrom = -1; bLeftClick = false; }
		}
		if (Looking >= 0) Label(PW / 2, 464, Blurb[Looking], Ink, 15, Body, AlignCentre);
		int OverSlot = -1;
		for (int b = 0; b < 2; ++b)
		{
			const float Y = 484 + b * 66.f;
			Label(60, Y + 28, b ? "Second bar" : "Action bar", b && !O.bSecondBar ? Dim : Ink, 18, Bold);
			for (int i = 0; i < BarSlots; ++i)
			{
				const int Slot = First[b] + i;
				const float X = 190 + i * 62.f;
				const Rect4 R{PX + X * M, PY + Y * M, 56 * M, 56 * M};
				Mark(IdSlot + Slot, R.X, R.Y, R.W, R.H);
				if (In(R, Mx, My)) OverSlot = Slot;
				DrawSlot(R, Held >= 0 && HeldFrom == Slot ? -1 : O.Slots[Slot], KeyLabel(O.Keys[BindSlot + Slot][0], true), false);
			}
		}
		if (bLeftClick && OverSlot >= 0 && O.Slots[OverSlot] >= 0) { Held = O.Slots[OverSlot]; HeldFrom = OverSlot; bLeftClick = false; }
		if (bRightClick && OverSlot >= 0) { O.Slots[OverSlot] = -1; Changed(); }
		Label(60, 630, "Drag an ability onto a button. Right click empties it.", Dim, 16);

		// Shapes of the bars, as columns by rows.
		const int Shape[4] = {6, 3, 2, 1};
		const char* const ShapeName[4] = {"6 x 1", "3 x 2", "2 x 3", "1 x 6"};
		for (int b = 0; b < 2; ++b)
			for (int i = 0; i < 4; ++i)
				if (Button(IdShape + b * 4 + i, 580 + i * 78.f, 494 + b * 66.f, 72, 34, ShapeName[i], O.Columns[b] == Shape[i], 14)) { O.Columns[b] = Shape[i]; Changed(); }
		if (Button(IdButton + 3, 900, 560, 150, 34, O.bSecondBar ? "Shown" : "Hidden", O.bSecondBar, 16)) { O.bSecondBar = !O.bSecondBar; Changed(); }

		Slider(48, 668, 476, "Button size", O.ButtonSize, 70, 160, 5, std::to_string(O.ButtonSize) + "%");
		Slider(48, 704, 476, "Interface size", O.UiScale, 70, 150, 5, std::to_string(O.UiScale) + "%");
		Toggle(580, 630, "Damage numbers", O.bNumbers);
		Toggle(580, 670, "Tooltips", O.bTooltips);

		if (Held >= 0)
		{
			P.Picture(SprIconMortal + Held, Mx - 30 * M, My - 30 * M, 60 * M, 60 * M, Fade(White, 0.85f));
			if (!Now.bLeft) Drop(OverSlot);
		}
	}

	// Along the bottom.
	if (Button(IdButton + 4, 48, PH - 62, 180, 42, Showing == TabGraphics ? "Default graphics" : Showing == TabControls ? "Default keys" : "Default layout", false, 17))
	{
		if (Showing == TabGraphics) O.ResetGraphics(); else if (Showing == TabControls) O.ResetControls(); else O.ResetLayout();
		Capture = -1; Changed();
	}
	if (Showing == TabBars && Button(IdButton + 5, 244, PH - 62, 210, 42, "Move the screen", false, 17)) Arrange();
	if (Button(IdButton + 6, PW - 248, PH - 64, 200, 46, "Back to the game", true, 20)) Close();
	Label(PW / 2 + 90, PH - 41, Game.Build, Fade(Dim, 0.6f), 13, Body, AlignCentre);
}
}
}
