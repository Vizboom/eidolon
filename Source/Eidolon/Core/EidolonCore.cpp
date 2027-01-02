#include "EidolonCore.h"

#include <algorithm>
#include <cmath>
#include <cstring>
#include <map>

namespace Eidolon
{
#include "Generated.inl"
#include "Bosses.inl"
#include "Mobs.inl"
#include "Packs.inl"

	namespace
	{
		const float Tau = 6.2831853f;
		float Lerp(float A, float B, float K) { return A + (B - A) * K; }
		float Clamp(float V, float Lo, float Hi) { return std::max(Lo, std::min(Hi, V)); }
		PoseRow Blend(const PoseRow& A, const PoseRow& B, float K, float WristK)
		{
			PoseRow R;
			for (int i = 0; i < 14; ++i) R.V[i] = Lerp(A.V[i], B.V[i], i == 6 ? WristK : K);
			return R;
		}
		PoseRow Blend(const PoseRow& A, const PoseRow& B, float K) { return Blend(A, B, K, K); }
		float Dist(const Fighter& A, const Fighter& B) { return std::hypot(A.X - B.X, A.Y - B.Y); }
		float AngleTo(const Fighter& A, const Fighter& B) { return std::atan2(B.Y - A.Y, B.X - A.X); }
		// Longer cooldowns and heavier hits than the browser game.
		const AbilityDef GAbilities[] = {
			{"mortal", "Mortal Strike", 2.7f, 3.5f, 0, 8, 0, 20, 0, false, false, 0.6f, 0.8f},
			{"heroic", "Heroic Strike", 2.f, 3.5f, 0, 3, 30, 0, 0, false, false, 0.45f, 0.6f},
			{"charge", "Charge", 1, 24, 6, 15, 0, 25, 0, true, false, 1, 0.7f},
			{"pummel", "Pummel", 0.8f, 3.5f, 0, 14, 0, 10, 0, true, false, 0.3f, 0.5f},
			{"whirlwind", "Whirlwind", 1.9f, 7, 0, 9, 30, 0, 0, false, true, 0.5f, 0.75f},
			{"execute", "Execute", 4.6f, 3.5f, 0, 6, 20, 0, 0.25f, false, false, 0.9f, 1},
			// The talents' abilities. Their ids pick the animation.
			{"taunt", "Recklessness", 0, 0, 0, 60, 0, 40, 0, true, true, 1, 0.5f},
			{"whirlwind", "Bladestorm", 1.15f, 8, 0, 40, 0, 0, 0, false, true, 0.5f, 0.8f},
			{"taunt", "Last Stand", 0, 0, 0, 60, 0, 0, 0, true, true, 1, 0.4f},
			{"thunderclap", "Shockwave", 1.8f, 10, 0, 25, 0, 0, 0, false, true, 0.7f, 1},
			{"righthammer", "Righteous Hammer", 1.05f, 3.5f, 0, 3, 0, 0, 0, false, false, 1, 0.4f},
			{"righteousshield", "Shield of Dawn", 1.3f, 3.5f, 0, 8, 0, 0, 0, false, false, 0.7f, 0.55f},
			{"reckoning", "Hand of Reckoning", 0, 24, 0, 8, 0, 0, 0, true, false, 1, 0},
		};
	}

	const FighterStats& WarlordStats = GWarlord;
	const FighterStats& WardenStats = GWarden;
	const FighterStats& GuardStats = GGuard;
	const FighterStats& PaladinStats = GPaladin;
	const AbilityDef& GetAbility(EAbility Id) { return GAbilities[static_cast<int>(Id)]; }
	float AbilityContact(EStyle Style, EAbility Id, float Haste)
	{
		const AbilityDef& A = GetAbility(Id);
		const float* D = TempoOf(Style);
		return D[0] * A.Wind / Haste + (std::string(A.Id) == "whirlwind" ? 0.2f : D[1] / Haste);
	}
	const float* TempoOf(EStyle Style) { return GTempo[static_cast<int>(Style)]; }
	float ContactTime(EStyle Style, float Haste) { const float* D = TempoOf(Style); return (D[0] + D[1]) / std::max(0.6f, Haste); }
	float WrapAngle(float A) { return std::atan2(std::sin(A), std::cos(A)); }
	const MoveDef* FindMove(const std::string& Name)
	{
		for (const MoveDef& M : GMoves) if (Name == M.Name) return &M;
		return nullptr;
	}
	float Rng::Next()
	{
		State += 0x6D2B79F5u;
		unsigned Z = (State ^ (State >> 15)) * (State | 1u);
		Z ^= Z + (Z ^ (Z >> 7)) * (Z | 61u);
		return static_cast<float>((Z ^ (Z >> 14)) >> 8) / 16777216.f;
	}

	static const float BruteLegs = 1.09f; // the warden's legs beside a hero's

	// ------------------------------------------------------------ animation
	void Animator::Strike(const std::string& Name, bool bQuick, float Haste)
	{
		if (bHold && Move) { bHold = false; Dur[0] = ActT; return; } // let go of a blow already wound up
		const std::vector<std::string>& Set = GSets[static_cast<int>(Style)];
		const MoveDef* Next = Name.empty() ? nullptr : FindMove(Name);
		if (!Next)
		{
			const auto Pick = [this](const std::vector<std::string>& Names) { return Names[std::min(Names.size() - 1, static_cast<size_t>(Random.Next() * static_cast<float>(Names.size())))]; };
			std::vector<std::string> Other, Chain;
			for (const std::string& N : Set) if (N != Last && !(bBlunt && N == "thrust")) Other.push_back(N);
			const auto It = GFlow.find(Last);
			if (It != GFlow.end()) for (const std::string& N : It->second) if (!(bBlunt && N == "thrust") && ((Style != EStyle::Two && Style != EStyle::Beast) || std::find(Set.begin(), Set.end(), N) != Set.end())) Chain.push_back(N);
			Next = FindMove(Pick(!Chain.empty() && Random.Next() < 0.8f ? Chain : Other.empty() ? Set : Other));
		}
		Move = Next;
		Last = Next->Name;
		for (int i = 0; i < 4; ++i) Dur[i] = TempoOf(Style)[i] / std::max(0.6f, Haste);
		if (bQuick) Dur[0] *= 0.3f;
		if (Last == "whirl") Dur[1] = Dur[2] = 0.2f;
		ActT = 0; Stop = 0; bHold = bWent = bContact = false; CurPhase = 0;
		From = Cur;
		++Swings;
	}
	float Animator::ClipPosition(float ContactAt) const
	{
		const float Land = std::max(0.01f, Dur[0] + Dur[1]), Rest = std::max(0.01f, Dur[2] + Dur[3]);
		return ActT < Land ? ContactAt * ActT / Land : std::min(1.f, ContactAt + (1.f - ContactAt) * (ActT - Land) / Rest);
	}
	void Animator::StrikeAbility(const std::string& Ability, float Wind, float Haste)
	{
		const auto It = GAbilityMove.find(Ability);
		bHold = false;
		Strike(It == GAbilityMove.end() ? std::string() : It->second, false, Haste);
		Dur[0] *= Wind;
	}
	void Animator::WindUp(const std::string& Name, float CastTime)
	{
		bHold = false;
		Strike(Name);
		Dur[0] = std::min(0.6f, CastTime * 0.5f);
		bHold = true;
	}
	void Animator::CancelWindUp() { if (bHold) { bHold = false; Move = nullptr; } }
	void Animator::Bite(float Seconds) { if (Move && !bContact) Stop = std::max(Stop, Seconds); else Freeze(Seconds); }
	void Animator::Freeze(float Seconds) { FreezeT = std::max(FreezeT, Seconds); }
	void Animator::Flinch(float Dir, float Force) { SwayVX += std::cos(Dir) * Force; SwayVZ -= std::sin(Dir) * Force; }

	PoseRow Animator::ActPose(const PoseRow& Base, float Dt)
	{
		if (!Move) return Base;
		if (!bHasCur) { From = Base; bHasCur = true; }
		const PoseRow &W = Move->Key[0], &C = Move->Key[1], &F = Move->Key[2];
		ActT += Dt; CurPhase = 0;
		if (bHold && ActT > Dur[0]) ActT = Dur[0];
		float Local = ActT;
		if (Local < Dur[0] || bHold)
		{
			const float K = 1.f - std::pow(1.f - std::min(1.f, Local / std::max(0.01f, Dur[0])), 3.f);
			PoseRow R = Blend(From, W, K);
			if (bHold && Local >= Dur[0]) { R.V[0] += std::sin(T * 38.f) * 0.012f; R.V[3] += std::sin(T * 31.f) * 0.015f; } // straining
			return R;
		}
		if (!bWent) { bWent = true; bWhoosh = true; }
		Local -= Dur[0];
		if (Local < Dur[1]) { const float K = Local / Dur[1]; CurPhase = 1; return Blend(W, C, K * K * 0.6f + K * 0.4f, K * K * K); }
		if (!bContact) { bContact = true; if (Stop > 0) FreezeT = Stop; }
		Local -= Dur[1];
		if (Local < Dur[2]) { CurPhase = 2; return Blend(C, F, 1.f - std::pow(1.f - Local / Dur[2], 3.f)); }
		Local -= Dur[2];
		const float K = std::min(1.f, Local / Dur[3]);
		if (K >= 1.f) { Move = nullptr; return Base; }
		PoseRow End = Base;
		if (F.V[13] != 0.f) End.V[13] = Tau;
		return Blend(F, End, K * K * (3.f - 2.f * K));
	}

	void TurnToward(float& Yaw, float& Speed, float Want, float Dt)
	{
		// A damped spring, so he swings round rather than snapping. It only holds together in short steps.
		while (Dt > 0.f)
		{
			const float Step = std::min(Dt, 1.f / 60.f);
			Speed += (std::remainder(Want - Yaw, 360.f) * 220.f - Speed * 28.f) * Step;
			Yaw = std::remainder(Yaw + Speed * Step, 360.f);
			Dt -= Step;
		}
	}

	const BodyPose& Animator::Step(float Dt, const Motion& Mv)
	{
		if (FreezeT > 0) { FreezeT -= Dt; Dt *= 0.06f; }
		// Fine steps while the blade is moving, so weapon trails are smooth at any frame rate.
		const bool bFine = Move && !bHold && ActT + Dt > Dur[0] && ActT < Dur[0] + Dur[1] + Dur[2];
		// A long step is taken in pieces whatever he is doing, or the springs that carry his weight run away.
		const int N = std::max(1, static_cast<int>(bFine ? std::ceil(Dt / 0.006f) : std::ceil(Dt / 0.05f - 0.001f)));
		for (int i = 0; i < N; ++i) Advance(Dt / static_cast<float>(N), Mv);
		return Out;
	}

