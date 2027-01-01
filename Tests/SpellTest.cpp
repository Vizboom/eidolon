// Checks the engine-free spell effects. Run with Tests/run.sh.
#include "../Source/Eidolon/Core/EidolonSpells.h"

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <functional>
#include <set>
#include <string>

using namespace Eidolon;
using namespace Eidolon::Spells;

static void Expect(bool bOk, const std::string& What)
{
	if (bOk) return;
	std::printf("FAIL %s\n", What.c_str());
	std::exit(1);
}

struct Seen { size_t Lights = 0, Smokes = 0, Lamps = 0; int Motes = 0; float Far = 0; };

/** A frame, checking that everything in it can be drawn. */
static Seen Frame(Stage& S, const std::string& What, const Vec& About = Vec())
{
	static std::vector<Quad> Lights, Smokes;
	static std::vector<Lamp> Lamps;
	S.Step(1.f / 30);
	S.Draw({-600, 0, 300}, Vec(0.9f, 0, -0.3f).Unit(), Lights, Smokes, Lamps);
	Seen R;
	R.Lights = Lights.size(); R.Smokes = Smokes.size(); R.Lamps = Lamps.size(); R.Motes = S.Count();
	for (const std::vector<Quad>* All : {&Lights, &Smokes}) for (const Quad& Q : *All)
	{
		for (const Vec& P : Q.P) { Expect(std::isfinite(P.X + P.Y + P.Z), What + " is somewhere"); R.Far = std::max(R.Far, std::hypot(P.X - About.X, P.Y - About.Y)); }
		Expect(Q.U0 >= 0 && Q.U1 <= 1 && Q.V0 >= 0 && Q.V1 <= 1 && Q.U0 < Q.U1 && Q.V0 < Q.V1, What + " is cut from the sheet");
		Expect(static_cast<int>(Q.U0 * 4) == static_cast<int>(Q.U1 * 4 - 0.001f) && static_cast<int>(Q.V0 * 4) == static_cast<int>(Q.V1 * 4 - 0.001f), What + " is one picture, not two");
		Expect(Q.Alpha >= 0 && Q.Alpha <= 1.001f && Q.Heat > 0 && Q.Heat < 12 && Q.Soft >= 1, What + " can be seen");
		Expect(Q.Colour.R >= 0 && Q.Colour.R <= 1 && Q.Colour.G >= 0 && Q.Colour.G <= 1 && Q.Colour.B >= 0 && Q.Colour.B <= 1, What + " has a colour");
	}
	const auto Away = [](const Quad& Q) { const Vec D = (Q.P[0] + Q.P[2]) * 0.5f - Vec(-600, 0, 300); return D.Length(); };
	for (size_t i = 1; i < Smokes.size(); ++i) Expect(Away(Smokes[i]) <= Away(Smokes[i - 1]) + 0.1f, What + " has its smoke furthest first");
	return R;
}

/** Do it once, or for a second, and see that it shows and then is gone. */
static int Passes(const std::string& What, const std::function<void(Stage&, float)>& Do, bool bHeld)
{
	Stage S;
	int Most = 0; size_t Shown = 0;
	for (int i = 0; i < 30; ++i)
	{
		if (bHeld || i == 0) Do(S, static_cast<float>(i) / 30);
		const Seen R = Frame(S, What);
		Most = std::max(Most, R.Motes); Shown = std::max(Shown, R.Lights + R.Smokes);
	}
	Expect(Shown > 0, What + " shows");
	for (int i = 0; i < 110; ++i) Frame(S, What);
	Expect(S.Count() == 0 && S.Flying() == 0 && Frame(S, What).Lights == 0, What + " is over when it is over");
	return Most;
}

