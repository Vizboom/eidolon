#include "EidolonSpells.h"

#include <algorithm>
#include <cmath>
#include <cstring>

namespace Eidolon
{
namespace Spells
{
	namespace
	{
		const float Tau = 6.2831853f, ConeHalf = 0.75f; // matches Battle::InCone
		const Tint Danger = {1.f, 0.13f, 0.03f}, Gold = {1.f, 0.66f, 0.2f};

		// In the order of ESchool.
		const Palette Palettes[] = {
			{{1.f, 0.92f, 0.75f}, {1.f, 0.52f, 0.18f}, {0.17f, 0.14f, 0.11f}, LookCount},
			{{1.f, 0.72f, 0.3f}, {1.f, 0.27f, 0.035f}, {0.045f, 0.036f, 0.03f}, Sigil},
			{{0.82f, 0.96f, 1.f}, {0.2f, 0.58f, 1.f}, {0.3f, 0.4f, 0.5f}, Sigil},
			{{0.92f, 0.66f, 1.f}, {0.44f, 0.1f, 1.f}, {0.045f, 0.018f, 0.075f}, Sigil},
			{{1.f, 0.95f, 0.7f}, {1.f, 0.66f, 0.17f}, {0.4f, 0.33f, 0.2f}, Sun},
			{{0.85f, 1.f, 0.5f}, {0.27f, 0.8f, 0.1f}, {0.05f, 0.08f, 0.025f}, Briar},
			{{0.72f, 1.f, 0.84f}, {0.1f, 0.8f, 0.45f}, {0.03f, 0.07f, 0.05f}, Sigil},
			{{0.9f, 1.f, 0.4f}, {0.42f, 0.55f, 0.05f}, {0.1f, 0.11f, 0.03f}, LookCount},
			{{1.f, 0.84f, 0.94f}, {0.95f, 0.28f, 0.55f}, {0.16f, 0.07f, 0.12f}, Sigil},
			{{1.f, 0.45f, 0.35f}, {0.85f, 0.03f, 0.02f}, {0.05f, 0.004f, 0.003f}, LookCount},
		};
		static_assert(sizeof(Palettes) / sizeof(Palettes[0]) == static_cast<size_t>(ESchool::Count), "one for each school");

		struct Named { const char* Ability; ESchool School; };
		/** Whatever is not here is done with steel, boots and bare strength. */
		const Named Magics[] = {
			{"Comfrey Poultice", ESchool::Thorn}, {"Nettle Sting", ESchool::Thorn}, {"Briar Patch", ESchool::Thorn}, {"Thorn Dart", ESchool::Thorn},
			{"Candleflame", ESchool::Fire}, {"Spilled Lamp", ESchool::Fire}, {"Hot Fat", ESchool::Fire},
			{"Grace Before Meals", ESchool::Holy}, {"Rebuke", ESchool::Holy}, {"Cold Regard", ESchool::Frost}, {"Hush", ESchool::Void},
			{"Leaking Bile", ESchool::Filth}, {"Slop Over", ESchool::Filth}, {"Spit", ESchool::Filth}, {"Burst", ESchool::Filth}, {"Slop Bucket", ESchool::Filth},
			{"Turn the Heap", ESchool::Filth}, {"Boil Over", ESchool::Filth}, {"Heave", ESchool::Filth}, {"Churn", ESchool::Filth},
			{"Sour Vintage", ESchool::Blood}, {"Joint the Meat", ESchool::Blood}, {"Gut Hook", ESchool::Blood},
			{"The High Note", ESchool::Song}, {"Tuning Fork", ESchool::Song}, {"Winter Aria", ESchool::Frost},
			{"Hollow Cleave", ESchool::Void}, {"Kingsfall", ESchool::Void}, {"Void Rift", ESchool::Void}, {"Crown of Ruin", ESchool::Void},
			{"Grave Bolt", ESchool::Grave}, {"Grasping Dead", ESchool::Grave}, {"Harvest Souls", ESchool::Grave}, {"Circle of Graves", ESchool::Grave},
		};

		Vec Heading(float Yaw) { return {std::cos(Yaw), std::sin(Yaw), 0}; }
		const Vec Up(0, 0, 1);
		float Clamp01(float V) { return std::min(1.f, std::max(0.f, V)); }
		/** A picture on the sheet, less the empty rim that keeps its neighbours from showing. */
		const float Rim = 0.007f;
		void Cut(Quad& Q, ELook Look)
		{
			Q.U0 = static_cast<float>(Look % 4) * 0.25f + Rim; Q.V0 = static_cast<float>(Look / 4) * 0.25f + Rim;
			Q.U1 = Q.U0 + 0.25f - 2 * Rim; Q.V1 = Q.V0 + 0.25f - 2 * Rim;
		}
	}

	float Vec::Length() const { return std::sqrt(X * X + Y * Y + Z * Z); }
	Vec Vec::Unit() const { const float L = Length(); return L > 1e-4f ? *this * (1.f / L) : Vec(0, 0, 1); }

	const Palette& Colours(ESchool School) { return Palettes[static_cast<int>(School)]; }

	ESchool SchoolOf(const FoeAbility& Ability)
	{
		for (const Named& One : Magics) if (!std::strcmp(One.Ability, Ability.Name)) return One.School;
		return ESchool::Steel;
	}

	ESchool SchoolOf(const Fighter& Foe)
	{
		for (const FoeAbility* One : Foe.Kit) if (One && SchoolOf(*One) != ESchool::Steel) return SchoolOf(*One);
		return ESchool::Steel;
	}

	ESound SoundOf(ESchool School)
	{
		switch (School)
		{
		case ESchool::Fire: return ESound::Blaze;
		case ESchool::Frost: return ESound::Shatter;
		case ESchool::Void: case ESchool::Grave: return ESound::Rift;
		case ESchool::Holy: case ESchool::Song: return ESound::Toll;
		case ESchool::Filth: case ESchool::Blood: return ESound::Splat;
		case ESchool::Thorn: return ESound::Rustle;
		case ESchool::Steel: case ESchool::Count: break;
		}
		return ESound::Crunch;
	}

	Vec Stage::Anyhow()
	{
		const float Z = Between(-1, 1), A = Between(0, Tau), R = std::sqrt(std::max(0.f, 1 - Z * Z));
		return {std::cos(A) * R, std::sin(A) * R, Z};
	}

	void Stage::Emit(const Mote& M)
	{
		if (static_cast<int>(Motes.size()) < Most) { Motes.push_back(M); return; }
		Oldest = (Oldest + 1) % Motes.size(); // one makes way
		Motes[Oldest] = M;
	}

	Mote Stage::Make(ELook Look, const Vec& Where, const Vec& Speed, const Tint& Colour, float Life, float Size)
	{
		Mote M;
		M.Look = Look; M.Where = Where; M.Speed = Speed; M.Colour = Colour; M.Life = Life; M.Size = Size;
		M.Turn = Between(0, Tau);
		return M;
	}

	void Stage::Shine(const Vec& At, const Tint& Colour, float Power, float Reach, float Time) { Lit.push_back({At, Colour, Power, Reach, Time, 0}); }

	void Stage::Sparks(const Vec& At, const Vec& Way, float Power, const Tint& Colour)
	{
		const Vec Out = Way.Unit();
		for (int i = Some(5 + Power * 30); i > 0; --i)
		{
			Mote M = Make(Streak, At, (Out * 0.8f + Anyhow() + Vec(0, 0, 0.35f)) * Between(150, 380 + Power * 560), Colour, Between(0.16f, 0.32f + Power * 0.35f), Between(2.2f, 4 + Power * 5));
			M.Face = EFace::Along; M.Tall = 6; M.Gravity = 900; M.Drag = 1.2f; M.Heat = 5; M.bSudden = true; M.Soft = 4;
			Emit(M);
		}
		Mote Pop = Make(Flare, At, {}, Colour, 0.1f + Power * 0.1f, 50 + Power * 130);
		Pop.Heat = 2.2f + Power * 2; Pop.bSudden = true; Pop.Grow = -120;
		Emit(Pop);
	}