	void Animator::Advance(float Dt, const Motion& Mv)
	{
		const bool bBrute = Style == EStyle::Brute, bTwo = Style == EStyle::Two, bShield = Style == EStyle::One;
		T += Dt;
		const float Back = Mv.Forward < -0.3f ? -1.f : 1.f, Was = std::sin(Walk);
		Walk += Dt * Mv.Speed * Back * (1.32f + 0.9f / (1.f + Mv.Speed)) / std::sqrt(Scale);
		if (bFootwork) Pace(Dt, Mv);
		Amt = Lerp(Amt, std::min(1.f, Mv.Speed / 3.f), std::min(1.f, Dt * 12.f));
		Run = Lerp(Run, Clamp(Mv.Speed / 7.f, 0, 1.2f), std::min(1.f, Dt * 9.f));
		GuardK = Lerp(GuardK, Mv.Guard, std::min(1.f, Dt * 6.f));
		if (bArcher)
		{
			// A bow takes about a second and a half to raise and draw, and a little less to ease down.
			Sight = Clamp(Sight + (Mv.Guard > 0.5f ? Dt / 1.5f : -Dt / 1.2f), 0, 1);
			const float K = std::min(1.f, Sight / 0.55f); GuardK = K * K * (3.f - 2.f * K);
		}
		if (!Mv.bAlive) { Move = nullptr; bHold = false; }
		const float S = std::sin(Walk), A = Amt, Stride = 0.3f + 0.6f * Run, Br = std::sin(T * 1.8f) * 0.02f, G = GuardK * (1.f - A * 0.7f), Idle = 1.f - A;
		if (!bFootwork && A > 0.3f && (S > 0) != (Was > 0)) bFoot = true;
		// A damped spring carries leaning, stopping and being hit through one body.
		const float SX = SwayX, SZ = SwayZ;
		SwayVX += ((Mv.LeanX - SX) * 150.f - SwayVX * 15.f) * Dt;
		SwayVZ += ((Mv.LeanZ - SZ) * 150.f - SwayVZ * 15.f) * Dt;
		SwayX = Clamp(SX + SwayVX * Dt, -0.6f, 0.6f);
		SwayZ = Clamp(SZ + SwayVZ * Dt, -0.5f, 0.5f);

		const float Look = std::sin(T * 0.55f + Walk) * 0.1f * Idle * (1.f - GuardK);
		PoseRow Base = {};
		float* B = Base.V;
		if (bBrute)
		{
			const float Row[10] = {S * 0.16f * A - G * 0.12f, 0.08f + A * 0.12f + G * 0.08f + Br, std::sin(T * 0.9f) * 0.02f, -0.3f - S * 0.45f * A - G * 0.3f, 0, -0.16f, 0.3f, -0.35f + S * 0.5f * A - G * 0.35f, 0.1f, 0.2f};
			std::copy(Row, Row + 10, B);
		}
		else
		{
			const float Row[10] = {S * 0.2f * A * Stride - G * (bTwo ? 0.5f : bShield ? -0.1f : 0.3f) + Look * 0.4f, 0.02f + Run * 0.13f + G * 0.07f + Br, std::sin(T * 0.7f) * 0.012f * Idle, -0.14f - S * 0.85f * Stride * A - G * 0.55f, G * 0.15f, -0.1f, 0.25f + G * 0.35f, -0.1f + S * 0.85f * Stride * A - G * (bShield ? 0.95f : 0.5f), G * (bShield ? 0.25f : 0.1f), 0.12f + G * 0.08f};
			std::copy(Row, Row + 10, B);
			if (bTwo) { B[3] = -0.62f - S * 0.16f * A - G * 0.25f; B[4] = 0.55f - G * 0.1f; B[6] = 0.1f - A * 0.25f + G * 0.35f; }
		}
		const PoseRow Row = ActPose(Base, Dt);
		if (bFootwork) LockWrists(Dt);
		Cur = Row; bHasCur = true;
		const float* V = Row.V;

		// Legs step along the line of travel, whatever way the chest faces.
		const float Still = 1.f - A * 0.75f, H = A > 0.05f ? std::atan2(Mv.Side, std::max(0.01f, std::fabs(Mv.Forward))) * Back : 0.f;
		Head = Lerp(Head, Clamp(H, -1.45f, 1.45f), std::min(1.f, Dt * 12.f));
		const float W = S * (bBrute ? 0.62f : 1.f) * Stride * A, Split = ((Move ? V[10] * 0.95f : 0.f) + G * 0.2f) * Still, CH = std::cos(Head), SH = std::sin(Head), Low = G * 0.09f * Still;
		const float R = V[12] != 0.f ? V[12] : W * CH + Split - Mv.Air * 0.6f, L = -W * CH - Split * 0.9f + Mv.Air * 0.4f;
		const float Hip = bBrute ? 0.84f : 0.94f, Least = std::min(std::fabs(R), std::fabs(L)), Bend = Least != 0.f ? Least : Split * 0.8f, Sink = V[12] != 0.f ? 0.f : Hip * (1.f - std::cos(Bend));
		Out.Row = Row;
		const bool bBlow = Move && !(bFootwork && (Last == "kick" || (bShield && (Last == "bash" || Last == "roar")))) && !(bFootwork && bBrute && !bHold && ActT > Dur[0] + Dur[1] + Dur[2]); // done from behind his guard; and a brute goes straight back to his from the end of a blow
		Out.Ready = Lerp(Out.Ready, bBlow ? 0.f : 1.f, std::min(1.f, Dt * (bBlow ? 13.f : 6.f)));
		Out.bLoosed = Move && CurPhase > 0;
		Out.Reach = Lerp(Out.Reach, Move && CurPhase > 0 ? 1.f : 0.f, std::min(1.f, Dt * (CurPhase == 1 ? 26.f : 7.f)));
		Out.LegRX = R; Out.LegRZ = -W * SH - Low; Out.LegLX = L; Out.LegLZ = W * SH + Low;
		Out.RigY = std::fabs(std::cos(Walk)) * (bBrute ? 0.1f : 0.03f + 0.06f * Run) * A - Sink * (1.f - Mv.Air) - std::max(-0.04f, V[11]) * 0.6f;
		Out.RigZ = V[10] * Still;
		Out.RigPitch = SwayX * 0.45f; Out.RigRoll = SwayZ * 0.6f + (bBrute ? S * 0.07f * A : 0.f);
		Out.TorsoX = V[1] + SwayX * 0.55f; Out.TorsoY = V[0]; Out.TorsoZ = V[2] + SwayZ * 0.4f - (bBrute ? 0.f : S * 0.03f * A);
		Out.TorsoDrop = std::max(0.f, V[11]) * 0.4f;
		Out.HeadX = -V[1] * 0.75f - SwayX * 0.4f + Br; Out.HeadY = -V[0] * 0.8f + Look;
		if (bFootwork)
		{
			// A cut back to his right starts with crossed arms, so the shoulders turn into it to bring the top hand through. His eyes stay on the enemy.
			Out.TorsoY += Shoulders; Out.HeadY -= Shoulders * 0.8f;
			Footwork(Dt, Mv, Row);
		}
	}

	void Animator::LockWrists(float Dt)
	{
		// Which way the blade is laid back from the leading forearm in each blow, and how far. Set during the wind-up, then held until the blow is over.
		struct Lock { const char* Name; float Lag, Cock, Lead, Roll, Shoulders, Draw; };
		static const Lock Locks[] = {
			{"slash", -1.13f, 0.45f, 0.85f, 0.f, 0.f, -1.f}, {"backhand", 1.13f, 0.45f, -0.2f, 0.f, -0.1f, 1.f}, {"chop", -0.1f, 0.7f, 0.f, 0.f, 0.f, -1.f}, {"thrust", 0.f, 0.4f, 0.f, 0.f, 0.f, 0.f}, {"rise", -1.4f, 0.55f, 0.f, 1.1f, 0.f, 0.f},
			{"cleave", -0.8f, 0.5f, 0.8f, 0.f, 0.f, -1.f}, {"recleave", 1.2f, 0.45f, -1.2f, 0.f, -0.85f, 1.f}, {"overhead", 0.f, 0.7f, 0.f, 0.f, 0.f, -0.6f}, {"sweep", -1.571f, 0.47f, 0.55f, 0.f, 0.f, -1.f}, {"whirl", -1.571f, 0.45f, 0.2f, 0.f, 0.f, -1.f},
			{"haul", -0.8f, 0.5f, 0.6f, 0.f, 0.f, -1.f}, {"slam", 0.f, 0.6f, 0.f, 0.f, 0.f, -0.7f}, {"swat", 1.2f, 0.45f, -0.5f, 0.f, -0.3f, 1.f}};
		const float RestCock = 1.05f;
		float ToLag = 0, ToCock = RestCock, ToLead = 0, ToRoll = 0, ToTurn = 0, ToDraw = 0;
		if (Move) for (const Lock& L : Locks) if (Last == L.Name) { ToLag = L.Lag; ToCock = L.Cock; ToLead = L.Lead; ToRoll = L.Roll; ToTurn = L.Shoulders; ToDraw = L.Draw; }
		if (WristSwing != Swings) { WristSwing = Swings; LagFrom = Lag; CockFrom = Cock; RollFrom = Roll; DrawFrom = Draw; }
		const auto Ease = [](float K) { K = Clamp(K, 0, 1); return K * K * (3.f - 2.f * K); };
		if (!Move) { Lag = Lerp(Lag, 0, std::min(1.f, Dt * 8.f)); Cock = Lerp(Cock, RestCock, std::min(1.f, Dt * 8.f)); Roll = Lerp(Roll, 0, std::min(1.f, Dt * 8.f)); }
		else
		{
			const float Over = ActT - Dur[0] - Dur[1] - Dur[2], K = Over > 0.f ? 1.f - Ease(Over / Dur[3]) : Ease(ActT / std::max(0.01f, Dur[0] * 0.8f));
			Lag = Over > 0.f ? ToLag * K : LagFrom + (ToLag - LagFrom) * K;
			Cock = Over > 0.f ? RestCock + (ToCock - RestCock) * K : CockFrom + (ToCock - CockFrom) * K;
			Roll = Over > 0.f ? ToRoll * K : RollFrom + (ToRoll - RollFrom) * K;
		}
		const float Past = ActT - Dur[0] - Dur[1];
		Lead = !Move || ActT < Dur[0] ? Lerp(Lead, 0, std::min(1.f, Dt * 10.f)) : ToLead * (Past < 0.f ? Ease(1.f + Past / Dur[1]) : 1.f - Ease(Past / Dur[2]));
		Shoulders = !Move || ActT < Dur[0] ? Lerp(Shoulders, 0, std::min(1.f, Dt * 10.f)) : ToTurn * (Past < 0.f ? Ease(1.f + Past / Dur[1]) : Past < Dur[2] ? 1.f - 0.55f * Ease(Past / Dur[2]) : 0.45f * (1.f - Ease((Past - Dur[2]) / Dur[3])));
		// Drawn back over the shoulder, then dropping into the line of the cut as it starts.
		Draw = !Move || Past > 0.f ? Lerp(Draw, 0, std::min(1.f, Dt * 10.f)) : ActT < Dur[0] ? DrawFrom + (ToDraw - DrawFrom) * Ease(ActT / std::max(0.01f, Dur[0] * 0.85f)) : ToDraw * (1.f - Ease((ActT - Dur[0]) / (Dur[1] * 0.7f)));
		Out.Draw = Draw;
		// The shield is drawn in and driven out; the hammer goes up for a challenge.
		const bool bBash = Move && Last == "bash", bCall = Move && Last == "roar";
		const float Drive = !bBash ? 0.f : ActT < Dur[0] ? -Ease(ActT / std::max(0.01f, Dur[0] * 0.85f)) : Past < 0.f ? 1.f + 2.f * std::min(0.f, Past / Dur[1]) : Past < Dur[2] ? 1.f : 1.f - Ease((Past - Dur[2]) / Dur[3]);
		Shove = bBash ? Drive : Lerp(Shove, 0, std::min(1.f, Dt * 10.f));
		Hail = Lerp(Hail, bCall && Past < Dur[2] ? 1.f : 0.f, std::min(1.f, Dt * (bCall ? 14.f : 7.f)));
		const bool bAcross = Move && (Last == "slash" || Last == "backhand") && ActT > (Last == "slash" ? Dur[0] * 0.4f : 0.f) && Past < (Last == "slash" ? Dur[2] + Dur[3] * 0.45f : 0.f);
		Open = Lerp(Open, bAcross ? 1.f : 0.f, std::min(1.f, Dt * (bAcross ? 16.f : 8.f)));
		Out.Shove = Shove; Out.Hail = Hail; Out.Open = Open;
		Out.Lag = Lag; Out.Cock = Cock; Out.Lead = Lead; Out.Roll = Roll;
		const bool bLevel = Move && (Last == "sweep" || Last == "whirl");
		Out.Level = Lerp(Out.Level, bLevel && (CurPhase > 0 || ActT <= Dur[0]) ? 1.f : 0.f, std::min(1.f, Dt * (bLevel ? 26.f : 7.f)));
	}

	// Footwork. Each foot is either planted, and then stays put on the ground while the body travels over it, or in the air on its way to its next place.

	void Animator::Pace(float Dt, const Motion& Mv)
	{
		const bool bBrute = Style == EStyle::Brute;
		const float Size = Scale * (bBrute ? BruteLegs : 1.f), Speed = std::hypot(Mv.Forward, Mv.Side) / Size, Aside = Speed > 0.1f ? std::fabs(Mv.Side) / Size / Speed : 0.f;
		const bool bWas = bPacing;
		const float Was = Cycle, Swung = Walk;
		bPacing = Mv.bAlive && Mv.Air < 0.5f && Speed > (bPacing ? 0.4f : 0.7f);
		if (bPacing)
		{
			// Strides a second, and the share of each that a foot spends on the ground. A leg only reaches so far, so the faster the run, the longer the flight.
			// Long, unhurried strides at a run. A slow walk is as long as a leg can reach with one foot always down.
			Cadence = (0.85f - 0.1275f * Clamp((Speed - 2.f) / 1.5f, 0, 1)) * (Speed < 3.f ? 0.8f + 0.2f * Speed : 1.4f + 0.075f * (Speed - 3.f)) * (1.f + 0.3f * Aside) * (Mv.Forward < -0.3f ? 1.15f : 1.f) * (bBrute ? 1.2f : 1.f) / std::sqrt(Scale); // too heavy to spend long in the air
			const float Want = Clamp((0.9f - 0.04f * Clamp((Speed - 2.f) / 3.f, 0, 1)) * (1.f - 0.4f * Aside) * (Mv.Forward < -0.3f ? 0.78f : 1.f) * Cadence / Speed, 0.16f, 0.62f);
			Duty = bWas ? Lerp(Duty, Want, std::min(1.f, Dt * 8.f)) : std::min(0.55f, Want);
			if (!bWas)
			{
				// Set off with the foot that is behind, as if already part of the way through a stride, so that the other is not left standing.
				const bool bRight = Feet[1].Z * Mv.Forward + Feet[1].X * Mv.Side < Feet[0].Z * Mv.Forward + Feet[0].X * Mv.Side;
				Cycle = Duty + (bRight ? 0.12f : 0.62f);
				if (bAloft && AirT < 0.12f) Cycle = Was; // a small step: carry on
				else if (bAloft) Cycle = Ahead ? 0.f : 0.5f; // out of a leap, straight onto the leading foot
			}
			Cycle += Dt * Cadence;
			Cycle -= std::floor(Cycle);
		}
		if (bAloft && !bPacing && Speed > 2.f)
		{
			// Arms and hips swing on through a leap, to be in time with the stride he lands in.
			const float To = (Ahead ? 0.f : 0.5f) - Cycle;
			Cycle += (To - std::floor(To + 0.5f)) * std::min(1.f, Dt * 8.f);
		}
		Walk = (Cycle - Duty * 0.5f) * Tau;
		if (bPacing && !bWas) Behind = (Swung - Walk) - Tau * std::floor((Swung - Walk) / Tau + 0.5f);
		Behind *= std::exp(-Dt * 9.f);
		Walk += Behind; // the right foot is under the hips at 0, so arms and chest keep time with the legs
	}

