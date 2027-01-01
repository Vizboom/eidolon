// The armory's screens: gear round the hero, training, the stash and the things to build. Included by
// EidolonUI.cpp, inside its private namespace, so that it shares the painter and the atlas.

const Colour RarityColour[4] = {Rgb(0xe8e0d0), Rgb(0x74d464), Rgb(0x6cb0ff), Rgb(0xc890ff)};
const char* const ArmourName[3] = {"plate", "cloth", "leather"};
const char* const SlotNoun[Loot::SlotKinds] = {"helm", "necklace", "wrists", "gloves", "belt", "legs", "trinket"};

Colour ColourOf(const Loot::Thing& T)
{
	if (T.IsGear()) return RarityColour[std::max(0, std::min(3, T.Rarity))];
	return Loot::Item(T.Id).Kind == Loot::EKind::Trophy ? Gold : Ink;
}

/** A thing in its square. */
void DrawThing(Painter& P, const Rect4& R, const Loot::Thing& T, float K, bool bAt, int Count = 1)
{
	P.Picture(SprSlotEmpty, R.X, R.Y, R.W, R.H);
	const float In_ = R.W * 0.07f;
	if (T.IsGear())
	{
		if (T.Rarity > 0) P.Picture(SprGlow, R.X - R.W * 0.42f, R.Y - R.H * 0.42f, R.W * 1.84f, R.H * 1.84f, Fade(ColourOf(T), 0.26f));
		P.Picture(SprWearHelm + T.Slot, R.X + In_, R.Y + In_, R.W - 2 * In_, R.H - 2 * In_);
	}
	else P.Picture(SprItemSpoon + Loot::Item(T.Id).Picture, R.X + In_, R.Y + In_, R.W - 2 * In_, R.H - 2 * In_);
	const Colour Edge = T.IsGear() && T.Rarity > 0 ? ColourOf(T) : White;
	P.Picture(SprSlot, R.X, R.Y, R.W, R.H, bAt ? Rgb(0xffe2a6) : Edge);
	if (Count > 1) P.Text(Bold, 15 * K, R.X + R.W - 7 * K, R.Y + R.H - 12 * K, std::to_string(Count), Ink, AlignRight);
}

std::string Percent(float Share) { return Number2(Share * 100) + "%"; }

/** What a thing is, line by line, against what is worn there if anything is. Draws from X, Y and returns the height. */
float DescribeThing(Painter& P, float X, float Y, float Wide, const Loot::Thing& T, const Loot::Thing* Worn, const Loot::Progress* Career, float K, bool bDraw)
{
	float At = Y + 22 * K;
	At += P.Wrapped(Title, 23 * K, X, At, Wide, Loot::NameOf(T), ColourOf(T), bDraw) - 2 * K;
	const auto Line = [&](const std::string& Text, Colour C, float Px = 16) { if (bDraw) P.Text(Body, Px * K, X, At, Text, C); At += (Px + 7) * K; };
	if (T.IsGear())
	{
		const bool bJewel = T.Slot == Loot::SlotNeck || T.Slot == Loot::SlotTrinket;
		Line(std::string(Loot::RarityName(T.Rarity)) + (bJewel ? "" : std::string(" ") + ArmourName[T.Armour]) + " " + SlotNoun[T.Slot] + ", level " + std::to_string(T.Level), Dim);
		const Loot::GearStats S = Loot::StatsOf(T), W = Worn ? Loot::StatsOf(*Worn) : Loot::GearStats();
		const auto Stat = [&](float Value, float Old, const char* Name, bool bShare)
		{
			if (Value <= 0 && (!Worn || Old <= 0)) return;
			const std::string Text = Value > 0 ? "+" + (bShare ? Percent(Value) : Whole(Value)) + " " + Name : std::string("no ") + Name;
			if (bDraw) P.Text(Body, 17 * K, X, At, Text, Value > 0 ? Ink : Dim);
			const float Change = Value - Old;
			if (bDraw && Worn && std::fabs(Change) > 0.0004f) P.Text(Bold, 15 * K, X + Wide, At, (Change > 0 ? "+" : "-") + (bShare ? Percent(std::fabs(Change)) : Whole(std::fabs(Change))), Change > 0 ? Rgb(0x74d464) : Bad, AlignRight);
			At += 23 * K;
		};
		Stat(S.Health, W.Health, "health", false); Stat(S.Power, W.Power, "power", false); Stat(S.Armour, W.Armour, "armour", true);
		Stat(S.Crit, W.Crit, "critical chance", true); Stat(S.Haste, W.Haste, "haste", true);
	}
	else
	{
		const Loot::EKind Kind = Loot::Item(T.Id).Kind;
		Line(Kind == Loot::EKind::Material ? "Material for the armory" : Kind == Loot::EKind::Trophy ? "A boss's trophy, for the armory" : "Treasure, only good for selling", Dim);
	}
	Line("Sells for " + Loot::Money(Career ? Career->Price(T) : Loot::ValueOf(T)), Dim, 15);
	return At - Y;
}