	void Stage::Flat(ELook Look, const Vec& Centre, float Radius, float Turn, const Tint& Colour, float Alpha, float Heat)
	{
		const Vec A = Heading(Turn) * (Radius * 1.4142f), B = Heading(Turn + Tau / 4) * (Radius * 1.4142f);
		Quad Q = {{Centre + A, Centre + B, Centre - A, Centre - B}, 0, 0, 0, 0, Colour, Alpha, Heat, 1};
		Cut(Q, Look);
		Show(Q);
	}

	Quad Stage::Strip(const Vec& EdgeA, const Vec& EdgeB, const Vec& InB, const Vec& InA, const Tint& Colour, float Alpha, float Heat, float Soft)
	{
		// The middle of the picture, clear of its sides.
		return {{EdgeA, EdgeB, InB, InA}, 0.80f, 0.76f, 0.95f, 0.995f, Colour, Alpha, Heat, Soft};
	}

	void Stage::Wave(const Vec& Floor, float Radius, const Tint& Colour, float Time, float Heat)
	{
		Mote M = Make(Ring, Floor, {}, Colour, Time, Radius * 0.3f);
		M.Face = EFace::Floor; M.Grow = Radius * 1.9f / Time; M.Drag = 2.2f / Time; M.Heat = Heat; M.bSudden = true; M.Soft = 2;
		Emit(M);
	}

	void Stage::Dust(const Vec& Floor, float Radius, const Tint& Colour, float Count, float Alpha)
	{
		const int N = Some(Count);
		for (int i = 0; i < N; ++i)
		{
			const Vec Out = Heading(Tau * (static_cast<float>(i) + Random.Next()) / static_cast<float>(N));
			Mote M = Make(Smoke, Floor + Out * (Radius * Between(0.25f, 0.5f)) + Vec(0, 0, 18), Out * (Radius * Between(0.8f, 1.4f)) + Vec(0, 0, Between(20, 70)), Colour, Between(0.7f, 1.3f), Between(50, 90));
			M.Drag = 2.5f; M.Grow = 110; M.Spin = Between(-0.8f, 0.8f); M.bSmoke = true; M.Alpha = Alpha; M.Soft = 50;
			Emit(M);
		}
	}

	void Stage::Gather(ESchool School, const Vec& Hands, const Vec& Feet, float K, float Size, float Dt)
	{
		const Palette& P = Colours(School);
		const float Beat = 1 + 0.12f * std::sin(Clock * (9 + K * 22));
		// Steel has no glow about it, only a glint that quickens as the blow comes.
		if (School == ESchool::Steel || School == ESchool::Blood || School == ESchool::Filth)
		{
			for (int i = Due(10 + 30 * K, Dt); i > 0; --i)
			{
				Mote M = Make(School == ESchool::Filth ? Glob : Streak, Hands + Anyhow() * (28 * Size), Up * Between(20, 90), P.Body, Between(0.25f, 0.5f), Between(3, 7) * Size);
				M.Face = School == ESchool::Filth ? EFace::Eye : EFace::Along; M.Tall = School == ESchool::Filth ? 1.f : 5.f; M.Heat = School == ESchool::Filth ? 0.8f : 3.5f; M.Gravity = School == ESchool::Filth ? 500.f : 0.f;
				Emit(M);
			}
			if (K > 0.6f) { Mote M = Make(Flare, Hands, {}, P.Hot, Dt * 1.5f + 0.02f, (40 + 120 * (K - 0.6f)) * Size * Beat); M.Heat = 2.5f; M.bSudden = true; M.Turn = Clock * 2; Emit(M); }
			return;
		}
		// Drawn in from all about, faster and faster.
		for (int i = Due((26 + 70 * K) * Size, Dt); i > 0; --i)
		{
			const Vec Off = Anyhow() * (Between(55, 120) * Size);
			const float Time = Between(0.3f, 0.5f);
			const Vec Round = Vec(-Off.Y, Off.X, 0) * 1.6f; // and round as they come
			Mote M = Make(Streak, Hands + Off, Off * (-1 / Time) + Round, P.Body, Time, Between(3, 6) * Size);
			M.Face = EFace::Along; M.Tall = 5; M.Heat = 3.5f;
			Emit(M);
		}
		const auto Orb = [&](ELook Look, const Tint& C, float Across, float Heat, float Turn)
		{
			Mote M = Make(Look, Hands, {}, C, 0.001f, Across * Size * Beat);
			M.Heat = Heat; M.Turn = Turn; M.bSudden = true; M.Alpha = std::min(1.f, K * 4);
			Emit(M);
		};
		Orb(Glow, P.Body, 46 + 74 * K, 2.2f + 2 * K, 0);
		Orb(Glow, P.Hot, 15 + 24 * K, 5, 0);
		Orb(Flare, P.Hot, 50 + 95 * K * K, 1.4f + 2 * K, Clock * 1.3f);
		if (School == ESchool::Fire) for (int i = Due(40 * Size, Dt); i > 0; --i)
		{
			Mote M = Make(Flame, Hands + Anyhow() * (10 * Size), Up * Between(60, 130), P.Body, Between(0.22f, 0.4f), Between(22, 38) * Size);
			M.Face = EFace::Upright; M.Turn = 0; M.Tall = 1.5f; M.Grow = -30; M.Heat = 3;
			Emit(M);
		}
		if (School == ESchool::Frost || School == ESchool::Grave || School == ESchool::Void) for (int i = Due(12 * Size, Dt); i > 0; --i)
		{
			Mote M = Make(Smoke, Hands + Anyhow() * (16 * Size), Up * Between(-50, -15), P.Smoke, Between(0.6f, 1.1f), Between(30, 55) * Size);
			M.Grow = 45; M.bSmoke = true; M.Alpha = 0.35f; M.Spin = Between(-1, 1);
			Emit(M);
		}
		Glint(Hands, P.Body, 900 + 3200 * K * Beat, 300 + 250 * K);
		if (P.Circle == LookCount) return;
		// The circle opens, then turns and brightens.
		const float Open = 1 - std::pow(1 - Clamp01(K * 3.5f), 3.f);
		const Vec On = Feet + Vec(0, 0, 3);
		Flat(P.Circle, On, 125 * Size * Open, Clock * 0.7f, P.Body, 0.35f + 0.5f * K, 1.8f + 1.5f * K * Beat);
		Flat(Glow, On, 150 * Size * Open, 0, P.Body, 0.3f + 0.3f * K, 0.8f);
		for (int i = Due(16 * K * Size, Dt); i > 0; --i)
		{
			Mote M = Make(Glow, On + Heading(Between(0, Tau)) * (112 * Size * Open), Up * Between(50, 140), P.Body, Between(0.5f, 0.9f), Between(4, 8));
			M.Heat = 4; M.Sway = 20;
			Emit(M);
		}
	}

