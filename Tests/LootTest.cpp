// Checks money, levels, gear, what is kept between runs, talents, the armory and the business of getting out.
#include "../Source/Eidolon/Core/EidolonTalents.h"

#include <cstdio>
#include <cstdlib>
#include <string>

using namespace Eidolon;
using namespace Eidolon::Loot;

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
	Expect(P.Capacity() == 24 && P.SlotPrice() == 10 * PerGold && !P.BuySlot(), "from 45 a slot costs 10 gold");
	P.Bank = 25 * PerGold;
	Expect(P.BuySlot() && P.Capacity() == 25 && P.Bank == 15 * PerGold && P.SlotPrice() == 15 * PerGold, "and each costs more than the last");
	P.Bank = 100000LL * PerGold;
	while (P.BuySlot()) {}
	P.Ranks[UpSatchel] = MaxRank;
	Expect(P.Capacity() == MostSlots && P.SlotPrice() == 0, "up to 36, and six more from the stitching bench");

	Progress Q;
	Expect(Q.GainXp(XpToNext(1) - 1) == 0 && Q.Level == 1, "not quite");
	Expect(Q.GainXp(1) == 1 && Q.Level == 2 && Q.Xp == 0, "a level");
	Expect(Q.GainXp(100000000) == MaxLevel - 2 && Q.Level == MaxLevel && Q.Xp == 0, "and no further than 60");
	Progress Taught; Taught.Ranks[UpTraining] = 3; Taught.GainXp(100);
	Expect(Taught.Xp + (Taught.Level - 1) * XpToNext(1) >= 130, "the training dummy adds experience");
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
	A.Ranks[UpShelves] = 2;
	Progress B; B.Load(A.Save());
	Expect(B.Save() == A.Save() && B.Stash.size() == 3 && B.Stash[1].Seed == 4000000000u && B.Worn[HeroDruid][WornTrinket2].Seed == 4294967295u, "what is saved comes back");
	Expect(A.Save().find('\n') == std::string::npos, "on one line");
	Progress C; C.Load("level=999;xp=-5;bank=-1;bought=99;hero=40;stash=i99,abc,,g9.9.9.9.9,g0.0,i13;ranks=9,9;worn3=g0.0.0.1.1;talents0=9;rubbish");
	Expect(C.Level == MaxLevel && C.Xp == 0 && C.Bank == 0 && C.Bought == ExtraSlots && C.Hero == HeroCount - 1 && C.Stash.size() == 1 && C.Stash[0].Id == 13, "a damaged file does no harm");
	Expect(C.Ranks[0] == MaxRank && C.Talents[0][0] == 3 && !C.Worn[HeroMage][WornHelm].IsSet(), "and nobody is put in what he cannot wear");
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
				Expect(Item(Got.Id).Kind == EKind::Treasure && Got.Id >= T * 3 && Got.Id < T * 3 + 3, "treasure suits the tier too");
			}
		}
		Expect(Coined > 1300 && Coined < 1700 && Materials > 650 && Materials < 950 && Pieces_ > 80 && Pieces_ < 220, "most carry coins, some materials, a few gear");
		const Pile Boss = Roll(Career, {4, true, "Malreth"}, Random);
		Expect(Boss.Coins >= 3 * Low[T] && Boss.Items.size() >= 3 && Boss.Items[0].Id == FirstTrophy + 4 && Boss.Items[2].IsGear(), "a boss has his trophy and a piece of gear");
	}
	Progress Charted; Charted.Ranks[UpCharts] = 3;
	int Found = 0;
	for (int i = 0; i < 4000; ++i) for (const Thing& T : Roll(Charted, {-1, false, "Guard"}, Random).Items) Found += T.IsGear();
	Expect(Found > 400, "the chart table finds more gear");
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

	Delve.Bag = std::vector<Thing>(30, Gear(SlotBelt)); Delve.Bag.push_back(Plain(Wood));
	const Haul Full = Extract(Delve, Career);
	Expect(Full.Sold == 7 && Career.GearStored() == 24 && Career.Count(Wood) == 1 && Career.Bank == 1000 + Full.SoldFor, "gear that will not fit is sold");

	Delve.Bag = {Plain(1), Gear(SlotHelm)}; Delve.Purse = 30;
	const long long Bank = Career.Bank;
	const size_t Stashed = Career.Stash.size();
	const Haul Dead = Lose(Delve);
	Expect(Dead.Items == 2 && Dead.Coins == 30 && Delve.Bag.empty() && Career.Bank == Bank && Career.Stash.size() == Stashed, "death takes what is carried and nothing else");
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
	const long long Price = C.Price(C.Stash[0]);
	C.Ranks[UpScales] = 2;
	Expect(C.Price(C.Stash[0]) > Price && C.Sell(0) && C.Bank == Price * 12 / 10, "the scales fetch a better price");
}

static void Armory()
{
	Progress C;
	Expect(!C.CanBuild(UpWeapons), "nothing to build with");
	C.Bank = 1000;
	C.Stash = {Plain(Iron), Plain(Wood), Plain(Iron), Plain(0), Plain(Iron), Plain(Wood)};
	Expect(C.Build(UpWeapons) && C.Ranks[UpWeapons] == 1 && C.Bank == 800 && C.Stash.size() == 1 && C.Stash[0].Id == 0, "the materials and money are spent");
	Expect(BuildFor(C, HeroWarrior).PowerShare > 0.029f, "and it helps");
	Expect(!C.Build(UpWeapons), "the next rank wants more, and a trophy");
	for (int U = 0; U < UpgradeCount; ++U)
		for (int R = 0; R < MaxRank; ++R)
		{
			Expect(Upgrade(U).Cost[R] > 0 && Upgrade(U).Needs[R][0].Count > 0, "every rank costs something");
			for (const Need& N : Upgrade(U).Needs[R]) Expect(N.Count == 0 || Item(N.Item).Kind != EKind::Treasure, "in materials and trophies");
		}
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

int main()
{
	Money_(); Levels(); Pieces(); Kept(); Drops(); Bag(); GettingOut(); Dressing(); Armory(); Training(); Fighting();
	std::printf("loot ok\n");
}
