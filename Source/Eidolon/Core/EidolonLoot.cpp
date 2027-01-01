#include "EidolonLoot.h"

#include <algorithm>
#include <cmath>
#include <cstdlib>

namespace Eidolon
{
namespace Loot
{
namespace
{
	/** Three treasures for each tier of levels, commonest first, then the armory's materials, then a trophy for each boss in the order of Boss(). */
	const ItemDef Items[] = {
		{"Pewter Spoon", EKind::Treasure, 40, PicSpoon}, {"Brass Candlestick", EKind::Treasure, 80, PicCandle}, {"Copper Signet", EKind::Treasure, 120, PicRing},
		{"Silver Goblet", EKind::Treasure, 300, PicGoblet}, {"Steward's Medallion", EKind::Treasure, 500, PicMedal}, {"Bound Prayer Book", EKind::Treasure, 800, PicTome},
		{"Silver Candelabrum", EKind::Treasure, 5000, PicCandle}, {"Cut Garnet", EKind::Treasure, 8000, PicGem}, {"Jewelled Goblet", EKind::Treasure, 12000, PicGoblet},
		{"Signet of the Hollow King", EKind::Treasure, 30000, PicRing}, {"Illuminated Grimoire", EKind::Treasure, 50000, PicTome}, {"Heart Ruby", EKind::Treasure, 80000, PicGem},
		{"Bramble Wood", EKind::Material, 20, PicWood}, {"Iron Fittings", EKind::Material, 30, PicIron}, {"Fine Linen", EKind::Material, 30, PicLinen},
		{"Sealing Wax", EKind::Material, 60, PicWax}, {"Warden Stitching", EKind::Material, 80, PicStitching}, {"Slime Jelly", EKind::Material, 60, PicJelly},
		{"Rusk's Gate Key", EKind::Trophy, 2000, PicTrophy}, {"Gristle's Cellar Tap", EKind::Trophy, 2000, PicTrophy}, {"Brannoc's Hunting Horn", EKind::Trophy, 3000, PicTrophy},
		{"Ysolde's Tuning Fork", EKind::Trophy, 3000, PicTrophy}, {"Crown of the Hollow King", EKind::Trophy, 6000, PicTrophy}, {"Mudgett's Shovel Badge", EKind::Trophy, 2000, PicTrophy},
		{"Grole's Great Hook", EKind::Trophy, 3000, PicTrophy}, {"Harrow's Shackle", EKind::Trophy, 4000, PicTrophy}, {"Vael's Grave Bell", EKind::Trophy, 6000, PicTrophy},
		{"Heart of the Curdle", EKind::Trophy, 3000, PicTrophy}};
	static_assert(sizeof(Items) / sizeof(Items[0]) == FirstTrophy + TrophyCount, "every item has a place");
	// The trophies by boss, for the armory's needs.
	enum { Rusk = FirstTrophy, Gristle, Brannoc, Ysolde, Malreth, Mudgett, Grole, Harrow, Vael, Curdle };