/** A tooltip by the pointer. */
void Tip(Painter& P, float Mx, float My, float W, float H, const Loot::Thing& T, const Loot::Thing* Worn, const Loot::Progress* Career, float K, const char* Hint)
{
	const float Wide = 300 * K, High = DescribeThing(P, 0, 0, Wide - 28 * K, T, Worn, Career, K, false) + (Hint ? 30 : 10) * K;
	float X = Mx + 24 * K, Y = My - 20 * K;
	if (X + Wide > W) X = Mx - Wide - 24 * K;
	X = Limit(X, 0, std::max(0.f, W - Wide)); Y = Limit(Y, 0, std::max(0.f, H - High));
	P.Frame(SprPlate, X, Y, Wide, High, 16, K * 0.8f);
	DescribeThing(P, X + 14 * K, Y, Wide - 28 * K, T, Worn, Career, K, true);
	if (Hint) P.Text(Bold, 14 * K, X + 14 * K, Y + High - 16 * K, Hint, Gold);
}

/** Everything the screens need for one frame. */
struct Hall
{
	Painter& P;
	ArmoryState& S;
	const Input& Now;
	const View& Game;
	Orders& Do;
	std::vector<Screen::Spot>& Spots;
	bool& bLeft;
	bool& bRight;
	bool& bOver;
	float M, OX, OY;

	Rect4 At(float X, float Y, float Wide, float High) const { return Rect4{OX + X * M, OY + Y * M, Wide * M, High * M}; }
	bool Under(const Rect4& R) const { return In(R, Now.X, Now.Y); }
	void Mark(int Id, const Rect4& R) { Spots.push_back(Screen::Spot{Id, Screen::Box{R.X, R.Y, R.W, R.H}}); }
	void Say(float X, float Y, const std::string& Text, Colour C = Ink, float Px = 18, EFont Font = Body, EAlign Align = AlignLeft) { P.Text(Font, Px * M, OX + X * M, OY + Y * M, Text, C, Align); }
	void Window(float X, float Y, float Wide, float High)
	{
		const Rect4 R = At(X, Y, Wide, High);
		P.Frame(SprPanel, R.X, R.Y, R.W, R.H, 48, M * 0.75f);
		if (Under(R)) bOver = true;
	}
	bool Button(int Id, const Rect4& R, const std::string& Text, bool bOn, bool bCan = true, float Px = 18)
	{
		Mark(Id, R);
		const bool bAt = Under(R);
		if (bAt) bOver = true;
		P.Frame(bOn ? SprButtonOn : bAt && bCan ? SprButtonHover : SprButton, R.X, R.Y, R.W, R.H, 14, M * 0.7f);
		P.Text(Bold, Px * M, R.X + R.W / 2, R.Y + R.H / 2, Text, !bCan ? Dim : bOn || bAt ? White : Ink, AlignCentre);
		if (!(bAt && bLeft)) return false;
		bLeft = false;
		if (bCan) Do.bClicked = true;
		return bCan;
	}
};