	void Stage::Warn(EShape Shape, ESchool School, const Vec& Centre, float Yaw, float Range, float K)
	{
		const bool bWedge = Shape == EShape::Cone;
		if (!bWedge && Shape != EShape::Ring && Shape != EShape::Spot) return;
		const Palette& P = Colours(School);
		const float Hurry = Clamp01((K - 0.6f) / 0.4f), Beat = 0.5f + 0.5f * std::sin(Clock * (5 + 20 * Hurry)), Open = 1 - std::pow(1 - Clamp01(K * 8), 2.f);
		const float From = bWedge ? Yaw - ConeHalf : 0, Across = bWedge ? 2 * ConeHalf : Tau, Edge = std::min(Range * 0.16f, 55.f), Done = std::max(0.03f, K) * Range;
		const int Parts = bWedge ? 14 : 40;
		const Vec On = Centre + Vec(0, 0, 4);
		for (int i = 0; i < Parts; ++i)
		{
			const Vec A = Heading(From + Across * static_cast<float>(i) / static_cast<float>(Parts)), B = Heading(From + Across * static_cast<float>(i + 1) / static_cast<float>(Parts));
			// The whole of it, its edge, and what has filled so far.
			Show(Strip(On + A * Range, On + B * Range, On, On, Danger, 0.3f * Open, 0.8f + 0.4f * Beat, 1));
			Show(Strip(On + A * Range, On + B * Range, On + B * (Range - Edge), On + A * (Range - Edge), Danger, Open, 1.5f + 0.9f * Beat + 1.5f * Hurry, 1));
			Show(Strip(On + A * Done, On + B * Done, On + B * (Done * 0.45f), On + A * (Done * 0.45f), Danger, 0.6f * Open, 1.1f + 0.8f * Hurry, 1));
		}
		if (bWedge) for (const float Side : {-1.f, 1.f})
		{
			const Vec A = Heading(Yaw + Side * ConeHalf), In = Heading(Yaw + Side * (ConeHalf - Tau / 4)) * (Edge * 0.7f);
			Show(Strip(On, On + A * Range, On + A * Range + In, On + In, Danger, Open, 1.5f + 0.9f * Beat + 1.5f * Hurry, 1));
		}
		else if (P.Circle != LookCount) Flat(P.Circle, On, Range * 0.8f, -Clock * 0.5f, P.Body, 0.5f * Open, 1.3f + Hurry);
		if (Random.Next() < 0.35f * Detail)
		{
			Mote M = Make(Glow, On + Heading(From + Across * Random.Next()) * (Range * std::sqrt(Random.Next())), Up * Between(40, 110), School == ESchool::Steel ? Danger : P.Body, Between(0.4f, 0.8f), Between(5, 9));
			M.Heat = 4;
			Emit(M);
		}
		Glint(On + Vec(0, 0, 60), Danger, 700 + 900 * Beat, Range * 1.1f);
	}

	void Stage::Aura(EAura Kind, const Vec& Feet, float Height, float Dt)
	{
		const Vec On = Feet + Vec(0, 0, 3), Middle = Feet + Up * (Height * 0.5f);
		const float Wide = Height * 0.24f;
		const auto Rising = [&](ELook Look, const Tint& C, float Rate, float Size, float Tall, float Speed, float Heat)
		{
			for (int i = Due(Rate, Dt); i > 0; --i)
			{
				Mote M = Make(Look, Feet + Heading(Between(0, Tau)) * (Wide * Between(0.6f, 1.15f)) + Up * (Height * Between(0, 0.55f)), Up * (Speed * Between(0.7f, 1.3f)), C, Between(0.35f, 0.7f), Size * Between(0.7f, 1.3f));
				M.Tall = Tall; M.Heat = Heat;
				if (Look == Flame) { M.Face = EFace::Upright; M.Turn = 0; M.Grow = -Size * 0.6f; }
				if (Look == Streak) M.Face = EFace::Along;
				Emit(M);
			}
		};
		switch (Kind)
		{
		case EAura::Fury: case EAura::Reckless:
			Rising(Flame, {1.f, 0.1f, 0.03f}, 34, 30, 1.7f, 90, 2.2f); Rising(Glow, {1.f, 0.25f, 0.05f}, 14, 5, 1, 150, 5);
			Flat(Glow, On, 110, 0, {1.f, 0.08f, 0.02f}, 0.5f, 1); Glint(Middle, {1.f, 0.15f, 0.05f}, 1400 + 400 * std::sin(Clock * 13), 320); break;
		case EAura::Enraged:
			Rising(Flame, {1.f, 0.08f, 0.02f}, 22, 46, 1.6f, 120, 1.8f); Rising(Smoke, {0.5f, 0.02f, 0.01f}, 5, 60, 1, 60, 0.5f); break;
		case EAura::Stoneskin:
			for (int i = 0; i < 6; ++i)
			{
				const Vec Out = Heading(Clock * 1.1f + static_cast<float>(i) * Tau / 6);
				Mote M = Make(Shard, Feet + Out * (Wide * 1.5f) + Up * (Height * (0.42f + 0.07f * std::sin(Clock * 2 + static_cast<float>(i)))), {}, {0.62f, 0.52f, 0.38f}, 0.001f, 13);
				M.Tall = 2; M.Turn = 0.3f * std::sin(Clock + static_cast<float>(i)); M.bSudden = true; M.bSmoke = true; M.Heat = 0.5f;
				Emit(M);
			}
			break;
		case EAura::Quicksilver: Rising(Streak, {0.55f, 0.85f, 1.f}, 26, 4, 7, 260, 3); break;
		case EAura::Whetstone: Rising(Flare, {1.f, 0.95f, 0.8f}, 7, 26, 1, 20, 3); break;
		case EAura::LastStand:
			Rising(Glow, Gold, 24, 6, 1, 120, 5); Flat(Sun, On, 120, Clock * 0.4f, Gold, 0.55f, 1.8f); Glint(Middle, Gold, 1800, 360); break;
		case EAura::Shield:
			Rising(Glow, Gold, 9, 5, 1, 70, 4);
			{ Mote M = Make(Ring, Middle, {}, Gold, 0.001f, Height * 1.02f); M.Heat = 0.9f + 0.25f * std::sin(Clock * 4); M.Alpha = 0.35f; M.Turn = Clock * 0.3f; M.bSudden = true; Emit(M); }
			break;
		case EAura::Battered: Rising(Glow, {1.f, 0.06f, 0.02f}, 9, 7, 1, -70, 2.5f); break;
		case EAura::Storm:
			for (int i = 0; i < 3; ++i) // three blades of light, whirling
			{
				const float A = Clock * 15 + static_cast<float>(i) * Tau / 3, Far = 250;
				for (int n = 0; n < 14; ++n)
				{
					const float Old = static_cast<float>(n) * 0.09f, Fade = 1 - static_cast<float>(n) / 14;
					const Vec U = Heading(A - Old), V = Heading(A - Old - 0.09f), Lift = Up * (Height * (0.36f + 0.12f * static_cast<float>(i)));
					Show(Strip(Feet + Lift + U * Far, Feet + Lift + V * Far, Feet + Lift + V * (Far * 0.5f), Feet + Lift + U * (Far * 0.5f), {1.f, 0.5f, 0.16f}, 0.7f * Fade * Fade * std::min(1.f, 0.5f + static_cast<float>(n)), 1.8f, 10));
				}
			}
			if (Random.Next() < Dt * 24 * Detail) { const Vec U = Heading(Between(0, Tau)); Sparks(Feet + U * 220 + Up * (Height * 0.4f), Vec(-U.Y, U.X, 0), 0.06f, Gold); }
			if (Random.Next() < Dt * 9) Dust(Feet, 260, Colours(ESchool::Steel).Smoke, 3, 0.3f);
			Glint(Middle, {1.f, 0.5f, 0.2f}, 2600, 520);
			break;
		}
	}

	void Stage::Throw(ESchool School, const Vec& From, const Vec& To, float Delay, float Time, float Size, float Arch, int Owner, bool bQuiet)
	{
		Flyers.push_back({School, From, To, From, Delay, std::max(0.05f, Time), 0, Size, Arch, Owner, bQuiet});
	}

