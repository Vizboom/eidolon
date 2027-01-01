#include "EidolonTalents.h"

#include <algorithm>

namespace Eidolon
{
namespace Loot
{
namespace
{
	const ClassDef Classes[HeroCount] = {
		{"Warrior", "Steel and stubbornness. Hold the line, or break the enemy's.", {
			{"Bulwark", "Tank", "Sword and shield. Keep every enemy looking at you.", {
				{0, 3, GlyphHeart, "Toughness", "+4% health per rank."},
				{0, 3, GlyphShield, "Heavy Plate", "+3% armour reduction per rank."},
				{1, 2, GlyphShield, "Bracing Slam", "Mortal Strike braces you, cutting damage taken by 5% per rank for 5 sec."},
				{1, 3, GlyphHorn, "Booming Voice", "Whirlwind and Shockwave deal 10% more damage per rank."},
				{2, 1, GlyphHeart, "Last Stand", "Learn Last Stand."},
				{2, 2, GlyphEye, "Menace", "+20% threat per rank."},
				{3, 3, GlyphFist, "Unbroken", "Take 3% less damage per rank."},
				{4, 1, GlyphBolt, "Shockwave", "Learn Shockwave."}}},
			{"Warlord", "Damage", "A two-handed weapon and no patience.", {
				{0, 3, GlyphSkull, "Cruelty", "+2% critical chance per rank."},
				{0, 3, GlyphSword, "Weapon Mastery", "+3% damage per rank."},
				{1, 2, GlyphDrop, "Deep Wounds", "Mortal Strike's bleed deals 25% more damage per rank."},
				{1, 3, GlyphSwirl, "Sweeping Strikes", "Whirlwind deals 10% more damage per rank."},
				{2, 1, GlyphFlame, "Recklessness", "Learn Recklessness."},
				{2, 2, GlyphAxe, "Headsman", "Execute deals 15% more damage per rank."},
				{3, 3, GlyphFang, "Impale", "Critical strikes deal 10% more damage per rank."},
				{4, 1, GlyphSwirl, "Bladestorm", "Learn Bladestorm."}}}}},
		{"Paladin", "Armoured faith: a wall, or the hand that mends it.", {
			{"Radiance", "Healer", "A plate-clad healer with strong single-target heals.", {
				{0, 3, GlyphStar, "Holy Power", "+3% healing per rank."},
				{0, 3, GlyphSun, "Illumination", "+10% mana regeneration per rank."},
				{1, 2, GlyphBolt, "Sanctified Shock", "Holy Shock cooldown reduced by 0.6 sec per rank."},
				{1, 3, GlyphShield, "Devout Armour", "Take 2% less damage per rank."},
				{2, 1, GlyphBubble, "Aura Mastery", "Learn Aura Mastery."},
				{2, 2, GlyphWing, "Swift Light", "Holy Light casts 0.15 sec faster per rank."},
				{3, 3, GlyphSun, "Breaking Dawn", "Light of Dawn heals 8% more per rank."},
				{4, 1, GlyphWing, "Avenging Wings", "Learn Avenging Wings."}}},
			{"Aegis", "Tank", "A holy shield. Strong against groups, and self-sufficient.", {
				{0, 3, GlyphHeart, "Stoicism", "+4% health per rank."},
				{0, 3, GlyphShield, "Blessed Armour", "+3% armour reduction per rank."},
				{1, 2, GlyphFlame, "Hallowed Ground", "Consecration deals 20% more damage per rank."},
				{1, 3, GlyphHammer, "Righteous Fury", "+12% threat and +2% damage per rank."},
				{2, 1, GlyphHeart, "Ardent Defender", "Learn Ardent Defender."},
				{2, 2, GlyphShield, "Ricochet", "Avenger's Shield hits one more enemy per rank."},
				{3, 3, GlyphShield, "Dawn Guard", "Shield of Dawn cooldown reduced by 0.6 sec per rank."},
				{4, 1, GlyphHammer, "Wrath of the Dawn", "Learn Wrath of the Dawn."}}}}},
		{"Priest", "Two faces of the same faith.", {
			{"Mercy", "Healer", "Direct heals and shields. Nobody dies on your watch.", {
				{0, 3, GlyphHands, "Devotion", "+3% healing per rank."},
				{0, 3, GlyphMoon, "Meditation", "+10% mana regeneration per rank."},
				{1, 2, GlyphBubble, "Stronger Wards", "Ward absorbs 12% more per rank."},
				{1, 3, GlyphLeaf, "Lingering Light", "Renew heals 10% more per rank."},
				{2, 1, GlyphWing, "Guardian Angel", "Learn Guardian Angel."},
				{2, 2, GlyphWing, "Quick Hands", "Mend casts 0.15 sec faster per rank."},
				{3, 3, GlyphSun, "Wide Circle", "Circle of Light heals 8% more per rank."},
				{4, 1, GlyphSun, "Hymn of Dawn", "Learn Hymn of Dawn."}}},
			{"Umbral", "Damage", "Shadow magic that gnaws at enemies over time.", {
				{0, 3, GlyphMoon, "Darkness", "+4% shadow damage per rank."},
				{0, 3, GlyphEye, "Focused Mind", "+10% mana regeneration per rank."},
				{1, 2, GlyphSkull, "Lasting Pain", "Word of Agony deals 15% more damage per rank."},
				{1, 3, GlyphOrb, "Twisted Thoughts", "Mind Blast cooldown reduced by 0.5 sec per rank."},
				{2, 1, GlyphMoon, "Dark Ascension", "Learn Dark Ascension."},
				{2, 2, GlyphEye, "Rending Grasp", "Mind Rend deals 10% more damage per rank."},
				{3, 3, GlyphTarget, "Umbral Precision", "+3% critical chance per rank."},
				{4, 1, GlyphSwirl, "Void Eruption", "Learn Void Eruption."}}}}},
		{"Mage", "Paper-thin armour. Exceptional reach.", {
			{"Frost", "Damage", "Control the field, then shatter what you froze.", {
				{0, 3, GlyphShard, "Piercing Cold", "+4% frost damage per rank."},
				{0, 3, GlyphMoon, "Ice Focus", "+10% mana regeneration per rank."},
				{1, 2, GlyphHands, "Numbing Fingers", "Frostbolt is 6% more likely to grant Fingers of Frost per rank."},
				{1, 3, GlyphStorm, "Deep Winter", "Blizzard deals 10% more damage per rank."},
				{2, 1, GlyphDrop, "Icy Veins", "Learn Icy Veins."},
				{2, 2, GlyphArrow, "Splintering", "Ice Lance deals 10% more damage per rank."},
				{3, 3, GlyphShard, "Shatter", "+3% critical chance per rank."},
				{4, 1, GlyphOrb, "Glacial Comet", "Learn Glacial Comet."}}},
			{"Fire", "Damage", "Fish for critical hits, then chain instant Pyroblasts.", {
				{0, 3, GlyphFlame, "Fire Power", "+4% fire damage per rank."},
				{0, 3, GlyphEye, "Pyromaniac", "+2% critical chance per rank."},
				{1, 2, GlyphBolt, "Flame On", "Fire Blast cooldown reduced by 1 sec per rank."},
				{1, 3, GlyphOrb, "Kindling", "Pyroblast deals 7% more damage per rank."},
				{2, 1, GlyphSun, "Combustion", "Learn Combustion."},
				{2, 2, GlyphStorm, "Scorched Earth", "Flamestrike deals 12% more damage per rank."},
				{3, 3, GlyphFlame, "Ignite", "Critical strikes deal 8% more damage per rank."},
				{4, 1, GlyphOrb, "Meteor", "Learn Meteor."}}}}},
		{"Ranger", "At home on the road long before the castle.", {
			{"Packlord", "Damage", "Fight beside a loyal wolf that does much of the work.", {
				{0, 3, GlyphFang, "Sharp Fangs", "Your wolf and Kill Command deal 6% more damage per rank."},
				{0, 3, GlyphHeart, "Thick Hide", "Your wolf has 12% more health per rank; you gain 2%."},
				{1, 2, GlyphArrow, "Serrated Barbs", "Barbed Shot deals 15% more damage per rank."},
				{1, 3, GlyphPaw, "Pack Tactics", "+8% focus regeneration per rank."},
				{2, 1, GlyphFang, "Bestial Wrath", "Learn Bestial Wrath."},
				{2, 2, GlyphArrow, "Spread Shot", "Multi-Shot deals 10% more damage per rank."},
				{3, 3, GlyphFang, "Go for the Throat", "Kill Command cooldown reduced by 0.3 sec per rank."},
				{4, 1, GlyphPaw, "Stampede", "Learn Stampede."}}},
			{"Trapper", "Damage", "Bow and traps: heavy single shots and ground that kills.", {
				{0, 3, GlyphTarget, "Marksmanship", "+2% critical chance per rank."},
				{0, 3, GlyphTrap, "Trap Mastery", "Trap damage over time raised by 12% per rank."},
				{1, 2, GlyphTarget, "Careful Aim", "Aimed Shot deals 6% more damage per rank."},
				{1, 3, GlyphArrow, "Steady Breath", "Steady Shot casts 0.08 sec faster per rank."},
				{2, 1, GlyphArrow, "Rapid Fire", "Learn Rapid Fire."},
				{2, 2, GlyphTrap, "Quick Tinker", "Both traps recharge 1.5 sec faster per rank."},
				{3, 3, GlyphSkull, "Lethal Shots", "Critical strikes deal 8% more damage per rank."},
				{4, 1, GlyphStorm, "Rain of Arrows", "Learn Rain of Arrows."}}}}},
		{"Druid", "Roots and claws.", {
			{"Grovekeeper", "Healer", "Heals over time, placed before the damage lands.", {
				{0, 3, GlyphLeaf, "Gift of the Grove", "+3% healing per rank."},
				{0, 3, GlyphMoon, "Dreamstate", "+10% mana regeneration per rank."},
				{1, 2, GlyphLeaf, "Deep Roots", "Rejuvenation heals 10% more per rank."},
				{1, 3, GlyphHeart, "Swift Bloom", "Swiftmend cooldown reduced by 0.8 sec per rank."},
				{2, 1, GlyphLeaf, "Ironbark", "Learn Ironbark."},
				{2, 2, GlyphWing, "Nature's Haste", "+3% haste per rank."},
				{3, 3, GlyphLeaf, "Overgrowth", "Wild Growth heals 8% more per rank."},
				{4, 1, GlyphStorm, "Tranquility", "Learn Tranquility."}}},
			{"Wildfang", "Damage", "Fight in cat form. Build combo points, then bite.", {
				{0, 3, GlyphPaw, "Feral Instinct", "+2% critical chance per rank."},
				{0, 3, GlyphFang, "Savage Fury", "+3% damage per rank."},
				{1, 2, GlyphDrop, "Open Wounds", "Rake's bleed deals 15% more damage per rank."},
				{1, 3, GlyphPaw, "Endless Hunt", "+5% energy regeneration per rank."},
				{2, 1, GlyphFlame, "Tiger's Fury", "Learn Tiger's Fury."},
				{2, 2, GlyphSwirl, "Raking Claws", "Swipe deals 10% more damage per rank."},
				{3, 3, GlyphFang, "Killer Bite", "Ferocious Bite deals 7% more damage per rank."},
				{4, 1, GlyphFang, "Berserk", "Learn Berserk."}}}}}};
	const int Needs[5] = {0, 3, 6, 8, 10};
	/** The warrior's talents by their place, so the sums below read as what they are. */
	enum { Toughness, HeavyPlate, BracingSlam, BoomingVoice, LastStand, Menace, Unbroken, Shockwave,
		Cruelty, WeaponMastery, DeepWounds, SweepingStrikes, Recklessness, Headsman, Impale, Bladestorm };