	const UpgradeDef Upgrades[UpgradeCount] = {
		{"Weapon Rack", "+3% damage", {200, 2000, PerGold}, {{{Iron, 3}, {Wood, 2}, {0, 0}}, {{Iron, 6}, {Rusk, 1}, {0, 0}}, {{Stitching, 6}, {Brannoc, 1}, {Harrow, 1}}}},
		{"Armour Stand", "+4% health", {200, 2000, PerGold}, {{{Iron, 2}, {Linen, 3}, {0, 0}}, {{Stitching, 4}, {Gristle, 1}, {0, 0}}, {{Stitching, 6}, {Grole, 1}, {Malreth, 1}}}},
		{"Training Dummy", "+10% experience", {100, 1500, 8000}, {{{Wood, 4}, {Linen, 2}, {0, 0}}, {{Wood, 6}, {Brannoc, 1}, {0, 0}}, {{Wood, 10}, {Iron, 8}, {Ysolde, 1}}}},
		{"Stitching Bench", "+2 bag slots", {300, 2500, PerGold}, {{{Linen, 4}, {Wood, 2}, {0, 0}}, {{Linen, 6}, {Jelly, 3}, {0, 0}}, {{Jelly, 6}, {Stitching, 6}, {Mudgett, 1}}}},
		{"Stash Shelves", "+12 places for gear", {100, 1000, 5000}, {{{Wood, 5}, {0, 0}, {0, 0}}, {{Wood, 6}, {Iron, 6}, {0, 0}}, {{Iron, 8}, {Wax, 5}, {0, 0}}}},
		{"Merchant's Scales", "+10% sale prices", {200, 2000, PerGold}, {{{Wax, 3}, {Iron, 1}, {0, 0}}, {{Wax, 5}, {Ysolde, 1}, {0, 0}}, {{Wax, 8}, {Vael, 1}, {0, 0}}}},
		{"Chart Table", "gear found 25% more often", {300, 2500, PerGold}, {{{Wax, 2}, {Linen, 2}, {Wood, 2}}, {{Jelly, 5}, {Curdle, 1}, {0, 0}}, {{Jelly, 8}, {Malreth, 1}, {Vael, 1}}}}};

	const char* const Metals[] = {"Steel", "Blackened", "Bronze", "Brass", "Verdigris", "Rust-Bitten", "Blued", "Coppered", "Pale Iron", "Leaden", "Wine-Dark", "Moss-Flecked"};
	const char* const Hides[] = {"Oxhide", "Buckskin", "Tarred", "Chestnut", "Mossy", "Ashen", "Heather", "Pinewood", "Slate", "Fox-Red", "Sandy", "Bramble"};
	const char* const Dyes[] = {"Crimson", "Rust", "Saffron", "Olive", "Fern", "Teal", "Sky", "Ink-Blue", "Violet", "Plum", "Undyed", "Soot-Grey"};
	const char* const Of[] = {"the Third Watch", "the Lower Garden", "Quiet Halls", "the Lost Key", "Long Service", "the Empty Chair", "Spilled Wine", "the Last Supper",
		"Cold Mornings", "the Kennels", "Borrowed Time", "the Hedge Maze", "Bent Nails", "the Old Stair", "Nine Candles", "the Drowned Bell", "Unpaid Wages", "the Back Door"};
	// One for each word above, in the same order.
	const int MetalPaint[12] = {0x9aa4ae, 0x34343a, 0x8c6232, 0xb8963e, 0x5f8a74, 0x7a4430, 0x44587c, 0xa86a42, 0xc2c6c8, 0x5c5c62, 0x6a2c38, 0x586648};
	const int HidePaint[12] = {0x8a5c36, 0xb08a58, 0x2c241e, 0x6e3c1e, 0x566034, 0x6e6660, 0x76506a, 0x4e5a3c, 0x4c545c, 0x9a4a22, 0xbc9c6a, 0x6a2e34};
	const int DyePaint[12] = {0x9a1c28, 0x9c4a1c, 0xd0992c, 0x6c702c, 0x3c7038, 0x1e6e6c, 0x4c86b8, 0x2a3470, 0x5c3484, 0x6e2a58, 0xc8bc9c, 0x484448};
	/** Edging and stones, by rarity. */
	const int TrimPaint[4] = {0x5a534c, 0xa8a49c, 0xc89a42, 0xeac264}, GemPaint[4] = {0x6a6460, 0x2e8a3c, 0x2a62c8, 0x8a36c0};
	void Split_(int Hex, float* Into) { Into[0] = ((Hex >> 16) & 255) / 255.f; Into[1] = ((Hex >> 8) & 255) / 255.f; Into[2] = (Hex & 255) / 255.f; }
	/** By armour (plate, cloth, leather), slot and shape. */
	const char* const Nouns[3][SlotKinds][3] = {
		{{"Sallet", "Crested Helm", "Horned Helm"}, {"Pendant", "Medallion", ""}, {"Vambraces", "Spiked Vambraces", ""}, {"Gauntlets", "Spiked Gauntlets", ""}, {"Girdle", "Pouched Belt", ""}, {"Legplates", "Banded Legplates", ""}, {"Charm", "Lantern", "Skull"}},
		{{"Circlet", "Crown", "Pointed Hat"}, {"Pendant", "Medallion", ""}, {"Cuffs", "Banded Cuffs", ""}, {"Gloves", "Ringed Gloves", ""}, {"Sash", "Pouched Sash", ""}, {"Tabard", "Long Tabard", ""}, {"Charm", "Lantern", "Skull"}},
		{{"Cap", "Feathered Cap", "Hood"}, {"Pendant", "Medallion", ""}, {"Bracers", "Banded Bracers", ""}, {"Grips", "Studded Grips", ""}, {"Belt", "Pouched Belt", ""}, {"Breeches", "Banded Breeches", ""}, {"Charm", "Lantern", "Skull"}}};
	const int ShapeCounts[SlotKinds] = {3, 2, 2, 2, 2, 2, 3};
	const float Weights[SlotKinds] = {1.2f, 0.8f, 0.8f, 1.f, 0.9f, 1.3f, 0.8f}, RarityScale[4] = {1.f, 1.25f, 1.55f, 1.9f};

