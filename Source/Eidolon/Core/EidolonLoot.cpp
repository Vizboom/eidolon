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
	/** Three treasures for each tier of levels, commonest first, then materials, a trophy for each boss in the order of Boss(), dust, gems and potions. */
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
		{"Heart of the Curdle", EKind::Trophy, 3000, PicTrophy},
		{"Arcane Dust", EKind::Material, 200, PicDust},
		{"Ruby", EKind::Gem, 3000, PicRuby}, {"Sapphire", EKind::Gem, 3000, PicSapphire}, {"Emerald", EKind::Gem, 3000, PicEmerald}, {"Topaz", EKind::Gem, 3000, PicTopaz},
		{"Draught of Fury", EKind::Potion, 60, PicFury}, {"Stoneskin Brew", EKind::Potion, 60, PicStoneskin}, {"Quicksilver Tonic", EKind::Potion, 60, PicQuicksilver},
		{"Rage Elixir", EKind::Potion, 60, PicRageElixir}, {"Whetstone", EKind::Potion, 40, PicWhetstone}};
	static_assert(sizeof(Items) / sizeof(Items[0]) == FirstPotion + PotionCount, "every item has a place");
	// The trophies by boss, for what stations need.
	enum { Rusk = FirstTrophy, Gristle, Brannoc, Ysolde, Malreth, Mudgett, Grole, Harrow, Vael, Curdle };

	const StationDef Stations[StationCount] = {
		{"Stash", 1, {{Wood, 3}, {Iron, 2}, {0, 0}}, "Keeps what you bring home safe for good."},
		{"Loom", 5, {{Linen, 5}, {Wood, 4}, {0, 0}}, "Sews bigger bags, and weaves cloaks and hats."},
		{"Training Dummies", 5, {{Wood, 6}, {Linen, 2}, {Iron, 1}}, "Something to practise your blows on, with the damage counted."},
		{"Forge", 10, {{Iron, 10}, {Wood, 6}, {Rusk, 1}}, "Makes weapons and armour, and makes them better."},
		{"Cauldron", 15, {{Jelly, 4}, {Iron, 6}, {Gristle, 1}}, "Brews potions to take out with you."},
		{"Enchanting Table", 30, {{Wax, 10}, {Stitching, 6}, {Ysolde, 1}}, "Lays enchantments on weapons and armour."},
		{"Jeweler's Table", 45, {{Iron, 10}, {Wax, 8}, {Malreth, 1}}, "Makes necklaces and trinkets, and sets gems."}};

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
	const char* const Nouns[3][7][3] = {
		{{"Sallet", "Crested Helm", "Horned Helm"}, {"Pendant", "Medallion", ""}, {"Vambraces", "Spiked Vambraces", ""}, {"Gauntlets", "Spiked Gauntlets", ""}, {"Girdle", "Pouched Belt", ""}, {"Legplates", "Banded Legplates", ""}, {"Charm", "Lantern", "Skull"}},
		{{"Circlet", "Crown", "Pointed Hat"}, {"Pendant", "Medallion", ""}, {"Cuffs", "Banded Cuffs", ""}, {"Gloves", "Ringed Gloves", ""}, {"Sash", "Pouched Sash", ""}, {"Tabard", "Long Tabard", ""}, {"Charm", "Lantern", "Skull"}},
		{{"Cap", "Feathered Cap", "Hood"}, {"Pendant", "Medallion", ""}, {"Bracers", "Banded Bracers", ""}, {"Grips", "Studded Grips", ""}, {"Belt", "Pouched Belt", ""}, {"Breeches", "Banded Breeches", ""}, {"Charm", "Lantern", "Skull"}}};
	/** Weapons by what sort (see WeaponsOf), then cloaks and hats. */
	const char* const Arms[3][3] = {{"Longsword", "War Axe", "Mace"}, {"Staff", "Crook", "Orb Staff"}, {"Recurve Bow", "Longbow", "Warbow"}};
	const char* const Garments[2][3] = {{"Cape", "Long Cloak", "Mantle"}, {"Wide Hat", "Feathered Hat", "Pointed Hat"}};
	const int ShapeCounts[SlotKinds] = {3, 2, 2, 2, 2, 2, 3, 3, 3, 3};
	const float Weights[SlotKinds] = {1.2f, 0.8f, 0.8f, 1.f, 0.9f, 1.3f, 0.8f, 1.2f, 0.f, 0.f}, RarityScale[4] = {1.f, 1.25f, 1.55f, 1.9f};

	bool IsItem(int Id) { return Id >= 0 && Id < ItemCount(); }
	bool IsArmour(int Slot) { return Slot >= 0 && Slot < SlotWeapon && !IsJewellery(Slot); }
	float Across(float X, float Y) { return std::sqrt(X * X + Y * Y); }
	/** A stream of numbers that depends only on the piece. */
	Rng StreamOf(const Thing& P) { Rng R; R.State = P.Seed ^ (static_cast<unsigned>(P.Slot + 1) * 2654435761u); return R; }
	int Pick(Rng& R, int Count) { return std::min(Count - 1, static_cast<int>(R.Next() * Count)); }

	std::string Encode(const Thing& T)
	{
		if (!T.IsSet()) return "-";
		if (!T.IsGear()) return "i" + std::to_string(T.Id);
		return "g" + std::to_string(T.Slot) + "." + std::to_string(T.Armour) + "." + std::to_string(T.Rarity) + "." + std::to_string(T.Level) + "." + std::to_string(T.Seed)
			+ "." + std::to_string(T.Plus) + "." + std::to_string(T.Enchant) + "." + std::to_string(T.Gem);
	}
	Thing Decode(const std::string& Text)
	{
		Thing T;
		if (Text.size() < 2) return T;
		if (Text[0] == 'i') { const int Id = std::atoi(Text.c_str() + 1); if (IsItem(Id)) T.Id = Id; return T; }
		if (Text[0] != 'g') return T;
		unsigned long long N[8] = {0, 0, 0, 0, 0, 0, 0, 0};
		const char* At = Text.c_str() + 1;
		for (int i = 0; i < 8; ++i)
		{
			char* End = nullptr;
			N[i] = std::strtoull(At, &End, 10);
			if (End == At || (i < 4 && *End != '.')) return Thing();
			if (i >= 4 && *End != '.') break; // an older piece ends after its seed
			At = End + 1;
		}
		if (N[0] >= SlotKinds || N[1] > 2 || N[2] > 3) return Thing();
		T.Slot = static_cast<int>(N[0]); T.Armour = static_cast<int>(N[1]); T.Rarity = static_cast<int>(N[2]);
		T.Level = static_cast<int>(std::max<unsigned long long>(1, std::min<unsigned long long>(MaxLevel, N[3])));
		T.Seed = static_cast<unsigned>(N[4]);
		T.Plus = static_cast<int>(std::min<unsigned long long>(MostPlus, N[5]));
		T.Enchant = N[6] < EnchantCount && Takes(T.Slot, static_cast<int>(N[6])) ? static_cast<int>(N[6]) : 0;
		T.Gem = N[7] <= GemCount && !IsCosmetic(T.Slot) ? static_cast<int>(N[7]) : 0;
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
const char* PotionText(int Potion)
{
	static const char* const Text[PotionCount] = {"20% more damage for 20 seconds.", "20% less damage taken for 20 seconds.", "25% quicker swings for 20 seconds.",
		"50 rage at once.", "8% more critical blows for 5 minutes."};
	return Potion >= 0 && Potion < PotionCount ? Text[Potion] : "";
}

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

int WeaponsOf(int Hero)
{
	if (Hero == HeroPriest || Hero == HeroMage || Hero == HeroDruid) return 1;
	return Hero == HeroRanger ? 2 : 0;
}

ESlot SlotOf(int Worn)
{
	if (Worn >= WornWeapon) return static_cast<ESlot>(SlotWeapon + std::min<int>(Worn, WornHat) - WornWeapon);
	return Worn >= WornTrinket ? SlotTrinket : static_cast<ESlot>(std::max(0, Worn));
}
EWorn PlaceOf(int Slot)
{
	if (Slot >= SlotWeapon) return static_cast<EWorn>(WornWeapon + std::min<int>(Slot, SlotHat) - SlotWeapon);
	return Slot >= SlotTrinket ? WornTrinket : static_cast<EWorn>(std::max(0, Slot));
}
const char* WornName(int Worn)
{
	static const char* const Names[WornCount] = {"Helm", "Neck", "Wrist", "Hands", "Belt", "Pants", "Trinket 1", "Trinket 2", "Weapon", "Cloak", "Hat"};
	return Worn >= 0 && Worn < WornCount ? Names[Worn] : "";
}
bool IsJewellery(int Slot) { return Slot == SlotNeck || Slot == SlotTrinket; }
bool IsCosmetic(int Slot) { return Slot == SlotCloak || Slot == SlotHat; }
int Shapes(int Slot) { return Slot >= 0 && Slot < SlotKinds ? ShapeCounts[Slot] : 1; }
const char* ShapeName(int Slot, int Shape)
{
	return IsCosmetic(Slot) && Shape >= 0 && Shape < 3 ? Garments[Slot - SlotCloak][Shape] : "";
}
const char* EnchantName(int Which)
{
	static const char* const Names[EnchantCount] = {"None", "Keen", "Swift", "Mighty", "Stalwart", "Warded"};
	return Names[std::max(0, std::min<int>(EnchantCount - 1, Which))];
}
bool Takes(int Slot, int Which)
{
	if (Slot == SlotWeapon) return Which == Keen || Which == Swift || Which == Mighty;
	return IsArmour(Slot) && (Which == Stalwart || Which == Warded);
}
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
	if (!Piece.IsGear() || IsCosmetic(Piece.Slot)) return S;
	Rng R = StreamOf(Piece);
	const float B = Weights[Piece.Slot] * RarityScale[Piece.Rarity], Tough = R.Next() * 0.8f, Luck = 0.85f + R.Next() * 0.35f;
	// A weapon is all in the hitting.
	if (Piece.Slot == SlotWeapon) S.Power = std::max(1.f, std::floor((4.f + 0.35f * Piece.Level) * B * Luck + 0.5f));
	else
	{
		S.Health = std::max(1.f, std::floor((10.f + 1.f * Piece.Level) * B * (0.55f + 1.15f * Tough) * Luck + 0.5f));
		S.Power = std::max(1.f, std::floor((0.9f + 0.08f * Piece.Level) * B * (1.3f - 0.75f * Tough) * Luck + 0.5f));
	}
	// Better pieces carry a chance of critical blows or quicker swings, and the best carry both.
	const bool bCritFirst = R.Next() < 0.5f;
	const int Extra = Piece.Rarity == Common ? 0 : Piece.Rarity == Epic ? 2 : 1;
	const float Bonus = std::floor(12.f * B * Luck + 0.5f) / 1000.f;
	for (int i = 0; i < Extra; ++i) ((i == 0) == bCritFirst ? S.Crit : S.Haste) = Bonus;
	const float ByArmour = Piece.Armour == static_cast<int>(EArmour::Plate) ? 0.004f : Piece.Armour == static_cast<int>(EArmour::Leather) ? 0.0025f : 0.0015f;
	if (IsArmour(Piece.Slot)) S.Armour = std::floor(ByArmour * B * 1000.f + 0.5f) / 1000.f;
	// Each step of raising adds 8% to all of it.
	const float Raised = 1.f + 0.08f * Piece.Plus;
	const auto Whole = [Raised](float V) { return std::floor(V * Raised + 0.5f); };
	const auto Share = [Raised](float V) { return std::floor(V * Raised * 1000.f + 0.5f) / 1000.f; };
	S.Health = Whole(S.Health); S.Power = Whole(S.Power); S.Crit = Share(S.Crit); S.Haste = Share(S.Haste); S.Armour = Share(S.Armour);
	const float L = static_cast<float>(Piece.Level);
	if (Piece.Enchant == Keen) S.Crit += 0.03f;
	if (Piece.Enchant == Swift) S.Haste += 0.03f;
	if (Piece.Enchant == Mighty) S.Power += std::floor(4.f + 0.3f * L);
	if (Piece.Enchant == Stalwart) S.Health += std::floor(20.f + 2.f * L);
	if (Piece.Enchant == Warded) S.Armour += 0.012f;
	if (Piece.Gem == 1) S.Power += std::floor(3.f + 0.2f * L);
	if (Piece.Gem == 2) S.Health += std::floor(15.f + 1.5f * L);
	if (Piece.Gem == 3) S.Haste += 0.02f;
	if (Piece.Gem == 4) S.Crit += 0.02f;
	return S;
}

