// The story, the bounties on the armory's board, and what both pay. Declared in EidolonLoot.h.
#include "EidolonLoot.h"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <cstring>

namespace Eidolon
{
namespace Loot
{
namespace
{
	/** Enemies a bounty can ask for together. */
	struct FamilyDef { const char* Title; const char* Who; const char* Text; const char* Ids[4]; };
	const FamilyDef Families[] = {
		{"Pruning", "gardeners and rosewrights", "They keep the hedges high so that nobody sees in. Thin them out.", {"gardener", "rosewright"}},
		{"The Night Watch", "watchmen and dog handlers", "Every lantern on the wall is an eye. Put some of them out.", {"watchman", "handler"}},
		{"Below Stairs", "kitchen and cellar servants", "They know what goes into the pots, and they serve it all the same.", {"potboy", "housemaid", "cellarman", "herbalist"}},
		{"The House Colours", "house guards, footmen and sergeants", "Whoever wears those colours took the lord's silver. Collect it.", {"houseguard", "footman", "sergeant"}},
		{"Cut the Strings", "archers and groundskeepers", "Nobody crosses that lawn while they have arrows left.", {"groundskeeper", "archer"}},
		{"Unlettered", "magisters, chaplains and librarians", "What they read aloud in there should have stayed shut.", {"magister", "chaplain", "librarian"}},
		{"Court Manners", "duellists and ladies-in-waiting", "The court still dances every night. Nobody remembers when the music stopped.", {"duellist", "courtier"}},
		{"Short of Keepers", "undercroft wardens", "Big, patient, and fond of the work. Leave fewer of them.", {"hookwarden", "bloatwarden", "fleshwarden"}},
		{"Something in the Drains", "slimes", "It gets into the wells. Only the whole ones count, not what falls off them.", {"sludge", "greatsludge", "tallow", "offal"}}};
	const int FamilyCount = static_cast<int>(sizeof(Families) / sizeof(Families[0]));

	const ChapterDef Chapters[] = {
		{"Over the Wall", "Hollowmoor shut its gates a year ago, and nobody has come out. The watch still walks the gardens. See whether they bleed.", {EQuest::Cull, 1, 4}, Uncommon},
		{"The Gatewarden", "Rusk holds the gate and every key to it. There is no way in but through him.", {EQuest::Hunt, 0, 1}, Uncommon},
		{"Sour Wine", "The cellars are still being filled, though no carts come. Ask Cellarer Gristle with what.", {EQuest::Hunt, 1, 1}, Uncommon},
		{"The Hunt Comes Home", "Brannoc's hounds have gone quiet. He has found them something better to chase.", {EQuest::Hunt, 2, 1}, Rare},
		{"The Last Song", "Dame Ysolde has sung for the court without a breath since the gates were shut. Let her stop.", {EQuest::Hunt, 3, 1}, Rare},
		{"Down the Drain", "Whatever the lord has been doing runs downhill. So does everything else. Go under the castle.", {EQuest::Cull, 8, 6}, Rare},
		{"The Butcher's Bill", "Warden Grole hangs up those who are brought down here. He has never been short of work.", {EQuest::Hunt, 6, 1}, Rare},
		{"What Rose to the Top", "All that was poured away has been gathering for a year, and it has begun to move.", {EQuest::Hunt, 9, 1}, Rare},
		{"The Final Count", "Harrow keeps the book of everyone who came down the stairs. Close it.", {EQuest::Hunt, 7, 1}, Epic},
		{"Grave Goods", "Sexton Vael buries nobody. He puts them by. Without him, the dead of Hollowmoor may lie still.", {EQuest::Hunt, 8, 1}, Epic},
		{"King of an Empty House", "Lord Malreth traded his people for a crown, one by one. He is the only one left who has not paid.", {EQuest::Hunt, 4, 1}, Epic}};

	const int RankFrom[RankCount] = {0, 4, 10, 20, 35, 60};
	const char* const RankNames[RankCount] = {"Stranger", "Hireling", "Trusted hand", "Proven blade", "Bane of Hollowmoor", "Legend"};

