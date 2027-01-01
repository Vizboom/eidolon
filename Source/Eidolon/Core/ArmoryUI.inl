// The armory's screens: gear round the hero, talents, the stash and the workstations. Included by
// EidolonUI.cpp, inside its private namespace, so that it shares the painter and the atlas.

const Colour RarityColour[4] = {Rgb(0xe8e0d0), Rgb(0x74d464), Rgb(0x6cb0ff), Rgb(0xc890ff)};
const char* const ArmourName[3] = {"plate", "cloth", "leather"};
const char* const SlotNoun[Loot::SlotKinds] = {"helm", "necklace", "wrists", "gloves", "belt", "legs", "trinket", "weapon", "cloak", "hat"};
const char* const WeaponSort[3] = {"blade", "staff", "bow"};
const char* const EnchantText[Loot::EnchantCount] = {"", "3% more critical blows", "3% more haste", "more power", "more health", "more armour"};
const char* const GemText[Loot::GemCount] = {"power", "health", "haste", "critical blows"};

/** The picture of a kind of gear, which for a weapon depends on its sort. */
int WearSprite(const Loot::Thing& T)
{
	if (T.Slot == Loot::SlotWeapon && T.Armour > 0) return T.Armour == 1 ? SprWearStaff : SprWearBow;
	return SprWearHelm + T.Slot;
}
int WearSprite(int Slot, int Hero)
{
	Loot::Thing T;
	T.Slot = Slot;
	T.Armour = Slot == Loot::SlotWeapon ? Loot::WeaponsOf(Hero) : 0;
	return WearSprite(T);
}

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
		P.Picture(WearSprite(T), R.X + In_, R.Y + In_, R.W - 2 * In_, R.H - 2 * In_);
	}
	else P.Picture(SprItemSpoon + Loot::Item(T.Id).Picture, R.X + In_, R.Y + In_, R.W - 2 * In_, R.H - 2 * In_);
	const Colour Edge = T.IsGear() && T.Rarity > 0 ? ColourOf(T) : White;
	P.Picture(SprSlot, R.X, R.Y, R.W, R.H, bAt ? Rgb(0xffe2a6) : Edge);
	if (T.IsGear() && T.Gem > 0) P.Picture(SprItemRuby + T.Gem - 1, R.X + R.W * 0.62f, R.Y + R.H * 0.04f, R.W * 0.34f, R.H * 0.34f);
	if (T.IsGear() && T.Plus > 0) P.Text(Bold, 14 * K, R.X + 7 * K, R.Y + R.H - 12 * K, "+" + std::to_string(T.Plus), Ink);
	if (Count > 1) P.Text(Bold, 15 * K, R.X + R.W - 7 * K, R.Y + R.H - 12 * K, std::to_string(Count), Ink, AlignRight);
}

std::string Percent(float Share) { return Number2(Share * 100) + "%"; }

/** What a thing is, line by line, against what is worn there if anything is. Draws from X, Y and returns the height. */
float DescribeThing(Painter& P, float X, float Y, float Wide, const Loot::Thing& T, const Loot::Thing* Worn, float K, bool bDraw)
{
	float At = Y + 22 * K;
	At += P.Wrapped(Title, 23 * K, X, At, Wide, Loot::NameOf(T), ColourOf(T), bDraw) - 2 * K;
	const auto Line = [&](const std::string& Text, Colour C, float Px = 16) { if (bDraw) P.Text(Body, Px * K, X, At, Text, C); At += (Px + 7) * K; };
	if (T.IsGear() && Loot::IsCosmetic(T.Slot)) Line(std::string("A ") + SlotNoun[T.Slot] + ", for looks", Dim);
	else if (T.IsGear())
	{
		const std::string Sort = Loot::IsJewellery(T.Slot) ? std::string(SlotNoun[T.Slot]) : T.Slot == Loot::SlotWeapon ? std::string(WeaponSort[T.Armour]) : std::string(ArmourName[T.Armour]) + " " + SlotNoun[T.Slot];
		Line(std::string(Loot::RarityName(T.Rarity)) + " " + Sort + ", level " + std::to_string(T.Level), Dim);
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
		if (T.Enchant) Line(std::string("Enchanted: ") + Loot::EnchantName(T.Enchant), Rgb(0xc8a8ff), 15);
		if (T.Gem) Line(std::string("Set with ") + (T.Gem == 3 ? "an " : "a ") + Loot::Item(Loot::FirstGem + T.Gem - 1).Name, Rgb(0xffc0d0), 15);
	}
	else
	{
		const Loot::EKind Kind = Loot::Item(T.Id).Kind;
		if (Kind == Loot::EKind::Potion) At += P.Wrapped(Body, 16 * K, X, At, Wide, Loot::PotionText(T.Id - Loot::FirstPotion), Ink, bDraw) + 10 * K;
		else Line(Kind == Loot::EKind::Material ? "Material for the armory" : Kind == Loot::EKind::Trophy ? "A boss's trophy, for the armory" : Kind == Loot::EKind::Gem ? "Set into gear at the jeweler's table" : "Treasure, only good for selling", Dim);
	}
	Line("Sells for " + Loot::Money(Loot::ValueOf(T)), Dim, 15);
	return At - Y;
}