void GearScreen(Hall& A)
{
	const Loot::Progress& C = *A.Game.Career;
	const int Hero = C.Hero;
	const float M = A.M;
	const Loot::Thing* Hovered = nullptr;
	const Loot::Thing* Against = nullptr;
	const char* Hint = nullptr;

	// What gear, training and the armory add.
	A.Window(30, 150, 430, 760);
	A.Say(62, 200, Loot::Class(Hero).Name, Gold, 36, Title);
	A.Say(62, 238, std::string("Wears ") + ArmourName[static_cast<int>(Loot::ArmourOf(Hero))] + " and any jewellery", Dim, 16);
	const HeroBuild B = Loot::BuildFor(C, Hero);
	A.Say(62, 292, "Gear, training and armory add", Ink, 18, Bold);
	int Row = 0;
	const auto Stat = [&](const char* Name, const std::string& Value) { A.Say(62, 330 + Row * 34.f, Name, Dim, 18); A.Say(428, 330 + Row * 34.f, Value, Ink, 18, Bold, AlignRight); ++Row; };
	Stat("Health", "+" + Whole(B.Health) + (B.HealthShare > 0 ? " and " + Percent(B.HealthShare) : ""));
	Stat("Power", "+" + Whole(B.Power) + (B.PowerShare > 0 ? " and " + Percent(B.PowerShare) : ""));
	Stat("Armour", "+" + Percent(B.Armour));
	Stat("Critical chance", "+" + Percent(B.Crit));
	Stat("Haste", "+" + Percent(B.Haste));
	A.P.Wrapped(Body, 15 * M, A.OX + 62 * M, A.OY + 560 * M, 366 * M, Loot::Class(Hero).Text, Dim);
	A.P.Wrapped(Body, 15 * M, A.OX + 62 * M, A.OY + 720 * M, 366 * M, "Click gear in the stash to wear it. Right click a worn piece to take it off. Drag beside the hero to turn.", Dim);

	// The places on the hero, four to a side.
	for (int i = 0; i < Loot::WornCount; ++i)
	{
		const Rect4 R = A.At(i < 4 ? 590.f : 1238.f, 196 + (i % 4) * 128.f, 92, 92);
		const Loot::Thing& Worn = C.Worn[Hero][i];
		const bool bAt = A.Under(R), bPicked = A.S.Filter == static_cast<int>(Loot::SlotOf(i));
		A.Mark(Screen::IdWorn + i, R);
		if (bAt) A.bOver = true;
		if (bPicked) A.P.Picture(SprGlow, R.X - R.W * 0.44f, R.Y - R.H * 0.44f, R.W * 1.88f, R.H * 1.88f, Rgb(0xffb030, 0.8f));
		if (Worn.IsSet()) DrawThing(A.P, R, Worn, M, bAt);
		else
		{
			A.P.Picture(SprSlotEmpty, R.X, R.Y, R.W, R.H);
			A.P.Picture(SprWearHelm + Loot::SlotOf(i), R.X + R.W * 0.17f, R.Y + R.H * 0.17f, R.W * 0.66f, R.H * 0.66f, Rgb(0x8a8078, 0.4f));
			A.P.Picture(SprSlot, R.X, R.Y, R.W, R.H, bAt ? Rgb(0xffe2a6) : Rgb(0x9a928a));
		}
		A.P.Text(Bold, 15 * M, R.X + R.W / 2, R.Y + R.H + 14 * M, Loot::WornName(i), Worn.IsSet() ? ColourOf(Worn) : Dim, AlignCentre);
		if (!bAt) continue;
		if (Worn.IsSet()) { Hovered = &Worn; Hint = "Right click to take it off"; }
		if (A.bRight && Worn.IsSet()) { A.Do.TakeOff = i; A.Do.bClicked = true; A.bRight = false; }
		if (A.bLeft) { A.S.Filter = bPicked ? -1 : static_cast<int>(Loot::SlotOf(i)); A.S.Page = 0; A.bLeft = false; A.Do.bClicked = true; }
	}

	// The stash, as far as this hero can wear it.
	A.Window(1360, 150, 530, 760);
	A.Say(1390, 196, "Stash", Gold, 32, Title);
	A.Say(1860, 198, std::to_string(C.GearStored()) + " / " + std::to_string(C.GearRoom()) + " pieces", Dim, 15, Body, AlignRight);
	std::vector<int> Shown;
	for (size_t i = 0; i < C.Stash.size(); ++i)
	{
		const Loot::Thing& T = C.Stash[i];
		if (!T.IsGear() || (A.S.Filter >= 0 && T.Slot != A.S.Filter)) continue;
		if (Loot::CanWear(Hero, T, T.Slot)) Shown.push_back(static_cast<int>(i));
	}
	if (A.S.Filter >= 0)
	{
		A.Say(1390, 238, std::string("Only the ") + SlotNoun[A.S.Filter], Ink, 16);
		if (A.Button(Screen::IdFilter, A.At(1740, 220, 120, 34), "Show all", false, true, 15)) { A.S.Filter = -1; A.S.Page = 0; }
	}
	else A.Say(1390, 238, "Everything the " + std::string(Loot::Class(Hero).Name) + " can wear", Dim, 16);
	const int PerPage = 30, Pages = std::max(1, (static_cast<int>(Shown.size()) + PerPage - 1) / PerPage);
	A.S.Page = std::max(0, std::min(A.S.Page, Pages - 1));
	for (int Cell = 0; Cell < PerPage; ++Cell)
	{
		const Rect4 R = A.At(1378 + (Cell % 5) * 100.f, 264 + (Cell / 5) * 96.f, 92, 92);
		const int Which = A.S.Page * PerPage + Cell;
		if (Which >= static_cast<int>(Shown.size())) { A.P.Picture(SprSlotEmpty, R.X, R.Y, R.W, R.H, Rgb(0x8a8480)); continue; }
		const int Index = Shown[static_cast<size_t>(Which)];
		const Loot::Thing& T = C.Stash[static_cast<size_t>(Index)];
		const bool bAt = A.Under(R);
		A.Mark(Screen::IdCell + Cell, R);
		DrawThing(A.P, R, T, M, bAt);
		if (!bAt) continue;
		Hovered = &T;
		const int Place = C.PlaceFor(Hero, T);
		if (Place >= 0 && C.Worn[Hero][Place].IsSet()) Against = &C.Worn[Hero][Place];
		Hint = "Click to wear it";
		if (A.bLeft && Place >= 0) { A.Do.Wear = Index; A.Do.WearPlace = Place; A.Do.bClicked = true; A.bLeft = false; }
	}
	if (Shown.empty()) A.Say(1625, 880, "Gear found out there is kept here.", Dim, 16, Body, AlignCentre);
	else if (Pages > 1)
	{
		if (A.Button(Screen::IdPrev, A.At(1500, 858, 60, 36), "<", false, A.S.Page > 0)) --A.S.Page;
		A.Say(1625, 876, std::to_string(A.S.Page + 1) + " / " + std::to_string(Pages), Ink, 17, Bold, AlignCentre);
		if (A.Button(Screen::IdNext, A.At(1690, 858, 60, 36), ">", false, A.S.Page + 1 < Pages)) ++A.S.Page;
	}

	if (Hovered) Tip(A.P, A.Now.X, A.Now.Y, A.Now.Width, A.Now.Height, *Hovered, Against, &C, M, Hint);
}

