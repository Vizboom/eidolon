// Money, levels, gear, what is found on a run and getting out alive with it, and what is kept between runs:
// the stash, what each hero wears and has learnt, and the armory. No Unreal types, so it can be tested
// anywhere (see Tests). Distances are metres. The game mode tells it what happens and does what it says.
#pragma once

#include "EidolonCore.h"

#include <string>
#include <vector>

namespace Eidolon
{
namespace Loot
{
	/** Money is counted in copper. A hundred copper make a silver, and a hundred silver a gold. */
	constexpr int PerSilver = 100, PerGold = 10000;
	struct Coins { long long Gold; int Silver, Copper; };
	Coins Split(long long Copper);
	/** "2g 40s 15c", leaving out what there is none of. */
	std::string Money(long long Copper);

	constexpr int MaxLevel = 60;
	/** 0 for levels 1 to 14, 1 for 15 to 29, 2 for 30 to 44, 3 from 45. Sets what enemies carry and how big the bag is. */
	int Tier(int Level);
	int XpToNext(int Level);
	int XpForKill(int Level, bool bBoss);

	constexpr int BaseSlots[3] = {12, 18, 24}, ExtraSlots = 12, MostSlots = 42, ExtraFrom = 45;

	// ------------------------------------------------------------------ things

	/** Treasure is for selling. Materials and trophies are what the armory is built from. */
	enum class EKind { Treasure, Material, Trophy };
	struct ItemDef { const char* Name; EKind Kind; long long Value; int Picture; };
	/** Pictures, in the order the interface's atlas has them. */
	enum EPicture { PicSpoon, PicCandle, PicRing, PicGoblet, PicMedal, PicGem, PicTome, PicWood, PicIron, PicLinen, PicWax, PicStitching, PicJelly, PicTrophy, PicCount };
	constexpr int FirstMaterial = 12, MaterialCount = 6, FirstTrophy = 18, TrophyCount = 10;
	enum EMaterial { Wood = FirstMaterial, Iron, Linen, Wax, Stitching, Jelly };
	int ItemCount();
	const ItemDef& Item(int Id);
	/** What an enemy that wears this model is likely to have on him for the armory, or -1. */
	int MaterialOf(const std::string& Model);

	// ------------------------------------------------------------------ gear

	enum EHero { HeroWarrior, HeroPaladin, HeroPriest, HeroMage, HeroRanger, HeroDruid, HeroCount };
	enum class EArmour { Plate, Cloth, Leather };
	EArmour ArmourOf(int Hero);

	enum ESlot { SlotHelm, SlotNeck, SlotWrist, SlotHands, SlotBelt, SlotPants, SlotTrinket, SlotKinds };
	/** The places on a hero: one of each kind, and a second trinket. */
	enum EWorn { WornHelm, WornNeck, WornWrist, WornHands, WornBelt, WornPants, WornTrinket, WornTrinket2, WornCount };
	ESlot SlotOf(int Worn);
	const char* WornName(int Worn);
	/** How many shapes there are of each kind. */
	int Shapes(int Slot);
	enum ERarity { Common, Uncommon, Rare, Epic };
	const char* RarityName(int Rarity);

	/** Something in the bag or the stash: an Item(), by Id, or a piece of gear, which grows entirely from its numbers. */
	struct Thing
	{
		int Id = -1;
		int Slot = -1;
		int Armour = 0, Rarity = 0, Level = 1;
		unsigned Seed = 0;
		bool IsGear() const { return Slot >= 0; }
		bool IsSet() const { return Slot >= 0 || Id >= 0; }
	};
	Thing Plain(int Id);
	struct GearStats { float Health = 0, Power = 0, Crit = 0, Haste = 0, Armour = 0; };
	GearStats StatsOf(const Thing& Piece);
	int ShapeOf(const Thing& Piece);
	/** What a piece is painted: sRGB for its body, its edging and its stones. The body matches the word in its name. */
	struct Paint { float Main[3], Trim[3], Gem[3]; };
	Paint PaintOf(const Thing& Piece);
	std::string NameOf(const Thing& Piece);
	long long ValueOf(const Thing& Piece);
	/** Jewellery fits anyone. The rest has to be of the armour the hero wears. */
	bool CanWear(int Hero, const Thing& Piece, int Worn);
	Thing RollGear(int Level, Rng& Random);