	void Stage::Douse(int Owner)
	{
		Flyers.erase(std::remove_if(Flyers.begin(), Flyers.end(), [Owner](const Flyer& F) { return F.Owner == Owner; }), Flyers.end());
	}

	Vec Stage::Along(const Flyer& F, float K) { return F.From + (F.To - F.From) * K + Up * (F.Arch * 4 * K * (1 - K)); }

	void Stage::Trail(Flyer& F, float Dt)
	{
		const Palette& P = Colours(F.School);
		const Vec At = Along(F, Clamp01(F.Age / F.Time)), Go = At - F.Was;
		const float Pace = Go.Length() / std::max(Dt, 0.001f), S = F.Size;
		const Vec Way = Pace > 1 ? Go.Unit() : (F.To - F.From).Unit();
		const auto Head = [&](ELook Look, const Tint& C, float Across, float Heat, float Tall, bool bAlong)
		{
			Mote M = Make(Look, At, bAlong ? Way : Vec(), C, 0.001f, Across * S);
			M.Heat = Heat; M.Tall = Tall; M.bSudden = true; M.Turn = Clock * 6;
			if (bAlong) M.Face = EFace::Along;
			Emit(M);
		};
		// Strewn evenly along the way it has come since the last frame, however long that took.
		const auto Strew = [&](ELook Look, const Tint& C, float Every, float Across, float Life, float Heat, float Scatter, float Carry, float Gravity, bool bSmoke, float Alpha)
		{
			const float Far = Go.Length();
			for (int i = static_cast<int>(Far / Every * Detail + Random.Next()); i > 0; --i)
			{
				Mote M = Make(Look, F.Was + Go * Random.Next() + Anyhow() * (Scatter * S), Way * (Pace * Carry) + Anyhow() * 35, C, Life * Between(0.7f, 1.3f), Across * S * Between(0.7f, 1.3f));
				M.Heat = Heat; M.Gravity = Gravity; M.bSmoke = bSmoke; M.Alpha = Alpha; M.bSudden = true; M.Grow = bSmoke ? 50.f : -Across * S * 0.7f; M.Spin = Between(-3, 3); M.Soft = 8;
				Emit(M);
			}
		};
		switch (F.School)
		{
		case ESchool::Steel:
			if (F.Arch > 0) { Head(Glob, {0.28f, 0.17f, 0.09f}, 26, 1, 1, false); Strew(Smoke, P.Smoke, 30, 16, 0.35f, 1, 5, 0, 0, true, 0.3f); }
			else { Head(Streak, {1.f, 0.9f, 0.7f}, 4, 2.4f, 26, true); Strew(Glow, {0.9f, 0.85f, 0.7f}, 24, 4, 0.14f, 1, 1, 0, 0, false, 0.5f); } // an arrow
			F.Was = At;
			return;
		case ESchool::Fire:
			Strew(Flame, P.Body, 9, 30, 0.3f, 3.2f, 5, 0.1f, -120, false, 1); Strew(Smoke, P.Smoke, 34, 26, 0.7f, 1, 6, 0, -40, true, 0.3f); Strew(Glow, P.Hot, 22, 4, 0.6f, 6, 10, 0.1f, 200, false, 1); break;
		case ESchool::Frost:
			Head(Shard, P.Hot, 15, 2.5f, 3, true); Strew(Smoke, P.Smoke, 24, 26, 0.6f, 1, 5, 0.05f, 30, true, 0.3f); Strew(Shard, P.Body, 26, 6, 0.5f, 3, 8, 0.1f, 260, false, 1); break;
		case ESchool::Void:
			Strew(Smoke, P.Smoke, 14, 40, 0.55f, 1, 8, 0.05f, 0, true, 0.65f); Strew(Glow, P.Body, 9, 15, 0.35f, 3.5f, 12, 0, 0, false, 1); break;
		case ESchool::Holy:
			Head(Streak, P.Hot, 18, 4, 7, true); Strew(Flare, P.Body, 26, 18, 0.4f, 3, 7, 0, 60, false, 1); break;
		case ESchool::Thorn:
			Strew(Leaf, {0.2f, 0.5f, 0.07f}, 14, 13, 0.6f, 1, 9, 0.12f, 220, true, 1); Strew(Glow, P.Body, 11, 9, 0.35f, 3, 6, 0, 0, false, 1); Head(Streak, P.Body, 13, 4, 7, true); break;
		case ESchool::Grave:
			Head(Wisp, P.Hot, 42, 1.8f, 1.1f, false); Strew(Glow, P.Body, 10, 13, 0.45f, 3, 9, 0.02f, -60, false, 1); Strew(Smoke, P.Smoke, 26, 34, 0.7f, 1, 8, 0, -20, true, 0.45f); break;
		case ESchool::Song:
			Strew(Ring, P.Body, 46, 34, 0.35f, 2, 0, 0, 0, false, 0.9f); Strew(Glow, P.Hot, 14, 6, 0.3f, 4, 9, 0, 0, false, 1); break;
		case ESchool::Filth: case ESchool::Blood:
			Head(Glob, P.Body, 30, 0.9f, 1, false); Strew(Glob, P.Body, 17, 12, 0.5f, 0.8f, 8, 0.25f, 600, true, 0.95f); F.Was = At; return;
		case ESchool::Count: break;
		}
		Head(Streak, P.Body, 30, 2.6f, 7, true); // one unbroken tail under all that is strewn
		Head(Glow, P.Body, 62, 3, 1, false);
		Head(Glow, P.Hot, 24, 6, 1, false);
		Glint(At, P.Body, 3200 * S, 420);
		F.Was = At;
	}