	int AnyOf(Rng& R, int Count) { return std::min(Count - 1, static_cast<int>(R.Next() * static_cast<float>(Count))); }
	/** How many of a family there are in the whole castle. */
	int Abroad(int Family)
	{
		int N = 0;
		for (int i = 0; i < SpotCount(); ++i) for (const char* Id : Families[Family].Ids) N += Id && std::strcmp(Id, Spot(i).Mob) == 0;
		return N;
	}
	/** Roughly what one ordinary enemy carries, which everything paid in money is measured by. */
	long long Worth(int Level) { const long long Each[4] = {30, 190, 4500, 15000}; return Each[Tier(Level)]; }
	int Minutes(const Quest& Q) { return 4 + 2 * Q.Stars; }
	/** Whether one run has to do it all. */
	bool InOne(EQuest Kind) { return Kind == EQuest::Haul || Kind == EQuest::Heedful || Kind == EQuest::Swift; }

	bool Wanted(const Quest& Q, const Foe& Killed)
	{
		if (Q.Kind == EQuest::Hunt) return Killed.bBoss && Killed.Boss == Q.What;
		if (Q.Kind != EQuest::Cull || Killed.bBoss || Killed.Mob < 0) return false;
		for (const char* Id : Families[Q.What].Ids) if (Id && std::strcmp(Id, Mob(Killed.Mob).Id) == 0) return true;
		return false;
	}

	int BroughtAlong(const Run& Delve, int Item_)
	{
		int N = 0;
		for (const Thing& T : Delve.Brought) N += !T.IsGear() && T.Id == Item_;
		return N;
	}

	/** What this run adds to one that has been taken, should he get out now. */
	int Adds(const Quest& Q, const Run& Delve, int Place)
	{
		switch (Q.Kind)
		{
		case EQuest::Cull: case EQuest::Hunt: case EQuest::Kicks: return Delve.Tally[Place];
		case EQuest::Bring: return std::max(0, Carried(Delve, Q.What) - BroughtAlong(Delve, Q.What));
		case EQuest::Haul: return static_cast<int>(std::min<long long>(Delve.Purse, Q.Need));
		case EQuest::Heedful: return Delve.Caught > MostCaught ? 0 : Delve.Kills;
		case EQuest::Swift: return Delve.Time > static_cast<float>(Minutes(Q)) * 60.f ? 0 : Delve.Kills;
		case EQuest::None: break;
		}
		return 0;
	}