	// ------------------------------------------------------------------ the armory

	enum EUpgrade { UpWeapons, UpArmour, UpTraining, UpSatchel, UpShelves, UpScales, UpCharts, UpgradeCount };
	constexpr int MaxRank = 3;
	struct Need { int Item, Count; };
	struct UpgradeDef { const char* Name; const char* Effect; long long Cost[MaxRank]; Need Needs[MaxRank][3]; };
	const UpgradeDef& Upgrade(int Index);

	/** Talents, over both of a class's branches. */
	constexpr int TalentCount = 16;

	/** What is kept between runs. */
	struct Progress
	{
		int Level = 1, Xp = 0;
		long long Bank = 0;
		/** Slots bought past level 45. */
		int Bought = 0;
		/** Who is being looked at in the armory. */
		int Hero = HeroWarrior;
		std::vector<Thing> Stash;
		Thing Worn[HeroCount][WornCount];
		unsigned char Talents[HeroCount][TalentCount] = {};
		int Ranks[UpgradeCount] = {};

		int Capacity() const;
		/** What the next slot costs, or 0 if none can be bought. */
		long long SlotPrice() const;
		bool BuySlot();
		/** Returns how many levels that made. The training dummy adds to it. */
		int GainXp(int Amount);

		/** Places for gear in the stash, and how many are filled. Other things take no room. */
		int GearRoom() const;
		int GearStored() const;
		int Count(int Item) const;
		/** What a thing sells for here. */
		long long Price(const Thing& Sold) const;
		bool Sell(int Index);
		/** Take a piece from the stash and put it on the hero, putting back what was there. */
		bool Wear(int Index, int Who, int Place);
		bool TakeOff(int Who, int Place);
		/** The place a piece would go: its own, or the emptier of the two trinket places. -1 if he cannot wear it. */
		int PlaceFor(int Who, const Thing& Piece) const;

		bool CanBuild(int Which) const;
		bool Build(int Which);

		std::string Save() const;
		void Load(const std::string& Text);
	};

	// ------------------------------------------------------------------ a run

	/** What lies where an enemy fell, or where something was put down. */
	struct Pile { float X = 0, Y = 0, Z = 0; long long Coins = 0; std::vector<Thing> Items; bool bPutDown = false; };
	/** Who was killed: which boss, or -1, and the model an ordinary one wears. */
	struct Foe { int Boss = -1; bool bBoss = false; std::string Model; };
	/** What he was carrying. */
	Pile Roll(const Progress& Career, const Foe& Killed, Rng& Random);

	/** A run: what is carried and at risk, and what still lies about. */
	struct Run
	{
		long long Purse = 0;
		std::vector<Thing> Bag;
		std::vector<Pile> Piles;
		/** Seconds spent getting out. */
		float Leaving = 0;
		bool Carrying() const { return Purse > 0 || !Bag.empty(); }
	};

	struct Took { long long Coins = 0; std::vector<Thing> Items; bool bFull = false; };
	/** Pick up what lies within reach, as far as the bag has room. */
	Took Gather(Run& Delve, const Progress& Career, float X, float Y, float Z);
	constexpr float Reach = 1.8f, ExitReach = 3.f, LeaveTime = 6.f;
	/** Put one thing on the floor. It is not picked up again until the hero has stepped away. */
	bool PutDown(Run& Delve, int Index, float X, float Y, float Z);

	enum class EOut { No, Leaving, Out };
	/** Stand at a way out, out of a fight, with something to take, for LeaveTime. */
	EOut Leave(Run& Delve, float Dt, bool bAtExit, bool bFighting, bool bAlive);

	/** What was brought out or lost: coins, how many things, and what had to be sold for want of room. */
	struct Haul { long long Coins = 0; int Items = 0, Sold = 0; long long SoldFor = 0; };
	/** Banks the money and puts everything else in the stash. */
	Haul Extract(Run& Delve, Progress& Career);
	/** Everything carried is gone. What the hero wears is not carried. */
	Haul Lose(Run& Delve);
}
}