void TalentScreen(Hall& A)
{
	const Loot::Progress& C = *A.Game.Career;
	const int Hero = C.Hero;
	const float M = A.M;
	const int Points = Loot::TalentPoints(C.Level) - Loot::TalentSpent(C, Hero);
	A.Window(150, 140, 1620, 820);
	A.Say(190, 192, std::string(Loot::Class(Hero).Name) + "'s training", Gold, 34, Title);
	A.Say(960, 192, std::to_string(std::max(0, Points)) + (Points == 1 ? " point to spend" : " points to spend") + "  (one every second level)", Points > 0 ? Rgb(0xffdc92) : Dim, 18, Bold, AlignCentre);
	if (A.Button(Screen::IdForget, A.At(1560, 170, 170, 42), "Start over", false, Loot::TalentSpent(C, Hero) > 0, 16)) A.Do.bForget = true;
	for (int Branch = 0; Branch < Loot::BranchCount; ++Branch)
	{
		const Loot::BranchDef& Def = Loot::Class(Hero).Branches[Branch];
		const float Left = 180 + Branch * 800.f;
		A.Say(Left + 380, 244, Def.Name + std::string("  -  ") + std::to_string(Loot::BranchSpent(C, Hero, Branch)) + " points", Gold, 27, Title, AlignCentre);
		A.Say(Left + 380, 276, std::string(Def.Role) + ". " + Def.Text, Dim, 15, Body, AlignCentre);
		int InRow[5] = {0, 0, 0, 0, 0};
		for (int i = 0; i < Loot::BranchTalents; ++i)
		{
			const int Index = Branch * Loot::BranchTalents + i;
			const Loot::TalentDef& T = Loot::Talent(Hero, Index);
			const float X = T.Tier >= 3 ? Left + 192 : Left + InRow[T.Tier]++ * 384.f, Y = 298 + T.Tier * 116.f;
			const Rect4 R = A.At(X, Y, 376, 108);
			const int Rank = C.Talents[Hero][Index];
			const std::string Why = Loot::CannotLearn(C, Hero, Index);
			const bool bCan = Why.empty(), bAt = A.Under(R);
			A.Mark(Screen::IdTalent + Index, R);
			A.P.Frame(Rank > 0 ? SprButtonOn : bCan && bAt ? SprButtonHover : SprButton, R.X, R.Y, R.W, R.H, 14, M * 0.9f, Rank > 0 || bCan ? White : Rgb(0x8a8480));
			if (bCan) A.P.Picture(SprGlow, R.X + 10 * M - 27 * M, R.Y + 22 * M - 27 * M, 118 * M, 118 * M, Rgb(0xffb030, 0.55f));
			A.P.Picture(SprGlyphHeart + T.Glyph, R.X + 10 * M, R.Y + 22 * M, 64 * M, 64 * M, Rank > 0 || bCan ? White : Rgb(0x6a6460));
			A.P.Text(Title, 21 * M, R.X + 86 * M, R.Y + 22 * M, T.Name, Rank > 0 || bCan ? Gold : Dim);
			A.P.Text(Bold, 16 * M, R.X + R.W - 14 * M, R.Y + 22 * M, std::to_string(Rank) + " / " + std::to_string(T.Max), Rank > 0 ? Ink : Dim, AlignRight);
			const bool bWaiting = bAt && !bCan && Rank < T.Max && Points >= 0;
			A.P.Wrapped(Body, 14.5f * M, R.X + 86 * M, R.Y + 48 * M, 278 * M, bWaiting ? Why + "." : std::string(T.Text), bWaiting ? Bad : Rank > 0 || bCan ? Ink : Dim);
			if (bAt && A.bLeft) { A.bLeft = false; if (bCan) { A.Do.Learn = Index; A.Do.bClicked = true; } }
		}
	}
	if (!Loot::CanGoOut(Hero)) A.Say(960, 930, "These plans are kept. Only the warrior can go out on runs so far.", Dim, 16, Body, AlignCentre);
}