	Thing GearPrize(int Level, int AtLeast, Rng& R)
	{
		Thing T;
		for (int i = 0; i < 40; ++i) // something the warrior, who earned it, can wear
		{
			T = RollGear(Level, R);
			if (CanWear(HeroWarrior, T, PlaceOf(T.Slot))) break;
		}
		T.Rarity = std::max(T.Rarity, AtLeast);
		return T;
	}
}

int ChapterCount() { return static_cast<int>(sizeof(Chapters) / sizeof(Chapters[0])); }
const ChapterDef& Chapter(int Index) { return Chapters[std::max(0, std::min(Index, ChapterCount() - 1))]; }
const char* RankName(int Rank) { return RankNames[std::max(0, std::min(Rank, RankCount - 1))]; }
int RankStart(int Rank) { return RankFrom[std::max(0, std::min(Rank, RankCount - 1))]; }

bool IsQuest(const Quest& Q)
{
	if (Q.Need < 1 || Q.Have < 0 || Q.Stars < 1 || Q.Stars > 3 || Q.Level < 1 || Q.Level > MaxLevel) return false;
	switch (Q.Kind)
	{
	case EQuest::Cull: return Q.What >= 0 && Q.What < FamilyCount;
	case EQuest::Hunt: return Q.What >= 0 && Q.What < BossCount() && Q.What != Unbuilt;
	case EQuest::Bring: return Q.What >= FirstMaterial && Q.What < FirstMaterial + MaterialCount;
	case EQuest::Haul: case EQuest::Kicks: case EQuest::Heedful: case EQuest::Swift: return true;
	case EQuest::None: break;
	}
	return false;
}

std::string TitleOf(const Quest& Q)
{
	switch (Q.Kind)
	{
	case EQuest::Cull: return Families[Q.What].Title;
	case EQuest::Hunt: return std::string("Wanted: ") + Boss(Q.What).Title;
	case EQuest::Bring: return std::string("Wanted: ") + Item(Q.What).Name;
	case EQuest::Haul: return "A Fat Purse";
	case EQuest::Kicks: return "Hold Your Tongue";
	case EQuest::Heedful: return "Light on Your Feet";
	case EQuest::Swift: return "In and Out";
	case EQuest::None: break;
	}
	return "";
}

std::string TaskOf(const Quest& Q)
{
	const std::string N = std::to_string(Q.Need);
	switch (Q.Kind)
	{
	case EQuest::Cull: return "Kill " + N + " " + Families[Q.What].Who;
	case EQuest::Hunt: return std::string("Kill ") + Boss(Q.What).Title;
	case EQuest::Bring: return "Bring out " + N + " of these: " + Item(Q.What).Name;
	case EQuest::Haul: return "Get out with " + Money(Q.Need) + " from one run";
	case EQuest::Kicks: return "Break off " + N + " spells or attacks before they land";
	case EQuest::Heedful: return "Kill " + N + " in one run, caught by no more than " + std::to_string(MostCaught) + " blows you were warned of";
	case EQuest::Swift: return "Kill " + N + " and be out within " + std::to_string(Minutes(Q)) + " minutes";
	case EQuest::None: break;
	}
	return "";
}

std::string TextOf(const Quest& Q)
{
	switch (Q.Kind)
	{
	case EQuest::Cull: return Families[Q.What].Text;
	case EQuest::Hunt: return "There is a price on this one. Whoever put it up has asked not to be named.";
	case EQuest::Bring: return "Good stuff is going to waste in there. Any condition.";
	case EQuest::Haul: return "A moneylender bets you will get greedy and never come back.";
	case EQuest::Kicks: return "Half of what they know is words. Stop them halfway through.";
	case EQuest::Heedful: return "They raise an arm, they draw a breath, and fools stand there to see what comes.";
	case EQuest::Swift: return "The one who pays for this has a boat waiting, and a short temper.";
	case EQuest::None: break;
	}
	return "";
}

Prize PrizeOf(const Quest& Q, int Rank)
{
	Prize P;
	if (!IsQuest(Q)) return P;
	const int Kills[3] = {6, 12, 22}, Lessons[3] = {3, 6, 11};
	P.Coins = Worth(Q.Level) * Kills[Q.Stars - 1] * (10 + Rank) / 10;
	P.Xp = XpForKill(Q.Level, false) * Lessons[Q.Stars - 1];
	P.Renown = Q.Stars;
	Rng R;
	R.State = Q.Seed;
	const float Luck = R.Next();
	P.Count = 1;
	if (Q.Stars == 3) P.Item = Tier(Q.Level) == 3 && Luck < 0.4f ? Plain(FirstGem + AnyOf(R, GemCount)) : GearPrize(Q.Level, Rare, R);
	else if (Q.Stars == 2 && Luck < 0.5f) P.Item = GearPrize(Q.Level, Uncommon, R);
	else { P.Item = Plain(FirstMaterial + AnyOf(R, MaterialCount)); P.Count = Q.Stars == 2 ? 4 : 2; }
	return P;
}

Prize PrizeOfChapter(int Index, int Level)
{
	Prize P;
	if (Index < 0 || Index >= ChapterCount()) return P;
	P.Coins = Worth(Level) * (12 + 4 * Index);
	P.Xp = XpForKill(Level, true);
	P.Count = 1;
	Rng R;
	R.State = 7919u * static_cast<unsigned>(Index + 1);
	P.Item = GearPrize(Level, Chapters[Index].Rarity, R);
	return P;
}

int Progress::Rank() const
{
	int R = 0;
	while (R + 1 < RankCount && Renown >= RankFrom[R + 1]) ++R;
	return R;
}

void Progress::FillBoard()
{
	Board = Board * 69069u + 12345u;
	Rng R;
	R.State = Board;
	Offers.clear();
	const auto Known = [&](const Quest& Q)
	{
		for (const std::vector<Quest>* List : {&Offers, &Taken}) for (const Quest& Other : *List) if (Other.Kind == Q.Kind && (InOne(Q.Kind) || Q.Kind == EQuest::Kicks || Other.What == Q.What)) return true;
		return false;
	};
	for (int Tries = 0; static_cast<int>(Offers.size()) < BoardSize && Tries < 200; ++Tries)
	{
		Quest Q;
		// The first is always an easy one. The hardest are kept for those who have made a name.
		Q.Stars = Offers.empty() ? 1 : Rank() == 0 ? 1 + AnyOf(R, 2) : 1 + AnyOf(R, 3);
		Q.Level = Level;
		Q.Seed = static_cast<unsigned>(R.Next() * 2147480000.f) + 1u;
		const int i = Q.Stars - 1;
		const float Which = R.Next();
		const auto Of = [i](int A, int B, int C) { return i == 0 ? A : i == 1 ? B : C; };
		if (Which < 0.34f)
		{
			Q.Kind = EQuest::Cull;
			Q.What = AnyOf(R, FamilyCount);
			Q.Need = std::max(2, Abroad(Q.What) * Of(7, 14, 28) / 20); // a third of them, most of them, or more than one run's worth
		}
		else if (Which < 0.5f)
		{
			Q.Kind = EQuest::Hunt;
			Q.What = AnyOf(R, BossCount());
			if (Q.What == Unbuilt || Offers.empty()) continue;
			Q.Stars = Q.What < 4 ? 2 : 3;
			if (Q.Stars == 3 && Rank() == 0) continue;
		}
		else if (Which < 0.64f) { Q.Kind = EQuest::Bring; Q.What = FirstMaterial + AnyOf(R, MaterialCount); Q.Need = Of(2, 4, 7); }
		else if (Which < 0.73f) { Q.Kind = EQuest::Haul; Q.Need = static_cast<int>(Worth(Level) * Of(5, 10, 18)); }
		else if (Which < 0.82f) { Q.Kind = EQuest::Kicks; Q.Need = Of(4, 8, 12); }
		else if (Which < 0.91f) { Q.Kind = EQuest::Heedful; Q.Need = Of(4, 8, 13); }
		else { Q.Kind = EQuest::Swift; Q.Need = Of(4, 8, 13); }
		if (!Known(Q)) Offers.push_back(Q);
	}
}

bool Progress::Take(int Index)
{
	if (Index < 0 || Index >= static_cast<int>(Offers.size()) || static_cast<int>(Taken.size()) >= MostTaken) return false;
	Taken.push_back(Offers[static_cast<size_t>(Index)]);
	Offers.erase(Offers.begin() + Index);
	return true;
}

bool Progress::GiveUp(int Index)
{
	if (Index < 0 || Index >= static_cast<int>(Taken.size())) return false;
	Taken.erase(Taken.begin() + Index);
	return true;
}

bool Progress::ChapterDone() const { return Chapter < ChapterCount() && ChapterHave >= Chapters[Chapter].Task.Need; }

Prize Progress::PrizeFor(int Which) const
{
	if (Which == TheStory) return PrizeOfChapter(Chapter, Level);
	return Which >= 0 && Which < static_cast<int>(Taken.size()) ? PrizeOf(Taken[static_cast<size_t>(Which)], Rank()) : Prize();
}

bool Progress::CanClaim(int Which) const
{
	if (Which == TheStory ? !ChapterDone() : Which < 0 || Which >= static_cast<int>(Taken.size()) || !Taken[static_cast<size_t>(Which)].IsDone()) return false;
	const Prize P = PrizeFor(Which);
	return Stashed() ? RoomFor(P.Item) : static_cast<int>(Stash.size()) + P.Count <= Capacity();
}

bool Progress::Claim(int Which)
{
	if (!CanClaim(Which)) return false;
	const Prize P = PrizeFor(Which);
	if (Which == TheStory) { ++Chapter; ChapterHave = 0; }
	else Taken.erase(Taken.begin() + Which);
	Bank += P.Coins;
	Renown += P.Renown;
	for (int i = 0; i < P.Count; ++i) Stash.push_back(P.Item);
	GainXp(P.Xp);
	return true;
}

int Standing(const Progress& Career, const Run* Delve, int Which)
{
	if (Which == TheStory) return Career.Chapter < ChapterCount() ? std::min(Career.ChapterHave, Chapters[Career.Chapter].Task.Need) : 0;
	if (Which < 0 || Which >= static_cast<int>(Career.Taken.size())) return 0;
	const Quest& Q = Career.Taken[static_cast<size_t>(Which)];
	return std::min(Q.Need, Q.Have + (Delve && !Q.IsDone() ? Adds(Q, *Delve, Which) : 0));
}

std::string StandingText(const Quest& Q, int Have)
{
	if (Q.Kind == EQuest::Haul) return Money(Have) + " / " + Money(Q.Need);
	return std::to_string(Have) + " / " + std::to_string(Q.Need);
}

std::vector<std::string> Slew(Run& Delve, Progress& Career, const Foe& Killed)
{
	std::vector<std::string> News;
	int Before[MostTaken] = {};
	for (int i = 0; i < static_cast<int>(Career.Taken.size()); ++i) Before[i] = Standing(Career, &Delve, i);
	++Delve.Kills;
	if (Career.Chapter < ChapterCount() && !Career.ChapterDone())
	{
		Quest Q = Chapters[Career.Chapter].Task;
		if (Wanted(Q, Killed) && ++Career.ChapterHave >= Q.Need) News.push_back(std::string(Chapters[Career.Chapter].Title) + " is done. Your reward is waiting in the armory.");
	}
	for (int i = 0; i < static_cast<int>(Career.Taken.size()); ++i)
	{
		const Quest& Q = Career.Taken[static_cast<size_t>(i)];
		if (Q.IsDone()) continue;
		if (Wanted(Q, Killed)) ++Delve.Tally[i];
		if (Before[i] < Q.Need && Standing(Career, &Delve, i) >= Q.Need) News.push_back("Bounty met: " + TitleOf(Q) + ". Get out alive for it to count.");
	}
	return News;
}

void Kicked(Run& Delve, const Progress& Career)
{
	for (size_t i = 0; i < Career.Taken.size(); ++i) Delve.Tally[i] += Career.Taken[i].Kind == EQuest::Kicks;
}

std::vector<std::string> Report(const Run& Delve, Progress& Career)
{
	std::vector<std::string> Met;
	for (int i = 0; i < static_cast<int>(Career.Taken.size()); ++i)
	{
		Quest& Q = Career.Taken[static_cast<size_t>(i)];
		if (Q.IsDone()) continue;
		const int More = Adds(Q, Delve, i);
		if (!InOne(Q.Kind)) Q.Have = std::min(Q.Need, Q.Have + More);
		else if (More >= Q.Need) Q.Have = Q.Need;
		if (Q.IsDone()) Met.push_back(TitleOf(Q));
	}
	return Met;
}

std::string Encode(const Quest& Q)
{
	std::string Text;
	for (const long long N : {static_cast<long long>(Q.Kind), static_cast<long long>(Q.What), static_cast<long long>(Q.Need), static_cast<long long>(Q.Have), static_cast<long long>(Q.Stars), static_cast<long long>(Q.Level), static_cast<long long>(Q.Seed)})
		Text += (Text.empty() ? "" : ".") + std::to_string(N);
	return Text;
}

Quest DecodeQuest(const std::string& Text)
{
	long long N[7] = {};
	const char* At = Text.c_str();
	for (int i = 0; i < 7; ++i)
	{
		char* End = nullptr;
		N[i] = std::strtoll(At, &End, 10);
		if (End == At || N[i] < 0 || N[i] > 4294967295LL || (i < 6 && *End != '.')) return Quest();
		At = End + 1;
	}
	Quest Q;
	if (N[0] < 1 || N[0] > static_cast<long long>(EQuest::Swift) || N[2] > 1000000000 || N[1] > 1000) return Q;
	Q.Kind = static_cast<EQuest>(N[0]); Q.What = static_cast<int>(N[1]); Q.Need = static_cast<int>(N[2]);
	Q.Have = static_cast<int>(std::min(N[3], N[2])); Q.Stars = static_cast<int>(std::min(N[4], 9LL)); Q.Level = static_cast<int>(std::min(N[5], 999LL)); Q.Seed = static_cast<unsigned>(N[6]);
	return IsQuest(Q) ? Q : Quest();
}
}
}