	void Stage::Struck(ESchool School, const Vec& At, const Vec& Way, float Power)
	{
		const Palette& P = Colours(School);
		const float S = 0.6f + Power * 0.9f;
		const Vec Out = Way.Unit();
		const bool bWet = School == ESchool::Filth || School == ESchool::Blood;
		if (!bWet)
		{
			Sparks(At, Out, Power * 0.7f, P.Body);
			Mote M = Make(Glow, At, {}, P.Body, 0.25f, 200 * S); M.Heat = 2.5f; M.bSudden = true; Emit(M);
			Shine(At, P.Body, 9000 * S, 600 * S, 0.3f);
		}
		const auto Spray = [&](ELook Look, const Tint& C, float Count, float Size, float Tall, float Pace, float Life, float Heat, float Gravity, bool bSmoke, float Alpha)
		{
			for (int i = Some(Count * S); i > 0; --i)
			{
				Mote M = Make(Look, At, (Anyhow() + Out * 0.5f + Vec(0, 0, 0.3f)) * (Pace * Between(0.35f, 1) * S), C, Life * Between(0.6f, 1.2f), Size * S * Between(0.6f, 1.3f));
				M.Tall = Tall; M.Heat = Heat; M.Gravity = Gravity; M.Drag = 2; M.bSmoke = bSmoke; M.Alpha = Alpha; M.bSudden = true; M.Spin = Between(-5, 5);
				if (Look == Shard || Look == Leaf) M.Face = EFace::Along;
				if (Look == Flame) { M.Face = EFace::Upright; M.Turn = 0; M.Grow = -Size * 0.6f; }
				if (Look == Smoke) { M.Grow = 110; M.Soft = 40; }
				Emit(M);
			}
		};
		switch (School)
		{
		case ESchool::Steel: Spray(Smoke, P.Smoke, 5, 40, 1, 130, 0.8f, 1, 0, true, 0.35f); break;
		case ESchool::Fire: Spray(Flame, P.Body, 16, 52, 1.5f, 240, 0.5f, 3.2f, -260, false, 1); Spray(Smoke, P.Smoke, 7, 60, 1, 120, 1.2f, 1, -80, true, 0.45f); Spray(Glow, P.Hot, 18, 5, 1, 480, 0.9f, 6, 500, false, 1); break;
		case ESchool::Frost: Spray(Shard, P.Hot, 16, 9, 3.2f, 520, 0.6f, 2.2f, 700, false, 1); Spray(Smoke, P.Smoke, 9, 60, 1, 150, 1.1f, 1, 30, true, 0.4f); break;
		case ESchool::Void: Spray(Smoke, P.Smoke, 10, 75, 1, 170, 0.9f, 1, 0, true, 0.7f); Spray(Streak, P.Body, 16, 7, 5, 430, 0.5f, 4, 0, false, 1); break;
		case ESchool::Holy: Spray(Flare, P.Body, 10, 32, 1, 260, 0.6f, 3, 0, false, 1); Spray(Glow, P.Hot, 14, 6, 1, 240, 0.9f, 5, -120, false, 1); break;
		case ESchool::Thorn: Spray(Leaf, {0.2f, 0.5f, 0.07f}, 16, 12, 1.5f, 420, 0.8f, 1, 500, true, 1); Spray(Glow, P.Body, 12, 7, 1, 260, 0.7f, 4, 60, false, 1); break;
		case ESchool::Grave: Spray(Wisp, P.Body, 5, 60, 1.3f, 130, 0.9f, 1.8f, -160, false, 0.9f); Spray(Smoke, P.Smoke, 7, 65, 1, 130, 1, 1, -40, true, 0.5f); break;
		case ESchool::Song: for (int i = 0; i < 3; ++i) { Mote M = Make(Ring, At, {}, P.Body, 0.4f, 30); M.Wait = static_cast<float>(i) * 0.07f; M.Grow = 560 * S; M.Heat = 2.5f; M.bSudden = true; Emit(M); } Spray(Glow, P.Hot, 14, 6, 1, 330, 0.6f, 5, 0, false, 1); break;
		case ESchool::Filth: case ESchool::Blood: Spray(Glob, P.Body, 20, 17, 1, 420, 0.7f, 0.8f, 980, true, 0.95f); Spray(Smoke, P.Smoke, 5, 50, 1, 110, 0.7f, 1, 0, true, 0.45f); break;
		case ESchool::Count: break;
		}
	}

	void Stage::Erupt(ESchool School, const Vec& Floor, float Radius)
	{
		const Palette& P = Colours(School);
		const float Area = std::min(2.5f, Radius / 350);
		const auto Anywhere = [&]() { return Floor + Heading(Between(0, Tau)) * (Radius * 0.92f * std::sqrt(Random.Next())); };
		const bool bWet = School == ESchool::Filth || School == ESchool::Blood;
		Wave(Floor + Vec(0, 0, 5), Radius, P.Body, 0.5f, bWet ? 1.2f : 3.f);
		if (!bWet) Shine(Floor + Vec(0, 0, 90), P.Body, 22000 * std::min(1.6f, Area), Radius * 2.2f, 0.45f);
		if (P.Circle != LookCount)
		{
			Mote M = Make(P.Circle, Floor + Vec(0, 0, 4), {}, P.Body, 0.9f, Radius * 1.8f); M.Face = EFace::Floor; M.Heat = 3; M.bSudden = true; M.Soft = 1; M.Spin = 0.5f; Emit(M);
		}
		const auto Column = [&](ELook Look, const Tint& C, float Count, float Size, float Tall, float Rise, float Life, float Heat, float Spread, bool bSmoke, float Alpha)
		{
			for (int i = Some(Count * Area); i > 0; --i)
			{
				Mote M = Make(Look, Anywhere(), Up * (Rise * Between(0.5f, 1.2f)), C, Life * Between(0.7f, 1.2f), Size * Between(0.65f, 1.3f));
				M.Wait = Between(0, Spread); M.Tall = Tall; M.Heat = Heat; M.bSudden = true; M.bSmoke = bSmoke; M.Alpha = Alpha; M.Soft = 20;
				if (Look == Flame || Look == Shard || Look == Wisp || Look == Streak) { M.Face = EFace::Upright; M.Turn = Look == Flame ? Between(-0.25f, 0.25f) : 0.f; }
				if (Look == Flame) M.Grow = -Size * 0.5f;
				if (Look == Smoke) { M.Grow = 90; M.Spin = Between(-1, 1); M.Soft = 60; }
				Emit(M);
			}
		};
		switch (School)
		{
		case ESchool::Fire:
			Column(Flame, P.Body, 80, 95, 1.9f, 190, 0.6f, 3, 0.16f, false, 1); Column(Glow, P.Hot, 34, 6, 1, 420, 1.1f, 6, 0.2f, false, 1); Column(Smoke, P.Smoke, 16, 110, 1, 170, 1.7f, 1, 0.3f, true, 0.5f); break;
		case ESchool::Frost:
			for (int i = Some(26 * Area); i > 0; --i) // spears of ice thrust up, stand a moment and melt
			{
				Mote M = Make(Shard, Anywhere() + Vec(0, 0, 35), {}, {0.5f, 0.8f, 1.f}, Between(0.7f, 1.1f), Between(26, 50));
				M.Face = EFace::Upright; M.Turn = Between(-0.35f, 0.35f); M.Tall = Between(2.2f, 3.6f); M.Heat = 1.5f; M.bSudden = true; M.Wait = Between(0, 0.12f); M.Soft = 6;
				Emit(M);
			}
			Column(Smoke, P.Smoke, 20, 120, 1, 40, 1.6f, 1, 0.2f, true, 0.4f); Column(Glow, P.Hot, 26, 5, 1, 200, 1, 5, 0.2f, false, 1); break;
		case ESchool::Void:
			for (int i = Some(34 * Area); i > 0; --i) // everything about is dragged in
			{
				const Vec Off = Heading(Between(0, Tau)) * (Radius * Between(0.6f, 1.1f)) + Vec(0, 0, Between(20, 160));
				Mote M = Make(Streak, Floor + Off, Off * -2.4f, P.Body, 0.42f, Between(6, 11)); M.Face = EFace::Along; M.Tall = 7; M.Heat = 4; Emit(M);
			}
			Column(Smoke, P.Smoke, 24, 130, 1, 120, 1.3f, 1, 0.25f, true, 0.75f); Column(Streak, P.Body, 16, 20, 9, 230, 0.6f, 3, 0.3f, false, 1);
			{ Mote M = Make(Glow, Floor + Vec(0, 0, 80), {}, P.Body, 0.6f, Radius * 1.5f); M.Heat = 2.5f; M.bSudden = true; M.Grow = -Radius * 1.5f; Emit(M); } break;
		case ESchool::Holy:
			Column(Streak, P.Body, 22, 26, 12, 60, 0.7f, 2.6f, 0.2f, false, 1); Column(Flare, P.Hot, 12, 40, 1, 160, 0.8f, 3, 0.3f, false, 1); break;
		case ESchool::Thorn:
			for (int i = Some(30 * Area); i > 0; --i)
			{
				Mote M = Make(Leaf, Anywhere() + Vec(0, 0, 30), {}, {0.13f, 0.34f, 0.05f}, Between(0.8f, 1.2f), Between(28, 48)); // briars spring up
				M.Face = EFace::Upright; M.Turn = Between(-0.5f, 0.5f); M.Tall = Between(1.8f, 2.8f); M.bSmoke = true; M.bSudden = true; M.Wait = Between(0, 0.15f); M.Soft = 5;
				Emit(M);
			}
			Column(Glow, P.Body, 24, 7, 1, 170, 1, 4, 0.2f, false, 1); Dust(Floor, Radius, Colours(ESchool::Steel).Smoke, 12, 0.35f); break;
		case ESchool::Grave:
			Column(Wisp, P.Body, 15, 75, 1.5f, 190, 1, 1.8f, 0.35f, false, 0.95f); Column(Smoke, P.Smoke, 18, 120, 1, 80, 1.5f, 1, 0.3f, true, 0.55f); Column(Glow, P.Hot, 22, 6, 1, 260, 1, 5, 0.3f, false, 1); break;
		case ESchool::Song:
			for (int i = 0; i < 3; ++i) { Mote M = Make(Ring, Floor + Vec(0, 0, 30 + 45 * static_cast<float>(i)), {}, P.Body, 0.5f, Radius * 0.4f); M.Face = EFace::Floor; M.Wait = static_cast<float>(i) * 0.08f; M.Grow = Radius * 2.6f; M.Heat = 2.5f; M.bSudden = true; Emit(M); }
			Column(Flare, P.Hot, 16, 34, 1, 150, 0.7f, 3, 0.3f, false, 1); break;
		case ESchool::Filth: case ESchool::Blood:
			for (int i = 0; i < 5; ++i) // pools of it
			{
				Mote M = Make(Glob, Floor + Heading(Between(0, Tau)) * (i ? Radius * 0.6f : 0.f) + Vec(0, 0, 4 + 0.3f * static_cast<float>(i)), {}, P.Body, 1.4f, Radius * (i ? Between(0.4f, 0.75f) : 1.15f)); M.Face = EFace::Floor; M.Grow = Radius * 0.3f; M.Drag = 3; M.bSmoke = true; M.bSudden = true; M.Heat = 0.45f; M.Alpha = 0.8f; M.Soft = 1; Emit(M);
			}
			for (int i = Some(85 * Area); i > 0; --i)
			{
				Mote M = Make(Glob, Anywhere(), Heading(Between(0, Tau)) * Between(30, 210) + Up * Between(160, 560), P.Body, Between(0.6f, 1), Between(7, 30)); M.Face = EFace::Along; M.Tall = 1.5f; M.Gravity = 980; M.bSmoke = true; M.bSudden = true; M.Heat = 0.8f; M.Alpha = 0.95f; M.Soft = 6; Emit(M);
			}
			for (int i = Some(12 * Area); i > 0; --i) // bubbles in what is left
			{
				Mote M = Make(Glob, Anywhere() + Vec(0, 0, 8), Up * 14, P.Hot, Between(0.5f, 1.1f), 6); M.Grow = Between(18, 40); M.Wait = Between(0.1f, 0.9f); M.Heat = 0.7f; M.Soft = 4; Emit(M);
			}
			Dust(Floor, Radius, P.Smoke, 12, 0.5f); break;
		case ESchool::Steel:
		{
			Mote M = Make(Cracks, Floor + Vec(0, 0, 4), {}, P.Body, 0.9f, Radius * 1.5f); M.Face = EFace::Floor; M.Heat = 2; M.bSudden = true; M.Soft = 1; Emit(M);
			Dust(Floor, Radius, P.Smoke, 20, 0.5f);
			for (int i = Some(20 * Area); i > 0; --i) { Mote S = Make(Shard, Anywhere(), Heading(Between(0, Tau)) * Between(40, 220) + Up * Between(200, 460), {0.2f, 0.17f, 0.14f}, Between(0.5f, 0.9f), Between(6, 15)); S.Gravity = 980; S.bSmoke = true; S.bSudden = true; S.Spin = Between(-9, 9); S.Tall = 1.4f; Emit(S); } // broken stone
			Sparks(Floor + Vec(0, 0, 25), Up, 0.5f, P.Body); break;
		}
		case ESchool::Count: break;
		}
	}

