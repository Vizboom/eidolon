// Money, levels, the bag, and getting out alive with what you have found. No Unreal types, so it can be tested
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

	constexpr int BaseSlots[3] = {12, 18, 24}, ExtraSlots = 12, MostSlots = 36, ExtraFrom = 45;

	enum class EKind { Treasure, Bandage, Draught };
	/** Treasure is sold for Value on getting out. Supplies are used for Heal, a share of full health, and kept. */
	struct ItemDef { const char* Name; EKind Kind; long long Value; float Heal; int Picture; };
	/** Pictures, in the order the interface's atlas has them. */
	enum EPicture { PicSpoon, PicCandle, PicRing, PicGoblet, PicMedal, PicGem, PicTome, PicBandage, PicDraught, PicCount };
	int ItemCount();
	const ItemDef& Item(int Id);
	constexpr int ItemBandage = 12, ItemDraught = 13;

	/** What is kept between runs. */
	struct Progress
	{
		int Level = 1, Xp = 0;
		long long Bank = 0;
		/** Slots bought past level 45. */
		int Bought = 0;
		/** Supplies brought out last time, to take in the next. */
		std::vector<int> Kit;
		int Capacity() const;
		/** What the next slot costs, or 0 if none can be bought. */
		long long SlotPrice() const;
		bool BuySlot();
		/** Returns how many levels that made. */
		int GainXp(int Amount);
		std::string Save() const;
		void Load(const std::string& Text);
	};

	/** What lies where an enemy fell, or where something was put down. */
	struct Pile { float X = 0, Y = 0, Z = 0; long long Coins = 0; std::vector<int> Items; bool bPutDown = false; };
	/** What an enemy was carrying, for a hero of this level. */
	Pile Roll(int Level, bool bBoss, Rng& Random);

	/** A run: what is carried and at risk, and what still lies about. */
	struct Run
	{
		long long Purse = 0;
		std::vector<int> Bag;
		std::vector<Pile> Piles;
		/** Seconds spent getting out, and until another bandage or draught can be used. */
		float Leaving = 0, HealWait = 0;
		/** Coins or treasure, which is what getting out is for. */
		bool Carrying() const;
	};

	struct Took { long long Coins = 0; std::vector<int> Items; bool bFull = false; };
	/** Pick up what lies within reach, as far as the bag has room. */
	Took Gather(Run& Delve, const Progress& Career, float X, float Y, float Z);
	constexpr float Reach = 1.8f, ExitReach = 3.f, LeaveTime = 6.f, HealRest = 10.f;
	/** Put one thing on the floor. It is not picked up again until the hero has stepped away. */
	bool PutDown(Run& Delve, int Index, float X, float Y, float Z);
	/** Use a bandage or draught. Returns the share of full health it gives back, or 0 if it cannot be used now. */
	float Use(Run& Delve, int Index);
	/** The one best suited to this much missing health, or -1. */
	int BestHeal(const Run& Delve, float Missing);

	enum class EOut { No, Leaving, Out };
	/** Stand at a way out, out of a fight, with something to take, for LeaveTime. */
	EOut Leave(Run& Delve, float Dt, bool bAtExit, bool bFighting, bool bAlive);

	/** What was brought out or lost: coins, what the treasure is worth, and how many things. */
	struct Haul { long long Coins = 0, Goods = 0; int Items = 0; };
	/** Sells the treasure, banks the money and keeps the supplies. */
	Haul Extract(Run& Delve, Progress& Career);
	/** Coins and treasure are gone. Supplies go too if bAll, as on death. */
	Haul Lose(Run& Delve, Progress& Career, bool bAll);
}
}