namespace
{
	/** Which word a piece is called by, and from which list: 0 metals, 1 hides, 2 dyes. R is left where the rest of the name comes from. */
	int WordOf(const Thing& Piece, Rng& R, int& List)
	{
		R = StreamOf(Piece);
		R.State ^= 0x51ed27u;
		// Metal for blades, plate and jewellery; wood for staves and bows; dyes for cloth, cloaks and hats.
		if (Piece.Slot == SlotWeapon) List = Piece.Armour == 0 ? 0 : 1;
		else if (IsCosmetic(Piece.Slot)) List = 2;
		else List = IsJewellery(Piece.Slot) || Piece.Armour == static_cast<int>(EArmour::Plate) ? 0 : Piece.Armour == static_cast<int>(EArmour::Leather) ? 1 : 2;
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
	// A set stone shows as what it is.
	static const float Set[GemCount][3] = {{0.75f, 0.06f, 0.1f}, {0.1f, 0.3f, 0.85f}, {0.08f, 0.65f, 0.25f}, {0.95f, 0.65f, 0.1f}};
	if (Piece.Gem >= 1 && Piece.Gem <= GemCount) for (int i = 0; i < 3; ++i) P.Gem[i] = Set[Piece.Gem - 1][i];
	return P;
}

bool IsMetal(const Thing& Piece)
{
	Rng R;
	int List = 1;
	if (Piece.IsGear()) WordOf(Piece, R, List);
	return List == 0;
}

std::string NameOf(const Thing& Piece)
{
	if (!Piece.IsGear()) return Item(Piece.Id).Name;
	Rng R;
	int List = 0;
	const int Picked = WordOf(Piece, R, List);
	const std::string Word = (List == 0 ? Metals : List == 1 ? Hides : Dyes)[Picked];
	const int Shape = ShapeOf(Piece);
	const char* const Noun = Piece.Slot == SlotWeapon ? Arms[Piece.Armour][Shape] : IsCosmetic(Piece.Slot) ? Garments[Piece.Slot - SlotCloak][Shape] : Nouns[Piece.Armour][Piece.Slot][Shape];
	const std::string Name = Word + " " + Noun + " of " + Of[Pick(R, static_cast<int>(sizeof(Of) / sizeof(Of[0])))];
	return Piece.Plus > 0 ? Name + " +" + std::to_string(Piece.Plus) : Name;
}

long long ValueOf(const Thing& Piece)
{
	if (!Piece.IsGear()) return Item(Piece.Id).Value;
	const long long Base[4] = {50, 300, 2500, 20000};
	return (Base[Piece.Rarity] + Piece.Level * 4LL * (Piece.Rarity + 1)) * (4 + Piece.Plus) / 4;
}

bool CanWear(int Hero, const Thing& Piece, int Worn)
{
	if (Hero < 0 || Hero >= HeroCount || Worn < 0 || Worn >= WornCount || !Piece.IsGear() || SlotOf(Worn) != Piece.Slot) return false;
	if (IsJewellery(Piece.Slot) || IsCosmetic(Piece.Slot)) return true;
	return Piece.Armour == (Piece.Slot == SlotWeapon ? WeaponsOf(Hero) : static_cast<int>(ArmourOf(Hero)));
}

Thing RollGear(int Level, Rng& Random)
{
	Thing T;
	T.Slot = Pick(Random, SlotCloak);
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

const StationDef& Station(int Index) { return Stations[std::max(0, std::min<int>(StationCount - 1, Index))]; }

namespace
{
	Work Costing(long long Coins, int A, int Na, int B = 0, int Nb = 0, int C = 0, int Nc = 0)
	{
		Work W;
		W.Coins = Coins;
		W.Needs[0] = Need{A, Na}; W.Needs[1] = Need{B, Nb}; W.Needs[2] = Need{C, Nc};
		return W;
	}
	/** Where a piece of this slot is made and raised. */
	int MakerOf(int Slot)
	{
		if (IsJewellery(Slot)) return StationJeweler;
		return Slot >= 0 && Slot < SlotCloak ? StationForge : -1;
	}
}

int Progress::Capacity() const { return (Level < ExtraFrom ? BaseSlots[Tier(Level)] : BaseSlots[2] + Bought) + BagAdds * Bags; }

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
	Xp += std::max(0, Amount);
	while (Level < MaxLevel && Xp >= XpToNext(Level)) { Xp -= XpToNext(Level); ++Level; ++Levels; }
	if (Level >= MaxLevel) Xp = 0;
	return Levels;
}

int Progress::GearStored() const
{
	int N = 0;
	for (const Thing& T : Stash) N += T.IsGear();
	return N;
}
bool Progress::RoomFor(const Thing& Piece) const
{
	if (!Stashed()) return static_cast<int>(Stash.size()) < Capacity();
	return !Piece.IsGear() || GearStored() < StashRoom;
}
int Progress::Count(int Wanted) const
{
	int N = 0;
	for (const Thing& T : Stash) N += !T.IsGear() && T.Id == Wanted;
	return N;
}

bool Progress::Sell(int Index)
{
	if (Index < 0 || Index >= static_cast<int>(Stash.size())) return false;
	Bank += ValueOf(Stash[static_cast<size_t>(Index)]);
	Stash.erase(Stash.begin() + Index);
	return true;
}

int Progress::PlaceFor(int Who, const Thing& Of_) const
{
	if (!Of_.IsGear() || Who < 0 || Who >= HeroCount) return -1;
	int Place = Of_.Slot < SlotTrinket ? Of_.Slot : Of_.Slot == SlotTrinket ? static_cast<int>(WornTrinket) : WornWeapon + Of_.Slot - SlotWeapon;
	if (Of_.Slot == SlotTrinket && Worn[Who][WornTrinket].IsSet() && !Worn[Who][WornTrinket2].IsSet()) Place = WornTrinket2;
	return CanWear(Who, Of_, Place) ? Place : -1;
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
	if (Who < 0 || Who >= HeroCount || Place < 0 || Place >= WornCount || !Worn[Who][Place].IsSet() || !RoomFor(Worn[Who][Place])) return false;
	Stash.push_back(Worn[Who][Place]);
	Worn[Who][Place] = Thing();
	return true;
}

Thing* Progress::Piece(int Ref)
{
	Thing* Found = nullptr;
	if (Ref >= 0 && Ref < static_cast<int>(Stash.size())) Found = &Stash[static_cast<size_t>(Ref)];
	else if (Ref < 0 && -1 - Ref < WornCount) Found = &Worn[Hero][-1 - Ref];
	return Found && Found->IsGear() ? Found : nullptr;
}
const Thing* Progress::Piece(int Ref) const { return const_cast<Progress*>(this)->Piece(Ref); }

bool Progress::CanPay(const Work& Cost) const
{
	if (Bank < Cost.Coins) return false;
	for (const Need& N : Cost.Needs) if (N.Count > 0 && Count(N.Item) < N.Count) return false;
	return true;
}

void Progress::Pay(const Work& Cost)
{
	Bank -= Cost.Coins;
	for (const Need& N : Cost.Needs)
	{
		int Left = N.Count;
		for (size_t i = Stash.size(); Left > 0 && i-- > 0;)
			if (!Stash[i].IsGear() && Stash[i].Id == N.Item) { Stash.erase(Stash.begin() + static_cast<std::ptrdiff_t>(i)); --Left; }
	}
}

bool Progress::CanUnlock(int Which) const
{
	if (Which < 0 || Which >= StationCount || Built[Which] || Level < Stations[Which].Level) return false;
	for (const Need& N : Stations[Which].Needs) if (N.Count > 0 && Count(N.Item) < N.Count) return false;
	return true;
}

bool Progress::Unlock(int Which)
{
	if (!CanUnlock(Which)) return false;
	Work Cost;
	for (int i = 0; i < 3; ++i) Cost.Needs[i] = Stations[Which].Needs[i];
	Pay(Cost);
	Built[Which] = true;
	return true;
}

Work Progress::MakeCost(int Slot) const
{
	const long long Price[4] = {200, 1000, 6000, 20000};
	const long long Coins = Price[Tier(Level)];
	if (IsJewellery(Slot)) return Costing(Coins, Wax, 4, Iron, 3);
	if (Slot == SlotWeapon) return WeaponsOf(Hero) == 0 ? Costing(Coins, Iron, 5, Wood, 2) : Costing(Coins, Wood, 5, Iron, 2);
	if (ArmourOf(Hero) == EArmour::Cloth) return Costing(Coins, Linen, 5, Wax, 1);
	if (ArmourOf(Hero) == EArmour::Leather) return Costing(Coins, Linen, 3, Stitching, 2);
	return Costing(Coins, Iron, 5, Linen, 1);
}

bool Progress::CanMake(int Slot) const
{
	const int Maker = MakerOf(Slot);
	Thing Any;
	Any.Slot = Slot;
	return Maker >= 0 && Built[Maker] && RoomFor(Any) && CanPay(MakeCost(Slot));
}

bool Progress::Make(int Slot, Rng& Random)
{
	if (!CanMake(Slot)) return false;
	const Work Cost = MakeCost(Slot);
	Thing T;
	T.Slot = Slot;
	T.Armour = IsJewellery(Slot) ? 0 : Slot == SlotWeapon ? WeaponsOf(Hero) : static_cast<int>(ArmourOf(Hero));
	// Better than the run of what is found: uncommon, then rare, and now and then epic from 45.
	T.Rarity = Level < 30 ? Uncommon : Level < ExtraFrom || Random.Next() < 0.75f ? Rare : Epic;
	T.Level = Level;
	T.Seed = static_cast<unsigned>(Random.Next() * 65536.f) * 65536u + static_cast<unsigned>(Random.Next() * 65536.f);
	Pay(Cost);
	Stash.push_back(T);
	return true;
}

Work Progress::RaiseCost(const Thing& Of_) const
{
	const int Step = Of_.Plus + 1;
	const long long Coins = 150LL * Step * Step * (1 + Of_.Rarity);
	if (IsJewellery(Of_.Slot)) return Costing(Coins, Wax, Step + 1);
	if (Of_.Slot == SlotWeapon) return Costing(Coins, Of_.Armour == 0 ? static_cast<int>(Iron) : static_cast<int>(Wood), Step + 1);
	return Costing(Coins, Of_.Armour == static_cast<int>(EArmour::Plate) ? static_cast<int>(Iron) : static_cast<int>(Linen), Step + 1);
}

bool Progress::CanRaise(int Ref) const
{
	const Thing* Found = Piece(Ref);
	if (!Found || Found->Plus >= MostPlus) return false;
	const int Maker = MakerOf(Found->Slot);
	return Maker >= 0 && Built[Maker] && CanPay(RaiseCost(*Found));
}

bool Progress::Raise(int Ref)
{
	if (!CanRaise(Ref)) return false;
	const Work Cost = RaiseCost(*Piece(Ref));
	++Piece(Ref)->Plus; // before paying, which moves what is stored about
	Pay(Cost);
	return true;
}

Work Progress::EnchantCost() const { return Costing(2000, Dust, 3, Wax, 2); }

bool Progress::CanEnchant(int Ref, int Which) const
{
	const Thing* Found = Piece(Ref);
	return Built[StationEnchant] && Found && Found->Enchant != Which && Takes(Found->Slot, Which) && CanPay(EnchantCost());
}

bool Progress::Enchant(int Ref, int Which)
{
	if (!CanEnchant(Ref, Which)) return false;
	Piece(Ref)->Enchant = Which;
	Pay(EnchantCost());
	return true;
}

bool Progress::CanBreak(int Index) const
{
	const Thing* Found = Index >= 0 ? Piece(Index) : nullptr;
	// In a bag, the dust needs the room: the piece leaves one place behind it.
	return Built[StationEnchant] && Found && !IsCosmetic(Found->Slot) && (Stashed() || static_cast<int>(Stash.size()) + Found->Rarity <= Capacity());
}

bool Progress::Break(int Index)
{
	if (!CanBreak(Index)) return false;
	const int Yield = 1 + Stash[static_cast<size_t>(Index)].Rarity;
	Stash.erase(Stash.begin() + Index);
	for (int i = 0; i < Yield; ++i) Stash.push_back(Plain(Dust));
	return true;
}

Work Progress::GemCost() const { return Costing(5000, 0, 0); }

bool Progress::CanSet(int Ref, int GemItem) const
{
	const Thing* Found = Piece(Ref);
	const int Which = GemItem - FirstGem + 1;
	return Built[StationJeweler] && Found && !IsCosmetic(Found->Slot) && Which >= 1 && Which <= GemCount && Found->Gem != Which && Count(GemItem) > 0 && CanPay(GemCost());
}

bool Progress::Set(int Ref, int GemItem)
{
	if (!CanSet(Ref, GemItem)) return false;
	Piece(Ref)->Gem = GemItem - FirstGem + 1;
	Work Cost = GemCost();
	Cost.Needs[0] = Need{GemItem, 1};
	Pay(Cost);
	return true;
}

Work Progress::BagCost() const
{
	switch (Bags)
	{
	case 0: return Costing(100, Linen, 6);
	case 1: return Costing(1000, Linen, 8, Wood, 4);
	case 2: return Costing(5000, Linen, 6, Stitching, 6);
	default: return Costing(20000, Stitching, 8, Jelly, 8);
	}
}
bool Progress::CanSewBag() const { return Built[StationLoom] && Bags < MostBags && CanPay(BagCost()); }
bool Progress::SewBag()
{
	if (!CanSewBag()) return false;
	const Work Cost = BagCost();
	++Bags;
	Pay(Cost);
	return true;
}

Work Progress::WeaveCost() const { return Costing(200, Linen, 3); }
bool Progress::CanWeave() const
{
	Thing Any;
	Any.Slot = SlotCloak;
	return Built[StationLoom] && RoomFor(Any) && CanPay(WeaveCost());
}
bool Progress::Weave(int Slot, int Shape, Rng& Random)
{
	if (!IsCosmetic(Slot) || Shape < 0 || Shape >= Shapes(Slot) || !CanWeave()) return false;
	Thing T;
	T.Slot = Slot;
	T.Rarity = Common;
	T.Level = Level;
	T.Seed = static_cast<unsigned>(Random.Next() * 65536.f) * 65536u + static_cast<unsigned>(Random.Next() * 65536.f);
	T.Seed -= T.Seed % static_cast<unsigned>(Shapes(Slot));
	T.Seed += static_cast<unsigned>(Shape);
	Pay(WeaveCost());
	Stash.push_back(T);
	return true;
}

Work Progress::BrewCost(int Potion) const
{
	const int Second[PotionCount] = {Iron, Stitching, Wax, Linen, Iron};
	if (Potion == PotionWhetstone) return Costing(50, Iron, 2, Wood, 1);
	return Costing(50, Jelly, 1, Second[std::max(0, std::min<int>(PotionCount - 1, Potion))], 1);
}
bool Progress::CanBrew(int Potion) const
{
	if (!Built[StationCauldron] || Potion < 0 || Potion >= PotionCount || !CanPay(BrewCost(Potion))) return false;
	if (Stashed()) return true;
	int Freed = 0;
	for (const Need& N : BrewCost(Potion).Needs) Freed += N.Count;
	return static_cast<int>(Stash.size()) - Freed + Brewed <= Capacity();
}
bool Progress::Brew(int Potion)
{
	if (!CanBrew(Potion)) return false;
	Pay(BrewCost(Potion));
	for (int i = 0; i < Brewed; ++i) Stash.push_back(Plain(FirstPotion + Potion));
	return true;
}

bool Progress::ToggleBelt(int Potion)
{
	if (Potion < 0 || Potion >= PotionCount) return false;
	const int Id = FirstPotion + Potion;
	for (int i = 0; i < BeltSlots; ++i)
		if (Belt[i] == Id)
		{
			for (int j = i; j + 1 < BeltSlots; ++j) Belt[j] = Belt[j + 1];
			Belt[BeltSlots - 1] = -1;
			return true;
		}
	for (int i = 0; i < BeltSlots; ++i) if (Belt[i] < 0) { Belt[i] = Id; return true; }
	for (int j = 0; j + 1 < BeltSlots; ++j) Belt[j] = Belt[j + 1];
	Belt[BeltSlots - 1] = Id;
	return true;
}

std::string Progress::Save() const
{
	std::string Text = "level=" + std::to_string(Level) + ";xp=" + std::to_string(Xp) + ";bank=" + std::to_string(Bank) + ";bought=" + std::to_string(Bought) + ";bags=" + std::to_string(Bags) + ";hero=" + std::to_string(Hero) + ";stash=";
	for (const Thing& T : Stash) Text += Encode(T) + ",";
	Text += ";built=";
	for (const bool B : Built) Text += B ? "1," : "0,";
	Text += ";belt=";
	for (const int B : Belt) Text += std::to_string(B) + ",";
	Text += ";offers=";
	for (const Quest& Q : Offers) Text += Encode(Q) + ",";
	Text += ";taken=";
	for (const Quest& Q : Taken) Text += Encode(Q) + ",";
	Text += ";board=" + std::to_string(Board) + ";renown=" + std::to_string(Renown) + ";chapter=" + std::to_string(Chapter) + ";chapterhave=" + std::to_string(ChapterHave) + ";";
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
	// A save from before there were stations: only those have upgrade ranks in them.
	bool bOld = false;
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
		else if (Name == "ranks") bOld = true;
		else if (Name == "bags") Bags = Within(Number, 0, MostBags);
		else if (Name == "built")
		{
			for (int i = 0; i < StationCount && i < static_cast<int>(List.size()); ++i) Built[i] = List[static_cast<size_t>(i)] == "1";
		}
		else if (Name == "offers" || Name == "taken")
		{
			std::vector<Quest>& To = Name == "taken" ? Taken : Offers;
			To.clear();
			for (const std::string& One : List) { const Quest Q = DecodeQuest(One); if (IsQuest(Q) && static_cast<int>(To.size()) < (Name == "taken" ? MostTaken : BoardSize)) To.push_back(Q); }
		}
		else if (Name == "board") Board = static_cast<unsigned>(std::max(0LL, std::min(4294967295LL, Number)));
		else if (Name == "renown") Renown = Within(Number, 0, 1000000);
		else if (Name == "chapter") Chapter = Within(Number, 0, ChapterCount());
		else if (Name == "chapterhave") ChapterHave = Within(Number, 0, 1000);
		else if (Name == "belt")
		{
			for (int i = 0; i < BeltSlots && i < static_cast<int>(List.size()); ++i)
			{
				const int Id = std::atoi(List[static_cast<size_t>(i)].c_str());
				Belt[i] = !List[static_cast<size_t>(i)].empty() && Id >= FirstPotion && Id < FirstPotion + PotionCount ? Id : -1;
			}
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
	// What such a save had stored was safe, and stays so.
	if (bOld && !Stash.empty()) Built[StationStash] = true;
}

Pile Roll(const Progress& Career, const Foe& Killed, Rng& Random)
{
	// Moderate copper, a little silver, a lot of silver, then a little gold.
	const int Low[4] = {20, 100, 4000, 10000}, High[4] = {60, 400, 8000, 30000};
	const int T = Tier(Career.Level);
	Pile P;
	if (Killed.bBoss || Random.Next() < 0.75f) P.Coins = static_cast<long long>(Low[T] + Random.Next() * (High[T] - Low[T])) * (Killed.bBoss ? 3 : 1);
	const int First = T * 3;
	const int Material = MaterialOf(Killed.Model);
	if (Killed.bBoss)
	{
		if (Killed.Boss >= 0 && Killed.Boss < TrophyCount) P.Items.push_back(Plain(FirstTrophy + Killed.Boss));
		P.Items.push_back(Plain(First + (Random.Next() < 0.6f ? 1 : 2)));
		P.Items.push_back(RollGear(Career.Level, Random));
		if (Random.Next() < 0.35f) P.Items.push_back(RollGear(Career.Level, Random));
		// From 45 the masters carry stones worth setting.
		if (T == 3 && Random.Next() < 0.6f) P.Items.push_back(Plain(FirstGem + static_cast<int>(Random.Next() * GemCount) % GemCount));
		return P;
	}
	if (Material >= 0 && Random.Next() < 0.4f) P.Items.push_back(Plain(Material));
	if (Random.Next() < 0.2f)
	{
		const float Which = Random.Next();
		P.Items.push_back(Plain(First + (Which < 0.6f ? 0 : Which < 0.9f ? 1 : 2)));
	}
	if (Random.Next() < 0.07f) P.Items.push_back(RollGear(Career.Level, Random));
	if (T == 3 && Random.Next() < 0.03f) P.Items.push_back(Plain(FirstGem + static_cast<int>(Random.Next() * GemCount) % GemCount));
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
	if (bAlive) Delve.Time += Dt;
	if (!bAtExit || bFighting || !bAlive || (!Delve.Carrying() && Delve.Kills == 0)) { Delve.Leaving = 0; return EOut::No; }
	Delve.Leaving += Dt;
	if (Delve.Leaving < LeaveTime) return EOut::Leaving;
	Delve.Leaving = 0;
	return EOut::Out;
}

Run SetOut(Progress& Career)
{
	Run Delve;
	// With no stash the bag goes along as it is. It stays in the Progress too, until the run is over, in case the game is shut first.
	if (!Career.Stashed()) { Delve.Bag = Delve.Brought = Career.Stash; return Delve; }
	for (const int Wanted : Career.Belt)
	{
		if (Wanted < 0) continue;
		int Left = OnBelt;
		for (size_t i = Career.Stash.size(); Left > 0 && i-- > 0 && static_cast<int>(Delve.Bag.size()) < Career.Capacity();)
			if (!Career.Stash[i].IsGear() && Career.Stash[i].Id == Wanted)
			{
				Delve.Bag.push_back(Career.Stash[i]);
				Career.Stash.erase(Career.Stash.begin() + static_cast<std::ptrdiff_t>(i));
				--Left;
			}
	}
	Delve.Brought = Delve.Bag;
	return Delve;
}

namespace
{
	/** Which of the bag came along from home: one for each of what was set out with that is still there. */
	std::vector<bool> FromHome(const Run& Delve)
	{
		std::vector<bool> Kept(Delve.Bag.size(), false);
		for (const Thing& Had : Delve.Brought)
			for (size_t i = 0; i < Delve.Bag.size(); ++i)
			{
				const Thing& T = Delve.Bag[i];
				if (Kept[i] || T.IsGear() != Had.IsGear() || (T.IsGear() ? T.Seed != Had.Seed || T.Slot != Had.Slot : T.Id != Had.Id)) continue;
				Kept[i] = true;
				break;
			}
		return Kept;
	}
}

bool Run::Gathered() const
{
	const std::vector<bool> Kept = FromHome(*this);
	return Purse > 0 || std::find(Kept.begin(), Kept.end(), false) != Kept.end();
}

Haul Abandon(Run& Delve)
{
	Haul Gone;
	Gone.Coins = Delve.Purse;
	const std::vector<bool> Kept = FromHome(Delve);
	std::vector<Thing> Stays;
	for (size_t i = 0; i < Delve.Bag.size(); ++i)
		if (Kept[i]) Stays.push_back(Delve.Bag[i]);
		else ++Gone.Items;
	Delve.Bag = Stays;
	Delve.StartOver();
	Delve.Purse = 0;
	Delve.Leaving = 0;
	return Gone;
}

Haul Extract(Run& Delve, Progress& Career)
{
	Haul Out;
	Out.Met = Report(Delve, Career);
	Career.FillBoard();
	Out.Coins = Delve.Purse;
	Career.Bank += Delve.Purse;
	Out.Items = static_cast<int>(Delve.Bag.size());
	if (!Career.Stashed()) Career.Stash = Delve.Bag;
	else for (const Thing& T : Delve.Bag)
	{
		if (!Career.RoomFor(T))
		{
			++Out.Sold;
			Out.SoldFor += ValueOf(T);
			Career.Bank += ValueOf(T);
			continue;
		}
		Career.Stash.push_back(T);
	}
	Delve.Bag.clear();
	Delve.Purse = 0;
	Delve.Leaving = 0;
	return Out;
}

Haul Lose(Run& Delve, Progress& Career)
{
	Haul Gone;
	Career.FillBoard();
	Gone.Coins = Delve.Purse;
	Gone.Items = static_cast<int>(Delve.Bag.size());
	if (!Career.Stashed()) Career.Stash.clear();
	Delve.Bag.clear();
	Delve.Purse = 0;
	Delve.Leaving = 0;
	return Gone;
}

int Carried(const Run& Delve, int Wanted)
{
	int N = 0;
	for (const Thing& T : Delve.Bag) N += !T.IsGear() && T.Id == Wanted;
	return N;
}

bool Use(Run& Delve, int Wanted)
{
	for (size_t i = Delve.Bag.size(); i-- > 0;)
		if (!Delve.Bag[i].IsGear() && Delve.Bag[i].Id == Wanted) { Delve.Bag.erase(Delve.Bag.begin() + static_cast<std::ptrdiff_t>(i)); return true; }
	return false;
}
}
}
