// Checks money, levels, gear, what is kept between runs, talents, the armory and the business of getting out.
#include "../Source/Eidolon/Core/EidolonTalents.h"

#include <cstdio>
#include <cstdlib>
#include <string>
#include <algorithm>
#include <cmath>
#include <map>

using namespace Eidolon;
using namespace Eidolon::Loot;
#include "Skirmish.h"

static void Expect(bool bOk, const char* What) { if (!bOk) { std::printf("FAIL: %s\n", What); std::exit(1); } }

static Thing Gear(int Slot, EArmour Armour = EArmour::Plate, int Rarity = Common, int Level = 1, unsigned Seed = 7)
{
	Thing T; T.Slot = Slot; T.Armour = static_cast<int>(Armour); T.Rarity = Rarity; T.Level = Level; T.Seed = Seed;
	return T;
}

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
	P.Bags = 0;
	Expect(P.Capacity() == 24 && P.SlotPrice() == 10 * PerGold && !P.BuySlot(), "from 45 a slot costs 10 gold");
	P.Bank = 25 * PerGold;
	Expect(P.BuySlot() && P.Capacity() == 25 && P.Bank == 15 * PerGold && P.SlotPrice() == 15 * PerGold, "and each costs more than the last");
	P.Bank = 100000LL * PerGold;
	while (P.BuySlot()) {}
	P.Bags = MostBags;
	Expect(P.Capacity() == MostSlots && P.SlotPrice() == 0, "up to 36, and sixteen more from the loom");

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

static void Pieces()
{
	const Thing A = Gear(SlotHelm), B = Gear(SlotHelm, EArmour::Plate, Epic, 45);
	const GearStats Sa = StatsOf(A), Sb = StatsOf(B);
	Expect(Sa.Health > 0 && Sa.Power > 0 && Sa.Crit == 0 && Sa.Haste == 0 && Sa.Armour > 0, "a common piece is plain");
	Expect(Sb.Health > 2 * Sa.Health && Sb.Power > 2 * Sa.Power && Sb.Crit > 0 && Sb.Haste > 0, "an epic one is not");
	Expect(StatsOf(Gear(SlotNeck)).Armour == 0, "jewellery turns no blows");
	Expect(NameOf(A) == NameOf(A) && NameOf(A).find(" of ") != std::string::npos && ValueOf(B) > 50 * ValueOf(A), "a piece keeps its name");
	Expect(CanWear(HeroWarrior, A, WornHelm) && CanWear(HeroPaladin, A, WornHelm) && !CanWear(HeroMage, A, WornHelm) && !CanWear(HeroRanger, A, WornHelm), "plate is for the plated");
	Expect(!CanWear(HeroWarrior, A, WornNeck) && !CanWear(HeroWarrior, Plain(0), WornHelm), "and goes where it belongs");
	Expect(CanWear(HeroMage, Gear(SlotTrinket), WornTrinket2) && CanWear(HeroDruid, Gear(SlotNeck), WornNeck), "anyone may wear jewellery");
	Rng Random;
	int Rare_ = 0, Plate = 0;
	for (int i = 0; i < 4000; ++i)
	{
		const Thing Low = RollGear(5, Random), Mid = RollGear(35, Random), Top = RollGear(50, Random);
		Expect(Low.Rarity == Common && Mid.Rarity >= Uncommon && Mid.Rarity <= Rare && Top.Rarity >= Rare && Low.Slot >= 0 && Low.Slot < SlotKinds, "rarity follows the level");
		Expect(ShapeOf(Low) < Shapes(Low.Slot) && !NameOf(Low).empty() && NameOf(Mid)[0] != ' ', "every piece has a shape and a name");
		Rare_ += Mid.Rarity == Rare;
		Plate += Low.Armour == static_cast<int>(EArmour::Plate);
	}
	Expect(Rare_ > 400 && Rare_ < 800 && Plate > 2100 && Plate < 2700, "rare pieces are rare, and most armour is plate");
}

static void Kept()
{
	Progress A;
	A.Level = 47; A.Xp = 12; A.Bank = 123456789012LL; A.Bought = 3; A.Hero = HeroMage;
	A.Stash = {Plain(Iron), Gear(SlotBelt, EArmour::Cloth, Rare, 31, 4000000000u), Plain(3)};
	A.Worn[HeroWarrior][WornHelm] = Gear(SlotHelm);
	A.Worn[HeroDruid][WornTrinket2] = Gear(SlotTrinket, EArmour::Cloth, Epic, 60, 4294967295u);
	A.Talents[HeroWarrior][0] = 3; A.Talents[HeroDruid][15] = 1;
	A.Built[StationStash] = A.Built[StationJeweler] = true; A.Bags = 2; A.Belt[0] = FirstPotion + PotionRage;
	A.Worn[HeroWarrior][WornWeapon] = Gear(SlotWeapon);
	A.Worn[HeroWarrior][WornWeapon].Plus = 4; A.Worn[HeroWarrior][WornWeapon].Enchant = Mighty; A.Worn[HeroWarrior][WornWeapon].Gem = 2;
	A.Worn[HeroMage][WornHat] = Gear(SlotHat);
	Progress B; B.Load(A.Save());
	Expect(B.Save() == A.Save() && B.Stash.size() == 3 && B.Stash[1].Seed == 4000000000u && B.Worn[HeroDruid][WornTrinket2].Seed == 4294967295u, "what is saved comes back");
	Expect(A.Save().find('\n') == std::string::npos, "on one line");
	Expect(B.Built[StationJeweler] && !B.Built[StationForge] && B.Bags == 2 && B.Belt[0] == FirstPotion + PotionRage && B.Belt[1] == -1 && B.Worn[HeroWarrior][WornWeapon].Plus == 4
		&& B.Worn[HeroWarrior][WornWeapon].Enchant == Mighty && B.Worn[HeroWarrior][WornWeapon].Gem == 2, "stations, bags, belt and what was done to a weapon");
	Progress Earlier; Earlier.Load("stash=g0.0.1.5.77,;worn0=g0.0.0.1.1,-,-,-,-,-,g6.0.0.1.3,-,;ranks=3,3,3,3,3,3,3,;");
	Expect(Earlier.Stash.size() == 1 && Earlier.Stash[0].Seed == 77 && Earlier.Stash[0].Plus == 0 && Earlier.Worn[0][WornHelm].IsSet() && Earlier.Worn[0][WornTrinket].IsSet(), "gear from before comes back");
	Progress C; C.Load("level=999;xp=-5;bank=-1;bought=99;bags=99;hero=40;stash=i99,abc,,g10.9.9.9.9,g0.0,i13;built=9,x;belt=13,;worn3=g0.0.0.1.1;talents0=9;rubbish");
	Expect(C.Level == MaxLevel && C.Xp == 0 && C.Bank == 0 && C.Bought == ExtraSlots && C.Hero == HeroCount - 1 && C.Stash.size() == 1 && C.Stash[0].Id == 13, "a damaged file does no harm");
	Expect(C.Bags == MostBags && !C.Built[0] && C.Belt[0] == -1 && C.Talents[0][0] == 3 && !C.Worn[HeroMage][WornHelm].IsSet(), "and nobody is put in what he cannot wear");
	Progress Old; Old.Load("level=12;xp=3;bank=450;bought=0;kit=12,13,;");
	Expect(Old.Level == 12 && Old.Bank == 450 && Old.Stash.empty(), "an older save keeps its level and money");
}