	namespace
	{
		/** A foot in the air: share of the swing, how far along the stride it is, height of the ball of the foot, and how far the heel is up. */
		struct SwingKey { float U, Along, High, Pitch; };
		// Worked out from the hip, knee and ankle angles of people walking, and running at about 7 m/s.
		const SwingKey WalkSwing[] = {{0.f, -0.5f, 0.f, 0.9f}, {0.35f, -0.28f, 0.1f, 0.8f}, {0.65f, 0.17f, 0.055f, 0.12f}, {0.88f, 0.5f, 0.03f, -0.28f}, {1.f, 0.5f, 0.f, -0.3f}};
		const SwingKey RunSwing[] = {{0.f, -0.54f, 0.f, 1.f}, {0.28f, -0.6f, 0.38f, 1.75f}, {0.52f, -0.23f, 0.34f, 1.35f}, {0.76f, 0.26f, 0.16f, 0.4f}, {0.92f, 0.48f, 0.05f, 0.f}, {1.f, 0.46f, 0.f, -0.05f}};

		/** A smooth line through the keys that leaves the ground and meets it again at the speed the ground is passing. */
		template <int N> SwingKey Swing(const SwingKey (&Keys)[N], float U, float Passing)
		{
			int k = 0;
			while (k < N - 2 && U > Keys[k + 1].U) ++k;
			const float Span = Keys[k + 1].U - Keys[k].U, K = Clamp((U - Keys[k].U) / Span, 0, 1), K2 = K * K, K3 = K2 * K;
			const auto Line = [&](float SwingKey::*M, float First, float Last)
			{
				const auto Slope = [&](int j) { return j == 0 ? First : j == N - 1 ? Last : (Keys[j + 1].*M - Keys[j - 1].*M) / (Keys[j + 1].U - Keys[j - 1].U); };
				return Keys[k].*M * (2 * K3 - 3 * K2 + 1) + Slope(k) * Span * (K3 - 2 * K2 + K) + Keys[k + 1].*M * (3 * K2 - 2 * K3) + Slope(k + 1) * Span * (K3 - K2);
			};
			return SwingKey{U, Line(&SwingKey::Along, -std::min(1.4f, Passing), -std::min(0.7f, Passing)), std::max(0.f, Line(&SwingKey::High, 0.35f, -0.25f)), Line(&SwingKey::Pitch, 1.5f, 0.f)};
		}
	}

