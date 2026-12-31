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
	/** Three treasures for each tier of levels, the commonest first, then the two supplies. */
	const ItemDef Items[] = {
		{"Pewter Spoon", EKind::Treasure, 40, 0, PicSpoon}, {"Brass Candlestick", EKind::Treasure, 80, 0, PicCandle}, {"Copper Signet", EKind::Treasure, 120, 0, PicRing},
		{"Silver Goblet", EKind::Treasure, 300, 0, PicGoblet}, {"Steward's Medallion", EKind::Treasure, 500, 0, PicMedal}, {"Bound Prayer Book", EKind::Treasure, 800, 0, PicTome},
		{"Silver Candelabrum", EKind::Treasure, 5000, 0, PicCandle}, {"Cut Garnet", EKind::Treasure, 8000, 0, PicGem}, {"Jewelled Goblet", EKind::Treasure, 12000, 0, PicGoblet},
		{"Signet of the Hollow King", EKind::Treasure, 30000, 0, PicRing}, {"Illuminated Grimoire", EKind::Treasure, 50000, 0, PicTome}, {"Heart Ruby", EKind::Treasure, 80000, 0, PicGem},
		{"Linen Bandage", EKind::Bandage, 0, 0.25f, PicBandage}, {"Healing Draught", EKind::Draught, 0, 0.6f, PicDraught}};

	bool IsItem(int Id) { return Id >= 0 && Id < ItemCount(); }
	bool IsSupply(int Id) { return Items[Id].Kind != EKind::Treasure; }
	float Across(float X, float Y) { return std::sqrt(X * X + Y * Y); }
}

int ItemCount() { return static_cast<int>(sizeof(Items) / sizeof(Items[0])); }
const ItemDef& Item(int Id) { return Items[IsItem(Id) ? Id : 0]; }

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

int Progress::Capacity() const { return Level < ExtraFrom ? BaseSlots[Tier(Level)] : BaseSlots[2] + Bought; }

long long Progress::SlotPrice() const
{
	if (Level < ExtraFrom || Bought >= ExtraSlots) return 0;
	return static_cast<long long>(10 + 5 * Bought) * PerGold;
}

bool Progress::BuySlot()
{
	const long long Price = SlotPrice();
	if (Price <= 0 || Bank < Price) return false;
	Bank -= Price;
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

std::string Progress::Save() const
{
	std::string Text = "level=" + std::to_string(Level) + ";xp=" + std::to_string(Xp) + ";bank=" + std::to_string(Bank) + ";bought=" + std::to_string(Bought) + ";kit=";
	for (const int Id : Kit) Text += std::to_string(Id) + ",";
	return Text + ";";
}

void Progress::Load(const std::string& Text)
{
	size_t At = 0;
	while (At < Text.size())
	{
		const size_t End = std::min(Text.find(';', At), Text.size()), Equals = Text.find('=', At);
		if (Equals != std::string::npos && Equals < End)
		{
			const std::string Name = Text.substr(At, Equals - At), Value = Text.substr(Equals + 1, End - Equals - 1);
			const long long Number = std::atoll(Value.c_str());
			const auto Within = [&](int Low, int High) { return static_cast<int>(std::max<long long>(Low, std::min<long long>(High, Number))); };
			if (Name == "level") Level = Within(1, MaxLevel);
			else if (Name == "xp") Xp = Within(0, 1000000);
			else if (Name == "bank") Bank = std::max(0LL, Number);
			else if (Name == "bought") Bought = Within(0, ExtraSlots);
			else if (Name == "kit")
			{
				Kit.clear();
				for (size_t From = 0; From < Value.size() && static_cast<int>(Kit.size()) < MostSlots;)
				{
					const size_t Comma = std::min(Value.find(',', From), Value.size());
					const int Id = std::atoi(Value.substr(From, Comma - From).c_str());
					if (Comma > From && IsItem(Id) && IsSupply(Id)) Kit.push_back(Id);
					From = Comma + 1;
				}
			}
		}
		At = End + 1;
	}
}

Pile Roll(int Level, bool bBoss, Rng& Random)
{
	// Moderate copper, a little silver, a lot of silver, then a little gold.
	const int Low[4] = {20, 100, 4000, 10000}, High[4] = {60, 400, 8000, 30000};
	const int T = Tier(Level);
	Pile P;
	if (bBoss || Random.Next() < 0.75f) P.Coins = static_cast<long long>(Low[T] + Random.Next() * (High[T] - Low[T])) * (bBoss ? 3 : 1);
	const int First = T * 3;
	if (bBoss)
	{
		for (int i = 0; i < 2; ++i) P.Items.push_back(First + (Random.Next() < 0.6f ? 1 : 2));
		P.Items.push_back(ItemDraught);
		return P;
	}
	if (Random.Next() < 0.3f)
	{
		const float Which = Random.Next();
		P.Items.push_back(First + (Which < 0.6f ? 0 : Which < 0.9f ? 1 : 2));
	}
	if (Random.Next() < 0.12f) P.Items.push_back(Random.Next() < 0.75f ? ItemBandage : ItemDraught);
	return P;
}

bool Run::Carrying() const
{
	if (Purse > 0) return true;
	for (const int Id : Bag) if (!IsSupply(Id)) return true;
	return false;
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

float Use(Run& Delve, int Index)
{
	if (Index < 0 || Index >= static_cast<int>(Delve.Bag.size()) || Delve.HealWait > 0) return 0;
	const int Id = Delve.Bag[static_cast<size_t>(Index)];
	if (!IsSupply(Id)) return 0;
	Delve.Bag.erase(Delve.Bag.begin() + Index);
	Delve.HealWait = HealRest;
	return Items[Id].Heal;
}

int BestHeal(const Run& Delve, float Missing)
{
	// The smallest that makes him whole, or failing that the biggest he has.
	int Best = -1;
	float BestHeals = 0;
	for (int i = 0; i < static_cast<int>(Delve.Bag.size()); ++i)
	{
		const float Heals = Items[Delve.Bag[static_cast<size_t>(i)]].Heal;
		if (Heals <= 0) continue;
		const bool bEnough = Heals >= Missing, bBestEnough = BestHeals >= Missing;
		if (Best < 0 || (bEnough && (!bBestEnough || Heals < BestHeals)) || (!bEnough && !bBestEnough && Heals > BestHeals)) { Best = i; BestHeals = Heals; }
	}
	return Best;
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
	std::vector<int> Kept;
	for (const int Id : Delve.Bag)
	{
		if (IsSupply(Id)) Kept.push_back(Id);
		else { Out.Goods += Items[Id].Value; ++Out.Items; }
	}
	Career.Bank += Out.Coins + Out.Goods;
	Career.Kit = Kept;
	Delve.Bag = Kept;
	Delve.Purse = 0;
	Delve.Leaving = 0;
	return Out;
}

Haul Lose(Run& Delve, Progress& Career, bool bAll)
{
	Haul Gone;
	Gone.Coins = Delve.Purse;
	std::vector<int> Kept;
	for (const int Id : Delve.Bag)
	{
		if (IsSupply(Id) && !bAll) { Kept.push_back(Id); continue; }
		Gone.Goods += Items[Id].Value;
		++Gone.Items;
	}
	if (bAll) Career.Kit.clear();
	Delve.Bag = Kept;
	Delve.Purse = 0;
	Delve.Leaving = 0;
	return Gone;
}
}
}