	void Stage::Sweep(ESchool School, const Vec& Feet, float Yaw, float Range)
	{
		const Palette& P = Colours(School);
		// The stroke itself, chest high and again along the floor, running out to the edge.
		for (int Low = 0; Low < 2; ++Low)
		{
			const int Parts = 12;
			for (int i = 0; i < Parts; ++i)
			{
				const float A = Yaw - ConeHalf + 2 * ConeHalf * (static_cast<float>(i) + 0.5f) / Parts;
				Mote M = Make(Slash, Feet + Heading(A) * (Range * (Low ? 0.45f : 0.3f)) + Vec(0, 0, Low ? 6.f : 105.f), Heading(A) * (Range * 1.5f), Low ? P.Body : P.Hot, 0.34f, Range * 0.42f);
				M.Face = EFace::Floor; M.Turn = A; M.Drag = 2.5f; M.Grow = Range * 0.5f; M.Heat = Low ? 1.1f : 1.3f; M.Wait = static_cast<float>(i) * 0.007f; M.bSudden = true; M.Soft = 3; M.Alpha = 0.6f;
				Emit(M);
			}
		}
		for (int i = 0; i < 4; ++i)
		{
			const float A = Yaw + ConeHalf * Between(-0.8f, 0.8f);
			const Vec At = Feet + Heading(A) * (Range * Between(0.35f, 0.85f));
			if (School == ESchool::Steel) { Sparks(At + Vec(0, 0, 20), Heading(A), 0.25f, P.Body); Dust(At, Range * 0.3f, P.Smoke, 5, 0.45f); }
			else Struck(School, At + Vec(0, 0, 40), Heading(A) + Up * 0.5f, 0.45f);
		}
		if (School == ESchool::Steel) { Mote M = Make(Cracks, Feet + Heading(Yaw) * (Range * 0.5f) + Vec(0, 0, 4), {}, P.Body, 0.7f, Range * 0.8f); M.Face = EFace::Floor; M.Heat = 1.4f; M.bSudden = true; M.Soft = 1; Emit(M); }
		Shine(Feet + Heading(Yaw) * (Range * 0.5f) + Vec(0, 0, 90), P.Body, 9000, Range * 1.5f, 0.3f);
	}

	void Stage::Roar(ESchool School, const Vec& Feet, float Radius)
	{
		const Palette& P = Colours(School);
		for (int i = 0; i < 4; ++i)
		{
			Mote M = Make(Ring, Feet + Vec(0, 0, 8 + 40 * static_cast<float>(i)), {}, P.Body, 0.9f, 120);
			M.Face = EFace::Floor; M.Wait = static_cast<float>(i) * 0.11f; M.Grow = Radius * 2.4f; M.Heat = 2.4f; M.bSudden = true; M.Soft = 3;
			Emit(M);
		}
		const int N = Some(44);
		for (int i = 0; i < N; ++i)
		{
			const Vec Out = Heading(Tau * (static_cast<float>(i) + Random.Next()) / static_cast<float>(N));
			Mote M = Make(School == ESchool::Grave ? Wisp : School == ESchool::Filth ? Glob : Streak, Feet + Out * 70 + Vec(0, 0, Between(50, 190)), Out * (Radius * Between(0.9f, 1.5f)), P.Body, Between(0.7f, 1.1f), School == ESchool::Grave ? 75.f : School == ESchool::Filth ? 24.f : 12.f);
			M.Drag = 0.9f; M.Heat = School == ESchool::Filth ? 0.8f : 2.4f; M.Spin = 0; M.bSudden = true;
			if (School == ESchool::Grave) { M.Turn = 0; M.Tall = 1.3f; M.Sway = 90; }
			else if (School == ESchool::Filth) { M.Gravity = 300; M.bSmoke = true; }
			else { M.Face = EFace::Along; M.Tall = 8; }
			Emit(M);
		}
		Shine(Feet + Vec(0, 0, 150), P.Body, 30000, Radius * 1.4f, 0.8f);
	}