	void Animator::Footwork(float Dt, const Motion& Mv, const PoseRow& Row)
	{
		const auto Smooth = [](float K) { K = Clamp(K, 0, 1); return K * K * (3.f - 2.f * K); };
		const auto Wrap = [](float A) { return A - Tau * std::floor(A / Tau + 0.5f); };
		const float* V = Row.V;
		const float Stout = Style == EStyle::Brute ? 1.f : 0.f, Legs = Stout > 0.f ? BruteLegs : 1.f, VX = Mv.Side / (Scale * Legs), VZ = Mv.Forward / (Scale * Legs), Speed = std::hypot(VX, VZ), G = GuardK, Spin = V[13], S = std::sin(Walk), Fwd = VZ < -0.3f ? -1.f : 1.f;

		Fast = Lerp(Fast, Clamp((Speed - 1.8f) / 4.5f, 0, 1.15f), std::min(1.f, Dt * 12.f));

		// While a blow is on its way the front foot steps to where it will land, and gets there with the weapon.
		const float Left = Move && !bHold ? Dur[0] + Dur[1] - ActT : 0.f;
		const bool bLunge = Left > 0.f && Left < Dur[1] + 0.16f;
		const float Lunge = bLunge ? Move->Key[1].V[10] : V[10], Hips = V[10] * (1.f - Amt * 0.75f) * 0.8f;
		const float Stern = Style == EStyle::One ? 1.f : 0.f; // the paladin holds himself like a man on parade: upright, feet together, nothing idle
		float HomeX[2] = {0.14f - 0.03f * Stern + 0.05f * G + 0.1f * Stout, -0.14f + 0.03f * Stern - (0.09f - 0.04f * Stern) * G - 0.1f * Stout}, HomeZ[2] = {0.11f - 0.01f * Stern + (0.24f - 0.08f * Stern) * G + std::max(0.f, Lunge) * 0.85f, 0.09f + 0.01f * Stern - (0.33f - 0.12f * Stern) * G + std::max(0.f, Lunge - 0.25f) * 0.7f}, HomeYaw[2] = {0.16f + 0.06f * Stern * (1.f - G), -0.2f - 0.45f * G};
		if (bArcher)
		{
			// She stands side-on, left foot towards the mark: a little at rest, and squarely across it to shoot.
			HomeX[0] = 0.12f - 0.05f * G; HomeX[1] = -0.12f + 0.05f * G; HomeZ[0] = 0.15f + 0.08f * G; HomeZ[1] = 0.03f - 0.23f * G;
			HomeYaw[0] = 0.1f - 0.5f * G; HomeYaw[1] = -0.55f - 0.75f * G;
		}
		if (Spin != 0.f) for (int i = 0; i < 2; ++i)
		{
			const float X = HomeX[i], Z = HomeZ[i], C = std::cos(Spin), N = std::sin(Spin);
			HomeX[i] = X * C + Z * N; HomeZ[i] = Z * C - X * N; HomeYaw[i] += Spin;
		}
		if (!bPlaced) for (int i = 0; i < 2; ++i) { Feet[i] = Tread{}; Feet[i].X = HomeX[i]; Feet[i].Z = HomeZ[i]; Feet[i].Yaw = HomeYaw[i]; }
		if (!bPlaced) CarryK = Mv.Guard < 0.5f && Style == EStyle::Two ? 1.f : 0.f;
		if (!bPlaced) TwoK = 1.f - CarryK;
		bPlaced = true;

		// Where a pacing foot belongs at any point of its cycle: passing under him with the ground, then swinging through to the front.
		const float Straight = Speed > 0.1f ? std::fabs(VZ) / Speed : 1.f, Running = Clamp((Speed - 1.8f) / 3.2f, 0, 1) * (Fwd > 0 ? Straight * Straight : 0.25f);
		const float Travel = std::min(0.9f, Speed * Duty / std::max(0.1f, Cadence)), Front = 0.5f - 0.04f * Running, Size = std::min(1.f, Travel / 0.6f);
		const auto Path = [&](int i, float P)
		{
			SwingKey K{};
			// Walking backwards is walking forwards with time reversed.
			const float Q = Fwd > 0 ? P : P < Duty ? Duty - P : 1.f + Duty - P;
			if (Q <= Duty)
			{
				const float A = Q / Duty;
				K.Along = Front - A;
				K.Pitch = (-0.3f + 0.25f * Running) * (1.f - Smooth(A / 0.25f)) + (0.9f + 0.1f * Running) * Smooth((A - 0.4f) / 0.6f);
			}
			else
			{
				const float U = (Q - Duty) / (1.f - Duty), Passing = (1.f - Duty) / Duty;
				const SwingKey W = Swing(WalkSwing, U, Passing), R = Swing(RunSwing, U, Passing);
				K = SwingKey{U, Lerp(W.Along, R.Along, Running), Lerp(W.High, R.High, Running), Lerp(W.Pitch, R.Pitch, Running)};
			}
			const float Along = K.Along * Travel * Fwd / std::max(0.1f, Speed);
			return FootPose{(i ? -1.f : 1.f) * (0.115f - 0.045f * Fast + 0.1f * Stout) + VX * Along, K.High * Size, Hips + (Fwd > 0 ? 0.02f : 0.07f) + VZ * Along, K.Pitch * Size * (0.25f + 0.75f * Straight) * (Fwd > 0 ? 1.f : 0.7f), (i ? -0.1f : 0.1f) + Out.HipYaw * 0.6f, false};
		};
		// A jump. He pushes off with straight legs and pointed toes, tucks, and reaches for the floor. From a run it is a leap from one foot to the other.
		const bool bAir = Mv.Air > 0.5f, bLanded = bAloft && !bAir;
		if (bAir && !bAloft)
		{
			AirT = 0; bSprang = Mv.Rise > 1.f;
			const float R = Cycle - std::floor(Cycle), L = Cycle + 0.5f - std::floor(Cycle + 0.5f);
			Ahead = Speed > 1.5f && R > L ? 1 : 0; // the foot already swinging through
		}
		if (bAir) { AirT += Dt; LastRise = Mv.Rise; }
		LandT = bAir ? 9.f : LandT + Dt;
		if (bLanded) { LandT = 0; Impact = Clamp((-LastRise - 0.8f) / 4.4f, 0.f, 1.3f); bFoot = bFoot || Impact > 0.1f; }
		const float Leap = Clamp((Speed - 1.5f) / 3.f, 0, 1) * (Fwd > 0 ? 1.f : 0.f);
		const float Push = bSprang && AirT < 0.3f ? 1.f - Smooth((AirT - 0.05f) / 0.17f) : 0.f, Reach = Mv.Rise < 0.f ? (1.f - Push) * Smooth((0.75f - Mv.Height) / 0.5f) : 0.f, Tuck = 1.f - Push - Reach;
		const auto Flight = [&](int i)
		{
			struct Spot { float Y, Z, Pitch; };
			const auto Mix3 = [&](const Spot& A, const Spot& B, const Spot& C) { return Spot{A.Y * Push + B.Y * Tuck + C.Y * Reach, A.Z * Push + B.Z * Tuck + C.Z * Reach, A.Pitch * Push + B.Pitch * Tuck + C.Pitch * Reach}; };
			const bool bLead = i == Ahead;
			const Spot Up = bLead ? Mix3({-0.07f, -0.03f, 1.05f}, {0.3f, 0.17f, 0.45f}, {0.f, 0.13f + 0.1f * G, 0.12f}) : Mix3({-0.07f, -0.07f, 1.1f}, {0.25f, -0.09f, 0.85f}, {0.f, 0.f - 0.2f * G, 0.3f});
			const Spot Over = bLead ? Mix3({0.4f, 0.32f, 0.35f}, {0.36f, 0.46f, 0.1f}, {0.f, 0.4f, -0.12f}) : Mix3({-0.05f, -0.5f, 1.15f}, {0.3f, -0.5f, 1.35f}, {0.34f, -0.3f, 1.3f});
			const float Along = Over.Z * Leap / std::max(0.1f, Speed);
			return FootPose{(i ? -1.f : 1.f) * Lerp(0.13f + 0.05f * G, 0.08f, Leap) + VX * Along, Lerp(Up.Y, Over.Y, Leap), Up.Z * (1.f - Leap) + VZ * Along, Lerp(Up.Pitch, Over.Pitch, Leap), i ? -0.12f : 0.12f, false};
		};
		const float HopTime = 0.17f; // for a foot put down again out of turn
		const auto Settle = [&](Tread& F, const FootPose& At) { F.OffX = F.X - At.X; F.OffY = F.Y - At.Y; F.OffZ = F.Z - At.Z; F.OffPitch = F.Pitch - At.Pitch; F.OffYaw = Wrap(F.Yaw - At.Yaw); };

		const float TC = std::cos(Mv.Turn * Dt), TS = std::sin(Mv.Turn * Dt);
		for (int i = 0; i < 2; ++i)
		{
			Tread& F = Feet[i];
			const float P = Cycle + (i ? 0.f : 0.5f) - std::floor(Cycle + (i ? 0.f : 0.5f)); // 0 as the foot lands, Duty as it leaves
			const auto Lift = [&](float Time) { F.bStep = true; F.U = 0; F.bStride = false; F.Time = Time; F.FromX = F.X; F.FromY = F.Y; F.FromZ = F.Z; F.FromPitch = F.Pitch; F.FromYaw = F.Yaw; F.TanX = F.TanZ = 0; F.bAimed = false; };
			const auto Chase = [&](float X, float Y, float Z, float Pitch, float Yaw, float Rate)
			{
				const float K = std::min(1.f, Dt * Rate);
				F.X = Lerp(F.X, X, K); F.Y = Lerp(F.Y, Y, K); F.Z = Lerp(F.Z, Z, K); F.Pitch = Lerp(F.Pitch, Pitch, K); F.Yaw += Wrap(Yaw - F.Yaw) * K; F.bStep = false;
			};
			if (bAir) { const FootPose At = Flight(i); Chase(At.X, At.Y, At.Z, At.Pitch, At.Yaw, (15.f + 15.f * Reach) * (bSprang ? 1.f : std::min(1.f, AirT / 0.12f))); continue; }
			if (bLanded && F.Y < (bPacing ? 0.02f : 0.09f)) F.Y = 0; // down with the rest of him
			if (i && V[12] != 0.f) { Chase(-0.11f, std::max(0.05f, 0.9f - 0.85f * std::cos(V[12])), Hips - 0.85f * std::sin(V[12]), V[12] < 0.f ? -0.7f : 0.6f, 0, 45); continue; }
			if (Spin != 0.f && !bPacing) { Chase(HomeX[i], 0.03f, HomeZ[i], 0.35f, HomeYaw[i], 28); continue; }
			if (Spin != 0.f)
			{
				// Spinning on the run, his feet go round with him.
				const FootPose At = Path(i, P); const float C = std::cos(Spin), N = std::sin(Spin);
				Chase(At.X * C + At.Z * N, std::max(0.03f, At.Y * 0.6f), At.Z * C - At.X * N, At.Pitch * 0.6f, At.Yaw + Spin, 40); continue;
			}

			if (F.bStep && F.bStride != bPacing) // set off, or stopped, with this foot in the air
			{
				if (bPacing) { F.bStride = true; F.Time = 0; Settle(F, Path(i, P)); }
				else { F.bStride = false; Lift(0.2f); }
			}
			if (!F.bStep)
			{
				const float X = F.X - VX * Dt, Z = F.Z - VZ * Dt;
				F.X = X * TC - Z * TS; F.Z = Z * TC + X * TS; F.Yaw = Wrap(F.Yaw - Mv.Turn * Dt);
				const float OffX = HomeX[i] - F.X, OffZ = HomeZ[i] - F.Z;
				if (F.Y > 0.02f && bPacing) { F.bStep = F.bStride = true; F.Time = 0; Settle(F, Path(i, P)); }
				else if (F.Y > 0.02f) Lift(0.14f); // just come down from a kick, a spin or a fall
				else if (bPacing)
				{
					const FootPose At = Path(i, P);
					const bool bLeft = (F.X * VX + (F.Z - Hips) * VZ) / std::max(0.1f, Speed) < -0.57f * Travel - 0.03f || std::hypot(F.X - At.X, F.Z - At.Z) > 0.45f; // a sudden start or turn has left it behind
					if (P >= Duty || bLeft) { F.bStep = F.bStride = true; F.Time = P < Duty ? HopTime : 0.f; Settle(F, At); }
					else F.Pitch += (At.Pitch - F.Pitch) * std::min(1.f, Dt * 40.f);
				}
				else if (!Feet[1 - i].bStep && Mv.bAlive && (std::hypot(OffX, OffZ) > 0.09f || std::fabs(Wrap(HomeYaw[i] - F.Yaw)) > 0.5f)) Lift(bLunge ? std::max(0.08f, Left) : 0.23f);
				if (!F.bStep)
				{
					F.Y = 0;
					if (!bPacing) F.Pitch = Lerp(F.Pitch, Clamp((Hips - F.Z - 0.22f) * 1.9f, 0, 0.7f), std::min(1.f, Dt * 32.f));
				}
			}
			if (F.bStep && bPacing)
			{
				// Wherever the foot was when it left the ground, it eases onto the path.
				const FootPose At = Path(i, P);
				const float Keep = std::exp(-Dt * (F.Time > 0.f ? 15.f : 11.f));
				F.Time = std::max(0.f, F.Time - Dt);
				F.OffX *= Keep; F.OffY *= Keep; F.OffZ *= Keep; F.OffPitch *= Keep; F.OffYaw *= Keep;
				F.X = At.X + F.OffX; F.Y = std::max(0.f, At.Y + F.OffY) + 0.07f * std::sin(F.Time / HopTime * Tau * 0.5f); F.Z = At.Z + F.OffZ; F.Pitch = At.Pitch + F.OffPitch; F.Yaw = Wrap(At.Yaw + F.OffYaw);
				F.U = P < Duty ? 1.f : (P - Duty) / (1.f - Duty);
				if (P < Duty && F.Time <= 0.f && F.Y < 0.012f) { F.bStep = false; F.Y = 0; if (Amt > 0.3f) bFoot = true; }
			}
			else if (F.bStep)
			{
				F.U += Dt / std::min(F.Time, 0.23f);
				const float U = std::min(1.f, F.U), U2 = U * U, U3 = U2 * U;
				const float AimX = HomeX[i], AimZ = HomeZ[i], ToYaw = HomeYaw[i], High = std::min(0.17f, 0.05f + 0.22f * std::hypot(AimX - F.FromX, AimZ - F.FromZ));
				// If he changes his mind in mid-step, the foot is steered to its new place rather than jumping there.
				const float Steer = F.bAimed ? std::min(1.f, Dt * 14.f) : 1.f;
				F.bAimed = true; F.ToX = Lerp(F.ToX, AimX, Steer); F.ToZ = Lerp(F.ToZ, AimZ, Steer); F.High = Lerp(F.High, High, Steer);
				const float A0 = 2 * U3 - 3 * U2 + 1, A1 = U3 - 2 * U2 + U, A2 = 3 * U2 - 2 * U3, A3 = U3 - U2;
				F.X = F.FromX * A0 + F.TanX * A1 + F.ToX * A2 + F.TanX * 0.6f * A3;
				F.Z = F.FromZ * A0 + F.TanZ * A1 + F.ToZ * A2 + F.TanZ * 0.6f * A3;
				F.Yaw = F.FromYaw + Wrap(ToYaw - F.FromYaw) * A2;
				F.Y = F.FromY * A0 + F.High * 6.75f * U * (1.f - U) * (1.f - U);
				F.Pitch = F.FromPitch * (1.f - Smooth(U / 0.8f)) + 0.12f * std::sin(U * Tau * 0.5f) * (1.f - U);
				if (F.U >= 1.f) { F.bStep = false; F.Y = 0; GiveV += bLunge ? 0.8f : 0.3f; if (Amt > 0.3f || bLunge) bFoot = true; }
			}
		}

		// Hips: a walker vaults over each planted leg, and a runner sinks onto it and springs up. They also sink as far as the planted legs need.
		const float Bob = std::cos(2.f * Walk) * Amt, Air = std::min(1.f, Mv.Air);
		// Knees give under his weight, and spring back: a little with every step, more with a blow or a landing.
		bAloft = bAir;
		// Gathering himself before a jump, and taking the weight after one: quick to sink, slower to rise. A runner carries most of it on into his stride.
		const float Soft = 1.f - 0.6f * std::min(1.f, Fast), Taken = Impact * (LandT < 0.1f ? Smooth(LandT / 0.1f) : 1.f - Smooth((LandT - 0.1f) / (0.24f + 0.18f * Soft)));
		Crouch = Lerp(Crouch, bAir ? 0.f : Mv.Crouch, std::min(1.f, Dt * 26.f));
		GiveV += (-Give * 260.f - GiveV * 21.f) * Dt;
		Give = Clamp(Give + GiveV * Dt, -0.03f, 0.16f);
		float Need = Lerp(0.045f, 0.018f + 0.037f * std::min(1.f, Fast), std::min(1.f, Amt * 2.f)) - 0.012f * Stern * (1.f - Amt) + (bArcher ? -0.02f : 0.1f - 0.055f * Stern) * G * (1.f - 0.75f * Amt) + Give + Bob * Lerp(-0.012f, 0.02f, std::min(1.f, Fast)) + std::sin(T * 1.8f) * 0.004f;
		// At rest his weight settles on one leg, then the other, and he looks about him. On guard he stays light on both feet.
		Out.Rest = Lerp(Out.Rest, (1.f - Amt) * (1.f - G) * (Move ? 0.f : 1.f), std::min(1.f, Dt * 7.f));
		const float Lean = std::tanh(2.5f * std::sin(T * 0.42f)) * (1.f - 0.85f * Stern), About = std::sin(T * (0.37f - 0.1f * Stern)) * (1.f - 0.25f * Stern);
		Need += bArcher ? 0.f : G * (1.f - Amt) * 0.02f * (1.f - 0.7f * Stern) * std::sin(T * 3.1f) + Out.Rest * 0.012f;
		Out.HipX = -0.01f + std::cos(Walk) * -0.025f * (1.f + 1.8f * Stout) * Amt - Lean * 0.045f * Out.Rest + std::sin(T * 1.55f) * 0.012f * (1.f - 0.7f * Stern) * G * (1.f - Amt);
		Out.HeadY += Out.Rest * 0.5f * About * About * About;
		Out.HeadX += Out.Rest * 0.05f * std::sin(T * 0.29f);
		for (int i = 0; i < 2; ++i)
		{
			const Tread& F = Feet[i];
			FootPose& O = Out.Foot[i];
			O.X = F.X; O.Y = F.Y; O.Z = F.Z; O.Pitch = F.Pitch; O.Yaw = F.Yaw; O.bDown = !F.bStep && F.Y < 0.01f;
			const float Due = O.bDown ? 1.f : F.bStep ? Smooth((F.U - 0.45f) / 0.5f) : 0.f; // a foot about to land already needs the room
			if (Due <= 0.f) continue;
			const float C = std::cos(F.Pitch), N = std::sin(F.Pitch), Back = -0.107f * C + 0.1f * N, AnkleY = 0.045f + 0.1f * C + 0.107f * N + std::max(0.f, -N) * 0.17f; // standing on the heel lifts the ankle
			const float DX = F.X + Back * std::sin(F.Yaw) - Out.HipX - (i ? -0.1f : 0.1f) * (1.f + 0.4f * Stout), DZ = F.Z + Back * std::cos(F.Yaw) - Hips - 0.02f;
			Need += std::max(0.f, 0.978f - F.Y - AnkleY - std::sqrt(std::max(0.12f, Lerp(0.64f, 0.7f, std::min(1.f, Amt * 2.f)) * (1.f - 0.06f * Stout) - DX * DX - DZ * DZ)) - Need) * Due;
		}
		Need = Lerp(Need + (0.17f * Crouch + 0.2f * Taken) * Soft, 0, Air);
		Drop = Lerp(Drop, std::min(0.42f, Need), std::min(1.f, Dt * (Need > Drop ? 34.f - 6.f * Amt : bAir ? 18.f : 11.f + 11.f * Amt)));
		Out.HipDrop = Drop;
		const float Way = bPacing && Speed > 0.7f ? std::atan2(VX * Fwd, std::fabs(VZ) + 0.01f) : 0.f;
		Out.HipYaw = Lerp(Out.HipYaw, Clamp(Way * 0.5f, -0.7f, 0.7f), std::min(1.f, Dt * 10.f));
		Out.HipRoll = std::cos(Walk) * 0.06f * Amt - Lean * 0.07f * Out.Rest;
		Out.RigZ = Hips;

		// With nothing to fight the weapon rests on his shoulder and his left arm is free.
		bCarry = Style == EStyle::Two && !Move && Mv.Guard < 0.5f && Mv.bAlive;
		CarryK = Clamp(CarryK + (bCarry ? Dt / 0.4f : -Dt / (Move ? 0.22f : 0.35f)), 0, 1);
		Out.Carry = Smooth(CarryK);
		const bool bTwoHands = Style == EStyle::Two && !bCarry && !(Move && Last == "kick");
		if (Stout <= 0.f) TwoK = Clamp(TwoK + (bTwoHands ? Dt / (Move ? 0.25f : 0.4f) : -Dt / 0.22f), 0, 1);
		Out.Two = Style == EStyle::Two ? Smooth(TwoK) : 0.f;
		Out.One = Style == EStyle::One ? 1.f : 0.f; Out.Wary = G;
		if (Stout > 0.f)
		{
			// The left hand joins in only to bring the cleaver down from overhead, and strikes by itself in one other blow.
			const bool bBoth = Move && Last == "slam" && ActT < Dur[0] + Dur[1] + Dur[2];
			TwoK = bPlacedArms ? Clamp(TwoK + (bBoth ? Dt / std::max(0.1f, Dur[0] * 0.8f) : -Dt / 0.3f), 0, 1) : 0.f; bPlacedArms = true;
			Out.Two = Smooth(TwoK);
			Fist = Lerp(Fist, Move && Last == "club" ? 1.f : 0.f, std::min(1.f, Dt * 13.f));
		}
		Out.Brute = Stout; Out.Fist = Fist; Out.Legs = Legs;
		Out.bArcher = bArcher; Out.Aim = G; Out.Pull = Smooth((Sight - 0.4f) / 0.6f);
		Out.ArmSwing = S * std::min(1.f, Amt * 1.6f); Out.Jog = Fast * Amt;
		const float Aloft = Move || Out.Ready < 0.5f ? 0.f : 1.f; // a blow has first call on his body
		Stoop = Lerp(Stoop, bAir ? Lerp(-0.1f * Push + 0.2f * Tuck + 0.12f * Reach, 0.06f, Leap) : (0.3f * Crouch + 0.34f * Taken) * Soft, std::min(1.f, Dt * 16.f));
		Loft = Lerp(Loft, Aloft * (bAir ? Push + 0.75f * Tuck + 0.5f * Reach : -Crouch - 0.6f * Taken * Soft), std::min(1.f, Dt * (bAir ? 13.f : 18.f)));
		Out.Loft = Loft; Out.TorsoX += Stoop * Aloft; Out.HeadX -= 0.75f * Stoop * Aloft;
		const float Bear = Stern * (Move ? 0.f : 1.f); Upright = Lerp(Upright, Bear, std::min(1.f, Dt * 7.f));
		Out.TorsoX -= (0.07f + 0.05f * G) * Upright; Out.HeadX += (-0.05f + 0.03f * G) * Upright; // chest out, chin up
		Out.TorsoX += (0.13f - 0.05f * Stern) * Out.Jog * Fwd; Out.HeadX -= (0.1f - 0.04f * Stern) * Out.Jog * Fwd; // leans into a run
	}