/** A tooltip by the pointer. */
void Tip(Painter& P, float Mx, float My, float W, float H, const Loot::Thing& T, const Loot::Thing* Worn, float K, const char* Hint)
{
	const float Wide = 300 * K, High = DescribeThing(P, 0, 0, Wide - 28 * K, T, Worn, K, false) + (Hint ? 30 : 10) * K;
	float X = Mx + 24 * K, Y = My - 20 * K;
	if (X + Wide > W) X = Mx - Wide - 24 * K;
	X = Limit(X, 0, std::max(0.f, W - Wide)); Y = Limit(Y, 0, std::max(0.f, H - High));
	P.Frame(SprPlate, X, Y, Wide, High, 16, K * 0.8f);
	DescribeThing(P, X + 14 * K, Y, Wide - 28 * K, T, Worn, K, true);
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
	const char* const Uses[3] = {"swords, axes and maces", "staves", "bows"};
	A.Say(62, 238, std::string("Wears ") + ArmourName[static_cast<int>(Loot::ArmourOf(Hero))] + ", carries " + Uses[Loot::WeaponsOf(Hero)], Dim, 16);
	const HeroBuild B = Loot::BuildFor(C, Hero);
	A.Say(62, 292, "Gear and talents add", Ink, 18, Bold);
	int Row = 0;
	const auto Stat = [&](const char* Name, const std::string& Value) { A.Say(62, 330 + Row * 34.f, Name, Dim, 18); A.Say(428, 330 + Row * 34.f, Value, Ink, 18, Bold, AlignRight); ++Row; };
	Stat("Health", "+" + Whole(B.Health) + (B.HealthShare > 0 ? " and " + Percent(B.HealthShare) : ""));
	Stat("Power", "+" + Whole(B.Power) + (B.PowerShare > 0 ? " and " + Percent(B.PowerShare) : ""));
	Stat("Armour", "+" + Percent(B.Armour));
	Stat("Critical chance", "+" + Percent(B.Crit));
	Stat("Haste", "+" + Percent(B.Haste));
	A.P.Wrapped(Body, 15 * M, A.OX + 62 * M, A.OY + 560 * M, 366 * M, Loot::Class(Hero).Text, Dim);
	A.P.Wrapped(Body, 15 * M, A.OX + 62 * M, A.OY + 720 * M, 366 * M, "Click gear on the right to wear it. Right click a worn piece to take it off. Drag beside the hero to turn.", Dim);

	// The places on the hero, down each side.
	const int Sides[2][6] = {{Loot::WornWeapon, Loot::WornHelm, Loot::WornNeck, Loot::WornWrist, Loot::WornHands, -1},
		{Loot::WornBelt, Loot::WornPants, Loot::WornTrinket, Loot::WornTrinket2, Loot::WornCloak, Loot::WornHat}};
	for (int Side = 0; Side < 2; ++Side) for (int Down = 0; Down < 6; ++Down)
	{
		const int i = Sides[Side][Down];
		if (i < 0) continue;
		const Rect4 R = A.At(Side ? 1246.f : 590.f, 160 + Down * 122.f, 86, 86);
		const Loot::Thing& Worn = C.Worn[Hero][i];
		const bool bAt = A.Under(R), bPicked = A.S.Filter == static_cast<int>(Loot::SlotOf(i));
		A.Mark(Screen::IdWorn + i, R);
		if (bAt) A.bOver = true;
		if (bPicked) A.P.Picture(SprGlow, R.X - R.W * 0.44f, R.Y - R.H * 0.44f, R.W * 1.88f, R.H * 1.88f, Rgb(0xffb030, 0.8f));
		if (Worn.IsSet()) DrawThing(A.P, R, Worn, M, bAt);
		else
		{
			A.P.Picture(SprSlotEmpty, R.X, R.Y, R.W, R.H);
			A.P.Picture(WearSprite(Loot::SlotOf(i), Hero), R.X + R.W * 0.17f, R.Y + R.H * 0.17f, R.W * 0.66f, R.H * 0.66f, Rgb(0x8a8078, 0.4f));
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
	A.Say(1390, 196, C.Stashed() ? "Stash" : "Bag", Gold, 32, Title);
	A.Say(1860, 198, C.Stashed() ? std::to_string(C.GearStored()) + " / " + std::to_string(Loot::StashRoom) + " pieces" : std::to_string(C.Stash.size()) + " / " + std::to_string(C.Capacity()) + " slots", Dim, 15, Body, AlignRight);
	std::vector<int> Shown;
	for (size_t i = 0; i < C.Stash.size(); ++i)
	{
		const Loot::Thing& T = C.Stash[i];
		if (!T.IsGear() || (A.S.Filter >= 0 && T.Slot != A.S.Filter)) continue;
		if (Loot::CanWear(Hero, T, Loot::PlaceOf(T.Slot))) Shown.push_back(static_cast<int>(i));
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
	if (Shown.empty()) A.Say(1625, 880, C.Stashed() ? "Gear found out there is kept here." : "Without a stash, dying loses all this.", C.Stashed() ? Dim : Bad, 16, Body, AlignCentre);
	else if (Pages > 1)
	{
		if (A.Button(Screen::IdPrev, A.At(1500, 858, 60, 36), "<", false, A.S.Page > 0)) --A.S.Page;
		A.Say(1625, 876, std::to_string(A.S.Page + 1) + " / " + std::to_string(Pages), Ink, 17, Bold, AlignCentre);
		if (A.Button(Screen::IdNext, A.At(1690, 858, 60, 36), ">", false, A.S.Page + 1 < Pages)) ++A.S.Page;
	}

	if (Hovered) Tip(A.P, A.Now.X, A.Now.Y, A.Now.Width, A.Now.Height, *Hovered, Against, M, Hint);
}

void TalentScreen(Hall& A)
{
	const Loot::Progress& C = *A.Game.Career;
	const int Hero = C.Hero;
	const float M = A.M;
	const int Points = Loot::TalentPoints(C.Level) - Loot::TalentSpent(C, Hero);
	A.Window(150, 140, 1620, 820);
	A.Say(190, 192, std::string(Loot::Class(Hero).Name) + "'s talents", Gold, 34, Title);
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
	A.Say(190, 192, C.Stashed() ? "Stash" : "Bag", Gold, 34, Title);
	const char* const Names[4] = {"All", "Gear", "Supplies", "Treasure"};
	for (int i = 0; i < 4; ++i)
		if (A.Button(Screen::IdKind + i, A.At(360 + i * 178.f, 170, 170, 42), Names[i], A.S.Kind == i, true, 17)) { A.S.Kind = i; A.S.Page = 0; A.S.Picked = -1; }
	A.Say(1730, 192, C.Stashed() ? std::to_string(C.GearStored()) + " / " + std::to_string(Loot::StashRoom) + " places for gear"
		: std::to_string(C.Stash.size()) + " / " + std::to_string(C.Capacity()) + " slots. Lost if you die: build a stash.", C.Stashed() ? Dim : Rgb(0xffb090), 16, Body, AlignRight);

	// Gear one to a square; the rest heaped with its own kind.
	struct Entry { int Index, Count; };
	std::vector<Entry> Shown;
	long long Treasure = 0;
	for (size_t i = 0; i < C.Stash.size(); ++i)
	{
		const Loot::Thing& T = C.Stash[i];
		const Loot::EKind Kind = T.IsGear() ? Loot::EKind::Treasure : Loot::Item(T.Id).Kind;
		if (!T.IsGear() && Kind == Loot::EKind::Treasure) Treasure += Loot::ValueOf(T);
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
		DescribeThing(A.P, A.OX + 1356 * M, A.OY + 396 * M, 348 * M, T, nullptr, M, true);
		const int Count = T.IsGear() ? 1 : C.Count(T.Id);
		if (A.Button(Screen::IdSell, A.At(1370, 690, 320, 46), "Sell for " + Loot::Money(Loot::ValueOf(T)), false)) { A.Do.Sell = A.S.Picked; A.S.Picked = -1; }
		if (Count > 1 && A.Button(Screen::IdSellStack, A.At(1370, 746, 320, 42), "Sell all " + std::to_string(Count), false, true, 16)) { A.Do.Sell = A.S.Picked; A.Do.bSellStack = true; A.S.Picked = -1; }
	}
	else A.P.Wrapped(Body, 16 * M, Side.X + 26 * M, Side.Y + 40 * M, 348 * M, C.Stash.empty() ? "Nothing yet. What you carry out of a run is kept here." : "Click something to look at it or sell it. Materials and trophies build the workstations and what they make.", Dim);
	if (A.Button(Screen::IdSellTreasure, A.At(1330, 870, 400, 46), "Sell all treasure" + (Treasure > 0 ? " for " + Loot::Money(Treasure) : std::string()), false, Treasure > 0, 16)) A.Do.bSellTreasure = true;
	if (Hovered) Tip(A.P, A.Now.X, A.Now.Y, A.Now.Width, A.Now.Height, *Hovered, nullptr, M, nullptr);
}

/** What something costs: each material with what there is of it, then the money. Returns nothing; Y is the top of the pictures. */
void DrawCost(Hall& A, float X, float Y, const Loot::Work& W, float Size, const Loot::Thing*& Hovered, Loot::Thing& Looked)
{
	const Loot::Progress& C = *A.Game.Career;
	const float M = A.M;
	float At = X;
	for (const Loot::Need& N : W.Needs)
	{
		if (N.Count <= 0) continue;
		const Loot::Thing T = Loot::Plain(N.Item);
		const Rect4 R = A.At(At, Y, Size, Size);
		const int Have = C.Count(N.Item);
		DrawThing(A.P, R, T, M, A.Under(R));
		A.P.Text(Bold, 14 * M, R.X + R.W / 2, R.Y + R.H + 11 * M, std::to_string(std::min(Have, 999)) + " / " + std::to_string(N.Count), Have >= N.Count ? Rgb(0xa9dd93) : Bad, AlignCentre);
		if (A.Under(R)) { Looked = T; Hovered = &Looked; }
		At += Size + 20;
	}
	if (W.Coins > 0) A.P.Money(A.OX + (At + 4) * M, A.OY + (Y + Size / 2) * M, W.Coins, 17 * M, false, C.Bank >= W.Coins ? Ink : Bad);
}

void Plate(Hall& A, float X, float Y, float Wide, float High)
{
	const Rect4 R = A.At(X, Y, Wide, High);
	A.P.Frame(SprPlate, R.X, R.Y, R.W, R.H, 16, A.M * 0.9f);
}

/** The pieces a station can work on, worn ones first. Picking one puts it in A.S.Piece. Returns what is picked, or null. */
template <class F> const Loot::Thing* Picker(Hall& A, float X, float Y, int Across, int Down, F Fits, const Loot::Thing*& Hovered)
{
	const Loot::Progress& C = *A.Game.Career;
	const float M = A.M;
	std::vector<int> Refs;
	for (int i = 0; i < Loot::WornCount; ++i) if (C.Worn[C.Hero][i].IsGear() && Fits(C.Worn[C.Hero][i])) Refs.push_back(-1 - i);
	for (size_t i = 0; i < C.Stash.size(); ++i) if (C.Stash[i].IsGear() && Fits(C.Stash[i])) Refs.push_back(static_cast<int>(i));
	// Paying for work shuffles what is stored, so the picked piece is looked for by its own number.
	const Loot::Thing* Chosen = C.Piece(A.S.Piece);
	if (A.S.Piece != NoPiece && (!Chosen || Chosen->Seed != A.S.PieceSeed))
	{
		A.S.Piece = NoPiece;
		for (const int Ref : Refs) if (C.Piece(Ref)->Seed == A.S.PieceSeed) { A.S.Piece = Ref; break; }
		Chosen = C.Piece(A.S.Piece);
	}
	if (Chosen && !Fits(*Chosen)) A.S.Piece = NoPiece;
	const int PerPage = Across * Down, Pages = std::max(1, (static_cast<int>(Refs.size()) + PerPage - 1) / PerPage);
	A.S.Page = std::max(0, std::min(A.S.Page, Pages - 1));
	for (int Cell = 0; Cell < PerPage; ++Cell)
	{
		const Rect4 R = A.At(X + (Cell % Across) * 86.f, Y + (Cell / Across) * 86.f, 78, 78);
		const int Which = A.S.Page * PerPage + Cell;
		if (Which >= static_cast<int>(Refs.size())) { A.P.Picture(SprSlotEmpty, R.X, R.Y, R.W, R.H, Rgb(0x8a8480)); continue; }
		const int Ref = Refs[static_cast<size_t>(Which)];
		const Loot::Thing& T = *C.Piece(Ref);
		const bool bAt = A.Under(R);
		A.Mark(Screen::IdPick + Cell, R);
		if (A.S.Piece == Ref) A.P.Picture(SprGlow, R.X - R.W * 0.44f, R.Y - R.H * 0.44f, R.W * 1.88f, R.H * 1.88f, Rgb(0xffb030, 0.9f));
		DrawThing(A.P, R, T, M, bAt);
		if (Ref < 0) A.P.Text(Bold, 12 * M, R.X + R.W / 2, R.Y + 10 * M, "worn", Rgb(0xffdc92), AlignCentre);
		if (bAt) { A.bOver = true; Hovered = &T; }
		if (bAt && A.bLeft) { A.S.Piece = Ref; A.S.PieceSeed = T.Seed; A.bLeft = false; A.Do.bClicked = true; }
	}
	if (Pages > 1)
	{
		const float By = Y + Down * 86.f + 4;
		if (A.Button(Screen::IdPickPrev, A.At(X, By, 52, 32), "<", false, A.S.Page > 0)) --A.S.Page;
		A.Say(X + Across * 43.f, By + 16, std::to_string(A.S.Page + 1) + " / " + std::to_string(Pages), Ink, 16, Bold, AlignCentre);
		if (A.Button(Screen::IdPickNext, A.At(X + Across * 86.f - 60, By, 52, 32), ">", false, A.S.Page + 1 < Pages)) ++A.S.Page;
	}
	if (Refs.empty()) A.Say(X, Y + Down * 86.f + 20, "Nothing here to work on yet.", Dim, 16);
	return C.Piece(A.S.Piece);
}

/** Make something: a picture, its name, what it takes and a button. */
void MakeRow(Hall& A, float X, float Y, int Slot, const Loot::Thing*& Hovered, Loot::Thing& Looked)
{
	const Loot::Progress& C = *A.Game.Career;
	const float M = A.M;
	Plate(A, X, Y, 500, 92);
	const Rect4 R = A.At(X + 12, Y + 14, 64, 64);
	A.P.Picture(SprSlotEmpty, R.X, R.Y, R.W, R.H);
	A.P.Picture(WearSprite(Slot, C.Hero), R.X + 6 * M, R.Y + 6 * M, R.W - 12 * M, R.H - 12 * M);
	A.Say(X + 90, Y + 19, Slot == Loot::SlotWeapon ? std::string("Weapon") : std::string(Loot::WornName(Loot::PlaceOf(Slot)) == std::string("Trinket 1") ? "Trinket" : Loot::WornName(Loot::PlaceOf(Slot))), Gold, 21, Title);
	DrawCost(A, X + 90, Y + 34, C.MakeCost(Slot), 32, Hovered, Looked);
	const bool bCan = C.CanMake(Slot);
	if (A.Button(Screen::IdMake + Slot, A.At(X + 386, Y + 24, 100, 44), "Make", false, bCan, 18)) A.Do.Make = Slot;
}

/** The side of a screen that shows the piece picked, and raises it. Returns how far down it got. */
float PieceSide(Hall& A, float X, float Y, float High, const Loot::Thing* T, const char* Ask)
{
	const float M = A.M;
	Plate(A, X, Y, 340, High);
	if (!T) { A.P.Wrapped(Body, 16 * M, A.OX + (X + 22) * M, A.OY + (Y + 34) * M, 296 * M, Ask, Dim); return Y + 80; }
	const float Tall = DescribeThing(A.P, A.OX + (X + 20) * M, A.OY + (Y + 8) * M, 300 * M, *T, nullptr, M, true);
	return Y + 8 + Tall / M;
}

void RaiseButton(Hall& A, float X, float Y, const Loot::Thing& T, const Loot::Thing*& Hovered, Loot::Thing& Looked)
{
	const Loot::Progress& C = *A.Game.Career;
	if (T.Plus >= Loot::MostPlus) { A.Say(X + 20, Y + 20, "Raised as far as it goes.", Rgb(0xa9dd93), 17, Bold); return; }
	DrawCost(A, X + 20, Y, C.RaiseCost(T), 44, Hovered, Looked);
	const bool bCan = C.CanRaise(A.S.Piece);
	if (A.Button(Screen::IdRaise, A.At(X + 20, Y + 70, 300, 44), "Raise to +" + std::to_string(T.Plus + 1), false, bCan, 19)) { A.Do.Raise = A.S.Piece; }
}

void ForgeScreen(Hall& A, const Loot::Thing*& Hovered, Loot::Thing& Looked)
{
	const Loot::Progress& C = *A.Game.Career;
	A.Say(560, 252, std::string("Make for the ") + Loot::Class(C.Hero).Name, Ink, 19, Bold);
	const int Made[6] = {Loot::SlotWeapon, Loot::SlotHelm, Loot::SlotWrist, Loot::SlotHands, Loot::SlotBelt, Loot::SlotPants};
	for (int i = 0; i < 6; ++i) MakeRow(A, 556, 270 + i * 98.f, Made[i], Hovered, Looked);
	A.Say(1080, 252, "Make better", Ink, 19, Bold);
	const Loot::Thing* T = Picker(A, 1080, 272, 3, 6, [](const Loot::Thing& P_) { return P_.Slot == Loot::SlotWeapon || (!Loot::IsJewellery(P_.Slot) && !Loot::IsCosmetic(P_.Slot)); }, Hovered);
	const float At = PieceSide(A, 1366, 272, 580, T, "Pick a piece to raise it a step. Each step adds 8% to all it gives, up to five.");
	if (T) RaiseButton(A, 1366, std::max(At + 6, 700.f), *T, Hovered, Looked);
}

void JewelerScreen(Hall& A, const Loot::Thing*& Hovered, Loot::Thing& Looked)
{
	const Loot::Progress& C = *A.Game.Career;
	const float M = A.M;
	A.Say(560, 252, "Make", Ink, 19, Bold);
	MakeRow(A, 556, 270, Loot::SlotNeck, Hovered, Looked);
	MakeRow(A, 556, 368, Loot::SlotTrinket, Hovered, Looked);
	// The stones to hand.
	A.Say(560, 500, "Your stones", Ink, 19, Bold);
	for (int i = 0; i < Loot::GemCount; ++i)
	{
		const Loot::Thing Stone_ = Loot::Plain(Loot::FirstGem + i);
		const Rect4 R = A.At(560 + i * 110.f, 520, 72, 72);
		DrawThing(A.P, R, Stone_, M, A.Under(R));
		A.Say(596 + i * 110.f, 610, std::to_string(C.Count(Stone_.Id)), C.Count(Stone_.Id) ? Ink : Dim, 17, Bold, AlignCentre);
		A.Say(596 + i * 110.f, 634, Loot::Item(Stone_.Id).Name, Dim, 14, Body, AlignCentre);
		if (A.Under(R)) { Looked = Stone_; Hovered = &Looked; }
	}
	A.P.Wrapped(Body, 15 * M, A.OX + 560 * M, A.OY + 676 * M, 480 * M, "Bosses carry stones from level 45, and now and then lesser enemies do. A piece holds one; setting another breaks the first.", Dim);
	A.Say(1080, 252, "Improve a piece", Ink, 19, Bold);
	const Loot::Thing* T = Picker(A, 1080, 272, 3, 6, [](const Loot::Thing& P_) { return !Loot::IsCosmetic(P_.Slot); }, Hovered);
	const float At = PieceSide(A, 1366, 272, 640, T, "Pick a piece to set a stone in it. Necklaces and trinkets can be raised here too.");
	if (!T) return;
	const float Gems = std::max(At + 4, 560.f);
	for (int i = 0; i < Loot::GemCount; ++i)
	{
		const int Item = Loot::FirstGem + i;
		const bool bCan = C.CanSet(A.S.Piece, Item);
		if (A.Button(Screen::IdGem + i, A.At(1386, Gems + i * 42, 300, 38), std::string("Set ") + Loot::Item(Item).Name + "  (" + GemText[i] + ")", T->Gem == i + 1, bCan, 16)) { A.Do.Gem = Item; A.Do.Piece = A.S.Piece; }
	}
	A.Say(1386, Gems + 186, "Setting costs", Dim, 14);
	A.P.Money(A.OX + 1500 * M, A.OY + (Gems + 186) * M, C.GemCost().Coins, 15 * M, false, C.Bank >= C.GemCost().Coins ? Ink : Bad);
	if (Loot::IsJewellery(T->Slot)) RaiseButton(A, 1366, Gems + 210 > 800 ? 800 : Gems + 210, *T, Hovered, Looked);
}

void EnchantScreen(Hall& A, const Loot::Thing*& Hovered, Loot::Thing& Looked)
{
	const Loot::Progress& C = *A.Game.Career;
	const float M = A.M;
	A.Say(560, 252, "Pick a weapon or armour", Ink, 19, Bold);
	const Loot::Thing* T = Picker(A, 560, 272, 5, 6, [](const Loot::Thing& P_) { return !Loot::IsCosmetic(P_.Slot); }, Hovered);
	const float At = PieceSide(A, 1030, 272, 580, T, "Enchantments go on weapons and armour, one to a piece. They cost Arcane Dust, which comes from breaking down gear you do not want.");
	A.Say(1400, 252, "Lay on it", Ink, 19, Bold);
	int Row = 0;
	for (int i = Loot::Keen; i < Loot::EnchantCount; ++i)
	{
		if (T && !Loot::Takes(T->Slot, i)) continue;
		const float Y = 272 + Row++ * 74.f;
		const bool bOn = T && T->Enchant == i, bCan = T && C.CanEnchant(A.S.Piece, i);
		if (A.Button(Screen::IdEnchant + i, A.At(1400, Y, 330, 44), Loot::EnchantName(i), bOn, bCan, 19)) { A.Do.Enchant = i; A.Do.Piece = A.S.Piece; }
		A.Say(1565, Y + 57, std::string(EnchantText[i]) + (i < Loot::Stalwart ? "  (weapons)" : "  (armour)"), Dim, 14, Body, AlignCentre);
	}
	A.Say(1400, 662, "Each costs", Dim, 15);
	DrawCost(A, 1400, 678, C.EnchantCost(), 50, Hovered, Looked);
	A.Say(1400, 776, "Arcane Dust held: " + std::to_string(C.Count(Loot::Dust)), Ink, 16);
	if (T && A.S.Piece >= 0 && !Loot::IsCosmetic(T->Slot))
	{
		const bool bCan = C.CanBreak(A.S.Piece);
		if (A.Button(Screen::IdBreak, A.At(1050, std::max(At + 10, 790.f), 300, 46), "Break down for " + std::to_string(1 + T->Rarity) + " dust", false, bCan, 17)) { A.Do.Break = A.S.Piece; A.S.Piece = NoPiece; }
	}
	else if (T) A.Say(1200, std::max(At + 24, 812.f), "Take it off to break it down.", Dim, 15, Body, AlignCentre);
	(void)M;
}

void LoomScreen(Hall& A, const Loot::Thing*& Hovered, Loot::Thing& Looked)
{
	const Loot::Progress& C = *A.Game.Career;
	const float M = A.M;
	Plate(A, 556, 252, 520, 360);
	A.Say(580, 286, "Bags", Gold, 27, Title);
	A.Say(580, 322, std::to_string(C.Capacity()) + " slots now. " + std::to_string(C.Bags) + " of " + std::to_string(Loot::MostBags) + " bags sewn, " + std::to_string(Loot::BagAdds) + " slots each.", Ink, 17);
	for (int i = 0; i < Loot::MostBags; ++i) A.P.Picture(SprBag, A.OX + (580 + i * 70) * M, A.OY + 346 * M, 58 * M, 58 * M, i < C.Bags ? White : Rgb(0x3a3430));
	if (C.Bags < Loot::MostBags)
	{
		DrawCost(A, 580, 432, C.BagCost(), 58, Hovered, Looked);
		if (A.Button(Screen::IdSew, A.At(580, 530, 300, 50), "Sew a bigger bag", false, C.CanSewBag(), 20)) A.Do.bSewBag = true;
	}
	else A.Say(580, 470, "Every bag there is has been sewn.", Rgb(0xa9dd93), 18, Bold);

	A.Say(1110, 286, "Cloaks and hats", Gold, 27, Title);
	A.Say(1110, 320, "For looks only, woven in a colour of the loom's choosing.", Dim, 16);
	const int Slots_[2] = {Loot::SlotCloak, Loot::SlotHat};
	for (int Row = 0; Row < 2; ++Row)
		for (int Shape = 0; Shape < 3; ++Shape)
		{
			const float X = 1110 + Shape * 206.f, Y = 344 + Row * 190.f;
			Plate(A, X, Y, 196, 176);
			const Rect4 R = A.At(X + 58, Y + 10, 80, 80);
			A.P.Picture(SprSlotEmpty, R.X, R.Y, R.W, R.H);
			A.P.Picture(SprWearHelm + Slots_[Row], R.X + 8 * M, R.Y + 8 * M, R.W - 16 * M, R.H - 16 * M);
			A.Say(X + 98, Y + 108, Loot::ShapeName(Slots_[Row], Shape), Ink, 16, Bold, AlignCentre);
			if (A.Button(Screen::IdWeave + Row * 3 + Shape, A.At(X + 38, Y + 124, 120, 40), "Weave", false, C.CanWeave(), 17)) { A.Do.WeaveSlot = Slots_[Row]; A.Do.WeaveShape = Shape; }
		}
	A.Say(1110, 752, "Each takes", Dim, 16);
	DrawCost(A, 1110, 772, C.WeaveCost(), 52, Hovered, Looked);
	A.Say(580, 660, "Put cloaks and hats on from the Gear tab.", Dim, 16);
	A.Say(580, 688, "A hat is shown in place of a helm, whose good you keep.", Dim, 16);
}

void CauldronScreen(Hall& A, const Loot::Thing*& Hovered, Loot::Thing& Looked)
{
	const Loot::Progress& C = *A.Game.Career;
	const float M = A.M;
	for (int i = 0; i < PotionCount; ++i)
	{
		const float Y = 248 + i * 128.f;
		const int Item = Loot::FirstPotion + i;
		Plate(A, 556, Y, 1180, 118);
		const Rect4 R = A.At(572, Y + 19, 80, 80);
		DrawThing(A.P, R, Loot::Plain(Item), M, false);
		A.Say(672, Y + 30, Loot::Item(Item).Name, Gold, 23, Title);
		A.Say(672, Y + 62, Loot::PotionText(i), Ink, 16);
		A.Say(672, Y + 90, "You have " + std::to_string(C.Count(Item)), C.Count(Item) ? Rgb(0xa9dd93) : Dim, 16, Bold);
		DrawCost(A, 1130, Y + 24, C.BrewCost(i), 52, Hovered, Looked);
		if (A.Button(Screen::IdBrew + i, A.At(1390, Y + 35, 150, 48), "Brew " + std::to_string(Loot::Brewed), false, C.CanBrew(i), 19)) A.Do.Brew = i;
		const bool bOnBelt = C.Belt[0] == Item || C.Belt[1] == Item;
		if (C.Stashed())
		{
			if (A.Button(Screen::IdBelt + i, A.At(1560, Y + 35, 156, 48), bOnBelt ? "Taken on runs" : "Take on runs", bOnBelt, true, 16)) A.Do.Belt = i;
		}
		else
		{
			if (A.Button(Screen::IdBelt + i, A.At(1560, Y + 35, 156, 48), bOnBelt ? "On the belt" : "To the belt", bOnBelt, true, 16)) A.Do.Belt = i;
		}
	}
	A.Say(1146, 912, C.Stashed() ? "Up to " + std::to_string(Loot::OnBelt) + " of each potion taken on runs goes into your bag when you set out. Two kinds at most."
		: "Brewed potions are in your bag. Put up to two kinds on the belt to drink them.", Dim, 15, Body, AlignCentre);
}

void WorkshopScreen(Hall& A)
{
	const Loot::Progress& C = *A.Game.Career;
	const float M = A.M;
	A.Window(150, 140, 1620, 820);
	const int Icons[Loot::StationCount] = {SprBag, SprItemLinen, SprGlyphTrap, SprItemIron, SprItemFury, SprItemDust, SprItemRuby};
	A.S.Station = std::max(0, std::min(A.S.Station, static_cast<int>(Loot::StationCount) - 1));
	for (int i = 0; i < Loot::StationCount; ++i)
	{
		const Loot::StationDef& D = Loot::Station(i);
		const Rect4 R = A.At(172, 166 + i * 111.f, 350, 103);
		const bool bAt = A.Under(R), bOn = A.S.Station == i;
		A.Mark(Screen::IdStation + i, R);
		A.P.Frame(bOn ? SprButtonOn : bAt ? SprButtonHover : SprButton, R.X, R.Y, R.W, R.H, 14, M * 0.9f);
		A.P.Picture(Icons[i], R.X + 16 * M, R.Y + 20 * M, 62 * M, 62 * M, C.Built[i] ? White : Rgb(0x6a6460));
		A.P.Text(Title, 20 * M, R.X + 92 * M, R.Y + 36 * M, D.Name, C.Built[i] || bOn ? Gold : Ink);
		const std::string Status = C.Built[i] ? "Built" : C.CanUnlock(i) ? "Ready to build" : C.Level < D.Level ? "From level " + std::to_string(D.Level) : "Needs materials";
		A.P.Text(Bold, 15 * M, R.X + 92 * M, R.Y + 70 * M, Status, C.Built[i] ? Rgb(0xa9dd93) : C.CanUnlock(i) ? Rgb(0xffdc92) : Dim);
		if (bAt) A.bOver = true;
		if (bAt && A.bLeft) { A.bLeft = false; if (!bOn) { A.S.Station = i; A.S.Page = 0; A.S.Piece = NoPiece; } A.Do.bClicked = true; }
	}
	const int Which = A.S.Station;
	const Loot::StationDef& D = Loot::Station(Which);
	const Loot::Thing* Hovered = nullptr;
	Loot::Thing Looked;
	A.Say(560, 190, D.Name, Gold, 34, Title);
	A.Say(560, 224, D.Text, Dim, 17);
	if (!C.Built[Which])
	{
		Plate(A, 556, 262, 1180, 420);
		A.Say(590, 314, "Not built yet", Ink, 27, Title);
		A.Say(590, 356, "Level " + std::to_string(D.Level) + (C.Level >= D.Level ? ": reached" : ": you are level " + std::to_string(C.Level)), C.Level >= D.Level ? Rgb(0xa9dd93) : Bad, 19, Bold);
		A.Say(590, 408, "And these, from your runs:", Dim, 17);
		float At = 590;
		for (const Loot::Need& N : D.Needs)
		{
			if (N.Count <= 0) continue;
			const Loot::Thing T = Loot::Plain(N.Item);
			const Rect4 R = A.At(At, 434, 86, 86);
			const int Have = C.Count(N.Item);
			DrawThing(A.P, R, T, M, A.Under(R));
			A.Say(At + 43, 538, std::to_string(std::min(Have, 999)) + " / " + std::to_string(N.Count), Have >= N.Count ? Rgb(0xa9dd93) : Bad, 18, Bold, AlignCentre);
			A.Say(At + 43, 564, Loot::Item(N.Item).Name, Dim, 14, Body, AlignCentre);
			if (A.Under(R)) { Looked = T; Hovered = &Looked; }
			At += 190;
		}
		if (A.Button(Screen::IdUnlock, A.At(590, 600, 300, 56), "Build it", C.CanUnlock(Which), C.CanUnlock(Which), 23)) A.Do.Unlock = Which;
		if (!C.Stashed() && Which != Loot::StationStash) A.Say(920, 628, "Until the stash is built, all you keep is lost if you die.", Rgb(0xffb090), 16);
	}
	else if (Which == Loot::StationStash)
	{
		A.Say(560, 300, "What you bring out is safe here, whatever happens to you.", Ink, 19);
		A.Say(560, 334, std::to_string(C.GearStored()) + " of " + std::to_string(Loot::StashRoom) + " places for gear are taken. Everything else takes no room.", Dim, 17);
		if (A.Button(Screen::IdOpenStash, A.At(560, 370, 300, 52), "Open the stash", false, true, 21)) { A.S.Pane = PaneStash; A.S.Page = 0; }
	}
	else if (Which == Loot::StationDummies)
	{
		A.P.Wrapped(Body, 19 * M, A.OX + 560 * M, A.OY + 300 * M, 900 * M, "Three dummies stand at the near end of the room, behind where you come in. Close this screen and fight them with everything you have. The damage is counted and shown with what dealt it, and the last time's figure beside it, to set one lot of gear or talents against another.", Ink);
		A.P.Wrapped(Body, 17 * M, A.OX + 560 * M, A.OY + 420 * M, 900 * M, "One dummy is all but finished, for trying Execute. Two stand close, for blows that cleave. Potions drunk here are not used up.", Dim);
	}
	else if (Which == Loot::StationLoom) LoomScreen(A, Hovered, Looked);
	else if (Which == Loot::StationForge) ForgeScreen(A, Hovered, Looked);
	else if (Which == Loot::StationCauldron) CauldronScreen(A, Hovered, Looked);
	else if (Which == Loot::StationEnchant) EnchantScreen(A, Hovered, Looked);
	else JewelerScreen(A, Hovered, Looked);
	if (Hovered) Tip(A.P, A.Now.X, A.Now.Y, A.Now.Width, A.Now.Height, *Hovered, nullptr, M, nullptr);
}

/** How hard, as stars. */
void Stars(Hall& A, float X, float Y, int Lit)
{
	for (int i = 0; i < 3; ++i) { const Rect4 R = A.At(X + i * 24.f, Y, 24, 24); A.P.Picture(SprGlyphStar, R.X, R.Y, R.W, R.H, i < Lit ? Gold : Rgb(0x5a5048, 0.7f)); }
}

/** What a quest pays: the thing in its square, and beside it money, experience and renown. */
void PrizeRow(Hall& A, float X, float Y, const Loot::Prize& Pays, const Loot::Thing*& Hovered, Loot::Thing& Looked)
{
	const float M = A.M;
	const Rect4 R = A.At(X, Y, 64, 64);
	DrawThing(A.P, R, Pays.Item, M, A.Under(R), Pays.Count);
	if (A.Under(R)) { Looked = Pays.Item; Hovered = &Looked; }
	A.P.Money(A.OX + (X + 76) * M, A.OY + (Y + 18) * M, Pays.Coins, 17 * M, false);
	A.Say(X + 76, Y + 46, std::to_string(Pays.Xp) + " xp" + (Pays.Renown ? ", " + std::to_string(Pays.Renown) + " renown" : ""), Rgb(0xc8a8ff), 15, Bold);
}

const Colour Met = Rgb(0xa9dd93);

/** The story on the left; what has been taken on, and the board with what could be, on the right. */
void QuestScreen(Hall& A)
{
	const Loot::Progress& C = *A.Game.Career;
	const float M = A.M;
	const Loot::Thing* Hovered = nullptr;
	Loot::Thing Looked;
	int Told = -1;
	A.Window(150, 140, 1620, 820);

	// The story.
	const int Chapters = Loot::ChapterCount();
	const bool bOver_ = C.Chapter >= Chapters;
	A.Say(190, 192, "The Fall of Hollowmoor", Gold, 32, Title);
	A.Say(190, 228, bOver_ ? "All " + std::to_string(Chapters) + " chapters done" : "Chapter " + std::to_string(C.Chapter + 1) + " of " + std::to_string(Chapters), Dim, 17);
	Plate(A, 184, 252, 456, 480);
	if (bOver_)
	{
		A.P.Wrapped(Title, 27 * M, A.OX + 210 * M, A.OY + 296 * M, 404 * M, "The gates stand open", Ink);
		A.P.Wrapped(Body, 18 * M, A.OX + 210 * M, A.OY + 350 * M, 404 * M, "Carts come up the road again. But something keeps walking those halls at night in the old livery, and the board never stays empty for long.", Dim);
	}
	else
	{
		const Loot::ChapterDef& D = Loot::Chapter(C.Chapter);
		const int Have = Loot::Standing(C, nullptr, Loot::TheStory);
		const bool bDone = C.ChapterDone(), bCan = C.CanClaim(Loot::TheStory);
		A.P.Wrapped(Title, 27 * M, A.OX + 210 * M, A.OY + 292 * M, 404 * M, D.Title, Ink);
		A.P.Wrapped(Body, 18 * M, A.OX + 210 * M, A.OY + 336 * M, 404 * M, D.Text, Dim);
		A.P.Wrapped(Bold, 18 * M, A.OX + 210 * M, A.OY + 484 * M, 404 * M, Loot::TaskOf(D.Task), Ink);
		const Rect4 B = A.At(210, 532, 404, 26);
		A.P.Bar(B.X, B.Y, B.W, B.H, static_cast<float>(Have) / static_cast<float>(D.Task.Need), bDone ? Rgb(0x49a83c) : Rgb(0xb8862c), M * 0.8f, Loot::StandingText(D.Task, Have), 15 * M);
		PrizeRow(A, 210, 578, C.PrizeFor(Loot::TheStory), Hovered, Looked);
		if (A.Button(Screen::IdClaimStory, A.At(210, 664, 404, 48), !bDone ? "Not done yet" : bCan ? "Claim" : "No room for the reward", bCan, bCan, 20)) A.Do.ClaimQuest = Loot::TheStory;
	}

	// The name he has made.
	const int Rank = C.Rank();
	Plate(A, 184, 748, 456, 180);
	A.Say(210, 782, Loot::RankName(Rank), Gold, 25, Title);
	A.Say(614, 784, "Renown " + std::to_string(C.Renown), Ink, 16, Bold, AlignRight);
	const bool bTop = Rank + 1 >= Loot::RankCount;
	const int From = Loot::RankStart(Rank), To = bTop ? From : Loot::RankStart(Rank + 1);
	const Rect4 Bar_ = A.At(210, 804, 404, 20);
	A.P.Bar(Bar_.X, Bar_.Y, Bar_.W, Bar_.H, bTop ? 1.f : static_cast<float>(C.Renown - From) / static_cast<float>(To - From), Rgb(0x9a6ae0), M * 0.7f);
	A.P.Wrapped(Body, 15 * M, A.OX + 210 * M, A.OY + 850 * M, 404 * M, Rank == 0 ? "Each star is a point of renown. At " + std::to_string(To) + " the board trusts you with the hardest bounties, and pays more." : "Bounties pay " + std::to_string(Rank * 10) + "% more" + (bTop ? ". Nobody has a greater name." : ", and another 10% at " + std::to_string(To) + "."), Dim);

	// What he has taken on.
	A.Say(672, 192, "Taken on", Gold, 27, Title);
	A.Say(1740, 194, std::to_string(C.Taken.size()) + " / " + std::to_string(Loot::MostTaken) + "   These only count once you get out alive.", Dim, 16, Body, AlignRight);
	for (int i = 0; i < Loot::MostTaken; ++i)
	{
		const float X = 668 + i * 360.f;
		Plate(A, X, 216, 348, 330);
		if (i >= static_cast<int>(C.Taken.size())) { A.Say(X + 174, 380, "Take a bounty from the board", Dim, 16, Body, AlignCentre); continue; }
		const Loot::Quest& Q = C.Taken[static_cast<size_t>(i)];
		const bool bCan = C.CanClaim(i);
		A.P.Wrapped(Title, 21 * M, A.OX + (X + 20) * M, A.OY + 246 * M, 228 * M, Loot::TitleOf(Q), Ink);
		Stars(A, X + 256, 234, Q.Stars);
		A.P.Wrapped(Body, 17 * M, A.OX + (X + 20) * M, A.OY + 304 * M, 308 * M, Loot::TaskOf(Q), Ink);
		const int Have = Loot::Standing(C, nullptr, i);
		const Rect4 B = A.At(X + 20, 376, 308, 24);
		A.P.Bar(B.X, B.Y, B.W, B.H, static_cast<float>(Have) / static_cast<float>(Q.Need), Q.IsDone() ? Rgb(0x49a83c) : Rgb(0xb8862c), M * 0.8f, Loot::StandingText(Q, Have), 14 * M);
		PrizeRow(A, X + 20, 412, C.PrizeFor(i), Hovered, Looked);
		if (Q.IsDone()) { if (A.Button(Screen::IdClaimQuest + i, A.At(X + 20, 488, 308, 42), bCan ? "Claim" : "No room for the reward", bCan, bCan, 18)) A.Do.ClaimQuest = i; }
		else if (A.Button(Screen::IdDropQuest + i, A.At(X + 20, 488, 308, 42), "Give up", false, true, 16)) A.Do.DropQuest = i;
	}

	// The board.
	A.Say(672, 580, "On the board", Gold, 27, Title);
	A.Say(1740, 582, "New ones go up after every run.", Dim, 16, Body, AlignRight);
	const bool bFree = static_cast<int>(C.Taken.size()) < Loot::MostTaken;
	for (int i = 0; i < static_cast<int>(C.Offers.size()) && i < Loot::BoardSize; ++i)
	{
		const float X = 668 + i * 269.f;
		const Loot::Quest& Q = C.Offers[static_cast<size_t>(i)];
		Plate(A, X, 604, 261, 330);
		Stars(A, X + 16, 616, Q.Stars);
		A.P.Wrapped(Title, 20 * M, A.OX + (X + 18) * M, A.OY + 658 * M, 228 * M, Loot::TitleOf(Q), Ink);
		A.P.Wrapped(Body, 15 * M, A.OX + (X + 18) * M, A.OY + 712 * M, 228 * M, Loot::TaskOf(Q), Ink);
		if (A.Under(A.At(X, 604, 261, 180))) { Told = i; }
		PrizeRow(A, X + 18, 800, Loot::PrizeOf(Q, Rank), Hovered, Looked);
		if (A.Button(Screen::IdTakeQuest + i, A.At(X + 18, 878, 225, 42), bFree ? "Take it" : "You have three", false, bFree, 17)) A.Do.TakeQuest = i;
	}
	// Who wants it done, for the one under the pointer.
	if (Told >= 0 && Told < static_cast<int>(C.Offers.size()))
	{
		const std::string Why = Loot::TextOf(C.Offers[static_cast<size_t>(Told)]);
		const float Wide = 320 * M, High = A.P.Wrapped(Body, 16 * M, 0, 0, Wide - 32 * M, Why, Ink, false) + 26 * M;
		const Rect4 R = A.At(668 + Told * 269.f, 604, 261, 0);
		const float X = Limit(R.X + R.W / 2 - Wide / 2, 0, A.Now.Width - Wide), Y = R.Y - High - 6 * M;
		A.P.Frame(SprPlate, X, Y, Wide, High, 16, M * 0.8f);
		A.P.Wrapped(Body, 16 * M, X + 16 * M, Y + 22 * M, Wide - 32 * M, Why, Ink);
	}
	if (Hovered)
	{
		const int Place = Hovered->IsGear() ? C.PlaceFor(Loot::HeroWarrior, *Hovered) : -1;
		Tip(A.P, A.Now.X, A.Now.Y, A.Now.Width, A.Now.Height, *Hovered, Place >= 0 && C.Worn[Loot::HeroWarrior][Place].IsSet() ? &C.Worn[Loot::HeroWarrior][Place] : nullptr, M, nullptr);
	}
}

/** During a run, down the right: what he is after and how far along it is. */
void QuestTracker(Painter& P, const Loot::Progress& C, const Loot::Run& Delve, float Right, float Y, float S)
{
	const float Wide = 330 * S;
	float At = Y;
	const auto One = [&](const std::string& Name, const std::string& Task, const std::string& Count, bool bMet, const char* When)
	{
		P.Text(Bold, 17 * S, Right, At, Name, bMet ? Met : Gold, AlignRight);
		At += 20 * S;
		// Long ones over two lines, each against the edge of the screen.
		std::string Left = bMet ? When : Task + ":  " + Count;
		while (!Left.empty())
		{
			size_t Cut = Left.size();
			while (Painter::Width(Body, 15 * S, Left.substr(0, Cut)) > Wide) { const size_t Gap = Left.rfind(' ', Cut - 1); if (Gap == std::string::npos || Gap == 0) break; Cut = Gap; }
			P.Text(Body, 15 * S, Right, At, Left.substr(0, Cut), bMet ? Met : Ink, AlignRight);
			Left = Cut < Left.size() ? Left.substr(Cut + 1) : std::string();
			At += 18 * S;
		}
		At += 10 * S;
	};
	if (C.Chapter < Loot::ChapterCount())
	{
		const Loot::ChapterDef& D = Loot::Chapter(C.Chapter);
		One(D.Title, Loot::TaskOf(D.Task), Loot::StandingText(D.Task, Loot::Standing(C, &Delve, Loot::TheStory)), C.ChapterDone(), "Done. Claim it in the armory");
	}
	for (int i = 0; i < static_cast<int>(C.Taken.size()); ++i)
	{
		const Loot::Quest& Q = C.Taken[static_cast<size_t>(i)];
		const int Have = Loot::Standing(C, &Delve, i);
		One(Loot::TitleOf(Q), Loot::TaskOf(Q), Loot::StandingText(Q, Have), Have >= Q.Need, Q.IsDone() ? "Done. Claim it in the armory" : "Met. Get out alive");
	}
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
	int Owed = C.CanClaim(Loot::TheStory);
	for (int i = 0; i < static_cast<int>(C.Taken.size()); ++i) Owed += C.CanClaim(i);
	const std::string Tabs[5] = {"Gear", "Talents", C.Stashed() ? "Stash" : "Bag", "Workshop", Owed ? "Quests (" + std::to_string(Owed) + ")" : "Quests"};
	for (int i = 0; i < 5; ++i)
		if (A.Button(Screen::IdPane + i, A.At(512 + i * 180.f, 74, 170, 44), Tabs[i], A.S.Pane == i + 1, true, 19)) { A.S.Pane = A.S.Pane == i + 1 ? 0 : i + 1; A.S.Page = 0; A.S.Filter = -1; A.S.Picked = -1; A.S.Piece = NoPiece; }

	if (A.S.Pane == PaneGear) GearScreen(A);
	else if (A.S.Pane == PaneTalents) TalentScreen(A);
	else if (A.S.Pane == PaneStash) StashScreen(A);
	else if (A.S.Pane == PaneWorkshop) WorkshopScreen(A);
	else if (A.S.Pane == PaneQuests) QuestScreen(A);

	// With dummies to fight, the action buttons take the middle and the way out moves aside.
	const bool bCan = Loot::CanGoOut(C.Hero), bAside = A.Game.bTraining && A.S.Pane == 0;
	if (A.Button(Screen::IdSetOut, bAside ? A.At(1620, 928, 270, 62) : A.At(780, 988, 360, 66), "Set out", bCan, bCan, 28)) A.Do.bSetOut = true;
	if (!bCan) A.Say(960, bAside ? 140.f : 972.f, std::string("The ") + Loot::Class(C.Hero).Name + " cannot go out yet. Pick the warrior to set out.", Dim, 16, Body, AlignCentre);
	else if (A.S.Pane == 0 && !bAside) A.Say(960, 968, "Walk about, or choose a tab above.", Dim, 16, Body, AlignCentre);

	// Turning the hero with the mouse, on the gear screen.
	if (A.S.Pane == PaneGear)
	{
		if (A.bLeft && !A.bOver && A.Under(A.At(690, 140, 540, 820))) { A.S.bTurning = true; A.S.LastX = A.Now.X; A.bLeft = false; }
		if (A.S.bTurning) { A.Do.Turn = (A.Now.X - A.S.LastX) / std::max(1.f, A.Now.Width) * 7.f; A.S.LastX = A.Now.X; }
	}
}