void StashScreen(Hall& A)
{
	const Loot::Progress& C = *A.Game.Career;
	const float M = A.M;
	A.Window(150, 140, 1620, 820);
	A.Say(190, 192, "Stash", Gold, 34, Title);
	const char* const Names[4] = {"All", "Gear", "Materials", "Treasure"};
	for (int i = 0; i < 4; ++i)
		if (A.Button(Screen::IdKind + i, A.At(360 + i * 178.f, 170, 170, 42), Names[i], A.S.Kind == i, true, 17)) { A.S.Kind = i; A.S.Page = 0; A.S.Picked = -1; }
	A.Say(1730, 192, std::to_string(C.GearStored()) + " / " + std::to_string(C.GearRoom()) + " places for gear", Dim, 16, Body, AlignRight);

	// Gear one to a square; the rest heaped with its own kind.
	struct Entry { int Index, Count; };
	std::vector<Entry> Shown;
	long long Treasure = 0;
	for (size_t i = 0; i < C.Stash.size(); ++i)
	{
		const Loot::Thing& T = C.Stash[i];
		const Loot::EKind Kind = T.IsGear() ? Loot::EKind::Treasure : Loot::Item(T.Id).Kind;
		if (!T.IsGear() && Kind == Loot::EKind::Treasure) Treasure += C.Price(T);
		if (A.S.Kind == 1 && !T.IsGear()) continue;
		if (A.S.Kind == 2 && (T.IsGear() || Kind == Loot::EKind::Treasure)) continue;
		if (A.S.Kind == 3 && (T.IsGear() || Kind != Loot::EKind::Treasure)) continue;
		bool bHeaped = false;
		if (!T.IsGear()) for (Entry& E : Shown) if (!C.Stash[static_cast<size_t>(E.Index)].IsGear() && C.Stash[static_cast<size_t>(E.Index)].Id == T.Id) { ++E.Count; bHeaped = true; break; }
		if (!bHeaped) Shown.push_back(Entry{static_cast<int>(i), 1});
	}
	const int PerPage = 66, Pages = std::max(1, (static_cast<int>(Shown.size()) + PerPage - 1) / PerPage);
	A.S.Page = std::max(0, std::min(A.S.Page, Pages - 1));
	const Loot::Thing* Hovered = nullptr;
	for (int Cell = 0; Cell < PerPage; ++Cell)
	{
		const Rect4 R = A.At(186 + (Cell % 11) * 100.f, 238 + (Cell / 11) * 100.f, 92, 92);
		const int Which = A.S.Page * PerPage + Cell;
		if (Which >= static_cast<int>(Shown.size())) { A.P.Picture(SprSlotEmpty, R.X, R.Y, R.W, R.H, Rgb(0x8a8480)); continue; }
		const Entry& E = Shown[static_cast<size_t>(Which)];
		const Loot::Thing& T = C.Stash[static_cast<size_t>(E.Index)];
		const bool bAt = A.Under(R);
		A.Mark(Screen::IdCell + Cell, R);
		if (A.S.Picked == E.Index) A.P.Picture(SprGlow, R.X - R.W * 0.44f, R.Y - R.H * 0.44f, R.W * 1.88f, R.H * 1.88f, Rgb(0xffb030, 0.9f));
		DrawThing(A.P, R, T, M, bAt, E.Count);
		if (bAt) Hovered = &T;
		if (bAt && A.bLeft) { A.S.Picked = E.Index; A.bLeft = false; A.Do.bClicked = true; }
	}
	if (Pages > 1)
	{
		if (A.Button(Screen::IdPrev, A.At(620, 870, 60, 36), "<", false, A.S.Page > 0)) --A.S.Page;
		A.Say(736, 888, std::to_string(A.S.Page + 1) + " / " + std::to_string(Pages), Ink, 17, Bold, AlignCentre);
		if (A.Button(Screen::IdNext, A.At(790, 870, 60, 36), ">", false, A.S.Page + 1 < Pages)) ++A.S.Page;
	}

	// The thing picked out, and selling it.
	const Rect4 Side = A.At(1330, 238, 400, 592);
	A.P.Frame(SprPlate, Side.X, Side.Y, Side.W, Side.H, 16, M * 0.9f);
	if (A.S.Picked >= 0 && A.S.Picked < static_cast<int>(C.Stash.size()))
	{
		const Loot::Thing& T = C.Stash[static_cast<size_t>(A.S.Picked)];
		DrawThing(A.P, A.At(1470, 262, 120, 120), T, M, false);
		DescribeThing(A.P, A.OX + 1356 * M, A.OY + 396 * M, 348 * M, T, nullptr, &C, M, true);
		const int Count = T.IsGear() ? 1 : C.Count(T.Id);
		if (A.Button(Screen::IdSell, A.At(1370, 690, 320, 46), "Sell for " + Loot::Money(C.Price(T)), false)) { A.Do.Sell = A.S.Picked; A.S.Picked = -1; }
		if (Count > 1 && A.Button(Screen::IdSellStack, A.At(1370, 746, 320, 42), "Sell all " + std::to_string(Count), false, true, 16)) { A.Do.Sell = A.S.Picked; A.Do.bSellStack = true; A.S.Picked = -1; }
	}
	else A.P.Wrapped(Body, 16 * M, Side.X + 26 * M, Side.Y + 40 * M, 348 * M, C.Stash.empty() ? "Nothing yet. What you carry out of a run is kept here." : "Click something to look at it or sell it. Materials and trophies build up the armory.", Dim);
	if (A.Button(Screen::IdSellTreasure, A.At(1330, 870, 400, 46), "Sell all treasure" + (Treasure > 0 ? " for " + Loot::Money(Treasure) : std::string()), false, Treasure > 0, 16)) A.Do.bSellTreasure = true;
	if (Hovered) Tip(A.P, A.Now.X, A.Now.Y, A.Now.Width, A.Now.Height, *Hovered, nullptr, &C, M, nullptr);
}