	// --------------------------------------------------------------- battle
	void Battle::Emit(EEvent Type, int Source, int Target, float Amount, bool bCrit, EAbility Ability, const FoeAbility* Cast, float X, float Y, bool bBleed)
	{
		if (OnEvent) OnEvent(Event{Type, Source, Target, Amount, bCrit, Ability, Cast, X, Y, bBleed});
	}
	int BossCount() { return static_cast<int>(sizeof(GBosses) / sizeof(GBosses[0])); }
	const BossDef& Boss(int Index) { return GBosses[Index]; }
	int Battle::AddBoss(int Which, float X, float Y, float Dir, bool bHelpers)
	{
		const BossDef& B = Boss(Which);
		const int Id = AddFoe(B.Stats, B.Style, X, Y, Dir, B.Kit[0], B.Kit[1]);
		Fighter& F = Units[static_cast<size_t>(Id)];
		for (int i = 2; i < 4; ++i) if ((F.Kit[i] = B.Kit[i]) != nullptr) F.AbilityT[i] = F.Kit[i]->First;
		F.EnrageAt = B.EnrageAt;
		F.bBoss = true;
		if (!bHelpers || !B.Help[0].Mob) return Id;
		const int Pack = HelperPack + Which;
		F.Pack = Pack;
		int Beside = 0;
		for (const Helpers& H : B.Help)
			for (int i = 0; H.Mob && i < H.Count; ++i)
			{
				const float A = Dir + (Beside % 2 ? -1.2f : 1.2f), R = H.Below > 0 ? 0.f : 2.2f + 0.7f * static_cast<float>(Beside++ / 2);
				Fighter& C = Units[static_cast<size_t>(AddMob(FindMob(H.Mob), X + std::cos(A) * R, Y + std::sin(A) * R, Dir, Pack))];
				if (H.Below > 0) { C.bAlive = false; C.bDormant = true; C.Parent = Id; C.CallBelow = H.Below; }
			}
		return Id;
	}
	int MobCount() { return static_cast<int>(sizeof(GMobs) / sizeof(GMobs[0])); }
	const MobDef& Mob(int Index) { return GMobs[Index]; }
	int FindMob(const char* Id)
	{
		for (int i = 0; i < MobCount(); ++i) if (!std::strcmp(GMobs[i].Id, Id)) return i;
		return -1;
	}
	int SpotCount() { return static_cast<int>(sizeof(GSpots) / sizeof(GSpots[0])); }
	const MobSpot& Spot(int Index) { return GSpots[Index]; }
	int Battle::AddMob(int Which, float X, float Y, float Dir, int Pack)
	{
		const MobDef& M = Mob(Which);
		const int Id = AddFoe(M.Stats, M.Style, X, Y, Dir, M.Kit[0], M.Kit[1]);
		{
			Fighter& F = Units[static_cast<size_t>(Id)];
			F.Mob = Which; F.Pack = Pack; F.Reach = M.Reach;
			const float Seasoned = Pack >= HelperPack ? 0.f : static_cast<float>(FoeLevel - 1); // talents tell most against a crowd, but a boss makes up for that himself
			F.Health = F.Stats.Health *= MobHealthScale * (1.f + 0.004f * Seasoned);
			if (M.Stats.Power < 200.f) F.Stats.Power *= 1.f + 0.006f * Seasoned;
			for (float& Left : F.AbilityT) Left *= 0.6f + Random.Next() * 0.8f; // two of a kind should not strike as one
		}
		const int Piece = M.Split ? FindMob(M.Split) : -1;
		for (int i = 0; Piece >= 0 && i < M.Pieces; ++i)
		{
			const int Child = AddMob(Piece, X, Y, Dir, Pack);
			Fighter& C = Units[static_cast<size_t>(Child)];
			C.bAlive = false; C.bDormant = true; C.Parent = Id;
		}
		return Id;
	}
	bool Battle::InDanger(const Fighter& Caster, float X, float Y)
	{
		if (!Caster.Cast) return false;
		const FoeAbility& A = *Caster.Cast;
		switch (A.Kind())
		{
		case EShape::Cone: return InCone(Caster, A, X, Y);
		case EShape::Ring: return std::hypot(X - Caster.X, Y - Caster.Y) <= A.Range;
		case EShape::Spot: return std::hypot(X - Caster.SpotX, Y - Caster.SpotY) <= A.Range;
		default: return false;
		}
	}
	/** A cast is done: whoever it catches is hit. */
	void Battle::Release(int Index, int Prey)
	{
		Fighter& E = Units[static_cast<size_t>(Index)];
		const FoeAbility* Done = E.Cast;
		const EShape Kind = Done->Kind();
		const float D = Dist(E, Units[static_cast<size_t>(Prey)]);
		Emit(EEvent::CastDone, Index, Prey, 0, false, EAbility::Count, Done);
		if (Kind == EShape::Call) { E.Cast = nullptr; Call(Index, Prey); return; }
		if (Kind == EShape::Mend)
		{
			const int Patient = Hurt(Index);
			E.Cast = nullptr;
			if (Patient < 0) return;
			Fighter& P = Units[static_cast<size_t>(Patient)];
			const float V = std::min(P.Stats.Health - P.Health, std::round(Done->Coef * E.Stats.Power));
			P.Health += V;
			Emit(EEvent::Hit, Index, Patient, -V, false, EAbility::Count, Done);
			return;
		}
		if (Kind == EShape::Blow || Kind == EShape::Bolt)
		{
			E.Cast = nullptr;
			if (D < (Kind == EShape::Blow ? 7.f + E.Stats.Radius : 30.f)) Damage(Index, Prey, Done->Coef, false, EAbility::Count, Done);
			return;
		}
		for (size_t i = 0; i < Units.size(); ++i)
		{
			const Fighter& U = Units[i];
			if (U.bAlly && U.bAlive && (Kind == EShape::Raid ? Dist(E, U) < 30.f : InDanger(E, U.X, U.Y))) Damage(Index, static_cast<int>(i), Done->Coef, false, EAbility::Count, Done);
		}
		E.Cast = nullptr;
	}
	void Battle::Reset(float X, float Y, float Dir)
	{
		Units.clear(); Time = 0; Meter = DamageMeter();
		Fighter P; P.Stats = GWarlord; P.Stats.Health *= HeroHealthScale; P.Health = P.Stats.Health; P.X = X; P.Y = Y; P.Dir = Dir; P.bPlayer = P.bAlly = true; P.Style = EStyle::Two;
		Units.push_back(P);
		Arm();
	}
	bool HeroBuild::Knows(EAbility Id) const
	{
		switch (Id)
		{
		case EAbility::Recklessness: return bRecklessness;
		case EAbility::Bladestorm: return bBladestorm;
		case EAbility::LastStand: return bLastStand;
		case EAbility::Shockwave: return bShockwave;
		default: return true;
		}
	}
	void Battle::Arm()
	{
		if (Units.empty()) return;
		Fighter& P = Units[0];
		bool bParty = false;
		for (const Fighter& U : Units) bParty = bParty || (U.bAlly && !U.bPlayer);
		const float Whole = P.Stats.Health > 0 ? P.Health / P.Stats.Health : 1.f;
		P.Stats = GWarlord;
		P.Stats.Health = (GWarlord.Health + Build.Health) * (bParty ? PartyHeroScale : HeroHealthScale) * (1.f + Build.HealthShare);
		P.Stats.Power = (GWarlord.Power + Build.Power) * (1.f + Build.PowerShare);
		P.Stats.Armour += Build.Armour;
		P.Stats.Crit += Build.Crit;
		P.Haste = 1.f + Build.Haste;
		P.Health = P.Stats.Health * Whole;
	}
	int Battle::AddFoe(const FighterStats& Stats, EStyle Style, float X, float Y, float Dir, const FoeAbility* First, const FoeAbility* Second)
	{
		Fighter F; F.Id = static_cast<int>(Units.size()); F.Stats = Stats; F.Stats.Health *= FoeHealthAt(FoeLevel); F.Stats.Power *= FoePowerAt(FoeLevel); F.Health = F.Stats.Health; F.X = F.HomeX = X; F.Y = F.HomeY = Y; F.Dir = Dir; F.Style = Style; F.Kit[0] = First; F.Kit[1] = Second;
		for (int i = 0; i < 2; ++i) if (F.Kit[i]) F.AbilityT[i] = F.Kit[i]->First;
		Units.push_back(F);
		return F.Id;
	}
	// Gear gets better faster from level 45, so they do too.
	float Battle::FoeHealthAt(int Level) { return 1.f + 0.02f * static_cast<float>(std::max(1, Level) - 1) + 0.03f * static_cast<float>(std::max(0, Level - 45)); }
	float Battle::FoePowerAt(int Level) { return 1.f + 0.02f * static_cast<float>(std::max(1, Level) - 1) + 0.024f * static_cast<float>(std::max(0, Level - 45)); }
	int Battle::AddWarden(float X, float Y, float Dir)
	{
		const int Id = AddFoe(GWarden, EStyle::Brute, X, Y, Dir, &GHaymaker, &GWideChop);
		Units[static_cast<size_t>(Id)].bBoss = true;
		return Id;
	}
	int Battle::AddGuard(float X, float Y, float Dir, int Pack)
	{
		const int Id = AddFoe(GGuard, EStyle::One, X, Y, Dir, &GShieldBash, nullptr);
		Fighter& F = Units[static_cast<size_t>(Id)];
		F.Pack = Pack;
		F.AbilityT[0] *= 0.6f + Random.Next() * 0.8f; // two of them should not strike as one
		return Id;
	}
	int Battle::AddDummy(float X, float Y, float Share)
	{
		const FighterStats Stuffed{100000.f, 0.f, 0.f, 0.f, 0.f, 0.5f};
		const int Id = AddFoe(Stuffed, EStyle::One, X, Y, 0.f, nullptr, nullptr);
		Fighter& F = Units[static_cast<size_t>(Id)];
		F.bDummy = true; F.Hold = Share; F.Health = F.Stats.Health * Share;
		return Id;
	}
	const char* Battle::Drink(int Potion)
	{
		Fighter& P = Units[0];
		if (Potion < 0 || Potion >= PotionCount) return "Nothing to drink";
		if (!P.bAlive) return "You are dead";
		if (P.PotionWait > 0) return "Not ready yet";
		P.PotionWait = PotionEvery;
		if (Potion == PotionFury) P.FuryT = 20.f;
		if (Potion == PotionStoneskin) P.StoneT = 20.f;
		if (Potion == PotionQuicksilver) P.QuickT = 20.f;
		if (Potion == PotionRage) P.Rage = std::min(100.f, P.Rage + 50.f);
		if (Potion == PotionWhetstone) P.WhetT = 300.f;
		return nullptr;
	}
	void DamageMeter::Hit(int Kind, float Amount)
	{
		if (!bRunning)
		{
			const float Last = Total > 0 ? PerSecond() : Before;
			*this = DamageMeter();
			Before = Last;
			bRunning = true;
		}
		Seconds += Since;
		Since = 0;
		Total += Amount;
		if (Kind >= 0 && Kind < Kinds) By[Kind] += Amount;
	}
	void DamageMeter::Step(float Dt)
	{
		if (bRunning && (Since += Dt) > Rest) { bRunning = false; Since = 0; }
	}
	int Battle::AddPaladin(float X, float Y, float Dir)
	{
		Fighter F; F.Id = static_cast<int>(Units.size()); F.Stats = GPaladin; F.Stats.Health *= PaladinHealthScale * FoePowerAt(FoeLevel); F.Stats.Power *= 1.f + 0.014f * static_cast<float>(FoeLevel - 1); F.Health = F.Stats.Health; F.X = F.WasX = X; F.Y = F.WasY = Y; F.Dir = Dir; F.Style = EStyle::One;
		F.bAlly = true; F.Haste = 0.72f; // a war hammer is not a sword
		FoeDamageScale = PartyDamageScale;
		for (Fighter& E : Units)
		{
			if (E.bAlly) continue;
			E.Stats.Health = E.Health = E.Stats.Health * PartyFoeHealth;
			if (E.Mob < 0 || E.Pack <= 0 || Mob(E.Mob).Stats.Power >= 200.f) continue;
			// Two who stand watch alone are picked for it; a crowd is made up of anyone.
			int With = 0;
			for (const Fighter& O : Units) With += O.Pack == E.Pack && !O.bDormant && !O.bAlly;
			const float Share = With <= 1 ? 1.9f : With == 2 ? 1.35f : With == 3 ? 1.1f : 0.9f;
			E.Stats.Health = E.Health = E.Stats.Health * Share;
			E.Stats.Power *= Share;
		}
		Units.push_back(F);
		Arm();
		return F.Id;
	}
	bool Battle::InCombat() const
	{
		for (const Fighter& F : Units) if (!F.bAlly && F.bAlive && F.bEngaged) return true;
		return false;
	}
	int Battle::NearestFoe(const Fighter& From, float Range) const
	{
		int Best = -1; float BestD = Range;
		for (const Fighter& F : Units)
		{
			if (F.bAlly || !F.bAlive) continue;
			const float D = Dist(From, F) + std::fabs(WrapAngle(AngleTo(From, F) - From.Dir)) * 2.f;
			if (Dist(From, F) < Range && (Best < 0 || D < BestD)) { BestD = D; Best = F.Id; }
		}
		return Best;
	}
	bool Battle::InCone(const Fighter& Caster, const FoeAbility& Ability, float X, float Y)
	{
		const float D = std::hypot(X - Caster.X, Y - Caster.Y);
		return D <= Ability.Range && (D < 1.2f || std::fabs(WrapAngle(std::atan2(Y - Caster.Y, X - Caster.X) - Caster.CastDir)) < 0.75f);
	}
	void Battle::Engage(int Foe, int By)
	{
		Fighter& F = Units[static_cast<size_t>(Foe)];
		if (F.bEngaged) return;
		F.bEngaged = true; F.EngagedAt = Time; F.Target = By; F.Threat.assign(Units.size(), 0.f); F.Threat[static_cast<size_t>(By)] = 1.f;
		Emit(EEvent::Engage, Foe, By);
		for (size_t i = 1; F.Pack > 0 && i < Units.size(); ++i) if (Units[i].Pack == F.Pack && !Units[i].bAlly && Units[i].bAlive && !Units[i].bEngaged) { Engage(static_cast<int>(i), By); Units[i].SwingT = 0.5f; }
	}
	void Battle::PickTarget(int Foe)
	{
		Fighter& E = Units[static_cast<size_t>(Foe)];
		E.Threat.resize(Units.size(), 0.f);
		const auto Up = [this](int i) { return i >= 0 && Units[static_cast<size_t>(i)].bAlive; };
		if (E.FixT > 0 && Up(E.FixOn)) { E.Target = E.FixOn; return; }
		int Best = -1;
		for (const Fighter& U : Units) if (U.bAlly && U.bAlive && (Best < 0 || E.Threat[static_cast<size_t>(U.Id)] > E.Threat[static_cast<size_t>(Best)])) Best = U.Id;
		// It takes a clear lead to turn its head.
		if (!Up(E.Target) || (Best >= 0 && E.Threat[static_cast<size_t>(Best)] > E.Threat[static_cast<size_t>(E.Target)] * 1.1f)) E.Target = Best;
	}
	void Battle::StopCast(int Index)
	{
		Fighter& F = Units[static_cast<size_t>(Index)];
		if (F.Cast) { Emit(EEvent::CastStop, Index, -1, 0, false, EAbility::Count, F.Cast); F.Cast = nullptr; }
	}
	void Battle::Damage(int Source, int Target, float Coef, bool bCanCrit, EAbility Ability, const FoeAbility* Cast, bool bBleed)
	{
		Fighter &S = Units[static_cast<size_t>(Source)], &D = Units[static_cast<size_t>(Target)];
		if (!D.bAlive) return;
		float V = Coef * S.Stats.Power * (0.95f + Random.Next() * 0.1f) * (S.bAlly ? 1.f : FoeDamageScale) * (D.ShieldT > 0 ? 1.f - DawnGuard : 1.f);
		const bool bMarked = Cast && !S.bAlly && (Cast->Kind() == EShape::Cone || Cast->Kind() == EShape::Ring || Cast->Kind() == EShape::Spot);
		if (Cast && !S.bAlly) V *= S.Mob >= 0 && Mob(S.Mob).Stats.Power < 200.f ? (bMarked ? MobRedScale : MobHeavyScale) : bMarked ? RedScale : HeavyScale;
		if (D.bAlly && D.BatteredT > 0) V *= 1.f + BatteredShare * static_cast<float>(D.Battered);
		if (bMarked) { ++D.Caught; D.Battered = D.BatteredT > 0 ? std::min(+MostBattered, D.Battered + 1) : 1; D.BatteredT = BatteredFor; }
		const bool bReckless = S.RecklessT > 0;
		const bool bCrit = bCanCrit && S.bAlly && Random.Next() < S.Stats.Crit + (bReckless ? 0.3f : 0.f) + (S.WhetT > 0 ? 0.08f : 0.f);
		if (bCrit) V *= 1.6f + (S.bPlayer ? Build.CritDamage : 0.f);
		if (bReckless) V *= 1.15f;
		if (S.FuryT > 0) V *= 1.2f;
		if (D.bPlayer) V *= 1.f - std::min(0.6f, Build.Ward + (D.LastStandT > 0 ? 0.3f : 0.f) + (D.BraceT > 0 ? Build.Brace : 0.f) + (D.StoneT > 0 ? 0.2f : 0.f));
		V = std::round(V * (1.f - std::min(0.7f, D.Stats.Armour)));
		D.Health = std::max(D.bDummy ? 1.f : 0.f, D.Health - V);
		if (D.bDummy) { D.IdleT = 0; Meter.Hit(bBleed ? DamageMeter::Bleeding : static_cast<int>(Ability), V); }
		if (D.bPlayer) D.Rage = std::min(100.f, D.Rage + std::min(12.f, 2.f + V / D.Stats.Health * 60.f));
		if (!D.bAlly && S.bAlly) { Engage(Target, Source); D.Threat.resize(Units.size(), 0.f); D.Threat[static_cast<size_t>(Source)] += V * (S.bPlayer ? 1.f + Build.Threat : TankThreat); }
		Emit(EEvent::Hit, Source, Target, V, bCrit, Ability, Cast, 0, 0, bBleed);
		if (D.Health <= 0) { D.bAlive = false; StopCast(Target); D.BlowT = -1; D.Pending = D.Queued = EAbility::Count; D.WantX = D.WantY = 0; Emit(EEvent::Death, Source, Target, V, bCrit, Ability); Break(Target, S.bAlly ? Source : 0); }
	}
	/** Let out whatever the one just killed breaks into. */
	void Battle::Break(int Dead, int Killer)
	{
		const Fighter& D = Units[static_cast<size_t>(Dead)];
		int Pieces = 0, Out = 0;
		for (const Fighter& U : Units) if (U.bDormant && U.Parent == Dead && U.CallBelow <= 0) ++Pieces;
		for (size_t i = 0; Pieces > 0 && i < Units.size(); ++i)
		{
			Fighter& C = Units[i];
			if (!C.bDormant || C.Parent != Dead || C.CallBelow > 0) continue;
			const float A = D.Dir + 6.2831853f * (static_cast<float>(Out++) + 0.5f) / static_cast<float>(Pieces), R = D.Stats.Radius + C.Stats.Radius;
			C.bDormant = false; C.bAlive = true; C.Health = C.Stats.Health; C.Z = D.Z;
			C.X = D.X + std::cos(A) * R; C.Y = D.Y + std::sin(A) * R; C.HomeX = D.HomeX; C.HomeY = D.HomeY;
			Emit(EEvent::Spawn, Dead, C.Id, 0, false, EAbility::Count, nullptr, C.X, C.Y);
			Engage(C.Id, Killer);
			C.SwingT = 1.2f;
		}
		// Those who were called have no fight in them without their master.
		for (Fighter& C : Units)
		{
			if (!C.bAlive || C.Parent != Dead || C.CallBelow <= 0) continue;
			StopCast(C.Id);
			C.bAlive = false; C.Health = 0; C.BlowT = -1; C.WantX = C.WantY = 0;
			Emit(EEvent::Death, Killer, C.Id);
		}
	}
	/** The share of health at which the next of those Master can call should have come, or 0 if none is due. */
	float Battle::Due(int Master) const
	{
		const Fighter& M = Units[static_cast<size_t>(Master)];
		float Next = 0;
		for (const Fighter& C : Units) if (C.bDormant && C.Parent == Master && M.Health <= M.Stats.Health * C.CallBelow) Next = std::max(Next, C.CallBelow);
		return Next;
	}
	/** Everyone who is due comes running, from all round him. */
	void Battle::Call(int Master, int Prey)
	{
		const Fighter& M = Units[static_cast<size_t>(Master)];
		const float Now = Due(Master);
		std::vector<int> Come;
		for (const Fighter& C : Units) if (Now > 0 && C.bDormant && C.Parent == Master && C.CallBelow >= Now) Come.push_back(C.Id);
		for (size_t i = 0; i < Come.size(); ++i)
		{
			Fighter& C = Units[static_cast<size_t>(Come[i])];
			const float A = M.Dir + 6.2831853f * static_cast<float>(i) / static_cast<float>(Come.size()), Close = M.Stats.Radius + C.Stats.Radius + 0.1f;
			C.Z = M.Z; C.Dir = M.Dir;
			// Nearer to him if there is a wall in the way.
			for (const float R : {3.5f, 2.f, Close}) { C.X = M.X + std::cos(A) * R; C.Y = M.Y + std::sin(A) * R; if (!CanSee || CanSee(M, C)) break; }
			C.bDormant = false; C.bAlive = true; C.Health = C.Stats.Health; C.HomeX = M.HomeX; C.HomeY = M.HomeY;
			Emit(EEvent::Spawn, Master, C.Id, 0, false, EAbility::Count, nullptr, C.X, C.Y);
			Engage(C.Id, Prey);
			C.SwingT = 0.8f;
		}
	}
	/** He has given up the chase: whoever he called goes back to wait for the next time. */
	void Battle::Recall(int Master)
	{
		for (Fighter& C : Units)
		{
			if (C.bDormant || C.Parent != Master || C.CallBelow <= 0) continue;
			StopCast(C.Id);
			C.bAlive = C.bEngaged = C.bReturning = false; C.bDormant = true; C.BlowT = -1; C.WantX = C.WantY = 0; C.BleedT = C.ExposedT = 0; C.Target = -1;
			Emit(EEvent::Recall, Master, C.Id);
		}
	}
	/** The enemy near Healer who is most in need, or -1 if all are well. */
	int Battle::Hurt(int Healer) const
	{
		const Fighter& H = Units[static_cast<size_t>(Healer)];
		int Best = -1; float Worst = 0.9f;
		for (const Fighter& F : Units)
			if (!F.bAlly && F.bAlive && F.bEngaged && Dist(H, F) < 25.f && std::fabs(F.Z - H.Z) < Storey && F.Health / F.Stats.Health < Worst) { Best = F.Id; Worst = F.Health / F.Stats.Health; }
		return Best;
	}
	const char* Battle::Use(EAbility Id)
	{
		const AbilityDef& A = GetAbility(Id);
		Fighter& P = Units[0];
		const int Slot = static_cast<int>(Id);
		if (Id >= EAbility::BarCount) return "Not yours to use";
		if (!Build.Knows(Id)) return "Not learnt";
		if (!P.bAlive) return "You are dead";
		if (P.StunT > 0) return "Stunned";
		if (P.Pending != EAbility::Count || P.Cooldown[Slot] > 0 || (!A.bOffGlobal && P.Gcd > 0) || (P.StormT > 0 && !A.bOffGlobal)) return "Not ready yet";
		if (P.Rage < A.Cost) return "Not enough rage";
		int T = P.Target;
		if (!A.bAround)
		{
			if (T < 0 || !Units[static_cast<size_t>(T)].bAlive) T = NearestFoe(P, 32.f);
			if (T < 0) return "No target";
			const Fighter& F = Units[static_cast<size_t>(T)];
			const float D = Dist(P, F);
			if (D > A.Range + F.Stats.Radius + 0.3f) return "Out of range";
			if (D < A.MinRange) return "Too close";
			if (A.Below > 0 && F.Health / F.Stats.Health > A.Below) return "Target must be below 25% health";
			P.Target = T; P.bAuto = true; P.Dir = AngleTo(P, F);
		}
		if (!A.bOffGlobal) P.Gcd = 1.3f;
		P.Cooldown[Slot] = A.Cooldown;
		P.Rage = Clamp(P.Rage - A.Cost + A.Gain, 0, 100);
		Emit(EEvent::Ability, 0, T, 0, false, Id);
		// Some take effect on him at once, with nothing for a weapon to bring.
		if (Id == EAbility::Recklessness) { P.RecklessT = 12.f; return nullptr; }
		if (Id == EAbility::LastStand) { P.LastStandT = 10.f; P.Health = std::min(P.Stats.Health, P.Health + P.Stats.Health * 0.35f); return nullptr; }
		if (Id == EAbility::Bladestorm) { P.StormT = 4.f; P.StormTick = 0.4f; P.Gcd = 4.f; P.SwingT = std::max(P.SwingT, 4.3f); P.BlowT = -1; return nullptr; }
		// The damage waits for the weapon. A basic swing in progress gives way to it.
		P.Pending = Id; P.PendingTarget = T; P.PendingT = AbilityContact(P.Style, Id);
		P.BlowT = -1;
		if (Id == EAbility::Charge)
		{
			const Fighter& F = Units[static_cast<size_t>(T)];
			const float Back = AngleTo(F, P), R = F.Stats.Radius + 1.4f;
			P.PendingT = std::max(0.f, Dist(P, F) - R) / 30.f + TempoOf(P.Style)[1];
			Emit(EEvent::Dash, 0, T, 30.f, false, Id, nullptr, F.X + std::cos(Back) * R, F.Y + std::sin(Back) * R);
		}
		P.SwingT = std::max(P.SwingT, P.PendingT + 0.45f);
		return nullptr;
	}
	void Battle::Select(int Index)
	{
		Fighter& P = Units[0];
		if (Index > 0 && Index < static_cast<int>(Units.size()) && Units[static_cast<size_t>(Index)].bAlive && !Units[static_cast<size_t>(Index)].bAlly) P.Target = Index;
		else if (Index < 0 && !InCombat()) { P.Target = -1; P.bAuto = false; }
	}

