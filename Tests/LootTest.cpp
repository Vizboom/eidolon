// Checks the money, levels, bag and the business of getting out.
#include "../Source/Eidolon/Core/EidolonLoot.h"

#include <cstdio>
#include <cstdlib>
#include <string>

using namespace Eidolon;
using namespace Eidolon::Loot;

static void Expect(bool bOk, const char* What) { if (!bOk) { std::printf("FAIL: %s\n", What); std::exit(1); } }

static void Money_()
{
	Expect(Money(0) == "0c" && Money(7) == "7c" && Money(100) == "1s" && Money(24015) == "2g 40s 15c" && Money(10005) == "1g 5c", "money is written in its coins");
	const Coins C = Split(24015);
	Expect(C.Gold == 2 && C.Silver == 40 && C.Copper == 15, "and split into them");
}

static void Levels()
{
	Expect(Tier(1) == 0 && Tier(14) == 0 && Tier(15) == 1 && Tier(29) == 1 && Tier(30) == 2 && Tier(44) == 2 && Tier(45) == 3 && Tier(60) == 3, "the tiers start at 15, 30 and 45");
	Progress P;
	Expect(P.Capacity() == 12, "a small bag to start");
	P.Level = 15; Expect(P.Capacity() == 18, "a moderate one at 15");
	P.Level = 30; Expect(P.Capacity() == 24, "more at 30");
	Expect(P.SlotPrice() == 0 && !P.BuySlot(), "nothing to buy before 45");
	P.Level = 45; P.Bank = 9 * PerGold;
	Expect(P.Capacity() == 24 && P.SlotPrice() == 10 * PerGold && !P.BuySlot(), "from 45 a slot costs 10 gold");
	P.Bank = 25 * PerGold;
	Expect(P.BuySlot() && P.Capacity() == 25 && P.Bank == 15 * PerGold && P.SlotPrice() == 15 * PerGold, "and each costs more than the last");
	P.Bank = 100000LL * PerGold;
	while (P.BuySlot()) {}
	Expect(P.Capacity() == MostSlots && P.SlotPrice() == 0, "up to 36");

	Progress Q;
	Expect(Q.GainXp(XpToNext(1) - 1) == 0 && Q.Level == 1, "not quite");
	Expect(Q.GainXp(1) == 1 && Q.Level == 2 && Q.Xp == 0, "a level");
	Expect(Q.GainXp(100000000) == MaxLevel - 2 && Q.Level == MaxLevel && Q.Xp == 0, "and no further than 60");
	// Roughly how long the road is, in ordinary kills.
	Progress R;
	int Kills = 0;
	while (R.Level < 45) { R.GainXp(XpForKill(R.Level, false)); ++Kills; }
	Expect(Kills > 150 && Kills < 400, "45 is a couple of hundred kills off");
}

static void Kept()
{
	Progress A;
	A.Level = 47; A.Xp = 12; A.Bank = 123456789012LL; A.Bought = 3; A.Kit = {ItemBandage, ItemDraught, ItemBandage};
	Progress B; B.Load(A.Save());
	Expect(B.Save() == A.Save(), "what is saved comes back");
	Expect(A.Save().find('\n') == std::string::npos, "on one line");
	Progress C; C.Load("level=999;xp=-5;bank=-1;bought=99;kit=0,99,abc,,13;rubbish");
	Expect(C.Level == MaxLevel && C.Xp == 0 && C.Bank == 0 && C.Bought == ExtraSlots && C.Kit == std::vector<int>({13}), "a damaged file does no harm, and no treasure is slipped in");
}

static void Drops()
{
	Rng Random;
	const long long Low[4] = {20, 100, 4000, 10000}, High[4] = {60, 400, 8000, 30000};
	const int Levels_[4] = {1, 15, 30, 45};
	for (int T = 0; T < 4; ++T)
	{
		int Coined = 0, Things = 0;
		for (int i = 0; i < 2000; ++i)
		{
			const Pile P = Roll(Levels_[T], false, Random);
			if (P.Coins) { ++Coined; Expect(P.Coins >= Low[T] && P.Coins <= High[T], "coins suit the tier"); }
			for (const int Id : P.Items)
			{
				++Things;
				Expect(Item(Id).Kind != EKind::Treasure || (Id >= T * 3 && Id < T * 3 + 3), "so does the treasure");
			}
		}
		Expect(Coined > 1300 && Coined < 1700 && Things > 600 && Things < 1100, "most carry coins, some carry things");
		const Pile Boss = Roll(Levels_[T], true, Random);
		Expect(Boss.Coins >= 3 * Low[T] && Boss.Items.size() == 3 && Boss.Items.back() == ItemDraught, "a boss carries plenty");
	}
}