void UpgradeScreen(Hall& A)
{
	const Loot::Progress& C = *A.Game.Career;
	const float M = A.M;
	A.Window(150, 140, 1620, 820);
	A.Say(190, 192, "Build up the armory", Gold, 34, Title);
	A.Say(1730, 192, "Materials and trophies come from runs and are shared by every hero.", Dim, 16, Body, AlignRight);
	const Loot::Thing* Hovered = nullptr;
	Loot::Thing Looked;
	for (int i = 0; i < Loot::UpgradeCount; ++i)
	{
		const Loot::UpgradeDef& U = Loot::Upgrade(i);
		const float X = 178 + (i % 2) * 786.f, Y = 226 + (i / 2) * 180.f;
		const int Rank = C.Ranks[i];
		const Rect4 Card = A.At(X, Y, 778, 172);
		A.P.Frame(SprPlate, Card.X, Card.Y, Card.W, Card.H, 16, M * 0.9f);
		A.Say(X + 24, Y + 30, U.Name, Gold, 27, Title);
		A.Say(X + 24, Y + 60, U.Effect + std::string(" a rank"), Ink, 17);
		for (int R = 0; R < Loot::MaxRank; ++R) A.P.Picture(SprKnob, A.OX + (X + 650 + R * 36) * M, A.OY + (Y + 14) * M, 32 * M, 32 * M, R < Rank ? White : Rgb(0x3a3430));
		if (Rank >= Loot::MaxRank) { A.Say(X + 24, Y + 122, "Built as far as it goes.", Rgb(0xa9dd93), 18, Bold); continue; }
		float At = X + 24;
		for (const Loot::Need& N : U.Needs[Rank])
		{
			if (N.Count <= 0) continue;
			const Loot::Thing T = Loot::Plain(N.Item);
			const Rect4 R = A.At(At, Y + 84, 60, 60);
			const int Have = C.Count(N.Item);
			DrawThing(A.P, R, T, M, A.Under(R));
			A.P.Text(Bold, 16 * M, R.X + R.W / 2, R.Y + R.H + 13 * M, std::to_string(std::min(Have, 999)) + " / " + std::to_string(N.Count), Have >= N.Count ? Rgb(0xa9dd93) : Bad, AlignCentre);
			if (A.Under(R)) { Looked = T; Hovered = &Looked; }
			At += 82;
		}
		const long long Cost = U.Cost[Rank];
		A.Say(X + 340, Y + 102, "and", Dim, 16);
		A.P.Money(A.OX + (X + 340) * M, A.OY + (Y + 132) * M, Cost, 19 * M, false, C.Bank >= Cost ? Ink : Bad);
		if (A.Button(Screen::IdBuild + i, A.At(X + 586, Y + 98, 170, 52), "Build", C.CanBuild(i), C.CanBuild(i), 20)) A.Do.Build = i;
	}
	if (Hovered) Tip(A.P, A.Now.X, A.Now.Y, A.Now.Width, A.Now.Height, *Hovered, nullptr, &C, M, nullptr);
}