	void Battle::SelectNext(float View, float Range)
	{
		const Fighter& P = Units[0];
		if (P.Target < 0) Seen.clear();
		for (int Try = 0; Try < 2; ++Try)
		{
			int Best = -1; float BestD = 0;
			for (const Fighter& F : Units)
			{
				if (F.bAlly || !F.bAlive || F.Id == P.Target || Dist(P, F) > Range || std::find(Seen.begin(), Seen.end(), F.Id) != Seen.end()) continue;
				const float D = Dist(P, F) + std::fabs(WrapAngle(AngleTo(P, F) - View)) * 12.f;
				if (Best < 0 || D < BestD) { BestD = D; Best = F.Id; }
			}
			if (Best >= 0) { Seen.push_back(Best); Select(Best); return; }
			Seen.clear();
		}
	}

	const char* Battle::Press(EAbility Id)
	{
		Fighter& P = Units[0];
		const AbilityDef& A = GetAbility(Id);
		const float Wait = std::max({P.Cooldown[static_cast<int>(Id)], A.bOffGlobal ? 0.f : P.Gcd, P.Pending != EAbility::Count ? P.PendingT : 0.f});
		if (P.bAlive && Wait > 0 && Wait <= QueueWindow) { P.Queued = Id; P.QueuedT = Wait + 0.1f; return nullptr; }
		return Use(Id);
	}
	void Battle::Land(int Index)
	{
		Fighter& P = Units[static_cast<size_t>(Index)];
		const EAbility Id = P.Pending;
		const AbilityDef& A = GetAbility(Id);
		P.Pending = EAbility::Count;
		if (!P.bAlive) return;
		if (A.bAround)
		{
			std::vector<int> Caught; // picked first, so that what a slime breaks into is not caught by the blow that broke it
			for (size_t i = 1; i < Units.size(); ++i) if (Units[i].bAlive && !Units[i].bAlly && Dist(P, Units[i]) <= A.Range + Units[i].Stats.Radius) Caught.push_back(static_cast<int>(i));
			const float Share = !P.bPlayer ? 0.f : Id == EAbility::Whirlwind ? Build.Whirlwind : Id == EAbility::Shockwave ? Build.Shockwave : 0.f;
			for (const int i : Caught)
			{
				Damage(Index, i, A.Coef * (1.f + Share), true, Id);
				Fighter& Struck = Units[static_cast<size_t>(i)];
				if (Id != EAbility::Shockwave || !Struck.bAlive || Struck.bBoss) continue;
				if (Struck.Cast) { Emit(EEvent::Interrupt, Index, i, 0, false, Id, Struck.Cast); StopCast(i); }
				Struck.StunT = 2.5f; Struck.BlowT = -1;
			}
			return;
		}
		Fighter& F = Units[static_cast<size_t>(P.PendingTarget)];
		if (!F.bAlive || Dist(P, F) > 3.5f + F.Stats.Radius + 2.5f) return;
		if (F.Cast && (Id == EAbility::Charge || (Id == EAbility::Pummel && F.Cast->Interruptible()))) // a kick stops a Haymaker; a charge stops anything
		{
			F.NextAbility = Time + 2.f;
			Emit(EEvent::Interrupt, Index, F.Id, 0, false, Id, F.Cast);
			StopCast(F.Id);
		}
		if (Id == EAbility::Charge) { F.StunT = 1.5f; F.BlowT = -1; }
		float Coef = A.Coef;
		if (Id == EAbility::Heroic && F.ExposedT > 0) { Coef *= ExposedBonus; F.ExposedT = 0; }
		if (Id == EAbility::Mortal) { F.ExposedT = 6.f; F.BleedT = 9.f; F.BleedTick = 3.f; if (P.bPlayer && Build.Brace > 0) P.BraceT = 5.f; }
		if (Id == EAbility::Execute && P.bPlayer) Coef *= 1.f + Build.Execute;
		Damage(Index, F.Id, Coef, true, Id);
	}
	void Battle::AutoAttack(int Index, float Dt)
	{
		Fighter& U = Units[static_cast<size_t>(Index)];
		// A blow already swung lands when the weapon arrives, if the target is still roughly in reach.
		if (U.BlowT >= 0 && (U.BlowT -= Dt) < 0)
		{
			const Fighter& V = Units[static_cast<size_t>(U.BlowTarget)];
			const float Reach = U.bAlly ? 3.4f + V.Stats.Radius : U.Reach > 0 ? U.Reach + 1.5f : 2.4f + U.Stats.Radius;
			if (V.bAlive && Dist(U, V) < Reach + 2.5f) Damage(Index, U.BlowTarget, U.bAlly ? 0.55f : 1.f, U.bAlly);
		}
		U.SwingT -= Dt;
		if (U.SwingT > 0 || U.Cast || !U.bAlive || U.Target < 0 || (U.bAlly ? !U.bAuto : !U.bEngaged) || (U.bAlly && !U.bPlayer && U.Pending != EAbility::Count)) return;
		const Fighter& Foe = Units[static_cast<size_t>(U.Target)];
		if (!Foe.bAlive || Dist(U, Foe) > (U.bAlly ? 3.4f + Foe.Stats.Radius : U.Reach > 0 ? U.Reach + 1.5f : 3.f + U.Stats.Radius)) return;
		if (!U.bAlly && U.Reach > 0 && CanSee && !CanSee(U, Foe)) return;
		const float Quick = U.bPlayer ? U.Haste * (U.QuickT > 0 ? 1.25f : 1.f) : 1.f;
		U.SwingT = 2.f / Quick; U.Dir = AngleTo(U, Foe); U.BlowT = ContactTime(U.Style, U.bPlayer ? Quick : U.Haste); U.BlowTarget = U.Target;
		if (U.bPlayer) U.Rage = std::min(100.f, U.Rage + 9.f);
		Emit(EEvent::Swing, Index, U.Target);
	}
	void Battle::Think(int Index, float Dt)
	{
		Fighter& E = Units[static_cast<size_t>(Index)];
		E.WantX = E.WantY = 0;
		const auto Walk = [&E](float X, float Y) { const float D = std::max(0.001f, std::hypot(X - E.X, Y - E.Y)); E.WantX = (X - E.X) / D; E.WantY = (Y - E.Y) / D; };
		if (!E.bEngaged)
		{
			int Near = -1;
			for (const Fighter& U : Units) if (U.bAlly && U.bAlive && std::fabs(U.Z - E.Z) < Storey && Dist(E, U) < (Near < 0 ? 9.5f : Dist(E, Units[static_cast<size_t>(Near)])) && (!CanSee || CanSee(E, U))) Near = U.Id;
			if (Near >= 0) Engage(Index, Near);
			return;
		}
		E.FixT -= Dt;
		if (std::hypot(E.HomeX - E.X, E.HomeY - E.Y) > Leash) E.bReturning = true;
		PickTarget(Index);
		if (E.Target < 0 || E.bReturning) // nobody left to fight, or drawn too far: walk home and mend
		{
			StopCast(Index); E.BlowT = -1;
			if (std::hypot(E.HomeX - E.X, E.HomeY - E.Y) > 0.6f) { Walk(E.HomeX, E.HomeY); E.Health = std::min(E.Stats.Health, E.Health + E.Stats.Health * Dt * 0.4f); }
			else { E.bEngaged = E.bReturning = false; E.Health = E.Stats.Health; E.BleedT = E.ExposedT = 0; E.Target = -1; Recall(Index); }
			return;
		}
		if (E.EnrageAt > 0 && !E.bEnraged && E.Health < E.Stats.Health * E.EnrageAt)
		{
			E.bEnraged = true; E.Stats.Power *= 1.2f; E.Stats.Speed *= 1.15f;
			Emit(EEvent::Enrage, Index, E.Target);
		}
		// Once a blow is wound up it stays meant for whoever it was meant for.
		const int Prey = E.Cast && Units[static_cast<size_t>(E.CastTarget)].bAlive ? E.CastTarget : E.Target;
		const Fighter& P = Units[static_cast<size_t>(Prey)];
		const float To = AngleTo(E, P), D = Dist(E, P);
		if (E.Cast)
		{
			E.CastT += Dt;
			// Away in time to be there as it lands: up to whoever is on the spot, and not into him.
			const float Far = std::hypot(E.SpotX - E.X, E.SpotY - E.Y), Gap = Far - E.Stats.Radius - 0.9f, K = Gap / std::max(0.01f, Far);
			if (E.Cast->bRush && !E.bRushed && Gap > 0.5f && E.CastT >= E.Cast->Cast - Gap / RushSpeed)
			{
				E.bRushed = true;
				Emit(EEvent::Dash, Index, Prey, 0, false, EAbility::Count, E.Cast, E.X + (E.SpotX - E.X) * K, E.Y + (E.SpotY - E.Y) * K);
			}
			if (!E.Cast->bCone) E.Dir += WrapAngle(To - E.Dir) * std::min(1.f, Dt * 8.f);
			if (E.CastT >= E.Cast->Cast) Release(Index, Prey);
			return;
		}
		for (float& Left : E.AbilityT) Left -= Dt;
		const bool bHidden = E.Reach > 0 && CanSee && !CanSee(E, P); // one who fights from range has to come round the corner first
		if (!bHidden && Time - E.EngagedAt > 1.f && Time >= E.NextAbility && E.BlowT < 0)
			for (int i = 0; i < 4; ++i)
			{
				if (!E.Kit[i] || E.AbilityT[i] > 0 || E.Health > E.Stats.Health * E.Kit[i]->Below) continue;
				const EShape Kind = E.Kit[i]->Kind();
				if (Kind == EShape::Call && Due(Index) <= 0) continue;
				const int Patient = Kind == EShape::Mend ? Hurt(Index) : -1;
				// What is thrown at a spot of floor, and most of what an ordinary enemy does, is meant for anyone in reach, whoever is holding his attention.
				int Mark = Prey;
				if (Kind == EShape::Spot || (E.Mob >= 0 && Mob(E.Mob).Stats.Power < 200.f && Kind != EShape::Mend) || Kind == EShape::Cone)
				{
					int Near = 0; const float Far = Kind == EShape::Cone ? E.Kit[i]->Range * 0.8f : Kind == EShape::Blow ? 4.5f + E.Stats.Radius : 22.f;
					for (const Fighter& U : Units) if (U.bAlly && U.bAlive && Dist(E, U) < Far && (!CanSee || CanSee(E, U)) && Random.Next() * static_cast<float>(++Near) < 1.f) Mark = U.Id;
				}
				if (Kind == EShape::Mend ? Patient < 0 : Kind != EShape::Call && D > (Kind == EShape::Spot || Kind == EShape::Bolt || Kind == EShape::Raid ? 22.f : 4.5f + E.Stats.Radius)) continue;
				E.SpotX = Units[static_cast<size_t>(Mark)].X; E.SpotY = Units[static_cast<size_t>(Mark)].Y;
				E.Cast = E.Kit[i]; E.CastT = 0; E.bRushed = false; E.CastTarget = Mark; E.CastDir = E.Dir = AngleTo(E, Units[static_cast<size_t>(Mark)]); E.AbilityT[i] = E.Cast->Every * (E.Mob >= 0 ? MobHurry : 1.f) * (0.92f + Random.Next() * 0.16f); E.NextAbility = Time + E.Cast->Cast + 2.f;
				Emit(EEvent::CastStart, Index, Patient >= 0 ? Patient : Mark, 0, false, EAbility::Count, E.Cast);
				return;
			}
		if (bHidden || D > (E.Reach > 0 ? E.Reach : E.Style == EStyle::Beast ? 0.55f + 1.6f * E.Stats.Radius : (E.Style == EStyle::Brute ? 1.7f : 1.35f) + E.Stats.Radius)) Walk(P.X, P.Y); else E.Dir += WrapAngle(To - E.Dir) * std::min(1.f, Dt * 7.f);
	}
	bool Battle::Help(int Index, EAbility Id, int Target)
	{
		Fighter &U = Units[static_cast<size_t>(Index)], &F = Units[static_cast<size_t>(Target)];
		const AbilityDef& A = GetAbility(Id);
		float& Left = U.Cooldown[static_cast<int>(Id)];
		if (Left > 0 || U.Pending != EAbility::Count || U.BlowT >= 0 || (!A.bOffGlobal && U.Gcd > 0) || Dist(U, F) > A.Range + F.Stats.Radius) return false;
		Left = A.Cooldown;
		if (!A.bOffGlobal) U.Gcd = 1.5f;
		if (Id == EAbility::Dawn) U.ShieldT = 5.f;
		U.Dir = AngleTo(U, F);
		Emit(EEvent::Ability, Index, Target, 0, false, Id);
		if (Id == EAbility::Reckoning)
		{
			F.Threat.resize(Units.size(), 0.f);
			const float Top = *std::max_element(F.Threat.begin(), F.Threat.end());
			F.Threat[static_cast<size_t>(Index)] = std::max(F.Threat[static_cast<size_t>(Index)], Top * 1.15f + 50.f);
			F.FixOn = Index; F.FixT = 3.f;
			U.SwingT = std::max(U.SwingT, 0.6f);
			return true;
		}
		U.Pending = Id; U.PendingTarget = Target; U.PendingT = AbilityContact(U.Style, Id, U.Haste);
		U.SwingT = std::max(U.SwingT, U.PendingT + 0.6f);
		return true;
	}