	bool Within(int Hero, int Index) { return Hero >= 0 && Hero < HeroCount && Index >= 0 && Index < TalentCount; }
}

const ClassDef& Class(int Hero) { return Classes[std::max(0, std::min<int>(HeroCount - 1, Hero))]; }
const TalentDef& Talent(int Hero, int Index)
{
	const int I = std::max(0, std::min(TalentCount - 1, Index));
	return Class(Hero).Branches[I / BranchTalents].Talents[I % BranchTalents];
}

int TierNeeds(int Tier) { return Needs[std::max(0, std::min(4, Tier))]; }
int TalentPoints(int Level) { return Level / 2; }

int BranchSpent(const Progress& Career, int Hero, int Branch)
{
	int Sum = 0;
	for (int i = 0; i < BranchTalents; ++i) if (Within(Hero, Branch * BranchTalents + i)) Sum += Career.Talents[Hero][Branch * BranchTalents + i];
	return Sum;
}

int TalentSpent(const Progress& Career, int Hero) { return BranchSpent(Career, Hero, 0) + BranchSpent(Career, Hero, 1); }

std::string CannotLearn(const Progress& Career, int Hero, int Index)
{
	if (!Within(Hero, Index)) return "No such talent";
	const TalentDef& T = Talent(Hero, Index);
	const int Branch = Index / BranchTalents;
	if (Career.Talents[Hero][Index] >= T.Max) return "Fully learned";
	if (BranchSpent(Career, Hero, Branch) < TierNeeds(T.Tier)) return "Needs " + std::to_string(TierNeeds(T.Tier)) + " points in " + Class(Hero).Branches[Branch].Name;
	if (TalentSpent(Career, Hero) >= TalentPoints(Career.Level)) return "No talent points left";
	return "";
}

bool Learn(Progress& Career, int Hero, int Index)
{
	if (!CannotLearn(Career, Hero, Index).empty()) return false;
	++Career.Talents[Hero][Index];
	return true;
}

void ForgetTalents(Progress& Career, int Hero)
{
	if (Hero >= 0 && Hero < HeroCount) for (unsigned char& R : Career.Talents[Hero]) R = 0;
}

bool CanGoOut(int Hero) { return Hero == HeroWarrior; }

GearStats WornStats(const Progress& Career, int Hero)
{
	GearStats Sum;
	if (Hero < 0 || Hero >= HeroCount) return Sum;
	for (const Thing& Piece : Career.Worn[Hero])
	{
		const GearStats S = StatsOf(Piece);
		Sum.Health += S.Health; Sum.Power += S.Power; Sum.Crit += S.Crit; Sum.Haste += S.Haste; Sum.Armour += S.Armour;
	}
	return Sum;
}

HeroBuild BuildFor(const Progress& Career, int Hero)
{
	HeroBuild B;
	const GearStats G = WornStats(Career, Hero);
	B.Health = G.Health; B.Power = G.Power; B.Crit = G.Crit; B.Haste = G.Haste; B.Armour = G.Armour;
	B.PowerShare = 0.03f * Career.Ranks[UpWeapons];
	B.HealthShare = 0.04f * Career.Ranks[UpArmour];
	if (Hero != HeroWarrior) return B;
	const unsigned char* R = Career.Talents[Hero];
	B.HealthShare += 0.04f * R[Toughness];
	B.Armour += 0.03f * R[HeavyPlate];
	B.Brace = 0.05f * R[BracingSlam];
	B.Whirlwind = 0.1f * R[BoomingVoice] + 0.1f * R[SweepingStrikes];
	B.Shockwave = 0.1f * R[BoomingVoice];
	B.bLastStand = R[LastStand] > 0;
	B.Threat = 0.2f * R[Menace];
	B.Ward = 0.03f * R[Unbroken];
	B.bShockwave = R[Shockwave] > 0;
	B.Crit += 0.02f * R[Cruelty];
	B.PowerShare += 0.03f * R[WeaponMastery];
	B.Bleed = 0.25f * R[DeepWounds];
	B.bRecklessness = R[Recklessness] > 0;
	B.Execute = 0.15f * R[Headsman];
	B.CritDamage = 0.1f * R[Impale];
	B.bBladestorm = R[Bladestorm] > 0;
	return B;
}
}
}