static void Drops()
{
	Rng Random;
	const long long Low[4] = {20, 100, 4000, 10000}, High[4] = {60, 400, 8000, 30000};
	const int Levels_[4] = {1, 15, 30, 45};
	for (int T = 0; T < 4; ++T)
	{
		Progress Career; Career.Level = Levels_[T];
		int Coined = 0, Materials = 0, Pieces_ = 0;
		for (int i = 0; i < 2000; ++i)
		{
			const Pile P = Roll(Career, {-1, false, "Guard"}, Random);
			if (P.Coins) { ++Coined; Expect(P.Coins >= Low[T] && P.Coins <= High[T], "coins suit the tier"); }
			for (const Thing& Got : P.Items)
			{
				if (Got.IsGear()) { ++Pieces_; continue; }
				if (Item(Got.Id).Kind == EKind::Material) { ++Materials; Expect(Got.Id == Iron, "a guard has iron about him"); continue; }
				if (Item(Got.Id).Kind == EKind::Gem) { Expect(T == 3, "stones only from 45"); continue; }
				Expect(Item(Got.Id).Kind == EKind::Treasure && Got.Id >= T * 3 && Got.Id < T * 3 + 3, "treasure suits the tier too");
			}
		}
		Expect(Coined > 1300 && Coined < 1700 && Materials > 650 && Materials < 950 && Pieces_ > 80 && Pieces_ < 220, "most carry coins, some materials, a few gear");
		const Pile Boss = Roll(Career, {4, true, "Malreth"}, Random);
		Expect(Boss.Coins >= 3 * Low[T] && Boss.Items.size() >= 3 && Boss.Items[0].Id == FirstTrophy + 4 && Boss.Items[2].IsGear(), "a boss has his trophy and a piece of gear");
	}
	Progress High_; High_.Level = 50;
	int Gems = 0, Weapons = 0;
	for (int i = 0; i < 4000; ++i) for (const Thing& T : Roll(High_, {-1, false, "Guard"}, Random).Items) { Gems += !T.IsGear() && Item(T.Id).Kind == EKind::Gem; Weapons += T.IsGear() && T.Slot == SlotWeapon; }
	Expect(Gems > 60 && Gems < 200 && Weapons > 10, "from 45 there are gems, and weapons turn up");
	Expect(MaterialOf("Gardener") == Wood && MaterialOf("Curdle") == Jelly && MaterialOf("Nobody") == -1, "each sort has its material");
}