	/** The paladin's mind: stay by the hero; in a fight keep every enemy looking at him, out of the red, and faced away from the hero. */
	void Battle::Escort(int Index, float Dt)
	{
		Fighter& U = Units[static_cast<size_t>(Index)];
		const Fighter& P = Units[0];
		// Something is in the way if he has tried to walk and got nowhere. Then he tries going round it for a moment.
		const float Tried = std::hypot(U.WantX, U.WantY) * U.Stats.Speed * Dt, Went = std::hypot(U.X - U.WasX, U.Y - U.WasY);
		U.WasX = U.X; U.WasY = U.Y;
		U.StuckT = Tried > 0.f && Went < Tried * 0.2f ? U.StuckT + Dt : std::max(0.f, U.StuckT - Dt * 2.f);
		if (U.StuckT > 0.4f) { U.StuckT = 0; U.AroundT = 0.45f; U.Round = -U.Round; }
		U.AroundT -= Dt;
		U.WantX = U.WantY = 0;
		const auto Face = [&U, Dt](float A) { U.Dir += WrapAngle(A - U.Dir) * std::min(1.f, Dt * 8.f); };
		const auto Go = [&U](float A, float Pace) { if (U.AroundT > 0) A += U.Round * 1.75f; U.WantX = std::cos(A) * Pace; U.WantY = std::sin(A) * Pace; };

		// Whom to fight: first anything that is after someone else.
		int T = -1; bool bLoose = false;
		for (const Fighter& F : Units)
		{
			if (F.bAlly || !F.bAlive || !F.bEngaged) continue;
			const bool bAway = F.Target != Index;
			if (T < 0 || (bAway && !bLoose) || (bAway == bLoose && (F.Id == U.Target || (T != U.Target && Dist(U, F) < Dist(U, Units[static_cast<size_t>(T)]))))) { T = F.Id; bLoose = bAway; }
		}
		U.Target = T; U.bAuto = T >= 0;
		if (T < 0)
		{
			U.bSidling = U.bClosing = false;
			if (!P.bAlive) return;
			// Beside the hero, where the camera can see him, on whichever side he is already.
			const float Side = WrapAngle(AngleTo(P, U) - P.Dir) < 0 ? -1.f : 1.f, A = P.Dir + Side * 1.4f;
			const float X = P.X + std::cos(A) * 2.3f, Y = P.Y + std::sin(A) * 2.3f, D = std::hypot(X - U.X, Y - U.Y);
			// Lets the hero get a few steps ahead first, and is not bothered by him turning on the spot.
			if (!U.bFollowing && Dist(U, P) > 4.4f) U.bFollowing = true;
			if (U.bFollowing && D < 0.5f) U.bFollowing = false;
			if (U.bFollowing) { const float Way = std::atan2(Y - U.Y, X - U.X); Go(Way, Clamp(D / 2.2f, 0.25f, 1.f)); Face(Way); }
			else Face(P.Dir);
			return;
		}
		U.bFollowing = false;
		Fighter& F = Units[static_cast<size_t>(T)];
		const float To = AngleTo(U, F), D = Dist(U, F), Stand = 1.9f + F.Stats.Radius;
		if (bLoose && Time - F.EngagedAt > 0.6f) Help(Index, EAbility::Reckoning, T);

		// Out of the red: straight away from a ring or a spot, and from a cone by the short way round, or away from the hero if there is little in it.
		for (const Fighter& E : Units)
		{
			if (E.bAlly || !E.bAlive || !E.Cast) continue;
			const EShape Kind = E.Cast->Kind();
			if (Kind == EShape::Ring || Kind == EShape::Spot)
			{
				const float CX = Kind == EShape::Ring ? E.X : E.SpotX, CY = Kind == EShape::Ring ? E.Y : E.SpotY;
				if (std::hypot(U.X - CX, U.Y - CY) > E.Cast->Range + 0.5f) continue;
				Face(To);
				if (E.CastT < 0.45f) return;
				Go(std::hypot(U.X - CX, U.Y - CY) > 0.2f ? std::atan2(U.Y - CY, U.X - CX) : U.Dir + 3.14159f, 1.f);
				return;
			}
			if (Kind != EShape::Cone) continue;
			const float From = AngleTo(E, U), Off = WrapAngle(From - E.CastDir), Away = Dist(E, U);
			if (Away > E.Cast->Range + 0.5f || (Away > 1.5f && std::fabs(Off) > 1.05f)) continue;
			Face(To);
			if (E.CastT < 0.45f) return; // takes a moment to see it
			if (E.CastT < 0.45f + Dt * 1.5f) U.Round = std::fabs(Off) > 0.3f || !P.bAlive ? (Off < 0 ? -1.f : 1.f) : (WrapAngle(AngleTo(E, P) - E.CastDir) < 0 ? 1.f : -1.f);
			Go(From + U.Round * (Away < 2.f ? 1.f : 1.57f), 1.f);
			return;
		}
		if (D > Stand + 0.6f) U.bClosing = true;
		if (D < Stand + 0.1f) U.bClosing = false;
		if (U.bClosing) { Go(To, Clamp((D - Stand) / 0.8f + 0.3f, 0.3f, 1.f)); if (D > 5.f) { Face(To); return; } }
		Face(To);
		// Holding it: work round until the hero is well to the side of where it is looking.
		const float Apart = WrapAngle(AngleTo(F, U) - AngleTo(F, P));
		U.bSidling = !bLoose && !F.Cast && !U.bClosing && P.bAlive && Dist(P, F) < 7.f && std::fabs(Apart) < (U.bSidling ? 1.5f : 1.05f);
		if (U.bSidling) { if (U.AroundT <= 0 && std::fabs(Apart) > 0.2f) U.Round = Apart < 0 ? -1.f : 1.f; const float A = AngleTo(F, U) + U.Round * 1.57f; U.WantX = std::cos(A) * 0.4f; U.WantY = std::sin(A) * 0.4f; }

		if (D > 3.4f + F.Stats.Radius) return;
		// The shield is kept for a Haymaker, or for when he is hurting.
		const bool bBraced = (F.Cast && F.Cast->Interruptible() && (F.CastTarget == Index || F.Cast->Kind() == EShape::Raid) && F.CastT > 0.3f) || U.Health < U.Stats.Health * 0.6f;
		if (!(bBraced && Help(Index, EAbility::Dawn, T))) Help(Index, EAbility::Hammer, T);
	}
	void Battle::Storm(float Dt)
	{
		Fighter& P = Units[0];
		if (P.StormT <= 0) return;
		P.StormT -= Dt;
		P.BlowT = -1;
		if (!P.bAlive) { P.StormT = 0; return; }
		if ((P.StormTick -= Dt) > 0) return;
		P.StormTick += 0.8f;
		const AbilityDef& A = GetAbility(EAbility::Bladestorm);
		Emit(EEvent::Ability, 0, -1, 0, false, EAbility::Bladestorm);
		std::vector<int> Caught;
		for (size_t i = 1; i < Units.size(); ++i) if (Units[i].bAlive && !Units[i].bAlly && Dist(P, Units[i]) <= A.Range + Units[i].Stats.Radius) Caught.push_back(static_cast<int>(i));
		for (const int i : Caught) Damage(0, i, A.Coef, true, EAbility::Bladestorm);
	}
	void Battle::Step(float Dt)
	{
		Time += Dt;
		Fighter& P = Units[0];
		P.Gcd = std::max(0.f, P.Gcd - Dt);
		if (P.Pending != EAbility::Count && (P.PendingT -= Dt) <= 0) Land(0);
		for (float& Left : P.Cooldown) Left = std::max(0.f, Left - Dt);
		P.RecklessT = std::max(0.f, P.RecklessT - Dt);
		P.LastStandT = std::max(0.f, P.LastStandT - Dt);
		P.BraceT = std::max(0.f, P.BraceT - Dt);
		for (float* Left : {&P.FuryT, &P.StoneT, &P.QuickT, &P.WhetT, &P.PotionWait}) *Left = std::max(0.f, *Left - Dt);
		Meter.Step(Dt);
		Storm(Dt);
		if (P.Queued != EAbility::Count)
		{
			const EAbility Next = P.Queued;
			if ((P.QueuedT -= Dt) <= 0 || !Use(Next)) P.Queued = EAbility::Count;
		}
		if (!InCombat() && P.bAlive) { P.Rage = std::max(0.f, P.Rage - 2.f * Dt); P.Health = std::min(P.Stats.Health, P.Health + P.Stats.Health * 0.05f * Dt); }
		if (P.Target >= 0 && !Units[static_cast<size_t>(P.Target)].bAlive) { P.Target = -1; P.bAuto = false; }
		for (size_t i = 0; i < Units.size(); ++i)
		{
			Fighter& U = Units[i];
			if (!U.bAlive) continue;
			U.ExposedT = std::max(0.f, U.ExposedT - Dt);
			U.ShieldT = std::max(0.f, U.ShieldT - Dt);
			if ((U.BatteredT -= Dt) <= 0) { U.BatteredT = 0; U.Battered = 0; }
			if (U.bAlly && !U.bPlayer)
			{
				U.Gcd = std::max(0.f, U.Gcd - Dt);
				for (float& Left : U.Cooldown) Left = std::max(0.f, Left - Dt);
				if (U.Pending != EAbility::Count && (U.PendingT -= Dt) <= 0) Land(static_cast<int>(i));
				if (!InCombat()) U.Health = std::min(U.Stats.Health, U.Health + U.Stats.Health * 0.05f * Dt);
				Escort(static_cast<int>(i), Dt);
			}
			if (U.BleedT > 0) { U.BleedT -= Dt; if ((U.BleedTick -= Dt) <= 0) { U.BleedTick += 3.f; Damage(0, static_cast<int>(i), 0.35f * (1.f + Build.Bleed), false, EAbility::Count, nullptr, true); if (!U.bAlive) continue; } }
			if (U.bDummy)
			{
				U.Health = U.Stats.Health * U.Hold;
				U.StunT = 0;
				// Left alone, it is out of the fight again.
				if (U.bEngaged && (U.IdleT += Dt) > DamageMeter::Rest) { U.bEngaged = false; U.BleedT = U.ExposedT = 0; U.Target = -1; }
				continue;
			}
			if (U.StunT > 0) { U.StunT -= Dt; U.BlowT = -1; U.WantX = U.WantY = 0; continue; }
			if (!U.bAlly) Think(static_cast<int>(i), Dt);
			AutoAttack(static_cast<int>(i), Dt);
		}
	}
}