	void Stage::Mend(const Vec& Feet, float Height)
	{
		const Tint Green = {0.25f, 1.f, 0.35f};
		Mote C = Make(Briar, Feet + Vec(0, 0, 4), {}, Green, 1.2f, 260); C.Face = EFace::Floor; C.Spin = 1.2f; C.Heat = 2.5f; C.bSudden = true; C.Soft = 1; Emit(C);
		for (int i = Some(30); i > 0; --i)
		{
			Mote M = Make(i % 3 ? Glow : Flare, Feet + Heading(Between(0, Tau)) * Between(20, 65) + Up * Between(0, Height * 0.5f), Up * Between(90, 240), Green, Between(0.7f, 1.2f), i % 3 ? 7.f : 30.f);
			M.Wait = Between(0, 0.35f); M.Heat = 4; M.Sway = 40;
			Emit(M);
		}
		Shine(Feet + Up * (Height * 0.5f), Green, 9000, 480, 0.8f);
	}

	void Stage::Fizzle(ESchool School, const Vec& Hands)
	{
		const Palette& P = Colours(School);
		for (int i = Some(18); i > 0; --i) { Mote M = Make(Streak, Hands, Anyhow() * Between(160, 420), P.Body, Between(0.3f, 0.6f), 5); M.Face = EFace::Along; M.Tall = 4; M.Gravity = 700; M.Heat = 3; M.bSudden = true; Emit(M); }
		for (int i = Some(5); i > 0; --i) { Mote M = Make(Smoke, Hands + Anyhow() * 15, Up * Between(30, 80), {0.12f, 0.12f, 0.13f}, Between(0.6f, 1), 45); M.Grow = 60; M.bSmoke = true; M.Alpha = 0.5f; Emit(M); }
		Mote M = Make(Ring, Hands, {}, {0.45f, 0.8f, 1.f}, 0.3f, 30); M.Grow = 700; M.Heat = 3; M.bSudden = true; Emit(M);
	}

	void Stage::Act(EAbility Ability, const Vec& Feet, float Yaw, const Vec& Goal)
	{
		const Palette& Steel = Colours(ESchool::Steel);
		const Vec On = Feet + Vec(0, 0, 4), Back = Heading(Yaw) * -1;
		switch (Ability)
		{
		case EAbility::Charge: // speed lines where he was, and the floor kicked up behind
			for (int i = Some(26); i > 0; --i)
			{
				const Vec Side(-Back.Y, Back.X, 0);
				Mote M = Make(Streak, Feet + Side * Between(-60, 60) + Vec(0, 0, Between(15, 175)) + Back * Between(-240, 60), Heading(Yaw) * Between(700, 1500), {1.f, 0.5f, 0.2f}, Between(0.2f, 0.42f), Between(4, 9)); M.Face = EFace::Along; M.Tall = 14; M.Drag = 2; M.Heat = 2.4f; Emit(M);
			}
			Dust(Feet, 170, Steel.Smoke, 16, 0.5f); Wave(On, 190, Steel.Body); break;
		case EAbility::Recklessness: Erupt(ESchool::Blood, Feet, 190); Struck(ESchool::Fire, Feet + Vec(0, 0, 90), Up, 0.7f); Wave(On, 320, {1.f, 0.08f, 0.02f}, 0.6f, 4); break;
		case EAbility::LastStand: Erupt(ESchool::Holy, Feet, 210); Wave(On, 330, Gold, 0.7f, 4); break;
		case EAbility::Bladestorm: Wave(On, 420, Steel.Body, 0.5f, 3); Dust(Feet, 300, Steel.Smoke, 18, 0.45f); break;
		case EAbility::Shockwave:
			for (int i = 0; i < 6; ++i) { const float Far = 130 + 150 * static_cast<float>(i); Mote M = Make(Cracks, On + Heading(Yaw) * (Far * 0.5f), {}, {1.f, 0.4f, 0.1f}, 1.1f, 200 + Far); M.Face = EFace::Floor; M.Wait = static_cast<float>(i) * 0.05f; M.Heat = 3; M.bSudden = true; M.Soft = 1; M.Alpha = 0.55f; Emit(M); }
			Wave(On, 1000, Steel.Body, 0.7f, 3.5f); Dust(Feet, 620, Steel.Smoke, 34, 0.5f); Erupt(ESchool::Steel, Feet, 460); break;
		case EAbility::Dawn:
		{
			Wave(On, 200, Gold, 0.5f, 3);
			Mote M = Make(Sun, Feet + Vec(0, 0, 110) - Back * 60, {}, Gold, 0.55f, 150); M.Heat = 3; M.Grow = 160; M.bSudden = true; M.Turn = 0; Emit(M);
			Shine(Feet + Vec(0, 0, 110), Gold, 12000, 520, 0.5f); break;
		}
		case EAbility::Reckoning: // a hand of light comes down on whoever is called out
		{
			for (int i = 0; i < 5; ++i) { Mote M = Make(Streak, Goal + Vec(0, 0, 60 + 90 * static_cast<float>(i)), Up * -500, Gold, 0.4f, 46); M.Face = EFace::Along; M.Tall = 6; M.Wait = 0.05f * static_cast<float>(4 - i); M.Heat = 3; M.bSudden = true; Emit(M); }
			Mote M = Make(Sun, Goal + Vec(0, 0, 4), {}, Gold, 1, 270); M.Face = EFace::Floor; M.Spin = 0.8f; M.Heat = 3; M.bSudden = true; M.Soft = 1; Emit(M);
			Wave(On, 240, Gold); Shine(Goal + Vec(0, 0, 130), Gold, 12000, 520, 0.6f); break;
		}
		default: break;
		}
	}

	void Stage::Land(EAbility Ability, const Vec& At, const Vec& Way, const Vec& Floor, bool bCrit)
	{
		const Vec Out = Way.Unit();
		const float Yaw = std::atan2(Out.Y, Out.X);
		const auto Gash = [&](const Tint& C, float Size, float Turn, float Life, float Heat)
		{
			Mote M = Make(Slash, At, {}, C, Life, Size); M.Turn = Turn; M.Grow = Size * 1.1f; M.Heat = Heat; M.bSudden = true; M.Soft = 6; Emit(M);
		};
		if (bCrit) { Mote M = Make(Flare, At, {}, Gold, 0.18f, 230); M.Heat = 4; M.bSudden = true; M.Turn = 0; Emit(M); }
		switch (Ability)
		{
		case EAbility::Mortal: Gash({1.f, 0.05f, 0.03f}, 260, 0.6f, 0.34f, 2.2f); Gash({1.f, 0.4f, 0.22f}, 200, 0.6f, 0.2f, 2.6f); Struck(ESchool::Blood, At, Out, 0.75f); Shine(At, {1.f, 0.15f, 0.05f}, 8000, 420, 0.25f); break;
		case EAbility::Heroic: Gash({1.f, 0.48f, 0.12f}, 250, -0.7f, 0.3f, 2.2f); Sparks(At, Out, 0.65f, Gold); Shine(At, Gold, 7000, 400, 0.22f); break;
		case EAbility::Charge: Wave(Floor + Vec(0, 0, 5), 260, {1.f, 0.5f, 0.2f}, 0.45f, 3.5f); Sparks(At, Out, 0.8f, {1.f, 0.6f, 0.25f}); Dust(Floor, 220, Colours(ESchool::Steel).Smoke, 14, 0.5f); break;
		case EAbility::Pummel: { Mote M = Make(Flare, At, {}, {0.7f, 0.5f, 1.f}, 0.25f, 250); M.Heat = 4.5f; M.bSudden = true; Emit(M); Mote R = Make(Ring, At, {}, {0.7f, 0.6f, 1.f}, 0.28f, 40); R.Grow = 800; R.Heat = 2.5f; R.bSudden = true; Emit(R); Sparks(At, Out, 0.35f, {0.8f, 0.7f, 1.f}); break; }
		case EAbility::Execute:
			Gash({1.f, 0.03f, 0.02f}, 430, 0.9f, 0.5f, 2.6f); Gash({1.f, 0.4f, 0.28f}, 340, 0.9f, 0.26f, 3); Struck(ESchool::Blood, At, Out, 1); Erupt(ESchool::Steel, Floor, 230); Wave(Floor + Vec(0, 0, 5), 430, {1.f, 0.05f, 0.02f}, 0.6f, 4);
			Shine(At, {1.f, 0.1f, 0.04f}, 20000, 700, 0.45f); break;
		case EAbility::Whirlwind: case EAbility::Bladestorm: Gash({1.f, 0.5f, 0.16f}, 190, 0.1f, 0.22f, 2); Sparks(At, Vec(-Out.Y, Out.X, 0.2f), 0.4f, {1.f, 0.6f, 0.25f}); break;
		case EAbility::Shockwave: Sparks(At, Up, 0.6f, {1.f, 0.5f, 0.2f}); Dust(Floor, 130, Colours(ESchool::Steel).Smoke, 8, 0.5f); break;
		case EAbility::Hammer: case EAbility::Dawn: { Struck(ESchool::Holy, At, Out, Ability == EAbility::Hammer ? 0.35f : 0.55f); Mote M = Make(Sun, At + Heading(Yaw) * -10, {}, Gold, 0.35f, 60); M.Grow = 260; M.Heat = 2.4f; M.Turn = 0; M.bSudden = true; Emit(M); break; }
		default: break;
		}
	}