static void Bag()
{
	Progress Career;
	Run Delve;
	Pile P; P.X = 10; P.Coins = 50; P.Items = std::vector<int>(15, 0);
	Delve.Piles.push_back(P);
	Expect(Gather(Delve, Career, 0, 0, 0).Coins == 0 && !Delve.Carrying(), "too far off");
	Expect(Gather(Delve, Career, 10, 0, 6).Coins == 0, "a floor above is too far off too");
	const Took Got = Gather(Delve, Career, 10, 1, 0);
	Expect(Got.Coins == 50 && Got.Items.size() == 12 && Got.bFull && Delve.Purse == 50 && Delve.Piles.size() == 1 && Delve.Piles[0].Items.size() == 3, "the bag takes twelve and the rest stay");
	Expect(PutDown(Delve, 0, 10, 1, 0) && Delve.Bag.size() == 11, "something is put down");
	Gather(Delve, Career, 10, 1, 0);
	Expect(Delve.Bag.size() == 12 && Delve.Piles.size() == 2, "it stays down, and another takes its place");
	Delve.Bag.pop_back();
	Gather(Delve, Career, 30, 0, 0);
	Gather(Delve, Career, 10, 1, 0);
	Expect(Delve.Bag.size() == 12, "until he has stepped away and come back");
}

static void Supplies()
{
	Run Delve;
	Delve.Bag = {0, ItemDraught, ItemBandage};
	Expect(BestHeal(Delve, 0.1f) == 2 && BestHeal(Delve, 0.5f) == 1 && BestHeal(Delve, 0.9f) == 1, "the right one for the wound");
	Expect(Use(Delve, 0) == 0 && Delve.Bag.size() == 3, "a spoon heals nobody");
	Expect(Use(Delve, 2) == 0.25f && Delve.Bag.size() == 2, "a bandage does");
	Expect(Use(Delve, 1) == 0, "but not twice running");
	Delve.HealWait = 0;
	Expect(Use(Delve, 1) == 0.6f, "until a while has passed");
}

static void GettingOut()
{
	Progress Career;
	Run Delve;
	Delve.Bag = {ItemBandage};
	Expect(!Delve.Carrying() && Leave(Delve, 10, true, false, true) == EOut::No, "supplies alone are nothing to bring out");
	Delve.Bag = {0, ItemBandage, 5}; Delve.Purse = 1000;
	Expect(Leave(Delve, 5, true, false, true) == EOut::Leaving && Delve.Leaving == 5, "getting out takes a while");
	Expect(Leave(Delve, 0.1f, true, true, true) == EOut::No && Delve.Leaving == 0, "a fight starts it over");
	Expect(Leave(Delve, 5, true, false, true) == EOut::Leaving && Leave(Delve, 0.1f, false, false, true) == EOut::No, "so does walking away");
	Expect(Leave(Delve, 7, true, false, true) == EOut::Out, "out");
	const Haul Out = Extract(Delve, Career);
	Expect(Out.Coins == 1000 && Out.Goods == 840 && Out.Items == 2 && Career.Bank == 1840, "coins are banked and treasure sold");
	Expect(Delve.Bag == std::vector<int>({ItemBandage}) && Career.Kit == Delve.Bag && Delve.Purse == 0, "supplies are kept");

	Delve.Bag = {1, ItemBandage}; Delve.Purse = 30;
	const Haul Left = Lose(Delve, Career, false);
	Expect(Left.Coins == 30 && Left.Items == 1 && Delve.Bag.size() == 1 && Career.Bank == 1840, "leaving it behind keeps the supplies");
	Delve.Bag = {1, ItemBandage}; Delve.Purse = 30;
	const Haul Dead = Lose(Delve, Career, true);
	Expect(Dead.Items == 2 && Delve.Bag.empty() && Career.Kit.empty() && Career.Bank == 1840, "death takes everything carried, but not the bank");
}

int main()
{
	Money_(); Levels(); Kept(); Drops(); Bag(); Supplies(); GettingOut();
	std::printf("loot ok\n");
}