static void Bag()
{
	Progress Career;
	Run Delve;
	Pile P; P.X = 10; P.Coins = 50; P.Items = std::vector<Thing>(15, Plain(0));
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

static void GettingOut()
{
	Progress Career;
	Run Delve;
	Expect(!Delve.Carrying() && Leave(Delve, 10, true, false, true) == EOut::No, "with nothing there is nothing to bring out");
	Delve.Bag = {Plain(0), Plain(Iron), Gear(SlotHelm)}; Delve.Purse = 1000;
	Expect(Leave(Delve, 5, true, false, true) == EOut::Leaving && Delve.Leaving == 5, "getting out takes a while");
	Expect(Leave(Delve, 0.1f, true, true, true) == EOut::No && Delve.Leaving == 0, "a fight starts it over");
	Expect(Leave(Delve, 5, true, false, true) == EOut::Leaving && Leave(Delve, 0.1f, false, false, true) == EOut::No, "so does walking away");
	Expect(Leave(Delve, 7, true, false, true) == EOut::Out, "out");
	const Haul Out = Extract(Delve, Career);
	Expect(Out.Coins == 1000 && Out.Items == 3 && Out.Sold == 0 && Career.Bank == 1000 && Career.Stash.size() == 3 && Delve.Bag.empty() && Delve.Purse == 0, "money is banked and the rest stashed");

	Progress Kept_ = Career;
	Kept_.Built[StationStash] = true; Kept_.Stash = std::vector<Thing>(StashRoom - 2, Gear(SlotBelt)); Kept_.Bank = 0;
	Delve.Bag = std::vector<Thing>(9, Gear(SlotBelt)); Delve.Bag.push_back(Plain(Wood));
	const Haul Full = Extract(Delve, Kept_);
	Expect(Full.Sold == 7 && Kept_.GearStored() == StashRoom && Kept_.Count(Wood) == 1 && Kept_.Bank == Full.SoldFor, "gear that will not fit is sold");

	Delve.Bag = {Plain(1), Gear(SlotHelm)}; Delve.Purse = 30;
	const long long Bank = Career.Bank;
	const size_t Stashed = Career.Stash.size();
	Career.Built[StationStash] = true;
	const Haul Dead = Lose(Delve, Career);
	Expect(Dead.Items == 2 && Dead.Coins == 30 && Delve.Bag.empty() && Career.Bank == Bank && Career.Stash.size() == Stashed, "with a stash, death takes what is carried and nothing else");

	// Without one, what was brought home goes out again, and is lost with him.
	Progress Poor; Poor.Stash = {Plain(Iron), Gear(SlotHelm)}; Poor.Bank = 50;
	Run Out_ = SetOut(Poor);
	Expect(Out_.Bag.size() == 2 && Poor.Stash.size() == 2 && Out_.Carrying(), "the bag goes along, and is still saved");
	Out_.Bag.push_back(Plain(Wood));
	Extract(Out_, Poor);
	Expect(Poor.Stash.size() == 3, "and comes home with what was added");
	Out_ = SetOut(Poor);
	Expect(Lose(Out_, Poor).Items == 3 && Poor.Stash.empty() && Poor.Bank == 50, "but dying loses it all");

	// A save from before the stations keeps what it had stored safe.
	Progress Had; Had.Stash = {Plain(Iron), Gear(SlotHelm)};
	const std::string Now = Had.Save();
	std::string Then = Now;
	const size_t At = Then.find(";built=");
	Then.replace(At, Then.find(';', At + 1) - At, ";ranks=1,0,0,0,0,0,0,");
	Progress Old_, New_; Old_.Load(Then); New_.Load(Now);
	Expect(Old_.Stashed() && Old_.Stash.size() == 2 && !New_.Stashed(), "an old save keeps its stash");

	// Travelling on leaves behind what was picked up, not what was set out with.
	Progress Mover; Mover.Stash = {Plain(Iron), Gear(SlotHelm)};
	Run Moving = SetOut(Mover);
	Expect(!Moving.Gathered() && Moving.Carrying(), "nothing new yet");
	Moving.Bag.push_back(Plain(Iron)); Moving.Bag.push_back(Gear(SlotBelt)); Moving.Purse = 40;
	Expect(Moving.Gathered(), "now there is");
	const Haul Behind = Abandon(Moving);
	Expect(Behind.Items == 2 && Behind.Coins == 40 && Moving.Bag.size() == 2 && !Moving.Gathered() && Mover.Stash.size() == 2, "which is all that stays behind");

	// Potions on the belt go out, three of each.
	Progress Drinker; Drinker.Built[StationStash] = true;
	Drinker.Stash = std::vector<Thing>(5, Plain(FirstPotion)); Drinker.Stash.push_back(Plain(FirstPotion + 1));
	Expect(Drinker.ToggleBelt(0) && Drinker.Belt[0] == FirstPotion, "on the belt");
	Run Drinking = SetOut(Drinker);
	Expect(Drinking.Bag.size() == 3 && Drinker.Stash.size() == 3 && Carried(Drinking, FirstPotion) == 3, "three are taken");
	Expect(Use(Drinking, FirstPotion) && Carried(Drinking, FirstPotion) == 2 && !Use(Drinking, FirstPotion + 1), "and drunk");
	Extract(Drinking, Drinker);
	Expect(Drinker.Count(FirstPotion) == 4, "what is left comes home");
	Drinker.ToggleBelt(1); Drinker.ToggleBelt(2);
	Expect(Drinker.Belt[0] == FirstPotion + 1 && Drinker.Belt[1] == FirstPotion + 2, "the oldest makes room");
	Drinker.ToggleBelt(1);
	Expect(Drinker.Belt[0] == FirstPotion + 2 && Drinker.Belt[1] == -1, "and comes off");
}

static void Dressing()
{
	Progress C;
	C.Stash = {Gear(SlotHelm), Gear(SlotTrinket, EArmour::Cloth, Common, 1, 1), Gear(SlotTrinket, EArmour::Cloth, Common, 1, 2), Gear(SlotHelm, EArmour::Cloth), Plain(2)};
	Expect(C.PlaceFor(HeroWarrior, C.Stash[3]) < 0 && !C.Wear(3, HeroWarrior, WornHelm) && !C.Wear(4, HeroWarrior, WornHelm), "not that");
	Expect(C.Wear(0, HeroWarrior, C.PlaceFor(HeroWarrior, C.Stash[0])) && C.Stash.size() == 4 && C.Worn[HeroWarrior][WornHelm].Slot == SlotHelm, "a helm goes on");
	Expect(C.PlaceFor(HeroWarrior, C.Stash[0]) == WornTrinket && C.Wear(0, HeroWarrior, WornTrinket) && C.PlaceFor(HeroWarrior, C.Stash[0]) == WornTrinket2, "the second trinket takes the other place");
	Expect(C.Wear(0, HeroWarrior, WornTrinket) && C.Worn[HeroWarrior][WornTrinket].Seed == 2 && C.Stash[0].Seed == 1, "a swap puts the old one back");
	const HeroBuild B = BuildFor(C, HeroWarrior);
	Expect(B.Health > 0 && B.Power > 0 && B.Armour > 0, "gear counts");
	Expect(BuildFor(C, HeroPaladin).Health == 0, "for whoever wears it");
	const size_t Before = C.Stash.size();
	Expect(C.TakeOff(HeroWarrior, WornHelm) && C.Stash.size() == Before + 1 && !C.Worn[HeroWarrior][WornHelm].IsSet() && !C.TakeOff(HeroWarrior, WornHelm), "and comes off again");
	const long long Price = ValueOf(C.Stash[0]);
	Expect(C.Sell(0) && C.Bank == Price, "sold for what it is worth");
	Expect(CanWear(HeroWarrior, Gear(SlotWeapon), WornWeapon) && CanWear(HeroPaladin, Gear(SlotWeapon), WornWeapon) && !CanWear(HeroMage, Gear(SlotWeapon), WornWeapon)
		&& CanWear(HeroDruid, Gear(SlotWeapon, EArmour::Cloth), WornWeapon) && CanWear(HeroRanger, Gear(SlotWeapon, EArmour::Leather), WornWeapon), "each has his own sort of weapon");
	Expect(CanWear(HeroMage, Gear(SlotCloak), WornCloak) && CanWear(HeroWarrior, Gear(SlotHat), WornHat) && StatsOf(Gear(SlotCloak)).Health == 0 && StatsOf(Gear(SlotHat)).Power == 0, "cloaks and hats are for looks");
	Thing Blade = Gear(SlotWeapon, EArmour::Plate, Rare, 30);
	const float Keen_ = StatsOf(Blade).Power;
	Blade.Plus = 5;
	Expect(StatsOf(Blade).Power > Keen_ * 1.3f && NameOf(Blade).find("+5") != std::string::npos, "raising makes it better");
}

static void Give(Progress& C, int Id, int Count) { for (int i = 0; i < Count; ++i) C.Stash.push_back(Plain(Id)); }

static void Armory()
{
	Progress C;
	Rng Random;
	for (int i = 0; i < StationCount; ++i)
	{
		Expect(Station(i).Name[0] && Station(i).Needs[0].Count > 0 && (i == 0 || Station(i).Level >= Station(i - 1).Level), "each station has its price, in order of level");
		for (const Need& N : Station(i).Needs) Expect(N.Count == 0 || Item(N.Item).Kind == EKind::Material || Item(N.Item).Kind == EKind::Trophy, "in materials and trophies");
	}
	Expect(Station(StationStash).Level == 1 && Station(StationLoom).Level == 5 && Station(StationDummies).Level == 5 && Station(StationForge).Level == 10 && Station(StationCauldron).Level == 15
		&& Station(StationEnchant).Level == 30 && Station(StationJeweler).Level == 45, "at the levels asked for");
	// Everything the stash needs can be carried in the first bag.
	int First = 0;
	for (const Need& N : Station(StationStash).Needs) First += N.Count;
	Expect(First <= C.Capacity() && !C.CanUnlock(StationStash), "nothing to build it with");
	Give(C, Wood, 3); Give(C, Iron, 2); Give(C, 0, 1);
	Expect(C.Unlock(StationStash) && C.Stashed() && C.Stash.size() == 1 && !C.Unlock(StationStash), "the stash is built");
	Give(C, Linen, 5); Give(C, Wood, 4);
	Expect(!C.CanUnlock(StationLoom), "not until level 5");
	C.Level = 5;
	Expect(C.Unlock(StationLoom) && C.Count(Linen) == 0, "then it is");

	// The loom.
	Give(C, Linen, 9); C.Bank = 100000;
	const int Before = C.Capacity();
	Expect(C.SewBag() && C.Capacity() == Before + BagAdds && C.Count(Linen) == 3, "a bigger bag");
	Expect(C.Weave(SlotHat, 2, Random) && C.Stash.back().Slot == SlotHat && ShapeOf(C.Stash.back()) == 2 && NameOf(C.Stash.back()).find("Pointed Hat") != std::string::npos, "and a hat of the shape asked for");
	Expect(!C.Weave(SlotHelm, 0, Random) && !C.Weave(SlotCloak, 0, Random), "only garments, and only with linen");

	// The forge.
	Expect(!C.CanMake(SlotWeapon), "no forge yet");
	C.Level = 10; Give(C, Iron, 10); Give(C, Wood, 6); Give(C, FirstTrophy, 1);
	Expect(C.Unlock(StationForge), "the forge is built");
	Give(C, Iron, 20); Give(C, Wood, 5); Give(C, Linen, 5);
	Expect(C.Make(SlotWeapon, Random), "a weapon");
	const int Sword = static_cast<int>(C.Stash.size()) - 1;
	Expect(C.Stash[static_cast<size_t>(Sword)].Slot == SlotWeapon && C.Stash[static_cast<size_t>(Sword)].Rarity == Uncommon && CanWear(HeroWarrior, C.Stash[static_cast<size_t>(Sword)], WornWeapon), "that he can use");
	Expect(!C.CanMake(SlotNeck) && !C.CanMake(SlotCloak), "jewellery and cloaks are made elsewhere");
	Expect(C.Wear(static_cast<int>(C.Stash.size()) - 1, HeroWarrior, WornWeapon), "put on");
	C.Hero = HeroWarrior;
	const float Power = StatsOf(C.Worn[HeroWarrior][WornWeapon]).Power;
	Expect(C.Raise(-1 - WornWeapon) && C.Worn[HeroWarrior][WornWeapon].Plus == 1 && StatsOf(C.Worn[HeroWarrior][WornWeapon]).Power > Power, "and raised where it is worn");
	Give(C, Iron, 100); C.Bank = 100000000;
	while (C.Raise(-1 - WornWeapon)) {}
	Expect(C.Worn[HeroWarrior][WornWeapon].Plus == MostPlus, "five times and no more");

	// The cauldron.
	C.Level = 15; Give(C, Jelly, 12); Give(C, Iron, 6); Give(C, FirstTrophy + 1, 1);
	Expect(C.Unlock(StationCauldron) && C.Brew(PotionFury) && C.Count(FirstPotion) == Brewed && !C.Brew(PotionStoneskin), "three to a brewing, if there is what it takes");

	// The enchanting table.
	C.Level = 30; Give(C, Wax, 20); Give(C, Stitching, 6); Give(C, FirstTrophy + 3, 1);
	Expect(C.Unlock(StationEnchant), "the table is built");
	Expect(!C.Enchant(-1 - WornWeapon, Mighty), "dust is wanted");
	C.Stash.push_back(Gear(SlotBelt, EArmour::Plate, Rare));
	Expect(C.Break(static_cast<int>(C.Stash.size()) - 1) && C.Count(Dust) == 3, "broken out of what is not wanted");
	Expect(!C.Enchant(-1 - WornWeapon, Warded) && C.Enchant(-1 - WornWeapon, Mighty) && C.Worn[HeroWarrior][WornWeapon].Enchant == Mighty && C.Count(Dust) == 0, "a weapon takes a weapon's enchantment");
	Expect(Takes(SlotHelm, Warded) && Takes(SlotPants, Stalwart) && !Takes(SlotHelm, Keen) && !Takes(SlotNeck, Warded) && !Takes(SlotHat, Stalwart), "each its own");

	// The jeweler's.
	C.Level = 45; Give(C, Iron, 10); Give(C, Wax, 8); Give(C, FirstTrophy + 4, 1);
	Expect(C.Unlock(StationJeweler), "the last is built");
	Give(C, Wax, 4); Give(C, Iron, 3);
	Expect(C.Make(SlotNeck, Random) && C.Stash.back().Slot == SlotNeck && C.Stash.back().Rarity >= Rare, "a necklace");
	Expect(!C.Set(-1 - WornWeapon, FirstGem), "no stone to set");
	Give(C, FirstGem, 1);
	const float Unset = StatsOf(C.Worn[HeroWarrior][WornWeapon]).Power;
	Expect(C.Set(-1 - WornWeapon, FirstGem) && C.Count(FirstGem) == 0 && StatsOf(C.Worn[HeroWarrior][WornWeapon]).Power > Unset, "set, and it tells");

	// With no stash, what is made has to fit in the bag.
	Progress Small; Small.Level = 10; Small.Built[StationForge] = true; Small.Bank = 100000;
	Give(Small, Iron, 5); Give(Small, Wood, 2); Give(Small, 0, 5);
	Expect(static_cast<int>(Small.Stash.size()) == Small.Capacity() && !Small.RoomFor(Plain(0)) && Small.CanMake(SlotWeapon) == false, "a full bag takes nothing more");
}

static void Training()
{
	Progress C;
	Expect(TalentPoints(C.Level) == 0 && !CannotLearn(C, HeroWarrior, 0).empty(), "no points at level 1");
	C.Level = 30;
	Expect(TalentPoints(C.Level) == 15, "a point every second level");
	Expect(!Learn(C, HeroWarrior, 7), "the deep talents are shut");
	Expect(Learn(C, HeroWarrior, 0) && Learn(C, HeroWarrior, 0) && Learn(C, HeroWarrior, 0) && !Learn(C, HeroWarrior, 0) && Learn(C, HeroWarrior, 2) == true, "three ranks, and three points open the next row");
	Expect(CannotLearn(C, HeroWarrior, 10).find("Warlord") != std::string::npos, "each branch counts its own");
	ForgetTalents(C, HeroWarrior);
	Expect(TalentSpent(C, HeroWarrior) == 0, "forgotten");
	C.Level = 60;
	for (int Hero = 0; Hero < HeroCount; ++Hero)
		for (int Branch = 0; Branch < BranchCount; ++Branch)
		{
			Progress D = C;
			for (int Pass = 0; Pass < 4; ++Pass) for (int i = 0; i < BranchTalents; ++i) while (Learn(D, Hero, Branch * BranchTalents + i)) {}
			Expect(D.Talents[Hero][Branch * BranchTalents + 7] == 1, "every branch can be walked to its end");
			Expect(Class(Hero).Name[0] && Class(Hero).Branches[Branch].Name[0], "and is named");
		}
	for (int i = 0; i < BranchTalents; ++i) while (Learn(C, HeroWarrior, BranchTalents + i)) {}
	const HeroBuild B = BuildFor(C, HeroWarrior);
	Expect(B.bRecklessness && B.bBladestorm && !B.bLastStand && B.Crit > 0.059f && B.PowerShare > 0.089f && B.CritDamage > 0.29f, "the warlord's training");
	Expect(CanGoOut(HeroWarrior) && !CanGoOut(HeroMage), "only the warrior goes out");
}

static void Practising()
{
	Battle B;
	B.Reset(0, 0, 0);
	const int Whole_ = B.AddDummy(2.f, 0), Low = B.AddDummy(0, 2.f, 0.2f);
	Expect(B.Use(EAbility::Execute) != nullptr, "no rage yet");
	B.Units[0].Rage = 100; B.Units[0].Target = Low; B.Units[0].bAuto = true;
	Expect(B.Use(EAbility::Execute) == nullptr, "the worn dummy can be executed");
	for (int i = 0; i < 100; ++i) B.Step(0.05f);
	Expect(B.Meter.bRunning && B.Meter.Total > 0 && B.Meter.PerSecond() > 0 && B.Meter.By[static_cast<int>(EAbility::Execute)] > 0 && B.Meter.By[static_cast<int>(EAbility::Count)] > 0, "the blows are counted");
	Expect(B.Units[static_cast<size_t>(Low)].bAlive && B.Units[static_cast<size_t>(Low)].Health == B.Units[static_cast<size_t>(Low)].Stats.Health * 0.2f && B.Units[static_cast<size_t>(Whole_)].bAlive, "and they stand");
	Expect(B.Units[0].Health == B.Units[0].Stats.Health, "and do not hit back");
	const float Rate = B.Meter.PerSecond(), Total = B.Meter.Total;
	B.Units[0].bAuto = false; B.Units[0].Target = -1; B.Units[0].BlowT = -1; B.Units[0].Pending = EAbility::Count;
	for (int i = 0; i < 200; ++i) B.Step(0.05f);
	Expect(!B.Meter.bRunning && B.Meter.Total == Total && !B.InCombat(), "left alone, the count stops");
	B.Units[0].Rage = 100; B.Units[0].Target = Whole_;
	Expect(B.Use(EAbility::Heroic) == nullptr, "again");
	for (int i = 0; i < 40; ++i) B.Step(0.05f);
	Expect(B.Meter.bRunning && B.Meter.Before == Rate && B.Meter.Total < Total, "the next is counted afresh, beside the last");

	// Potions.
	Battle Plain_, Fired;
	Plain_.Reset(0, 0, 0); Fired.Reset(0, 0, 0);
	Plain_.AddDummy(2.f, 0); Fired.AddDummy(2.f, 0);
	Expect(Fired.Drink(PotionFury) == nullptr && Fired.Drink(PotionStoneskin) != nullptr, "one at a time");
	for (Battle* One : {&Plain_, &Fired}) { One->Units[0].Target = 1; One->Units[0].bAuto = true; for (int i = 0; i < 300; ++i) One->Step(0.05f); }
	Expect(Fired.Meter.Total > Plain_.Meter.Total * 1.1f, "fury hits harder");
	Battle Quick;
	Quick.Reset(0, 0, 0); Quick.AddDummy(2.f, 0);
	Quick.Units[0].Target = 1; Quick.Units[0].bAuto = true;
	Expect(Quick.Drink(PotionQuicksilver) == nullptr, "drunk");
	for (int i = 0; i < 300; ++i) Quick.Step(0.05f);
	Expect(Quick.Meter.Total > Plain_.Meter.Total * 1.1f, "quicksilver swings more often");
	Battle Angry;
	Angry.Reset(0, 0, 0);
	Expect(Angry.Drink(PotionRage) == nullptr && Angry.Units[0].Rage == 50.f, "rage at once");
	for (int i = 0; i < 700; ++i) Angry.Step(0.05f);
	Expect(Angry.Drink(PotionStoneskin) == nullptr && Angry.Units[0].StoneT > 0, "and another in time");
}

/** What the build and its abilities do in a fight. */
static float Dealt(const HeroBuild& Build, EAbility Use, float Seconds)
{
	Battle B;
	B.Build = Build;
	B.Reset(0, 0, 0);
	const int A = B.AddGuard(2.f, 0, 3.14159f), C = B.AddGuard(0, 2.f, 0);
	B.Units[0].Rage = 100;
	B.Units[0].Target = A;
	B.Units[0].bAuto = true;
	for (const int Foe_ : {A, C}) B.Units[static_cast<size_t>(Foe_)].Stats.Health = B.Units[static_cast<size_t>(Foe_)].Health = 1000000.f;
	for (int i = 2; i < static_cast<int>(B.Units.size()); ++i) B.Units[static_cast<size_t>(i)].Target = 0;
	if (Use != EAbility::Count) Expect(B.Use(Use) == nullptr, "it can be used");
	const float Start = B.Units[static_cast<size_t>(A)].Health + B.Units[static_cast<size_t>(C)].Health;
	for (float T = 0; T < Seconds; T += 0.05f) { B.Units[0].Health = B.Units[0].Stats.Health; B.Step(0.05f); }
	return Start - B.Units[static_cast<size_t>(A)].Health - B.Units[static_cast<size_t>(C)].Health;
}

static void Fighting()
{
	Battle Plain_;
	Plain_.Reset(0, 0, 0);
	const float Health = Plain_.Units[0].Stats.Health, Power = Plain_.Units[0].Stats.Power;
	Expect(std::string(Plain_.Use(EAbility::Bladestorm)) == "Not learnt", "untaught");
	HeroBuild H;
	H.Health = 100; H.Power = 10; H.HealthShare = 0.1f; H.PowerShare = 0.1f;
	Battle Strong;
	Strong.Build = H;
	Strong.Reset(0, 0, 0);
	Expect(Strong.Units[0].Stats.Health > Health && Strong.Units[0].Health == Strong.Units[0].Stats.Health && Strong.Units[0].Stats.Power > Power, "the build is put on him");
	Strong.AddPaladin(1, 0, 0);
	Expect(Strong.Units[0].Stats.Power > Power && Strong.Units[0].Health == Strong.Units[0].Stats.Health, "and stays on with a paladin at his side");

	HeroBuild Taught;
	Taught.bRecklessness = Taught.bBladestorm = Taught.bLastStand = Taught.bShockwave = true;
	Expect(Dealt(Taught, EAbility::Bladestorm, 4.f) > Dealt(Taught, EAbility::Count, 4.f) * 1.5f, "Bladestorm strikes all about him");
	Expect(Dealt(Taught, EAbility::Recklessness, 10.f) > Dealt(Taught, EAbility::Count, 10.f) * 1.1f, "Recklessness hits harder");
	Expect(Dealt(Taught, EAbility::Shockwave, 1.5f) > 0, "Shockwave lands");
	Battle B;
	B.Build = Taught;
	B.Reset(0, 0, 0);
	B.Units[0].Health = 10;
	Expect(B.Use(EAbility::LastStand) == nullptr && B.Units[0].Health > 10 && B.Units[0].LastStandT > 0, "Last Stand mends him");
}

/** He is better dressed and better taught at every level, and so is everything that wants him dead. */
static void KeepingPace()
{
	int Packs = 0;
	for (int i = 0; i < SpotCount(); ++i) Packs = std::max(Packs, Spot(i).Pack);
	for (const int Level : {30, 60})
	{
		Progress Career; Career.Level = Level;
		Rng Luck; Luck.State = 99u;
		for (int Place = 0; Place < WornCloak; ++Place)
			while (!Career.Worn[HeroWarrior][Place].IsSet()) { const Thing Found = RollGear(Level - 3, Luck); if (CanWear(HeroWarrior, Found, Place)) Career.Worn[HeroWarrior][Place] = Found; }
		for (int Point = 0; Point < TalentPoints(Level); ++Point)
			for (int i = 0; i < TalentCount; ++i) if (Learn(Career, HeroWarrior, (Point % 2 * 8 + i) % TalentCount)) break;
		const HeroBuild Build = BuildFor(Career, HeroWarrior);
		const int N = 8; int Careless = 0, Careful = 0;
		for (int Pack = 1; Pack <= Packs; ++Pack) for (int i = 0; i < N; ++i)
		{
			const unsigned Seed = static_cast<unsigned>(i) * 7919u + static_cast<unsigned>(Pack);
			Careless += Skirmish(Seed, 0.f, Pack, -1, Build, Level).bWon;
			Careful += Skirmish(Seed, 0.95f, Pack, -1, Build, Level).bWon;
		}
		std::printf("level %d: heeding nothing wins %d of %d against packs, paying attention %d\n", Level, Careless, Packs * N, Careful);
		Expect(Careless * 5 < Packs * N * 2, "gear does not save one who heeds nothing");
		Expect(Careful * 20 > Packs * N * 17, "nor is it hopeless for one who does");
	}
}

/** A kill of a kind of enemy, or of a boss. */
static Foe Dead(const char* Id)
{
	Foe F;
	F.Mob = FindMob(Id);
	Expect(F.Mob >= 0, "there is such an enemy");
	F.Model = Mob(F.Mob).Model;
	return F;
}
static Foe DeadBoss(int Which) { Foe F; F.bBoss = true; F.Boss = Which; F.Model = Boss(Which).Model; return F; }
static Quest Make(EQuest Kind, int What, int Need) { Quest Q(Kind, What, Need); Q.Level = 10; Q.Seed = 9; return Q; }

static void Bounties()
{
	// Whatever goes up on the board can be done, says so, and pays.
	int Seen[8] = {};
	for (int Level = 1; Level <= MaxLevel; ++Level) for (unsigned Board = 1; Board < 30; ++Board)
	{
		Progress C;
		C.Level = Level; C.Board = Board; C.Renown = Board % 2 ? 0 : 20;
		C.FillBoard();
		Expect(static_cast<int>(C.Offers.size()) == BoardSize && C.Offers[0].Stars == 1, "a full board, beginning with an easy one");
		for (const Quest& Q : C.Offers)
		{
			++Seen[static_cast<int>(Q.Kind)];
			Expect(IsQuest(Q) && !TitleOf(Q).empty() && !TaskOf(Q).empty() && !TextOf(Q).empty(), "a proper bounty");
			Expect(C.Renown > 0 || Q.Stars < 3, "strangers are not trusted with the hardest");
			const Prize P = PrizeOf(Q, C.Rank());
			Expect(P.Coins > 0 && P.Xp > 0 && P.Renown == Q.Stars && P.Item.IsSet() && P.Count > 0, "with a prize");
			Expect(P.Item.IsGear() || (P.Item.Id < FirstPotion), "which is never a potion");
			Expect(Encode(DecodeQuest(Encode(Q))) == Encode(Q), "and is written down as it is");
			if (Q.Kind != EQuest::Cull) continue;
			// There have to be that many in the castle at once.
			int There = 0;
			Progress Alone; Alone.Chapter = ChapterCount(); Alone.Taken.push_back(Q); Run Delve;
			for (int i = 0; i < SpotCount(); ++i) { Foe F; F.Mob = FindMob(Spot(i).Mob); Slew(Delve, Alone, F); }
			There = Delve.Tally[0];
			Expect(Q.Need >= 2 && There * 3 >= Q.Need * 2 && (Q.Stars == 3 || There >= Q.Need), "enough of them to be found in one run, or for the hardest, two");
		}
	}
	for (int Kind = 1; Kind < 8; ++Kind) Expect(Seen[Kind] > 100, "every kind comes up");

	// Harder pays better.
	Quest Easy = Make(EQuest::Kicks, 0, 4), Hard = Easy;
	Hard.Stars = 3;
	Expect(PrizeOf(Hard, 0).Coins > 2 * PrizeOf(Easy, 0).Coins && PrizeOf(Hard, 0).Item.Rarity >= Rare && PrizeOf(Easy, 5).Coins > PrizeOf(Easy, 0).Coins, "the harder and the better known, the more");

	// What is done counts only once he is out.
	Progress C;
	C.Level = 10; C.Chapter = ChapterCount();
	C.Taken = {Make(EQuest::Cull, 0, 3), Make(EQuest::Hunt, 1, 1), Make(EQuest::Bring, Iron, 2)};
	Run Delve = SetOut(C);
	Slew(Delve, C, Dead("gardener")); Slew(Delve, C, Dead("rosewright")); Slew(Delve, C, Dead("watchman"));
	Expect(Standing(C, &Delve, 0) == 2 && Standing(C, nullptr, 0) == 0 && Standing(C, &Delve, 1) == 0, "those asked for count, and only for now");
	Lose(Delve, C);
	Expect(C.Taken[0].Have == 0 && static_cast<int>(C.Offers.size()) == BoardSize, "dying loses it");
	Delve = SetOut(C);
	Expect(Slew(Delve, C, DeadBoss(0)).empty() && Slew(Delve, C, DeadBoss(1)).size() == 1, "the right boss is told of");
	Slew(Delve, C, Dead("gardener")); Slew(Delve, C, Dead("gardener"));
	Delve.Bag.push_back(Plain(Iron)); Delve.Bag.push_back(Plain(Iron));
	Expect(!C.CanClaim(1), "not before he is out");
	const Haul Out = Extract(Delve, C);
	Expect(Out.Met.size() == 2 && C.Taken[0].Have == 2 && C.Taken[1].IsDone() && C.Taken[2].IsDone(), "getting out keeps it");
	Delve = SetOut(C);
	Expect(Standing(C, &Delve, 2) == 2, "done is done");
	Lose(Delve, C);
	const long long Bank = C.Bank;
	const Prize Owed = C.PrizeFor(1);
	Expect(!C.Claim(0) && C.Claim(1) && C.Bank == Bank + Owed.Coins && C.Renown == Owed.Renown && C.Taken.size() == 2, "and is paid for, once");
	Expect(!C.Claim(5) && !C.Claim(-7) && !C.Take(-1) && !C.Take(99) && !C.GiveUp(9), "nothing that is not there");

	// Materials he took along do not count.
	Progress D;
	D.Chapter = ChapterCount();
	D.Stash = {Plain(Iron), Plain(Iron)};
	D.Taken = {Make(EQuest::Bring, Iron, 2)};
	Delve = SetOut(D);
	Expect(Standing(D, &Delve, 0) == 0, "no carrying the same iron in and out");

	// Those that have to be done in one go.
	Progress E;
	E.Chapter = ChapterCount();
	E.Taken = {Make(EQuest::Heedful, 0, 3), Make(EQuest::Swift, 0, 3), Make(EQuest::Haul, 0, 100)};
	Delve = SetOut(E);
	for (int i = 0; i < 2; ++i) Slew(Delve, E, Dead("footman"));
	Delve.Purse = 60;
	Extract(Delve, E);
	Expect(!E.Taken[0].Have && !E.Taken[1].Have && !E.Taken[2].Have, "half is nothing");
	Delve = SetOut(E);
	for (int i = 0; i < 3; ++i) Slew(Delve, E, Dead("footman"));
	Delve.Purse = 100; Delve.Caught = MostCaught + 1; Delve.Time = 3600;
	Expect(Standing(E, &Delve, 0) == 0 && Standing(E, &Delve, 1) == 0 && Standing(E, &Delve, 2) == 100, "careless and slow");
	Delve.Caught = MostCaught; Delve.Time = 60;
	Expect(Report(Delve, E).size() == 3, "careful and quick");
	Progress K;
	K.Taken = {Make(EQuest::Kicks, 0, 2)};
	Run Kicks; Kicked(Kicks, K);
	Expect(Standing(K, &Kicks, 0) == 1, "kicks are counted");
	Kicks.StartOver();
	Expect(Standing(K, &Kicks, 0) == 0, "until he starts over");

	// Out with nothing in the bag, but with something done.
	Run Bare; Bare.Kills = 1;
	EOut Gone = EOut::No;
	for (int i = 0; i < 100 && Gone != EOut::Out; ++i) Gone = Leave(Bare, 0.1f, true, false, true);
	Expect(Gone == EOut::Out && Bare.Time > 5, "a kill is reason enough to go home");

	// Gear needs room.
	Progress F;
	F.Taken = {Make(EQuest::Hunt, 0, 1)};
	F.Taken[0].Have = 1;
	while (static_cast<int>(F.Stash.size()) < F.Capacity()) F.Stash.push_back(Plain(0));
	Expect(!F.CanClaim(0) && !F.Claim(0) && F.Taken.size() == 1, "no room, no prize lost");
}

static void Story()
{
	// From one end to the other, and every chapter is about somebody who is there.
	Progress C;
	for (int i = 0; i < ChapterCount(); ++i)
	{
		const Quest& Q = Chapter(i).Task;
		Expect(C.Chapter == i && IsQuest(Q) && !C.CanClaim(TheStory), "the next chapter");
		Run Delve = SetOut(C);
		for (int Spot_ = 0; Spot_ < SpotCount(); ++Spot_) { Foe F; F.Mob = FindMob(Spot(Spot_).Mob); Slew(Delve, C, F); }
		for (int Who = 0; Who < BossCount(); ++Who) if (Who != Unbuilt) Slew(Delve, C, DeadBoss(Who));
		Lose(Delve, C);
		Expect(C.ChapterDone() && C.PrizeFor(TheStory).Item.Rarity >= Chapter(i).Rarity, "counts even if he dies");
		Progress Again;
		Again.Load(C.Save());
		Expect(Again.Save() == C.Save() && Again.ChapterDone(), "and is kept");
		Expect(C.Claim(TheStory), "and pays");
		C.Stash.clear();
	}
	Expect(C.Chapter == ChapterCount() && !C.Claim(TheStory) && C.PrizeFor(TheStory).Count == 0, "and then it is over");

	// Nonsense in the file does no harm.
	Progress Bad;
	Bad.Load("taken=1.99.3.0.1.1.1,2.5.1.0.1.1.1,nonsense,1.0.3.9.1.1.7,..,1.0.-3.0.1.1.1,3.13.2.0.2.10.5,4.0.100.0.1.1.1,5.0.4.0.1.1.1;offers=;chapter=900;renown=-5;board=99999999999999;chapterhave=-3;");
	Expect(Bad.Taken.size() == MostTaken && Bad.Taken[0].Have == 3 && Bad.Chapter == ChapterCount() && Bad.Renown == 0 && Bad.ChapterHave == 0, "only what makes sense is read");
	Expect(Bad.Rank() == 0 && RankStart(RankCount - 1) > RankStart(1), "ranks");
}

int main()
{
	Bounties(); Story();
	KeepingPace();
	Money_(); Levels(); Pieces(); Kept(); Drops(); Bag(); GettingOut(); Dressing(); Armory(); Training(); Fighting(); Practising();
	std::printf("loot ok\n");
}