	bool IsItem(int Id) { return Id >= 0 && Id < ItemCount(); }
	bool IsJewellery(int Slot) { return Slot == SlotNeck || Slot == SlotTrinket; }
	float Across(float X, float Y) { return std::sqrt(X * X + Y * Y); }
	/** A stream of numbers that depends only on the piece. */
	Rng StreamOf(const Thing& P) { Rng R; R.State = P.Seed ^ (static_cast<unsigned>(P.Slot + 1) * 2654435761u); return R; }
	int Pick(Rng& R, int Count) { return std::min(Count - 1, static_cast<int>(R.Next() * Count)); }

	std::string Encode(const Thing& T)
	{
		if (!T.IsSet()) return "-";
		if (!T.IsGear()) return "i" + std::to_string(T.Id);
		return "g" + std::to_string(T.Slot) + "." + std::to_string(T.Armour) + "." + std::to_string(T.Rarity) + "." + std::to_string(T.Level) + "." + std::to_string(T.Seed);
	}
	Thing Decode(const std::string& Text)
	{
		Thing T;
		if (Text.size() < 2) return T;
		if (Text[0] == 'i') { const int Id = std::atoi(Text.c_str() + 1); if (IsItem(Id)) T.Id = Id; return T; }
		if (Text[0] != 'g') return T;
		unsigned long long N[5] = {0, 0, 0, 0, 0};
		const char* At = Text.c_str() + 1;
		for (int i = 0; i < 5; ++i)
		{
			char* End = nullptr;
			N[i] = std::strtoull(At, &End, 10);
			if (End == At || (i < 4 && *End != '.')) return Thing();
			At = End + 1;
		}
		if (N[0] >= SlotKinds || N[1] > 2 || N[2] > 3) return Thing();
		T.Slot = static_cast<int>(N[0]); T.Armour = static_cast<int>(N[1]); T.Rarity = static_cast<int>(N[2]);
		T.Level = static_cast<int>(std::max<unsigned long long>(1, std::min<unsigned long long>(MaxLevel, N[3])));
		T.Seed = static_cast<unsigned>(N[4]);
		return T;
	}
	std::vector<std::string> Parts(const std::string& Text, char By)
	{
		std::vector<std::string> Out;
		for (size_t From = 0; From <= Text.size();)
		{
			const size_t To = std::min(Text.find(By, From), Text.size());
			Out.push_back(Text.substr(From, To - From));
			From = To + 1;
		}
		return Out;
	}
}

int ItemCount() { return static_cast<int>(sizeof(Items) / sizeof(Items[0])); }
const ItemDef& Item(int Id) { return Items[IsItem(Id) ? Id : 0]; }

int MaterialOf(const std::string& Model)
{
	if (Model == "Gardener" || Model == "Groundskeeper" || Model == "Watchman") return Wood;
	if (Model == "Guard" || Model == "Footman" || Model == "Sergeant") return Iron;
	if (Model == "Housemaid" || Model == "Potboy") return Linen;
	if (Model == "Magister" || Model == "Chaplain") return Wax;
	if (Model == "Hookwarden" || Model == "Bloatwarden" || Model == "Warden") return Stitching;
	if (Model == "Curdle") return Jelly;
	return -1;
}

Coins Split(long long Copper)
{
	const long long C = std::max(0LL, Copper);
	return Coins{C / PerGold, static_cast<int>(C % PerGold / PerSilver), static_cast<int>(C % PerSilver)};
}

std::string Money(long long Copper)
{
	const Coins C = Split(Copper);
	std::string Text;
	const auto Add = [&](long long Count, const char* Unit) { if (Count > 0) Text += (Text.empty() ? "" : " ") + std::to_string(Count) + Unit; };
	Add(C.Gold, "g"); Add(C.Silver, "s"); Add(C.Copper, "c");
	return Text.empty() ? "0c" : Text;
}

int Tier(int Level) { return Level < 15 ? 0 : Level < 30 ? 1 : Level < ExtraFrom ? 2 : 3; }
int XpToNext(int Level) { return 95 + 13 * Level; }
int XpForKill(int Level, bool bBoss) { return static_cast<int>((bBoss ? 150 : 25) * (1 + 0.1f * (Level - 1)) + 0.5f); }

EArmour ArmourOf(int Hero)
{
	if (Hero == HeroPriest || Hero == HeroMage) return EArmour::Cloth;
	return Hero == HeroRanger || Hero == HeroDruid ? EArmour::Leather : EArmour::Plate;
}

ESlot SlotOf(int Worn) { return Worn >= WornTrinket ? SlotTrinket : static_cast<ESlot>(std::max(0, Worn)); }
const char* WornName(int Worn)
{
	static const char* const Names[WornCount] = {"Helm", "Neck", "Wrist", "Hands", "Belt", "Pants", "Trinket 1", "Trinket 2"};
	return Worn >= 0 && Worn < WornCount ? Names[Worn] : "";
}
int Shapes(int Slot) { return Slot >= 0 && Slot < SlotKinds ? ShapeCounts[Slot] : 1; }
const char* RarityName(int Rarity)
{
	static const char* const Names[4] = {"Common", "Uncommon", "Rare", "Epic"};
	return Names[std::max(0, std::min(3, Rarity))];
}

Thing Plain(int Id) { Thing T; T.Id = Id; return T; }
int ShapeOf(const Thing& Piece) { return Piece.IsGear() ? static_cast<int>(Piece.Seed % static_cast<unsigned>(Shapes(Piece.Slot))) : 0; }

GearStats StatsOf(const Thing& Piece)
{
	GearStats S;
	if (!Piece.IsGear()) return S;
	Rng R = StreamOf(Piece);
	const float B = Weights[Piece.Slot] * RarityScale[Piece.Rarity], Tough = R.Next() * 0.8f, Luck = 0.85f + R.Next() * 0.35f;
	S.Health = std::max(1.f, std::floor((10.f + 1.f * Piece.Level) * B * (0.55f + 1.15f * Tough) * Luck + 0.5f));
	S.Power = std::max(1.f, std::floor((0.9f + 0.08f * Piece.Level) * B * (1.3f - 0.75f * Tough) * Luck + 0.5f));
	// Better pieces carry a chance of critical blows or quicker swings, and the best carry both.
	const bool bCritFirst = R.Next() < 0.5f;
	const int Extra = Piece.Rarity == Common ? 0 : Piece.Rarity == Epic ? 2 : 1;
	const float Bonus = std::floor(12.f * B * Luck + 0.5f) / 1000.f;
	for (int i = 0; i < Extra; ++i) ((i == 0) == bCritFirst ? S.Crit : S.Haste) = Bonus;
	const float ByArmour = Piece.Armour == static_cast<int>(EArmour::Plate) ? 0.004f : Piece.Armour == static_cast<int>(EArmour::Leather) ? 0.0025f : 0.0015f;
	if (!IsJewellery(Piece.Slot)) S.Armour = std::floor(ByArmour * B * 1000.f + 0.5f) / 1000.f;
	return S;
}

namespace
{
	/** Which word a piece is called by, and from which list: 0 metals, 1 hides, 2 dyes. R is left where the rest of the name comes from. */
	int WordOf(const Thing& Piece, Rng& R, int& List)
	{
		R = StreamOf(Piece);
		R.State ^= 0x51ed27u;
		List = IsJewellery(Piece.Slot) || Piece.Armour == static_cast<int>(EArmour::Plate) ? 0 : Piece.Armour == static_cast<int>(EArmour::Leather) ? 1 : 2;
		return Pick(R, 12);
	}
}

Paint PaintOf(const Thing& Piece)
{
	Paint P = {{0.5f, 0.5f, 0.5f}, {0.5f, 0.4f, 0.2f}, {0.5f, 0.1f, 0.1f}};
	if (!Piece.IsGear()) return P;
	Rng R;
	int List = 0;
	const int Word = WordOf(Piece, R, List), Rarity = std::max(0, std::min(3, Piece.Rarity));
	Split_((List == 0 ? MetalPaint : List == 1 ? HidePaint : DyePaint)[Word], P.Main);
	Split_(TrimPaint[Rarity], P.Trim);
	Split_(GemPaint[Rarity], P.Gem);
	return P;
}

std::string NameOf(const Thing& Piece)
{
	if (!Piece.IsGear()) return Item(Piece.Id).Name;
	Rng R;
	int List = 0;
	const int Picked = WordOf(Piece, R, List);
	const std::string Word = (List == 0 ? Metals : List == 1 ? Hides : Dyes)[Picked];
	return Word + " " + Nouns[Piece.Armour][Piece.Slot][ShapeOf(Piece)] + " of " + Of[Pick(R, static_cast<int>(sizeof(Of) / sizeof(Of[0])))];
}

long long ValueOf(const Thing& Piece)
{
	if (!Piece.IsGear()) return Item(Piece.Id).Value;
	const long long Base[4] = {50, 300, 2500, 20000};
	return Base[Piece.Rarity] + Piece.Level * 4LL * (Piece.Rarity + 1);
}

bool CanWear(int Hero, const Thing& Piece, int Worn)
{
	if (Hero < 0 || Hero >= HeroCount || Worn < 0 || Worn >= WornCount || !Piece.IsGear() || SlotOf(Worn) != Piece.Slot) return false;
	return IsJewellery(Piece.Slot) || Piece.Armour == static_cast<int>(ArmourOf(Hero));
}

Thing RollGear(int Level, Rng& Random)
{
	Thing T;
	T.Slot = Pick(Random, SlotKinds);
	// Mostly plate, for whoever can go out to find it; the rest is for the others.
	const float Who = Random.Next();
	T.Armour = static_cast<int>(Who < 0.6f ? EArmour::Plate : Who < 0.8f ? EArmour::Cloth : EArmour::Leather);
	// Common, then uncommon, then a few rare, then rare and some epic.
	const int Band = Tier(Level);
	const float Luck = Random.Next();
	T.Rarity = Band == 0 ? Common : Band == 1 ? Uncommon : Band == 2 ? (Luck < 0.85f ? Uncommon : Rare) : (Luck < 0.9f ? Rare : Epic);
	T.Level = std::max(1, std::min(MaxLevel, Level));
	T.Seed = static_cast<unsigned>(Random.Next() * 65536.f) * 65536u + static_cast<unsigned>(Random.Next() * 65536.f);
	return T;
}

const UpgradeDef& Upgrade(int Index) { return Upgrades[std::max(0, std::min<int>(UpgradeCount - 1, Index))]; }

int Progress::Capacity() const { return (Level < ExtraFrom ? BaseSlots[Tier(Level)] : BaseSlots[2] + Bought) + 2 * Ranks[UpSatchel]; }

long long Progress::SlotPrice() const
{
	if (Level < ExtraFrom || Bought >= ExtraSlots) return 0;
	return static_cast<long long>(10 + 5 * Bought) * PerGold;
}

bool Progress::BuySlot()
{
	const long long Cost = SlotPrice();
	if (Cost <= 0 || Bank < Cost) return false;
	Bank -= Cost;
	++Bought;
	return true;
}

int Progress::GainXp(int Amount)
{
	int Levels = 0;
	if (Level >= MaxLevel) return 0;
	Xp += static_cast<int>(std::max(0, Amount) * (1.f + 0.1f * Ranks[UpTraining]) + 0.5f);
	while (Level < MaxLevel && Xp >= XpToNext(Level)) { Xp -= XpToNext(Level); ++Level; ++Levels; }
	if (Level >= MaxLevel) Xp = 0;
	return Levels;
}

int Progress::GearRoom() const { return 24 + 12 * Ranks[UpShelves]; }
int Progress::GearStored() const
{
	int N = 0;
	for (const Thing& T : Stash) N += T.IsGear();
	return N;
}
int Progress::Count(int Wanted) const
{
	int N = 0;
	for (const Thing& T : Stash) N += !T.IsGear() && T.Id == Wanted;
	return N;
}

long long Progress::Price(const Thing& Sold) const { return ValueOf(Sold) * (10 + Ranks[UpScales]) / 10; }

bool Progress::Sell(int Index)
{
	if (Index < 0 || Index >= static_cast<int>(Stash.size())) return false;
	Bank += Price(Stash[static_cast<size_t>(Index)]);
	Stash.erase(Stash.begin() + Index);
	return true;
}

int Progress::PlaceFor(int Who, const Thing& Piece) const
{
	if (!Piece.IsGear() || Who < 0 || Who >= HeroCount) return -1;
	int Place = Piece.Slot;
	if (Piece.Slot == SlotTrinket && Worn[Who][WornTrinket].IsSet() && !Worn[Who][WornTrinket2].IsSet()) Place = WornTrinket2;
	return CanWear(Who, Piece, Place) ? Place : -1;
}

bool Progress::Wear(int Index, int Who, int Place)
{
	if (Index < 0 || Index >= static_cast<int>(Stash.size()) || !CanWear(Who, Stash[static_cast<size_t>(Index)], Place)) return false;
	const Thing Old = Worn[Who][Place];
	Worn[Who][Place] = Stash[static_cast<size_t>(Index)];
	if (Old.IsSet()) Stash[static_cast<size_t>(Index)] = Old;
	else Stash.erase(Stash.begin() + Index);
	return true;
}

bool Progress::TakeOff(int Who, int Place)
{
	if (Who < 0 || Who >= HeroCount || Place < 0 || Place >= WornCount || !Worn[Who][Place].IsSet() || GearStored() >= GearRoom()) return false;
	Stash.push_back(Worn[Who][Place]);
	Worn[Who][Place] = Thing();
	return true;
}

bool Progress::CanBuild(int Which) const
{
	if (Which < 0 || Which >= UpgradeCount || Ranks[Which] >= MaxRank) return false;
	const UpgradeDef& U = Upgrades[Which];
	if (Bank < U.Cost[Ranks[Which]]) return false;
	for (const Need& N : U.Needs[Ranks[Which]]) if (N.Count > 0 && Count(N.Item) < N.Count) return false;
	return true;
}

bool Progress::Build(int Which)
{
	if (!CanBuild(Which)) return false;
	const UpgradeDef& U = Upgrades[Which];
	Bank -= U.Cost[Ranks[Which]];
	for (const Need& N : U.Needs[Ranks[Which]])
	{
		int Left = N.Count;
		for (size_t i = Stash.size(); Left > 0 && i-- > 0;)
			if (!Stash[i].IsGear() && Stash[i].Id == N.Item) { Stash.erase(Stash.begin() + static_cast<std::ptrdiff_t>(i)); --Left; }
	}
	++Ranks[Which];
	return true;
}

std::string Progress::Save() const
{
	std::string Text = "level=" + std::to_string(Level) + ";xp=" + std::to_string(Xp) + ";bank=" + std::to_string(Bank) + ";bought=" + std::to_string(Bought) + ";hero=" + std::to_string(Hero) + ";stash=";
	for (const Thing& T : Stash) Text += Encode(T) + ",";
	Text += ";ranks=";
	for (const int R : Ranks) Text += std::to_string(R) + ",";
	Text += ";";
	for (int H = 0; H < HeroCount; ++H)
	{
		Text += "worn" + std::to_string(H) + "=";
		for (const Thing& T : Worn[H]) Text += Encode(T) + ",";
		Text += ";talents" + std::to_string(H) + "=";
		for (const unsigned char R : Talents[H]) Text += std::to_string(static_cast<int>(R)) + ",";
		Text += ";";
	}
	return Text;
}

void Progress::Load(const std::string& Text)
{
	for (const std::string& Entry : Parts(Text, ';'))
	{
		const size_t Equals = Entry.find('=');
		if (Equals == std::string::npos) continue;
		const std::string Name = Entry.substr(0, Equals), Value = Entry.substr(Equals + 1);
		const long long Number = std::atoll(Value.c_str());
		const auto Within = [](long long V, int Low, int High) { return static_cast<int>(std::max<long long>(Low, std::min<long long>(High, V))); };
		const std::vector<std::string> List = Parts(Value, ',');
		if (Name == "level") Level = Within(Number, 1, MaxLevel);
		else if (Name == "xp") Xp = Within(Number, 0, 1000000);
		else if (Name == "bank") Bank = std::max(0LL, Number);
		else if (Name == "bought") Bought = Within(Number, 0, ExtraSlots);
		else if (Name == "hero") Hero = Within(Number, 0, HeroCount - 1);
		else if (Name == "stash")
		{
			Stash.clear();
			for (const std::string& One : List) { const Thing T = Decode(One); if (T.IsSet() && Stash.size() < 4000) Stash.push_back(T); }
		}
		else if (Name == "ranks")
		{
			for (int i = 0; i < UpgradeCount && i < static_cast<int>(List.size()); ++i) Ranks[i] = Within(std::atoi(List[static_cast<size_t>(i)].c_str()), 0, MaxRank);
		}
		else for (int H = 0; H < HeroCount; ++H)
		{
			if (Name == "worn" + std::to_string(H))
				for (int i = 0; i < WornCount && i < static_cast<int>(List.size()); ++i)
				{
					const Thing T = Decode(List[static_cast<size_t>(i)]);
					Worn[H][i] = CanWear(H, T, i) ? T : Thing();
				}
			else if (Name == "talents" + std::to_string(H))
				for (int i = 0; i < TalentCount && i < static_cast<int>(List.size()); ++i) Talents[H][i] = static_cast<unsigned char>(Within(std::atoi(List[static_cast<size_t>(i)].c_str()), 0, 3));
		}
	}
}

Pile Roll(const Progress& Career, const Foe& Killed, Rng& Random)
{
	// Moderate copper, a little silver, a lot of silver, then a little gold.
	const int Low[4] = {20, 100, 4000, 10000}, High[4] = {60, 400, 8000, 30000};
	const int T = Tier(Career.Level);
	const float Chart = 1.f + 0.25f * Career.Ranks[UpCharts];
	Pile P;
	if (Killed.bBoss || Random.Next() < 0.75f) P.Coins = static_cast<long long>(Low[T] + Random.Next() * (High[T] - Low[T])) * (Killed.bBoss ? 3 : 1);
	const int First = T * 3;
	const int Material = MaterialOf(Killed.Model);
	if (Killed.bBoss)
	{
		if (Killed.Boss >= 0 && Killed.Boss < TrophyCount) P.Items.push_back(Plain(FirstTrophy + Killed.Boss));
		P.Items.push_back(Plain(First + (Random.Next() < 0.6f ? 1 : 2)));
		P.Items.push_back(RollGear(Career.Level, Random));
		if (Random.Next() < 0.35f * Chart) P.Items.push_back(RollGear(Career.Level, Random));
		return P;
	}
	if (Material >= 0 && Random.Next() < 0.4f) P.Items.push_back(Plain(Material));
	if (Random.Next() < 0.2f)
	{
		const float Which = Random.Next();
		P.Items.push_back(Plain(First + (Which < 0.6f ? 0 : Which < 0.9f ? 1 : 2)));
	}
	if (Random.Next() < 0.07f * Chart) P.Items.push_back(RollGear(Career.Level, Random));
	return P;
}

Took Gather(Run& Delve, const Progress& Career, float X, float Y, float Z)
{
	Took Got;
	const size_t Room = static_cast<size_t>(Career.Capacity());
	for (Pile& P : Delve.Piles)
	{
		const bool bWithin = Across(P.X - X, P.Y - Y) <= Reach && std::fabs(P.Z - Z) < 2.f;
		if (P.bPutDown) { if (!bWithin) P.bPutDown = false; continue; }
		if (!bWithin) continue;
		Got.Coins += P.Coins;
		Delve.Purse += P.Coins;
		P.Coins = 0;
		size_t Taken = 0;
		while (Taken < P.Items.size() && Delve.Bag.size() < Room)
		{
			Delve.Bag.push_back(P.Items[Taken]);
			Got.Items.push_back(P.Items[Taken]);
			++Taken;
		}
		P.Items.erase(P.Items.begin(), P.Items.begin() + static_cast<std::ptrdiff_t>(Taken));
		if (!P.Items.empty()) Got.bFull = true;
	}
	Delve.Piles.erase(std::remove_if(Delve.Piles.begin(), Delve.Piles.end(), [](const Pile& P) { return P.Coins == 0 && P.Items.empty(); }), Delve.Piles.end());
	return Got;
}

bool PutDown(Run& Delve, int Index, float X, float Y, float Z)
{
	if (Index < 0 || Index >= static_cast<int>(Delve.Bag.size())) return false;
	Pile P;
	P.X = X; P.Y = Y; P.Z = Z; P.bPutDown = true;
	P.Items.push_back(Delve.Bag[static_cast<size_t>(Index)]);
	Delve.Bag.erase(Delve.Bag.begin() + Index);
	Delve.Piles.push_back(P);
	return true;
}

EOut Leave(Run& Delve, float Dt, bool bAtExit, bool bFighting, bool bAlive)
{
	if (!bAtExit || bFighting || !bAlive || !Delve.Carrying()) { Delve.Leaving = 0; return EOut::No; }
	Delve.Leaving += Dt;
	if (Delve.Leaving < LeaveTime) return EOut::Leaving;
	Delve.Leaving = 0;
	return EOut::Out;
}

Haul Extract(Run& Delve, Progress& Career)
{
	Haul Out;
	Out.Coins = Delve.Purse;
	Career.Bank += Delve.Purse;
	for (const Thing& T : Delve.Bag)
	{
		++Out.Items;
		if (T.IsGear() && Career.GearStored() >= Career.GearRoom())
		{
			++Out.Sold;
			Out.SoldFor += Career.Price(T);
			Career.Bank += Career.Price(T);
			continue;
		}
		Career.Stash.push_back(T);
	}
	Delve.Bag.clear();
	Delve.Purse = 0;
	Delve.Leaving = 0;
	return Out;
}

Haul Lose(Run& Delve)
{
	Haul Gone;
	Gone.Coins = Delve.Purse;
	Gone.Items = static_cast<int>(Delve.Bag.size());
	Delve.Bag.clear();
	Delve.Purse = 0;
	Delve.Leaving = 0;
	return Gone;
}
}
}