	void Stage::Step(float Dt)
	{
		Clock += Dt;
		for (size_t i = 0; i < Flyers.size();)
		{
			Flyer& F = Flyers[i];
			if (F.Delay > 0) { F.Delay -= Dt; ++i; continue; }
			F.Age += Dt;
			Trail(F, Dt);
			if (F.Age < F.Time) { ++i; continue; }
			const Flyer Done = F;
			Flyers.erase(Flyers.begin() + static_cast<std::ptrdiff_t>(i));
			if (!Done.bQuiet) Struck(Done.School, Done.To, Done.From - Done.To, std::min(1.f, 0.35f * Done.Size));
		}
		for (size_t i = 0; i < Motes.size();)
		{
			Mote& M = Motes[i];
			if (M.Wait > 0) { M.Wait -= Dt; ++i; continue; }
			// What is made for one frame is shown before it ages.
			if (M.Age >= M.Life || (M.Age > 0 && M.Life <= 0.001f)) { M = Motes.back(); Motes.pop_back(); continue; }
			M.Age += M.Life <= 0.001f ? 0.0005f : Dt;
			const float Keep = M.Drag > 0 ? std::exp(-M.Drag * Dt) : 1.f;
			M.Speed = M.Speed * Keep;
			M.Speed.Z -= M.Gravity * Dt;
			M.Where = M.Where + M.Speed * Dt;
			if (M.Sway > 0) { const float Odd = M.Turn * 3; M.Where = M.Where + Vec(std::sin(Clock * 2.1f + Odd), std::cos(Clock * 1.7f + Odd), 0) * (M.Sway * Dt); }
			if (M.Face == EFace::Floor) M.Grow *= Keep;
			M.Size = std::max(0.f, M.Size + M.Grow * Dt);
			M.Turn += M.Spin * Dt;
			++i;
		}
		for (Lamp& L : Lit) L.Age += Dt;
		Lit.erase(std::remove_if(Lit.begin(), Lit.end(), [](const Lamp& L) { return L.Age >= L.Life; }), Lit.end());
	}

	void Stage::Draw(const Vec& Eye, const Vec& Ahead, std::vector<Quad>& Lights, std::vector<Quad>& Smokes, std::vector<Lamp>& Lamps)
	{
		Lights.clear(); Smokes.clear(); Lamps.clear();
		Lights.swap(Now); Smokes.swap(NowSmoke);
		Vec Right = Vec(-Ahead.Y, Ahead.X, 0);
		Right = Right.Length() > 0.01f ? Right.Unit() : Vec(0, 1, 0);
		const Vec Top(Ahead.Y * Right.Z - Ahead.Z * Right.Y, Ahead.Z * Right.X - Ahead.X * Right.Z, Ahead.X * Right.Y - Ahead.Y * Right.X);
		for (const Mote& M : Motes)
		{
			if (M.Wait > 0 || M.Size <= 0.1f || M.Age >= M.Life) continue;
			if ((M.Where - Eye).X * Ahead.X + (M.Where - Eye).Y * Ahead.Y + (M.Where - Eye).Z * Ahead.Z < -M.Size * 2) continue; // behind him
			const float K = M.Life <= 0.001f ? 0.f : Clamp01(M.Age / M.Life);
			const float Fade = M.bSudden ? 1 - K * K * (3 - 2 * K) : std::min(1.f, std::min(K * 6, (1 - K) * 2.5f));
			if (M.Alpha * Fade < 0.004f) continue;
			Vec U = Right, V = Top, At = M.Where;
			float Wide = M.Size * 0.5f, Tall = Wide * M.Tall;
			if (M.Face == EFace::Floor) { U = Heading(M.Turn); V = Heading(M.Turn - Tau / 4); }
			else if (M.Face == EFace::Along)
			{
				// Lies along the way it goes, turned about that line to be seen as broadly as it can.
				const Vec Go = M.Speed.Unit(), See = M.Where - Eye;
				const Vec Side(Go.Y * See.Z - Go.Z * See.Y, Go.Z * See.X - Go.X * See.Z, Go.X * See.Y - Go.Y * See.X);
				V = Side.Length() > 0.5f ? Side.Unit() : Top;
				U = Go;
				if (M.Look == Streak) { std::swap(Wide, Tall); At = At - U * (Wide * 0.55f); } // its head is where it is
				else { V = Go; U = Side.Length() > 0.5f ? Side.Unit() : Right; }
			}
			else
			{
				if (M.Face == EFace::Upright) V = Up;
				const float C = std::cos(M.Turn), S = std::sin(M.Turn);
				const Vec A = U * C + V * S, B = V * C - U * S;
				U = A; V = B;
			}
			Quad Q = {{At - U * Wide + V * Tall, At + U * Wide + V * Tall, At + U * Wide - V * Tall, At - U * Wide - V * Tall}, 0, 0, 0, 0, M.Colour, M.Alpha * Fade, M.Heat, M.Soft};
			Cut(Q, M.Look);
			(M.bSmoke ? Smokes : Lights).push_back(Q);
		}
		const auto Far = [&](const Quad& Q) { const Vec D = (Q.P[0] + Q.P[2]) * 0.5f - Eye; return D.X * D.X + D.Y * D.Y + D.Z * D.Z; };
		std::sort(Smokes.begin(), Smokes.end(), [&](const Quad& A, const Quad& B) { return Far(A) > Far(B); });
		Lamps.swap(NowLamps);
		for (Lamp L : Lit) { const float K = 1 - L.Age / L.Life; L.Power *= K * K; Lamps.push_back(L); }
		const auto Strength = [&](const Lamp& L) { const Vec D = L.At - Eye; return L.Power / (40000 + D.X * D.X + D.Y * D.Y + D.Z * D.Z); };
		std::sort(Lamps.begin(), Lamps.end(), [&](const Lamp& A, const Lamp& B) { return Strength(A) > Strength(B); });
	}

	void Stage::Clear() { Motes.clear(); Flyers.clear(); Lit.clear(); NowLamps.clear(); Now.clear(); NowSmoke.clear(); }
}
}