static void Schools()
{
	std::set<std::string> Names; std::set<ESchool> Used;
	const auto Look = [&](const FoeAbility* One) { if (One) { Names.insert(One->Name); Used.insert(SchoolOf(*One)); } };
	for (int i = 0; i < BossCount(); ++i) for (const FoeAbility* One : Boss(i).Kit) Look(One);
	for (int i = 0; i < MobCount(); ++i) for (const FoeAbility* One : Mob(i).Kit) Look(One);
	Expect(Used.size() == static_cast<size_t>(ESchool::Count), "every kind of magic is used by someone");
	// Spells by their shape are never mere steel, unless something real is thrown.
	for (int i = 0; i < MobCount(); ++i) for (const FoeAbility* One : Mob(i).Kit) if (One && (One->Kind() == EShape::Bolt || One->Kind() == EShape::Mend)) Expect(SchoolOf(*One) != ESchool::Steel, std::string(One->Name) + " is magic");
	for (int i = 0; i < static_cast<int>(ESchool::Count); ++i) if (static_cast<ESchool>(i) != ESchool::Steel) Expect(SoundOf(static_cast<ESchool>(i)) != ESound::Crunch, "each has a sound");
}

static void Everything()
{
	int Most = 0;
	for (int i = 0; i < static_cast<int>(ESchool::Count); ++i)
	{
		const ESchool School = static_cast<ESchool>(i);
		const std::string Name = "school " + std::to_string(i);
		Most = std::max(Most, Passes(Name + " gathering", [=](Stage& S, float T) { S.Gather(School, {0, 0, 150}, {}, T, 1, 1.f / 30); }, true));
		for (const EShape Shape : {EShape::Cone, EShape::Ring, EShape::Spot}) Passes(Name + " warning", [=](Stage& S, float T) { S.Warn(Shape, School, {}, 0.5f, 600, T); }, true);
		Most = std::max(Most, Passes(Name + " flying", [=](Stage& S, float) { S.Throw(School, {0, 0, 150}, {500, 0, 100}, 0.1f, 0.4f, 1); S.Throw(School, {0, 0, 150}, {500, 0, 0}, 0, 0.5f, 1, 200); }, false));
		Most = std::max(Most, Passes(Name + " striking", [=](Stage& S, float) { S.Struck(School, {0, 0, 100}, {1, 0, 0}, 1); }, false));
		Most = std::max(Most, Passes(Name + " erupting", [=](Stage& S, float) { S.Erupt(School, {}, 1000); }, false));
		Most = std::max(Most, Passes(Name + " sweeping", [=](Stage& S, float) { S.Sweep(School, {}, 1, 900); }, false));
		Most = std::max(Most, Passes(Name + " roaring", [=](Stage& S, float) { S.Roar(School, {}, 1400); }, false));
		Passes(Name + " stopped", [=](Stage& S, float) { S.Fizzle(School, {0, 0, 150}); }, false);
	}
	for (int i = 0; i <= static_cast<int>(EAura::Storm); ++i) Passes("aura " + std::to_string(i), [=](Stage& S, float) { S.Aura(static_cast<EAura>(i), {}, 190, 1.f / 30); }, true);
	for (int i = 0; i < static_cast<int>(EAbility::Count); ++i)
	{
		const EAbility Use = static_cast<EAbility>(i);
		if (i != static_cast<int>(EAbility::BarCount) + 2 && i != static_cast<int>(EAbility::Recklessness) && i != static_cast<int>(EAbility::LastStand)) Most = std::max(Most, Passes(std::string(GetAbility(Use).Name) + " landing", [=](Stage& S, float) { S.Land(Use, {0, 0, 120}, {1, 0, 0}, {}, true); }, false));
		if (Use == EAbility::Charge || Use == EAbility::Recklessness || Use == EAbility::LastStand || Use == EAbility::Bladestorm || Use == EAbility::Shockwave || Use == EAbility::Dawn || Use == EAbility::Reckoning)
			Most = std::max(Most, Passes(std::string(GetAbility(Use).Name) + " used", [=](Stage& S, float) { S.Act(Use, {}, 0.3f, {300, 0, 0}); }, false));
	}
	Passes("mending", [](Stage& S, float) { S.Mend({}, 190); }, false);
	std::printf("spells: the fullest of them has %d motes\n", Most);
	Expect(Most < 700, "no one spell crowds out the rest");
}