/** The whole of the armory's interface: who and where you are, the tabs, whichever screen is up, and the way out. */
void ArmoryFrame(Hall& A)
{
	const Loot::Progress& C = *A.Game.Career;
	const float M = A.M;
	A.S.bTurning = A.S.bTurning && A.Now.bLeft;

	A.Say(34, 48, "Armory", Gold, 46, Title);
	A.Say(34, 96, "Level " + std::to_string(A.Game.Level), Ink, 18, Bold);
	A.P.Bar(A.OX + 130 * M, A.OY + 88 * M, 260 * M, 16 * M, A.Game.Xp, Rgb(0x9a6ae0), M * 0.6f);
	A.Say(1886, 34, "Banked", Dim, 15, Body, AlignRight);
	A.P.Money(A.OX + 1886 * M, A.OY + 66 * M, C.Bank, 24 * M, true);

	for (int Hero = 0; Hero < Loot::HeroCount; ++Hero)
		if (A.Button(Screen::IdHero + Hero, A.At(482 + Hero * 160.f, 18, 152, 44), Loot::Class(Hero).Name, C.Hero == Hero, true, 19) && C.Hero != Hero) { A.Do.PickHero = Hero; A.S.Page = 0; A.S.Filter = -1; }
	const char* const Tabs[4] = {"Gear", "Training", "Stash", "Build"};
	for (int i = 0; i < 4; ++i)
		if (A.Button(Screen::IdPane + i, A.At(602 + i * 180.f, 74, 170, 44), Tabs[i], A.S.Pane == i + 1, true, 19)) { A.S.Pane = A.S.Pane == i + 1 ? 0 : i + 1; A.S.Page = 0; A.S.Filter = -1; A.S.Picked = -1; }

	if (A.S.Pane == PaneGear) GearScreen(A);
	else if (A.S.Pane == PaneTalents) TalentScreen(A);
	else if (A.S.Pane == PaneStash) StashScreen(A);
	else if (A.S.Pane == PaneBuild) UpgradeScreen(A);

	const bool bCan = Loot::CanGoOut(C.Hero);
	if (A.Button(Screen::IdSetOut, A.At(780, 988, 360, 66), "Set out", bCan, bCan, 28)) A.Do.bSetOut = true;
	if (!bCan) A.Say(960, 972, std::string("The ") + Loot::Class(C.Hero).Name + " cannot go out yet. Pick the warrior to set out.", Dim, 16, Body, AlignCentre);
	else if (A.S.Pane == 0) A.Say(960, 968, "Walk about, or choose a tab above.", Dim, 16, Body, AlignCentre);

	// Turning the hero with the mouse, on the gear screen.
	if (A.S.Pane == PaneGear)
	{
		if (A.bLeft && !A.bOver && A.Under(A.At(690, 140, 540, 820))) { A.S.bTurning = true; A.S.LastX = A.Now.X; A.bLeft = false; }
		if (A.S.bTurning) { A.Do.Turn = (A.Now.X - A.S.LastX) / std::max(1.f, A.Now.Width) * 7.f; A.S.LastX = A.Now.X; }
	}
}
