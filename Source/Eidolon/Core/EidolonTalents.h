// The six classes and their two branches of talents, taken from the browser game, and what a hero is worth
// once his talents, his gear and the armory are added up. No Unreal types (see Tests).
#pragma once

#include "EidolonLoot.h"

namespace Eidolon
{
namespace Loot
{
	constexpr int BranchCount = 2, BranchTalents = TalentCount / BranchCount;

	/** Pictures for talents, in the order the interface's atlas has them. */
	enum EGlyph { GlyphHeart, GlyphShield, GlyphHorn, GlyphEye, GlyphFist, GlyphBolt, GlyphSkull, GlyphSword, GlyphDrop, GlyphSwirl, GlyphFlame, GlyphAxe, GlyphFang,
		GlyphHands, GlyphMoon, GlyphBubble, GlyphLeaf, GlyphWing, GlyphSun, GlyphOrb, GlyphTarget, GlyphStar, GlyphHammer, GlyphArrow, GlyphStorm, GlyphShard, GlyphPaw, GlyphTrap, GlyphCount };

	struct TalentDef
	{
		/** Row in the branch, 0 to 4, and how many times it can be taken. */
		int Tier, Max, Glyph;
		const char* Name;
		const char* Text;
	};
	struct BranchDef { const char* Name; const char* Role; const char* Text; TalentDef Talents[BranchTalents]; };
	struct ClassDef { const char* Name; const char* Text; BranchDef Branches[BranchCount]; };
	const ClassDef& Class(int Hero);
	/** Index 0 to 15: the first branch's eight, then the second's. */
	const TalentDef& Talent(int Hero, int Index);

	/** Points a branch needs before a row opens. */
	int TierNeeds(int Tier);
	/** A point for every second level, for each hero. */
	int TalentPoints(int Level);
	int TalentSpent(const Progress& Career, int Hero);
	int BranchSpent(const Progress& Career, int Hero, int Branch);
	/** Empty if another rank can be taken, otherwise why not. */
	std::string CannotLearn(const Progress& Career, int Hero, int Index);
	bool Learn(Progress& Career, int Hero, int Index);
	void ForgetTalents(Progress& Career, int Hero);

	/** Only the warrior can go out so far. The others can be dressed and have their training planned. */
	bool CanGoOut(int Hero);
	/** What the gear a hero wears adds up to. */
	GearStats WornStats(const Progress& Career, int Hero);
	/** Everything added to a hero on a run. */
	HeroBuild BuildFor(const Progress& Career, int Hero);
}
}