/** The red on the floor has to be where the blow will land, no more and no less. */
static void Honest()
{
	for (const float Range : {3.f, 6.f, 11.f})
	{
		Stage S;
		const Vec Centre(300, -200, 10);
		S.Warn(EShape::Spot, ESchool::Steel, Centre, 0, Range * 100, 0.5f);
		const float Far = Frame(S, "warning", Centre).Far;
		Expect(std::fabs(Far - Range * 100) < 12, "the circle is as big as the blow");
	}
	// The wedge against the rule the battle goes by, all the way round.
	std::vector<Quad> Lights, Smokes; std::vector<Lamp> Lamps;
	Stage S;
	S.Detail = 0.0001f;
	S.Warn(EShape::Cone, ESchool::Steel, {}, 0.7f, 800, 0.999f);
	S.Draw({-600, 0, 300}, {1, 0, 0}, Lights, Smokes, Lamps);
	float Low = 10, High = -10;
	for (const Quad& Q : Lights) for (const Vec& P : Q.P) if (std::hypot(P.X, P.Y) > 780) { Low = std::min(Low, std::atan2(P.Y, P.X)); High = std::max(High, std::atan2(P.Y, P.X)); }
	Fighter F; F.X = F.Y = 0; F.Dir = F.CastDir = 0.7f;
	Expect(std::fabs(Low - (0.7f - 0.75f)) < 0.02f && std::fabs(High - (0.7f + 0.75f)) < 0.02f, "the wedge is as wide as the blow");
}

static void Flying()
{
	Stage S;
	S.Throw(ESchool::Fire, {0, 0, 100}, {600, 0, 100}, 0.2f, 0.4f, 1, 0, 7);
	S.Throw(ESchool::Frost, {0, 0, 100}, {600, 0, 100}, 0.2f, 0.4f, 1, 0, 8);
	for (int i = 0; i < 9; ++i) Frame(S, "flying");
	Expect(S.Flying() == 2, "on their way");
	S.Douse(7);
	Expect(S.Flying() == 1, "one kicked out of the air");
	for (int i = 0; i < 12; ++i) Frame(S, "flying");
	Expect(S.Flying() == 0, "the other lands on time");
}

static void Crowded()
{
	// Ten casters and five eruptions at once, and a slow PC's share of it.
	Stage Full, Slow;
	Slow.Detail = 0.3f;
	int Most[2] = {0, 0};
	for (int i = 0; i < 90; ++i)
	{
		int n = 0;
		for (Stage* S : {&Full, &Slow})
		{
			for (int c = 0; c < 10; ++c) { S->Gather(static_cast<ESchool>(c), {static_cast<float>(c) * 100, 0, 150}, {static_cast<float>(c) * 100, 0, 0}, static_cast<float>(i) / 90, 1, 1.f / 30); S->Warn(EShape::Spot, static_cast<ESchool>(c), {static_cast<float>(c) * 100, 0, 0}, 0, 400, 0.5f); }
			if (i % 15 == 0) for (int c = 0; c < 5; ++c) S->Erupt(static_cast<ESchool>(c + 1), {static_cast<float>(c) * 200, 0, 0}, 800);
			Most[n] = std::max(Most[n], Frame(*S, "crowd").Motes);
			++n;
		}
	}
	std::printf("spells: a crowd has %d motes, or %d on the lowest setting\n", Most[0], Most[1]);
	Expect(Most[0] <= Full.Most, "there is a limit");
	Expect(Most[1] * 2 < Most[0], "slower PCs are spared");
	Full.Clear();
	Expect(Full.Count() == 0 && Frame(Full, "nothing").Lights == 0, "cleared away");
}

int main()
{
	Schools(); Everything(); Honest(); Flying(); Crowded();
	std::printf("spells ok\n");
}
