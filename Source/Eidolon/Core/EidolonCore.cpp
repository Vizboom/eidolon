#include "EidolonCore.h"

#include <algorithm>
#include <cmath>
#include <map>

namespace Eidolon
{
#include "Generated.inl"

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
		const FoeAbility* const GWardenKit[2] = {&GHaymaker, &GWideChop};
		// Longer cooldowns and heavier hits than the browser game.
		const AbilityDef GAbilities[] = {
			{"mortal", "Mortal Strike", 2.7f, 3.5f, 0, 8, 0, 20, 0, false, false, 0.6f, 0.8f},
			{"heroic", "Heroic Strike", 2.f, 3.5f, 0, 3, 30, 0, 0, false, false, 0.45f, 0.6f},
			{"charge", "Charge", 1, 24, 6, 15, 0, 25, 0, true, false, 1, 0.7f},
			{"pummel", "Pummel", 0.8f, 3.5f, 0, 14, 0, 10, 0, true, false, 0.3f, 0.5f},
			{"whirlwind", "Whirlwind", 1.9f, 7, 0, 9, 30, 0, 0, false, true, 0.5f, 0.75f},
			{"execute", "Execute", 4.6f, 3.5f, 0, 6, 20, 0, 0.25f, false, false, 0.9f, 1},
		};
	}

	const FighterStats& WarlordStats = GWarlord;
	const FighterStats& WardenStats = GWarden;
	const AbilityDef& GetAbility(EAbility Id) { return GAbilities[static_cast<int>(Id)]; }
	float AbilityContact(EStyle Style, EAbility Id)
	{
		const AbilityDef& A = GetAbility(Id);
		const float* D = TempoOf(Style);
		return D[0] * A.Wind + (std::string(A.Id) == "whirlwind" ? 0.2f : D[1]);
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
			for (const std::string& N : Set) if (N != Last) Other.push_back(N);
			const auto It = GFlow.find(Last);
			if (It != GFlow.end()) for (const std::string& N : It->second) if (Style != EStyle::Two || std::find(Set.begin(), Set.end(), N) != Set.end()) Chain.push_back(N);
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
	void Animator::StrikeAbility(const std::string& Ability, float Wind)
	{
		const auto It = GAbilityMove.find(Ability);
		bHold = false;
		Strike(It == GAbilityMove.end() ? std::string() : It->second);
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

	const BodyPose& Animator::Step(float Dt, const Motion& Mv)
	{
		if (FreezeT > 0) { FreezeT -= Dt; Dt *= 0.06f; }
		// Fine steps while the blade is moving, so weapon trails are smooth at any frame rate.
		const bool bFine = Move && !bHold && ActT + Dt > Dur[0] && ActT < Dur[0] + Dur[1] + Dur[2];
		const int N = bFine ? std::max(1, static_cast<int>(std::ceil(Dt / 0.006f))) : 1;
		for (int i = 0; i < N; ++i) Advance(Dt / static_cast<float>(N), Mv);
		return Out;
	}

	void Animator::Advance(float Dt, const Motion& Mv)
	{
		const bool bBrute = Style == EStyle::Brute, bTwo = Style == EStyle::Two, bShield = Style == EStyle::One;
		T += Dt;
		const float Back = Mv.Forward < -0.3f ? -1.f : 1.f, Was = std::sin(Walk);
		Walk += Dt * Mv.Speed * Back * (1.32f + 0.9f / (1.f + Mv.Speed)) / std::sqrt(Scale);
		Amt = Lerp(Amt, std::min(1.f, Mv.Speed / 3.f), std::min(1.f, Dt * 12.f));
		Run = Lerp(Run, Clamp(Mv.Speed / 7.f, 0, 1.2f), std::min(1.f, Dt * 9.f));
		GuardK = Lerp(GuardK, Mv.Guard, std::min(1.f, Dt * 6.f));
		if (!Mv.bAlive) { Move = nullptr; bHold = false; }
		const float S = std::sin(Walk), A = Amt, Stride = 0.3f + 0.6f * Run, Br = std::sin(T * 1.8f) * 0.02f, G = GuardK * (1.f - A * 0.7f), Idle = 1.f - A;
		if (A > 0.3f && (S > 0) != (Was > 0)) bFoot = true;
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
		Cur = Row; bHasCur = true;
		const float* V = Row.V;

		// Legs step along the line of travel, whatever way the chest faces.
		const float Still = 1.f - A * 0.75f, H = A > 0.05f ? std::atan2(Mv.Side, std::max(0.01f, std::fabs(Mv.Forward))) * Back : 0.f;
		Head = Lerp(Head, Clamp(H, -1.45f, 1.45f), std::min(1.f, Dt * 12.f));
		const float W = S * (bBrute ? 0.62f : 1.f) * Stride * A, Split = ((Move ? V[10] * 0.95f : 0.f) + G * 0.2f) * Still, CH = std::cos(Head), SH = std::sin(Head), Low = G * 0.09f * Still;
		const float R = V[12] != 0.f ? V[12] : W * CH + Split - Mv.Air * 0.6f, L = -W * CH - Split * 0.9f + Mv.Air * 0.4f;
		const float Hip = bBrute ? 0.84f : 0.94f, Least = std::min(std::fabs(R), std::fabs(L)), Bend = Least != 0.f ? Least : Split * 0.8f, Sink = V[12] != 0.f ? 0.f : Hip * (1.f - std::cos(Bend));
		Out.Row = Row;
		const float Step = std::cos(Walk) * A * (0.35f + 0.65f * Run) * (bBrute ? 0.6f : 1.f) * (Mv.Forward < -0.3f ? -1.f : 1.f);
		Out.LiftR = std::max(0.f, -Step); Out.LiftL = std::max(0.f, Step);
		Out.Ready = Lerp(Out.Ready, Move ? 0.f : 1.f, std::min(1.f, Dt * (Move ? 9.f : 6.f)));
		Out.Air = Lerp(Out.Air, Mv.Air, std::min(1.f, Dt * 14.f));
		Out.Reach = Lerp(Out.Reach, Move && CurPhase > 0 ? 1.f : 0.f, std::min(1.f, Dt * (CurPhase == 1 ? 26.f : 7.f)));
		Out.LegRX = R; Out.LegRZ = -W * SH - Low; Out.LegLX = L; Out.LegLZ = W * SH + Low;
		Out.RigY = std::fabs(std::cos(Walk)) * (bBrute ? 0.1f : 0.03f + 0.06f * Run) * A - Sink * (1.f - Mv.Air) - std::max(-0.04f, V[11]) * 0.6f;
		Out.RigZ = V[10] * Still;
		Out.RigPitch = SwayX * 0.45f; Out.RigRoll = SwayZ * 0.6f + (bBrute ? S * 0.07f * A : 0.f);
		Out.TorsoX = V[1] + SwayX * 0.55f; Out.TorsoY = V[0]; Out.TorsoZ = V[2] + SwayZ * 0.4f - (bBrute ? 0.f : S * 0.03f * A);
		Out.TorsoDrop = std::max(0.f, V[11]) * 0.4f;
		Out.HeadX = -V[1] * 0.75f - SwayX * 0.4f + Br; Out.HeadY = -V[0] * 0.8f + Look;
	}

	// --------------------------------------------------------------- battle
	void Battle::Emit(EEvent Type, int Source, int Target, float Amount, bool bCrit, EAbility Ability, const FoeAbility* Cast, float X, float Y, bool bBleed)
	{
		if (OnEvent) OnEvent(Event{Type, Source, Target, Amount, bCrit, Ability, Cast, X, Y, bBleed});
	}
	void Battle::Reset(float X, float Y, float Dir)
	{
		Units.clear(); Time = 0;
		Fighter P; P.Stats = GWarlord; P.Stats.Health *= HeroHealthScale; P.Health = P.Stats.Health; P.X = X; P.Y = Y; P.Dir = Dir; P.bPlayer = true; P.Style = EStyle::Two;
		Units.push_back(P);
	}
	int Battle::AddWarden(float X, float Y, float Dir)
	{
		Fighter F; F.Id = static_cast<int>(Units.size()); F.Stats = GWarden; F.Health = F.Stats.Health; F.X = F.HomeX = X; F.Y = F.HomeY = Y; F.Dir = Dir; F.Style = EStyle::Brute;
		for (int i = 0; i < 2; ++i) F.AbilityT[i] = GWardenKit[i]->First;
		Units.push_back(F);
		return F.Id;
	}
	bool Battle::InCombat() const
	{
		for (const Fighter& F : Units) if (!F.bPlayer && F.bAlive && F.bEngaged) return true;
		return false;
	}
	int Battle::NearestFoe(const Fighter& From, float Range) const
	{
		int Best = -1; float BestD = Range;
		for (const Fighter& F : Units)
		{
			if (F.bPlayer || !F.bAlive) continue;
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
	void Battle::Engage(int Foe)
	{
		Fighter& F = Units[static_cast<size_t>(Foe)];
		if (!F.bEngaged) { F.bEngaged = true; F.EngagedAt = Time; F.Target = 0; }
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
		float V = Coef * S.Stats.Power * (0.95f + Random.Next() * 0.1f) * (S.bPlayer ? 1.f : FoeDamageScale);
		const bool bCrit = bCanCrit && S.bPlayer && Random.Next() < S.Stats.Crit;
		if (bCrit) V *= 1.6f;
		V = std::round(V * (1.f - std::min(0.7f, D.Stats.Armour)));
		D.Health = std::max(0.f, D.Health - V);
		if (D.bPlayer) D.Rage = std::min(100.f, D.Rage + std::min(12.f, 2.f + V / D.Stats.Health * 60.f));
		else Engage(Target);
		Emit(EEvent::Hit, Source, Target, V, bCrit, Ability, Cast, 0, 0, bBleed);
		if (D.Health <= 0) { D.bAlive = false; StopCast(Target); D.BlowT = -1; D.Pending = D.Queued = EAbility::Count; D.WantX = D.WantY = 0; Emit(EEvent::Death, Source, Target, V, bCrit, Ability); }
	}
	const char* Battle::Use(EAbility Id)
	{
		const AbilityDef& A = GetAbility(Id);
		Fighter& P = Units[0];
		const int Slot = static_cast<int>(Id);
		if (!P.bAlive) return "You are dead";
		if (P.StunT > 0) return "Stunned";
		if (P.Pending != EAbility::Count || P.Cooldown[Slot] > 0 || (!A.bOffGlobal && P.Gcd > 0)) return "Not ready yet";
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
	const char* Battle::Press(EAbility Id)
	{
		Fighter& P = Units[0];
		const AbilityDef& A = GetAbility(Id);
		const float Wait = std::max({P.Cooldown[static_cast<int>(Id)], A.bOffGlobal ? 0.f : P.Gcd, P.Pending != EAbility::Count ? P.PendingT : 0.f});
		if (P.bAlive && Wait > 0 && Wait <= QueueWindow) { P.Queued = Id; P.QueuedT = Wait + 0.1f; return nullptr; }
		return Use(Id);
	}
	void Battle::Land()
	{
		Fighter& P = Units[0];
		const EAbility Id = P.Pending;
		const AbilityDef& A = GetAbility(Id);
		P.Pending = EAbility::Count;
		if (!P.bAlive) return;
		if (A.bAround)
		{
			for (size_t i = 1; i < Units.size(); ++i) if (Units[i].bAlive && Dist(P, Units[i]) <= A.Range + Units[i].Stats.Radius) Damage(0, static_cast<int>(i), A.Coef, true, Id);
			return;
		}
		Fighter& F = Units[static_cast<size_t>(P.PendingTarget)];
		if (!F.bAlive || Dist(P, F) > 3.5f + F.Stats.Radius + 2.5f) return;
		if (F.Cast && (Id == EAbility::Charge || (Id == EAbility::Pummel && !F.Cast->bCone))) // a kick stops a Haymaker; a charge stops anything
		{
			F.NextAbility = Time + 2.f;
			Emit(EEvent::Interrupt, 0, F.Id, 0, false, Id, F.Cast);
			StopCast(F.Id);
		}
		if (Id == EAbility::Charge) { F.StunT = 1.5f; F.BlowT = -1; }
		float Coef = A.Coef;
		if (Id == EAbility::Heroic && F.ExposedT > 0) { Coef *= ExposedBonus; F.ExposedT = 0; }
		if (Id == EAbility::Mortal) { F.ExposedT = 6.f; F.BleedT = 9.f; F.BleedTick = 3.f; }
		Damage(0, F.Id, Coef, true, Id);
	}
	void Battle::AutoAttack(int Index, float Dt)
	{
		Fighter& U = Units[static_cast<size_t>(Index)];
		// A blow already swung lands when the weapon arrives, if the target is still roughly in reach.
		if (U.BlowT >= 0 && (U.BlowT -= Dt) < 0)
		{
			const Fighter& V = Units[static_cast<size_t>(U.BlowTarget)];
			const float Reach = U.bPlayer ? 3.4f + V.Stats.Radius : 2.4f + U.Stats.Radius;
			if (V.bAlive && Dist(U, V) < Reach + 2.5f) Damage(Index, U.BlowTarget, U.bPlayer ? 0.55f : 1.f, U.bPlayer);
		}
		U.SwingT -= Dt;
		if (U.SwingT > 0 || U.Cast || !U.bAlive || U.Target < 0 || (U.bPlayer ? !U.bAuto : !U.bEngaged)) return;
		const Fighter& Foe = Units[static_cast<size_t>(U.Target)];
		if (!Foe.bAlive || Dist(U, Foe) > (U.bPlayer ? 3.4f + Foe.Stats.Radius : 3.f + U.Stats.Radius)) return;
		U.SwingT = 2.f; U.Dir = AngleTo(U, Foe); U.BlowT = ContactTime(U.Style); U.BlowTarget = U.Target;
		if (U.bPlayer) U.Rage = std::min(100.f, U.Rage + 9.f);
		Emit(EEvent::Swing, Index, U.Target);
	}
	void Battle::Think(int Index, float Dt)
	{
		Fighter &E = Units[static_cast<size_t>(Index)], &P = Units[0];
		E.WantX = E.WantY = 0;
		const auto Walk = [&E](float X, float Y) { const float D = std::max(0.001f, std::hypot(X - E.X, Y - E.Y)); E.WantX = (X - E.X) / D; E.WantY = (Y - E.Y) / D; };
		if (!E.bEngaged) { if (P.bAlive && Dist(E, P) < 9.5f) Engage(Index); return; }
		if (!P.bAlive) // nobody left to fight: walk home and mend
		{
			StopCast(Index); E.BlowT = -1;
			if (std::hypot(E.HomeX - E.X, E.HomeY - E.Y) > 0.6f) { Walk(E.HomeX, E.HomeY); E.Health = std::min(E.Stats.Health, E.Health + E.Stats.Health * Dt * 0.4f); }
			else { E.bEngaged = false; E.Health = E.Stats.Health; E.BleedT = E.ExposedT = 0; }
			return;
		}
		const float To = AngleTo(E, P), D = Dist(E, P);
		if (E.Cast)
		{
			E.CastT += Dt;
			if (!E.Cast->bCone) E.Dir += WrapAngle(To - E.Dir) * std::min(1.f, Dt * 8.f);
			if (E.CastT >= E.Cast->Cast)
			{
				const FoeAbility* Done = E.Cast; E.Cast = nullptr;
				Emit(EEvent::CastDone, Index, 0, 0, false, EAbility::Count, Done);
				if (Done->bCone ? InCone(E, *Done, P.X, P.Y) : D < 7.f + E.Stats.Radius) Damage(Index, 0, Done->Coef, false, EAbility::Count, Done);
			}
			return;
		}
		for (float& Left : E.AbilityT) Left -= Dt;
		if (Time - E.EngagedAt > 1.f && Time >= E.NextAbility && D <= 4.5f + E.Stats.Radius && E.BlowT < 0)
			for (int i = 0; i < 2; ++i)
			{
				if (E.AbilityT[i] > 0) continue;
				E.Cast = GWardenKit[i]; E.CastT = 0; E.CastDir = E.Dir = To; E.AbilityT[i] = E.Cast->Every * (0.92f + Random.Next() * 0.16f); E.NextAbility = Time + E.Cast->Cast + 2.f;
				Emit(EEvent::CastStart, Index, 0, 0, false, EAbility::Count, E.Cast);
				return;
			}
		if (D > 1.7f + E.Stats.Radius) Walk(P.X, P.Y); else E.Dir += WrapAngle(To - E.Dir) * std::min(1.f, Dt * 7.f);
	}
	void Battle::Step(float Dt)
	{
		Time += Dt;
		Fighter& P = Units[0];
		P.Gcd = std::max(0.f, P.Gcd - Dt);
		if (P.Pending != EAbility::Count && (P.PendingT -= Dt) <= 0) Land();
		for (float& Left : P.Cooldown) Left = std::max(0.f, Left - Dt);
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
			if (U.BleedT > 0) { U.BleedT -= Dt; if ((U.BleedTick -= Dt) <= 0) { U.BleedTick += 3.f; Damage(0, static_cast<int>(i), 0.35f, false, EAbility::Count, nullptr, true); if (!U.bAlive) continue; } }
			if (U.StunT > 0) { U.StunT -= Dt; U.BlowT = -1; U.WantX = U.WantY = 0; continue; }
			if (!U.bPlayer) Think(static_cast<int>(i), Dt);
			AutoAttack(static_cast<int>(i), Dt);
		}
	}
}
