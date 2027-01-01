// Money, levels, gear, what is found on a run and getting out alive with it, and what is kept between runs:
// what is stored, what each hero wears and has learnt, and the armory's workstations. No Unreal types, so it
// can be tested anywhere (see Tests). Distances are metres. The game mode tells it what happens and does what it says.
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

	constexpr int BaseSlots[3] = {12, 18, 24}, ExtraSlots = 12, MostBags = 4, BagAdds = 4, MostSlots = 52, ExtraFrom = 45;
	/** Places for gear once the stash is built. Everything else takes no room in it. */
	constexpr int StashRoom = 72;

	// ------------------------------------------------------------------ things

	/** Treasure is for selling. Materials and trophies are what things are made from, gems are set into gear, and potions are drunk. */
	enum class EKind { Treasure, Material, Trophy, Gem, Potion };
	struct ItemDef { const char* Name; EKind Kind; long long Value; int Picture; };
	/** Pictures, in the order the interface's atlas has them. */
	enum EPicture { PicSpoon, PicCandle, PicRing, PicGoblet, PicMedal, PicGem, PicTome, PicWood, PicIron, PicLinen, PicWax, PicStitching, PicJelly, PicTrophy,
		PicDust, PicRuby, PicSapphire, PicEmerald, PicTopaz, PicFury, PicStoneskin, PicQuicksilver, PicRageElixir, PicWhetstone, PicCount };
	constexpr int FirstMaterial = 12, MaterialCount = 6, FirstTrophy = 18, TrophyCount = 10, FirstGem = 29, GemCount = 4, FirstPotion = 33;
	enum EMaterial { Wood = FirstMaterial, Iron, Linen, Wax, Stitching, Jelly, Dust = FirstTrophy + TrophyCount };
	int ItemCount();
	const ItemDef& Item(int Id);
	/** What a potion does, in a line. */
	const char* PotionText(int Potion);
	/** What an enemy that wears this model is likely to have on him for the armory, or -1. */
	int MaterialOf(const std::string& Model);

	// ------------------------------------------------------------------ gear

	enum EHero { HeroWarrior, HeroPaladin, HeroPriest, HeroMage, HeroRanger, HeroDruid, HeroCount };
	enum class EArmour { Plate, Cloth, Leather };
	EArmour ArmourOf(int Hero);
	/** Which weapons he can use, kept in a weapon's Armour: 0 swords, axes and maces; 1 staves; 2 bows. */
	int WeaponsOf(int Hero);

	/** Cloaks and hats are for looks only. */
	enum ESlot { SlotHelm, SlotNeck, SlotWrist, SlotHands, SlotBelt, SlotPants, SlotTrinket, SlotWeapon, SlotCloak, SlotHat, SlotKinds };
	/** The places on a hero: one of each kind, and a second trinket. */
	enum EWorn { WornHelm, WornNeck, WornWrist, WornHands, WornBelt, WornPants, WornTrinket, WornTrinket2, WornWeapon, WornCloak, WornHat, WornCount };
	ESlot SlotOf(int Worn);
	/** The place a kind of gear goes, the first of the two for a trinket. */
	EWorn PlaceOf(int Slot);
	const char* WornName(int Worn);
	bool IsJewellery(int Slot);
	bool IsCosmetic(int Slot);
	/** How many shapes there are of each kind. */
	int Shapes(int Slot);
	const char* ShapeName(int Slot, int Shape);
	enum ERarity { Common, Uncommon, Rare, Epic };
	const char* RarityName(int Rarity);
	/** What the enchanting table can lay on a weapon (the first three) or a piece of armour. */
	enum EEnchant { Unenchanted, Keen, Swift, Mighty, Stalwart, Warded, EnchantCount };
	const char* EnchantName(int Enchant);
	bool Takes(int Slot, int Enchant);

	/** Something in the bag or the stash: an Item(), by Id, or a piece of gear, which grows entirely from its numbers. */
	struct Thing
	{
		int Id = -1;
		int Slot = -1;
		int Armour = 0, Rarity = 0, Level = 1;
		unsigned Seed = 0;
		/** Times it has been raised at the forge or the jeweler's, its enchantment, and its gem: 0, or 1 to GemCount. */
		int Plus = 0, Enchant = 0, Gem = 0;
		bool IsGear() const { return Slot >= 0; }
		bool IsSet() const { return Slot >= 0 || Id >= 0; }
	};
	Thing Plain(int Id);
	constexpr int MostPlus = 5;
	struct GearStats { float Health = 0, Power = 0, Crit = 0, Haste = 0, Armour = 0; };
	GearStats StatsOf(const Thing& Piece);
	int ShapeOf(const Thing& Piece);
	/** What a piece is painted: sRGB for its body, its edging and its stones. The body matches the word in its name. */
	struct Paint { float Main[3], Trim[3], Gem[3]; };
	Paint PaintOf(const Thing& Piece);
	/** Whether its body is metal, rather than hide, wood or cloth. */
	bool IsMetal(const Thing& Piece);
	std::string NameOf(const Thing& Piece);
	long long ValueOf(const Thing& Piece);
	/** Jewellery, cloaks and hats fit anyone. Armour has to be of the sort the hero wears, and a weapon of the sort he uses. */
	bool CanWear(int Hero, const Thing& Piece, int Worn);
	/** A piece found out in the world. Never a cloak or a hat, which are only woven. */
	Thing RollGear(int Level, Rng& Random);

	// ------------------------------------------------------------------ the armory's workstations

	/** In the order they can first be built. */
	enum EStation { StationStash, StationLoom, StationDummies, StationForge, StationCauldron, StationEnchant, StationJeweler, StationCount };
	struct Need { int Item, Count; };
	struct StationDef { const char* Name; int Level; Need Needs[3]; const char* Text; };
	const StationDef& Station(int Index);
	/** What something made at a station costs. */
	struct Work { long long Coins = 0; Need Needs[3] = {{0, 0}, {0, 0}, {0, 0}}; };
	/** Potions a brewing makes, and how many of each kind on the belt are taken out on a run. */
	constexpr int Brewed = 3, OnBelt = 3, BeltSlots = 2;

	// ------------------------------------------------------------------ quests

	/** Kill so many of a family of enemies; kill a boss; bring out a material; get out with so much money; kick spells; kill without being caught
	    by what you were warned of; kill and be out in time. The last two, and the money, have to be done in one run. */
	enum class EQuest { None, Cull, Hunt, Bring, Haul, Kicks, Heedful, Swift };
	struct Quest
	{
		EQuest Kind = EQuest::None;
		/** Which family, boss or material. */
		int What = 0;
		int Need = 1, Have = 0, Stars = 1, Level = 1;
		/** What its prize grows from. */
		unsigned Seed = 0;
		Quest() {}
		Quest(EQuest InKind, int InWhat, int InNeed) : Kind(InKind), What(InWhat), Need(InNeed) {}
		bool IsDone() const { return Kind != EQuest::None && Have >= Need; }
	};
	bool IsQuest(const Quest& Q);
	std::string TitleOf(const Quest& Q);
	/** What to do, and why. */
	std::string TaskOf(const Quest& Q);
	std::string TextOf(const Quest& Q);
	/** "3 / 8", or for money "40c of 2s". */
	std::string StandingText(const Quest& Q, int Have);
	struct Prize { long long Coins = 0; int Xp = 0, Renown = 0; Thing Item; int Count = 0; };
	Prize PrizeOf(const Quest& Q, int Rank);
	/** The story goes through the castle boss by boss. Unlike a bounty, what is done for it counts at once. */
	struct ChapterDef { const char* Title; const char* Text; Quest Task; int Rarity; };
	int ChapterCount();
	const ChapterDef& Chapter(int Index);
	Prize PrizeOfChapter(int Index, int Level);
	/** How many bounties are up at once and can be on the go, the blows that Heedful forgives, and the boss who has nowhere to stand yet. */
	constexpr int BoardSize = 4, MostTaken = 3, MostCaught = 2, RankCount = 6, Unbuilt = 5;
	/** In place of a bounty's number, the story. */
	constexpr int TheStory = -1;
	/** Renown is earned a star at a time. Each rank makes bounties pay a tenth more, and the first brings the hardest. */
	const char* RankName(int Rank);
	int RankStart(int Rank);
	std::string Encode(const Quest& Q);
	Quest DecodeQuest(const std::string& Text);

	/** Talents, over both of a class's branches. */
	constexpr int TalentCount = 16;

	/** What is kept between runs. */
	struct Progress
	{
		int Level = 1, Xp = 0;
		long long Bank = 0;
		/** Slots bought past level 45, and bags sewn at the loom. */
		int Bought = 0, Bags = 0;
		/** Who is being looked at in the armory. */
		int Hero = HeroWarrior;
		/** What is stored. Until the stash is built this is what is in the bag, which goes out on every run and is lost by dying. */
		std::vector<Thing> Stash;
		Thing Worn[HeroCount][WornCount];
		unsigned char Talents[HeroCount][TalentCount] = {};
		bool Built[StationCount] = {};
		/** Which potions are taken on runs, by item, or -1. */
		int Belt[BeltSlots] = {-1, -1};
		/** The bounties on the board, those being done, what the board grows from, and the name he has made. */
		std::vector<Quest> Offers, Taken;
		unsigned Board = 1;
		int Renown = 0;
		/** Which chapter of the story he is at, and how far through. */
		int Chapter = 0, ChapterHave = 0;

		int Rank() const;
		/** Put up new bounties. Done whenever a run ends. */
		void FillBoard();
		bool Take(int Index);
		bool GiveUp(int Index);
		bool ChapterDone() const;
		/** What one of Taken, or TheStory, pays. */
		Prize PrizeFor(int Which) const;
		/** Whether it is done and there is room for the prize. */
		bool CanClaim(int Which) const;
		bool Claim(int Which);

		int Capacity() const;
		/** What the next slot costs, or 0 if none can be bought. */
		long long SlotPrice() const;
		bool BuySlot();
		/** Returns how many levels that made. */
		int GainXp(int Amount);

		bool Stashed() const { return Built[StationStash]; }
		int GearStored() const;
		bool RoomFor(const Thing& Piece) const;
		int Count(int Item) const;
		bool Sell(int Index);
		/** Take a piece from storage and put it on the hero, putting back what was there. */
		bool Wear(int Index, int Who, int Place);
		bool TakeOff(int Who, int Place);
		/** The place a piece would go: its own, or the emptier of the two trinket places. -1 if he cannot wear it. */
		int PlaceFor(int Who, const Thing& Piece) const;
		/** A piece by where it is: 0 and up in storage, or below 0 worn by the hero being looked at (-1 - place). Null if there is none. */
		const Thing* Piece(int Ref) const;
		Thing* Piece(int Ref);

		bool CanPay(const Work& Cost) const;
		bool CanUnlock(int Which) const;
		bool Unlock(int Which);
		/** A new weapon or armour at the forge, or a necklace or trinket at the jeweler's, for the hero being looked at. */
		Work MakeCost(int Slot) const;
		bool CanMake(int Slot) const;
		bool Make(int Slot, Rng& Random);
		/** Raise a piece a step, at whichever of those two made it. */
		Work RaiseCost(const Thing& Of) const;
		bool CanRaise(int Ref) const;
		bool Raise(int Ref);
		Work EnchantCost() const;
		bool CanEnchant(int Ref, int Enchant) const;
		bool Enchant(int Ref, int Which);
		/** Break a stored piece down into dust. */
		bool CanBreak(int Index) const;
		bool Break(int Index);
		Work GemCost() const;
		bool CanSet(int Ref, int GemItem) const;
		bool Set(int Ref, int GemItem);
		Work BagCost() const;
		bool CanSewBag() const;
		bool SewBag();
		Work WeaveCost() const;
		bool CanWeave() const;
		bool Weave(int Slot, int Shape, Rng& Random);
		Work BrewCost(int Potion) const;
		bool CanBrew(int Potion) const;
		bool Brew(int Potion);
		/** Put a potion on the belt or take it off. With the belt full, the one longest there makes room. */
		bool ToggleBelt(int Potion);

		std::string Save() const;
		void Load(const std::string& Text);

	private:
		void Pay(const Work& Cost);
	};

	// ------------------------------------------------------------------ a run

	/** What lies where an enemy fell, or where something was put down. */
	struct Pile { float X = 0, Y = 0, Z = 0; long long Coins = 0; std::vector<Thing> Items; bool bPutDown = false; };
	/** Who was killed: which boss, or -1, and the model an ordinary one wears. */
	struct Foe { int Boss = -1; bool bBoss = false; std::string Model; /** Its place in Mob(), or -1. */ int Mob = -1; };
	/** What he was carrying. */
	Pile Roll(const Progress& Career, const Foe& Killed, Rng& Random);

	/** What was brought out or lost: coins, how many things, and what had to be sold for want of room. */
	struct Haul { long long Coins = 0; int Items = 0, Sold = 0; long long SoldFor = 0; /** Bounties that are now done. */ std::vector<std::string> Met; };

	/** A run: what is carried and at risk, and what still lies about. */
	struct Run
	{
		long long Purse = 0;
		std::vector<Thing> Bag;
		std::vector<Pile> Piles;
		/** Seconds spent getting out. */
		float Leaving = 0;
		/** What was in the bag on setting out, which travelling on does not leave behind. */
		std::vector<Thing> Brought;
		/** For the bounties: how long it has lasted in seconds, the dead, the blows he was warned of and took all the same, and what has been done for each of Progress::Taken. */
		float Time = 0;
		int Kills = 0, Caught = 0;
		int Tally[MostTaken] = {};
		/** Everyone is back in their places, so nothing done so far counts. */
		void StartOver() { Time = 0; Kills = Caught = 0; for (int& N : Tally) N = 0; }
		bool Carrying() const { return Purse > 0 || !Bag.empty(); }
		/** Whether anything has been picked up since setting out. */
		bool Gathered() const;
	};
	/** Leave behind the money and whatever has been picked up, and keep what was set out with. */
	Haul Abandon(Run& Delve);

	struct Took { long long Coins = 0; std::vector<Thing> Items; bool bFull = false; };
	/** Pick up what lies within reach, as far as the bag has room. */
	Took Gather(Run& Delve, const Progress& Career, float X, float Y, float Z);
	constexpr float Reach = 1.8f, ExitReach = 3.f, LeaveTime = 6.f;
	/** Put one thing on the floor. It is not picked up again until the hero has stepped away. */
	bool PutDown(Run& Delve, int Index, float X, float Y, float Z);

	enum class EOut { No, Leaving, Out };
	/** Stand at a way out, out of a fight, with something to take, for LeaveTime. */
	EOut Leave(Run& Delve, float Dt, bool bAtExit, bool bFighting, bool bAlive);

	/** Somebody died. Returns what that finished, to be told. */
	std::vector<std::string> Slew(Run& Delve, Progress& Career, const Foe& Killed);
	/** He kicked someone out of a spell. */
	void Kicked(Run& Delve, const Progress& Career);
	/** How far along one of Taken, or TheStory, is, with what this run would add. */
	int Standing(const Progress& Career, const Run* Delve, int Which);
	/** What a run that was got out of did for the bounties. Extract sees to it. */
	std::vector<std::string> Report(const Run& Delve, Progress& Career);

	/** Start a run: with no stash the bag goes along as it is; with one, potions from the belt do. */
	Run SetOut(Progress& Career);
	/** Banks the money and stores everything else. */
	Haul Extract(Run& Delve, Progress& Career);
	/** Everything carried is gone. What the hero wears is not carried, and neither is what is in a stash. */
	Haul Lose(Run& Delve, Progress& Career);
	/** Take one of a thing out of the bag. */
	bool Use(Run& Delve, int Item);
	int Carried(const Run& Delve, int Item);
}
}
