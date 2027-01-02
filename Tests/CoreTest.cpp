// Checks the C++ port against motion recorded from the browser game, then plays whole fights.
#include "../Source/Eidolon/Core/EidolonCore.h"
#include "../Source/Eidolon/Core/EidolonRig.h"
#include "../Source/Eidolon/Core/EidolonHound.h"
#include "../Source/Eidolon/Core/EidolonSound.h"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <cstdio>
#include <cstring>
#include <map>
#include <set>

using namespace Eidolon;
struct GoldenCase { EStyle Style; const char* Move; float Speed, Scale; std::vector<std::vector<float>> Rows; };
#include "Golden.inl"
#include "Skirmish.h"

static int Failures = 0;
static void Expect(bool bOk, const char* What) { if (!bOk) { ++Failures; std::printf("FAIL %s\n", What); } }

static void Parity()
{
	const float Dt = 0.005f; float Worst = 0; int Values = 0; char Where[96] = "";
	for (const GoldenCase& G : GGolden)
	{
		Animator A; A.Style = G.Style; A.Scale = G.Scale; Motion M; M.Speed = M.Forward = G.Speed; M.Guard = 1;
		for (int i = 0; i < 40; ++i) A.Step(Dt, M);
		A.Strike(G.Move); A.Flinch(0.6f, 1.5f);
		for (int i = 0; i < 280; ++i)
		{
			const BodyPose& P = A.Step(Dt, M);
			if (i % 2 == 0) continue;
			std::vector<float> Mine(P.Row.V, P.Row.V + 14);
			for (float V : {P.LegRX, P.LegLX, P.RigY, P.RigZ, P.RigPitch, P.RigRoll, P.TorsoX, P.TorsoY, P.TorsoZ, P.HeadX}) Mine.push_back(V);
			const std::vector<float>& Ref = G.Rows[static_cast<size_t>(i / 2)];
			for (size_t k = 0; k < Ref.size(); ++k) { ++Values; const float E = std::fabs(Mine[k] - Ref[k]); if (E > Worst) { Worst = E; std::snprintf(Where, sizeof Where, "%s at %.2fs, value %d", G.Move, static_cast<double>(static_cast<float>(i + 1) * Dt), static_cast<int>(k)); } }
		}
	}
	std::printf("motion: %d values compared, largest difference %.5f (%s)\n", Values, static_cast<double>(Worst), Where);
	Expect(Worst < 0.004f, "motion matches the browser game");
}

static void Swings()
{
	for (EStyle S : {EStyle::One, EStyle::Two, EStyle::Pole, EStyle::Fist, EStyle::Brute})
	{
		Animator A; A.Style = S; Motion M; M.Guard = 1; std::set<std::string> Seen; int Repeats = 0; std::string Prev;
		for (int i = 0; i < 60; ++i) { A.Strike(); Seen.insert(A.LastMove()); if (A.LastMove() == Prev) ++Repeats; Prev = A.LastMove(); for (int k = 0; k < 120; ++k) A.Step(1.f / 60, M); }
		Expect(Seen.size() >= 3, "varied swings"); Expect(Repeats == 0, "no swing repeats back to back");
	}
	{ // a recorded clip is stretched so that its blow connects when ours does, and never runs backwards
		Animator A; Motion M; float Prev = 0, AtContact = -1; const int Before = A.SwingCount(); A.WindUp("overhead", 2); bool bOk = A.SwingCount() == Before + 1;
		for (int i = 0; i < 300; ++i) { if (i == 150) A.Strike(); A.Step(0.005f, M); if (!A.IsSwinging()) break; const float P = A.ClipPosition(0.4f); if (P < Prev - 1e-5f) bOk = false; if (A.Phase() == 2 && AtContact < 0) AtContact = P; Prev = P; }
		Expect(bOk, "clips only play forwards"); Expect(std::fabs(AtContact - 0.4f) < 0.02f, "clips connect on contact"); Expect(Prev > 0.95f, "clips play to the end");
	}
	Animator A; Motion M; A.WindUp("overhead", 2); for (int i = 0; i < 200; ++i) A.Step(0.01f, M); Expect(A.IsHolding() && A.IsSwinging(), "holds a wind-up"); A.Strike(); A.Step(0.03f, M); Expect(A.Phase() == 1, "releases straight into the strike");
}

/** The full body has to hold its weapon, keep its feet on the floor and never jump, whatever the animator does. */
/** Every cut lands with the edge of the blade, not the flat. Thrusts and kicks do not cut. */
static void Edges()
{
	float Most = 0; std::string Where;
	for (const char* Name : {"slash", "backhand", "chop", "rise", "cleave", "recleave", "overhead", "sweep", "whirl"})
	{
		Animator A; A.bFootwork = true; Motion M; M.Guard = 1; RigMemory Mem; RigPose Prev, R;
		for (int i = 0; i < 120; ++i) SolveRig(WarriorRig, A.Step(1.f / 120, M), Prev, &Mem, 1.f / 120);
		A.Strike(Name);
		float Fastest = 0, Off = 0;
		for (int i = 0; i < 240; ++i)
		{
			const BodyPose& P = A.Step(1.f / 240, M); SolveRig(WarriorRig, P, R, &Mem, 1.f / 240);
			const Quat Turn = R.WeaponTurn; const Vec Way = Turn.Inverse() * (R.WeaponAt + Turn * Vec(0, 0, 1.1f) - Prev.WeaponAt - Prev.WeaponTurn * Vec(0, 0, 1.1f));
			const float Speed = std::hypot(Way.X, Way.Y);
			if (A.Phase() == 1 && std::fabs(P.Draw) < 0.1f && Speed > Fastest) // once it is off the shoulder
				 { Fastest = Speed; Off = std::atan2(std::fabs(Way.X), std::fabs(Way.Y)) * 57.2958f; }
			Prev = R;
		}
		if (!(Off <= Most)) { Most = Off; Where = Name; }
	}
	std::printf("edge: at worst %.0f degrees off its path at full speed (%s)\n", static_cast<double>(Most), Where.c_str());
	Expect(Most < 25.f, "blades cut with the edge");
}

/** Wrists stay locked from the moment a blow is let go until it is over, and the top hand leads a sideways cut while the lower one follows. */
static void Wrists()
{
	const auto Angle = [](const Quat& A, const Quat& B) { const Quat Q = A.Inverse() * B; return 2.f * std::acos(std::min(1.f, std::fabs(Q.W))) * 57.2958f; };
	float Most[2] = {0, 0}, Snap = 0; std::string Where[2], SnapAt;
	for (const char* Name : {"slash", "backhand", "chop", "thrust", "rise", "cleave", "recleave", "overhead", "sweep"})
		for (float Speed : {0.f, 3.f, 7.f, -4.f})
		{
			Animator A; A.bFootwork = true; Motion M; M.Guard = 1; M.Forward = Speed; M.Speed = std::fabs(Speed); RigMemory Mem; RigPose R; Quat Set[2], Prev[2]; bool bCut = false, bRound = false; Vec Top, Low; float Far[2] = {0, 0};
			for (int i = 0; i < 180; ++i) A.Step(1.f / 120, M);
			A.Strike(Name);
			const std::string At = std::string(Name) + " speed " + std::to_string(static_cast<int>(Speed));
			for (int i = 0; i < 220; ++i)
			{
				const BodyPose& P = A.Step(1.f / 240, M); SolveRig(WarriorRig, P, R, &Mem, 1.f / 240);
				bRound = bRound || (A.Phase() > 0 && std::fabs(P.Draw) < 0.1f);
				const Vec T = R.WeaponAt, L = T + R.WeaponTurn * Vec(0, 0, -0.19f);
				for (int H = 0; H < 2; ++H)
				{
					const int Hand = H ? BHandR : BHandL; const Quat Bent = R.Turn[Hand - 1].Inverse() * R.Turn[Hand];
					if (A.Phase() > 0 && (!bCut || H || !bRound)) Set[H] = bCut && H ? Set[H] : Bent; // the lower hand settles as the sword comes off the shoulder
					if (A.Phase() > 0) { const float Off = Angle(Set[H], Bent); if (!(Off <= Most[H])) { Most[H] = Off; Where[H] = At; } }
					if (i > 0) { const float Off = Angle(Prev[H], Bent); if (!(Off <= Snap)) { Snap = Off; SnapAt = At; } }
					Prev[H] = Bent;
				}
				if (A.Phase() > 0) { if (bCut) { Far[1] += Length(T - Top); Far[0] += Length(L - Low); } bCut = true; }
				Top = T; Low = L;
			}
			const std::string N = Name;
			if (N == "slash" || N == "backhand" || N == "cleave" || N == "recleave" || N == "sweep") Expect(Far[1] > Far[0] * 1.05f, ("the top hand leads: " + At).c_str());
		}
	std::printf("wrists: during a cut the leading one moves %.0f degrees at most (%s), the other %.0f (%s), quickest change %.0f in 1/240 s (%s)\n", static_cast<double>(Most[1]), Where[1].c_str(), static_cast<double>(Most[0]), Where[0].c_str(), static_cast<double>(Snap), SnapAt.c_str());
	{
		Animator A; A.bFootwork = true; Motion M; M.Guard = 1; RigMemory Mem; RigPose R; float Short = 9;
		for (int i = 0; i < 120; ++i) A.Step(1.f / 120, M);
		A.Strike("kick");
		for (int i = 0; i < 60; ++i) { SolveRig(WarriorRig, A.Step(1.f / 120, M), R, &Mem, 1.f / 120); Short = std::min(Short, Length(R.At[BHandL] - R.At[BArmL])); }
		Expect(Short > 0.3f, "his free arm is thrown out in a kick, not folded into the shoulder");
	}
	for (const char* Name : {"slash", "backhand", "chop", "recleave", "sweep"}) for (float Speed : {0.f, 7.f})
	{
		const bool bHammer = std::string(Name) == "slash" || std::string(Name) == "backhand" || std::string(Name) == "chop"; // the paladin's
		Animator A; if (bHammer) A.Style = EStyle::One; A.bFootwork = true; Motion M; M.Guard = 1; M.Forward = M.Speed = Speed; RigMemory Mem; RigPose R; int Hit = 0; float Wide = 90;
		for (int i = 0; i < 480; ++i) A.Step(1.f / 480, M);
		A.Strike(Name);
		for (int i = 0; i < 400; ++i)
		{
			SolveRig(bHammer ? PaladinRig : WarriorRig, A.Step(1.f / 480, M), R, &Mem, 1.f / 480);
			const Vec Point = R.WeaponTurn * Vec(0, 0, 1);
			if (A.Phase() == 2 && ++Hit <= 12) Wide = std::min(Wide, std::fabs(std::atan2(Point.X, Point.Z)) * 57.2958f);
		}
		Expect(Wide < 25.f, (std::string("the blade is on the enemy as the blow lands: ") + Name + " " + std::to_string(Wide)).c_str());
	}
	for (const char* Name : {"slash", "chop", "cleave", "overhead", "sweep", "whirl", "backhand", "recleave"})
	{
		Animator A; A.bFootwork = true; Motion M; M.Guard = 1; RigMemory Mem; RigPose R;
		for (int i = 0; i < 240; ++i) A.Step(1.f / 240, M);
		A.Strike(Name);
		for (int i = 0; i < 400; ++i) { const BodyPose& P = A.Step(1.f / 240, M); if (A.Phase() > 0) break; SolveRig(WarriorRig, P, R, &Mem, 1.f / 240); }
		const std::string N = Name; const bool bLeft = N == "backhand" || N == "recleave";
		const Vec Back = R.Turn[BChest].Inverse() * (R.WeaponTurn * Vec(0, 0, 1)), Hand = R.WeaponAt - R.At[bLeft ? BArmL : BArmR];
		Expect(Back.Z < -0.8f && Hand.Y > 0.1f && std::fabs(Hand.X) < 0.15f, ("drawn back over the shoulder: " + N).c_str());
	}
	{
		// The paladin: both hands on what they hold, relaxed or on guard, still or moving, with the shield clear of his body and facing out.
		Animator A; A.bFootwork = true; A.Style = EStyle::One; Motion M; RigMemory Mem; RigPose R; float Slip = 0, Jump = 0, Near = 9, Facing = 1, Lowest = 9, Room = 9; Vec Was;
		for (int i = 0; i < 240 * 24; ++i)
		{
			const int Part = i / 240 / 4; // 4 s each: idle, walk, idle, guard, run, guard
			M.Guard = Part > 2 ? 1.f : 0.f; M.Speed = M.Forward = Part == 1 ? 1.6f : Part == 4 ? 7.f : 0.f;
			SolveRig(PaladinRig, A.Step(1.f / 240, M), R, &Mem, 1.f / 240);
			Slip = std::max(Slip, Length(R.At[BHandL] + R.Turn[BHandL] * PaladinRig.Grip[0] - R.ShieldAt));
			const Vec Hand = R.At[BHandR], Face = R.ShieldTurn * Vec(0, 0, 1), Out = R.Turn[BChest].Inverse() * (R.ShieldAt - R.At[BChest]);
			if (i > 0) Jump = std::max(Jump, Length(Hand - Was));
			Was = Hand;
			for (float K : {0.f, 0.3f, 0.6f, 0.9f})
			{
				const Vec P = R.ShieldTurn.Inverse() * (R.At[BForearmL] + (R.At[BHandL] - R.At[BForearmL]) * K - R.ShieldAt);
				if (std::fabs(P.X) < 0.24f) Room = std::min(Room, 0.085f - 0.4f * P.X * P.X - P.Z);
			}
			Near = std::min(Near, std::sqrt(Out.X * Out.X + Out.Z * Out.Z));
			Facing = std::min(Facing, Dot(R.Turn[BChest].Inverse() * Face, Part > 2 && i % 960 > 240 ? Vec(0, 0, 1) : Vec(0.7f, 0, 0.7f)));
			Lowest = std::min(Lowest, (R.WeaponAt + R.WeaponTurn * Vec(0, 0, 0.5f)).Y);
		}
		std::printf("paladin: shield at least %.0f cm out, quickest hand %.1f cm in 1/240 s, hammer no lower than %.0f cm, forearm %.1f cm behind the shield\n", static_cast<double>(Near * 100), static_cast<double>(Jump * 100), static_cast<double>(Lowest * 100), static_cast<double>(Room * 100));
		Expect(Slip < 0.001f && Near > 0.2f && Facing > 0.4f && Room > 0.045f, "the paladin's shield is in front of him, facing out");
		Expect(Jump < 0.03f && Lowest > 0.1f, "the paladin's hammer moves smoothly and clears the floor");
	}
	Expect(Most[1] < 18.f, "the leading wrist stays locked"); Expect(Most[0] < 27.f, "the following wrist stays firm"); Expect(Snap < 24.f, "no wrist flips");
}

/** Feet: planted ones stay where they are on the ground while he sets off, runs, turns, fights and stops. Selecting an enemy changes how he stands. */
/** How far the second bone turns from the first about the forearm, in degrees. */
static float Wound(const RigBind& Bind, const RigPose& R, int Upper, int Lower, int Fore)
{
	const Quat Q = R.Turn[Upper].Inverse() * R.Turn[Lower];
	const Vec Along = Bind.At[Fore + 1] - Bind.At[Fore], Axis = Along * (1.f / Length(Along));
	const float A = 2.f * std::atan2(Dot(Vec(Q.X, Q.Y, Q.Z), Axis), Q.W);
	return std::fabs(std::remainder(A, 6.2831853f)) * 57.2958f;
}
/** An enemy a long way off is only brought up to date ten times a second, and less when frames are slow. */
static void LongSteps()
{
	for (float Dt : {0.05f, 0.1f, 0.12f})
	{
		Animator A; A.bFootwork = true; Motion M; RigPose R; float Yaw = 37.f, Speed = 0, Want = 37.001f, Fastest = 0; bool bSound = true;
		for (int i = 0; i < 3000; ++i)
		{
			if (i % 200 == 100) Want = std::remainder(Want + 130.f, 360.f);
			TurnToward(Yaw, Speed, Want, Dt);
			Fastest = std::max(Fastest, std::fabs(Speed));
			M.Turn = -Speed * 0.0174533f; M.Speed = M.Forward = i % 90 < 40 ? 3.f : 0.f;
			SolveRig(WarriorRig, A.Step(Dt, M), R);
			for (int b = 0; b < BoneCount; ++b) { const Quat& Q = R.Turn[b]; if (!(std::fabs(1.f - Q.X * Q.X - Q.Y * Q.Y - Q.Z * Q.Z - Q.W * Q.W) < 0.01f)) bSound = false; }
		}
		Expect(bSound, "every bone keeps a true rotation however long the step");
		Expect(Fastest < 1500.f && std::fabs(std::remainder(Want - Yaw, 360.f)) < 0.1f, "he turns to face where he should, however long the step");
	}
}

static void Elbows()
{
	// The elbow only bends: the hand's turn is made along the forearm, by the roll bone and the bone after it.
	float Joint = 0, Along = 0;
	for (const char* Name : {"", "cleave", "overhead", "thrust", "sweep"})
		for (int Guard : {0, 1})
		{
			Animator A; A.bFootwork = true; Motion M; M.Guard = static_cast<float>(Guard); RigMemory Mem; RigPose R;
			for (int i = 0; i < 240; ++i)
			{
				if (i == 120 && *Name) A.Strike(Name);
				SolveRig(WarriorRig, A.Step(1.f / 60, M), R, &Mem, 1.f / 60);
				for (int Side = 0; Side < 2; ++Side)
				{
					const int Upper = Side ? BArmR : BArmL, Roll = Side ? BRollR : BRollL;
					Joint = std::max(Joint, Wound(WarriorRig, R, Upper, Roll, Upper + 1));
					Along = std::max(Along, Wound(WarriorRig, R, Upper, Upper + 1, Upper + 1));
				}
			}
		}
	std::printf("elbows: wound by %.0f degrees at most, where the forearm takes up to %.0f\n", static_cast<double>(Joint), static_cast<double>(Along));
	Expect(Joint < 40.f, "the elbow is not twisted");
}
static void Footing()
{
	const float Dt = 1.f / 120; float Slide = 0, Jump = 0; std::string SlideAt, JumpAt;
	for (const char* Name : {"", "cleave", "overhead", "thrust", "sweep"})
		for (float Speed : {0.f, 1.5f, 3.f, 7.f, -4.f})
			for (float Turn : {0.f, 2.f})
				for (int Guard : {0, 1})
				{
					Animator A; A.bFootwork = true; Motion M; RigMemory Mem; RigPose Prev, R; float V = 0, Total = 0; bool bDown[2] = {false, false};
					const std::string At = std::string(Name) + " speed " + std::to_string(static_cast<int>(Speed)) + (Guard ? " ready" : " relaxed") + (Turn > 0 ? " turning" : "");
					for (int i = 0; i < 480; ++i)
					{
						const float Want = i < 60 || i > 340 ? 0.f : Speed; V += std::max(-0.2f, std::min(0.2f, Want - V));
						M.Guard = static_cast<float>(Guard); M.Forward = V; M.Speed = std::fabs(V); M.Turn = i > 60 && i < 200 ? Turn : 0.f;
						if (i == 150 && *Name) A.Strike(Name);
						const BodyPose& P = A.Step(Dt, M); SolveRig(WarriorRig, P, R, &Mem, Dt);
						for (int f = 0; f < 2; ++f)
						{
							const int B = f ? BToeR : BToeL; const bool bNow = P.Foot[f].bDown;
							const float X = Prev.At[B].X, Z = Prev.At[B].Z - V * Dt, C = std::cos(M.Turn * Dt), N = std::sin(M.Turn * Dt);
							if (i && bNow && bDown[f]) Total += std::hypot(R.At[B].X - (X * C - Z * N), R.At[B].Z - (Z * C + X * N));
							bDown[f] = bNow;
						}
						if (i) for (int B = 0; B < BoneCount; ++B) { const float J = Length(R.At[B] - Prev.At[B]) - Length(R.WeaponAt - Prev.WeaponAt); if (!(J <= Jump)) { Jump = J; JumpAt = At + " at " + std::to_string(i); } }
						Prev = R;
					}
					if (!(Total <= Slide)) { Slide = Total; SlideAt = At; }
				}
	std::printf("feet: planted ones slide %.1f cm in 4 s (%s), fastest limb %.1f cm a frame (%s)\n", static_cast<double>(Slide * 100), SlideAt.c_str(), static_cast<double>(Jump * 100), JumpAt.c_str());
	Expect(Slide < 0.15f, "planted feet stay put"); Expect(Jump < 0.12f, "no limb jumps when starting, stopping or readying");
	Animator A; A.bFootwork = true; Motion M; float Relaxed = 0;
	for (int i = 0; i < 120; ++i) Relaxed = A.Step(Dt, M).Carry;
	M.Guard = 1; BodyPose P{}; for (int i = 0; i < 120; ++i) P = A.Step(Dt, M);
	Expect(Relaxed > 0.99f && P.Carry < 0.01f && P.Two > 0.99f && P.Foot[0].Z - P.Foot[1].Z > 0.4f, "he readies his weapon and stance for an enemy");
	{
		RigMemory Mem; RigPose R; SolveRig(WarriorRig, P, R, &Mem, Dt);
		const Vec Point = R.WeaponTurn * Vec(0, 0, 1);
		Expect(std::fabs(R.WeaponAt.X) < 0.03f && std::fabs(Point.X) < 0.03f && Point.Z > 0.5f && Point.Y > 0.3f, "on guard the sword is straight out in front of him");
		A.Strike("sweep"); float Low = 9, High = 0;
		for (int i = 0; i < 120; ++i) { const BodyPose& Q = A.Step(Dt, M); SolveRig(WarriorRig, Q, R, &Mem, Dt); const Vec Ahead = R.WeaponTurn * Vec(0, 0, 1); if (A.Phase() == 2 || (A.Phase() == 1 && Ahead.Z > 0.5f)) for (float K : {0.f, 1.3f}) { const float Y = (R.WeaponAt + R.WeaponTurn * Vec(0, 0, K)).Y; Low = std::min(Low, Y); High = std::max(High, Y); } }
		Expect(Low > 0.88f && High < 1.15f, "the sweep is level at the waist");
	}
	{
		float Straightest = 180; std::string Which;
		for (const char* Name : {"", "cleave", "recleave", "overhead", "sweep", "thrust"}) for (float Speed : {0.f, 1.6f, 7.f, -4.f}) for (int Guard : {0, 1})
		{
			Animator W; W.bFootwork = true; Motion N; N.Guard = static_cast<float>(Guard); N.Forward = Speed; N.Speed = std::fabs(Speed); RigMemory Mem; RigPose R;
			for (int i = 0; i < 240; ++i)
			{
				if (i == 60 && *Name) W.Strike(Name);
				const BodyPose& Q = W.Step(Dt, N); SolveRig(WarriorRig, Q, R, &Mem, Dt);
				if (i > 30) for (int T : {BThighL, BThighR}) { const Vec U = R.At[T + 1] - R.At[T], L = R.At[T + 2] - R.At[T + 1]; const float Bent = std::acos(std::min(1.f, Dot(U, L) / Length(U) / Length(L))) * 57.2958f; if (Bent < Straightest) { Straightest = Bent; Which = std::string(Name) + " speed " + std::to_string(static_cast<int>(Speed)); } }
			}
		}
		std::printf("knees: straightest is %.0f degrees bent (%s)\n", static_cast<double>(Straightest), Which.c_str());
		Expect(Straightest > 22.f, "knees never lock");
	}
	Battle B; B.Reset(0, 0, 0); B.AddWarden(20, 0, 3.14f); B.Select(1);
	Expect(B.Units[0].Target == 1 && !B.Units[0].bAuto && !B.InCombat(), "selecting is not attacking"); B.Select(-1); Expect(B.Units[0].Target == -1, "a target can be let go");
	B.AddWarden(8, 1, 3.14f); B.AddWarden(-5, 0, 0); B.AddWarden(90, 0, 0); // ahead, behind and out of sight
	std::string Order; for (int i = 0; i < 6; ++i) { B.SelectNext(0); Order += std::to_string(B.Units[0].Target); }
	Expect(Order == "213213", ("Tab goes round every enemy in reach, nearest to the view first: " + Order).c_str()); Expect(!B.InCombat() && !B.Units[0].bAuto, "Tab does not attack");
	B.Units[1].bAlive = B.Units[3].bAlive = false; B.SelectNext(0); B.SelectNext(0); Expect(B.Units[0].Target == 2, "Tab stays on the only enemy left");
}

/** Walking and running have the shape of a person's: straight-ish leg under the body, heel up behind, knee through, leg reaching out to land. Nothing depends on an even frame rate. */
static void Gait()
{
	const auto Degrees = [](const Vec& A, const Vec& B) { return std::acos(std::max(-1.f, std::min(1.f, Dot(A, B) / (Length(A) * Length(B))))) * 57.3f; };
	for (const RigBind* Bind : {&WarriorRig, &PaladinRig})
		for (float Speed : {1.6f, 3.f, 5.f, 7.f})
			for (int Guard : {0, 1})
			{
				Animator A; A.bFootwork = true; A.Style = Bind == &WarriorRig ? EStyle::Two : EStyle::One; Motion M; M.Guard = static_cast<float>(Guard); M.Speed = M.Forward = Speed;
				Rng Uneven; RigPose R, Prev; float Time = 0, Under = 0, Most = 0, High = 0, Behind = 0, Ankle = 0, Up = 0, Low = 9, Jerk = 0, Air = 0; int Lands = 0, Unders = 0; bool bDown = false; Vec Was;
				for (int i = 0; i < 1200; ++i)
				{
					const float Dt = 0.004f + 0.02f * Uneven.Next(); // 40 to 250 frames a second, all jumbled up
					const BodyPose& P = A.Step(Dt, M); SolveRig(*Bind, P, R);
					if (i < 200) { Prev = R; bDown = P.Foot[0].bDown; continue; }
					const Vec Thigh = R.At[BShinL] - R.At[BThighL], Shin = R.At[BFootL] - R.At[BShinL], Foot = R.Turn[BFootL] * Vec(0, 0, 1);
					const float Knee = Degrees(Thigh, Shin);
					Time += Dt;
					if (P.Foot[0].bDown && !bDown) ++Lands;
					bDown = P.Foot[0].bDown;
					if (bDown && std::fabs(P.Foot[0].Z - 0.1f) < 0.12f) { Under += Knee; ++Unders; }
					Most = std::max(Most, Knee); High = std::max(High, std::atan2(Thigh.Z, -Thigh.Y) * 57.3f); Behind = std::min(Behind, std::atan2(Thigh.Z, -Thigh.Y) * 57.3f);
					Ankle = std::max(Ankle, std::fabs(Degrees(Shin, Foot) - 90.f));
					Up = std::max(Up, R.At[BHips].Y); Low = std::min(Low, R.At[BHips].Y);
					if (!P.Foot[0].bDown && !P.Foot[1].bDown) Air += Dt;
					// How fast the foot moves over the body, in metres a second.
					Jerk = std::max(Jerk, Length((R.At[BFootL] - R.At[BHips]) - (Prev.At[BFootL] - Prev.At[BHips])) / Dt);
					Prev = R;
				}
				const float Steps = static_cast<float>(Lands) / Time; Under /= static_cast<float>(std::max(1, Unders));
				const std::string At = std::string(Bind == &WarriorRig ? "warrior" : "paladin") + " at " + std::to_string(Speed).substr(0, 3) + (Guard ? " ready" : " relaxed");
				if (!Guard) std::printf("gait: %s: knee %.0f under him and %.0f at most, thigh %.0f to %.0f, ankle %.0f, hips move %.1f cm, %.2f strides a second, foot up to %.0f m/s, off the ground %.0f%%\n", At.c_str(), static_cast<double>(Under), static_cast<double>(Most), static_cast<double>(Behind), static_cast<double>(High), static_cast<double>(Ankle), static_cast<double>((Up - Low) * 100), static_cast<double>(Steps), static_cast<double>(Jerk), static_cast<double>(Air / Time * 100));
				Expect(Under < (Speed < 2.f && !Guard ? 42.f : 62.f), ("the leg he stands on is not crouched: " + At).c_str());
				Expect(Most > 55.f && Most < 132.f && High < 72.f && Behind < -8.f, ("the leg swings behind him and through: " + At).c_str());
				Expect(Ankle < 50.f, ("ankles do not fold: " + At).c_str()); Expect(Up - Low < 0.075f, ("hips stay steady: " + At).c_str());
				Expect(Speed > 2.f || Air < 0.005f * Time, ("one foot is always down in a walk: " + At).c_str()); Expect(Steps > 0.85f && Steps < 1.35f, ("no stuttering steps: " + At).c_str()); Expect(Jerk < Speed * 1.9f + 3.f, ("feet do not snap: " + At).c_str());
			}
}

/** Every body through every kind of blow: no wrist, elbow, knee or ankle bends past what it can, and none of them turns over between one frame and the next. */
static void Joints()
{
	const auto Between = [](const Vec& A, const Vec& B) { return std::acos(std::max(-1.f, std::min(1.f, Dot(A, B) / (Length(A) * Length(B))))) * 57.2958f; };
	const auto Turned = [](const Quat& A, const Quat& B) { const Quat Q = A.Inverse() * B; return 2.f * std::acos(std::min(1.f, std::fabs(Q.W))) * 57.2958f; };
	struct One { const char* Name; EStyle Style; };
	float Wrist = 0, Fold = 0, Knee = 0, Ankle = 0, Wrung = 0, Spin[3] = {0, 0, 0}; std::string At[8];
	for (const One& W : {One{"Warrior", EStyle::Two}, One{"Malreth", EStyle::Two}, One{"Housemaid", EStyle::Two}, One{"Mage", EStyle::One}, One{"Guard", EStyle::One}, One{"Chaplain", EStyle::One}, One{"Warden", EStyle::Brute}, One{"Hookwarden", EStyle::Brute}})
		for (const char* Blow : {"", "slash", "backhand", "chop", "thrust", "cleave", "recleave", "overhead", "sweep", "rise", "whirl", "kick", "lift", "haul", "slam", "swat", "stomp"})
			for (float Speed : {0.f, 6.f})
			{
				const std::string Name = Blow; const bool bBig = Name == "haul" || Name == "slam" || Name == "swat" || Name == "stomp";
				if ((W.Style == EStyle::Brute) != bBig && !Name.empty() && Name != "lift") continue;
				if (W.Style == EStyle::One && (Name == "cleave" || Name == "recleave" || Name == "sweep" || Name == "rise" || Name == "whirl")) continue;
				const RigBind& Bind = *RigNamed(W.Name);
				Animator A; A.Style = W.Style; A.bFootwork = true; Motion M; M.Guard = 1; RigMemory Mem; RigPose R, Prev;
				for (int i = 0; i < 400; ++i)
				{
					M.Speed = M.Forward = i < 300 ? Speed : 0.f;
					if (i == 120 && !Name.empty()) A.Strike(Name);
					SolveRig(Bind, A.Step(1.f / 120, M), R, &Mem, 1.f / 120);
					const auto Most = [&](float& Worst, float V, int Which) { if (!(V <= Worst)) { Worst = V; At[Which] = std::string(W.Name) + " " + Name + " speed " + std::to_string(static_cast<int>(Speed)) + " at " + std::to_string(i); } };
					if (i > 20) for (int S = 0; S < 2; ++S)
					{
						const int Arm = S ? BArmR : BArmL, Leg = S ? BThighR : BThighL;
						const Vec Upper = R.At[Arm + 1] - R.At[Arm], Fore = R.At[Arm + 2] - R.At[Arm + 1], Thigh = R.At[Leg + 1] - R.At[Leg], Shin = R.At[Leg + 2] - R.At[Leg + 1];
						Most(Wrist, Between(Fore, R.Turn[Arm + 2] * Bind.Along[S]), 0); Most(Fold, Between(Upper, Fore), 1);
						// The shin never swings out in front of the thigh's own line, which is a knee bent the wrong way.
						const Vec Across = R.Turn[BHips] * Vec(1, 0, 0), Ahead(Thigh.Y * Across.Z - Thigh.Z * Across.Y, Thigh.Z * Across.X - Thigh.X * Across.Z, Thigh.X * Across.Y - Thigh.Y * Across.X);
						Most(Knee, Dot(Shin, Ahead) / (Length(Shin) * Length(Ahead)), 2);
						// Cloth and skin are fastened to hips, thigh, shin and foot alike, so none may be turned far round the leg from the next.
						Most(Wrung, std::max(Wound(Bind, R, BHips, Leg, Leg), Wound(Bind, R, Leg + 1, Leg + 2, Leg + 1)), 7);
						Most(Ankle, std::fabs(Between(Shin, R.Turn[Leg + 2] * Vec(0, 0, 1)) - 90.f), 3);
						Most(Spin[0], Turned(Prev.Turn[Arm + 1].Inverse() * Prev.Turn[Arm + 2], R.Turn[Arm + 1].Inverse() * R.Turn[Arm + 2]), 4);
						Most(Spin[1], Turned(Prev.Turn[BChest].Inverse() * Prev.Turn[Arm], R.Turn[BChest].Inverse() * R.Turn[Arm]), 5);
						Most(Spin[2], Turned(Prev.Turn[Leg].Inverse() * Prev.Turn[Leg + 1], R.Turn[Leg].Inverse() * R.Turn[Leg + 1]), 6);
					}
					Prev = R;
				}
			}
	std::printf("joints: wrists bend %.0f (%s), elbows fold %.0f, knees %.2f the wrong way (%s), ankles %.0f (%s); in 1/120 s wrists turn %.0f (%s), shoulders %.0f (%s), knees %.0f (%s)\n", static_cast<double>(Wrist), At[0].c_str(), static_cast<double>(Fold), static_cast<double>(Knee), At[2].c_str(), static_cast<double>(Ankle), At[3].c_str(), static_cast<double>(Spin[0]), At[4].c_str(), static_cast<double>(Spin[1]), At[5].c_str(), static_cast<double>(Spin[2]), At[6].c_str());
	std::printf("joints: legs are wrung round by %.0f at most (%s)\n", static_cast<double>(Wrung), At[7].c_str()); Expect(Wrung < 80.f, "no leg is wrung round");
	Expect(Wrist < 66.f && Fold < 146.f, "no arm bends further than an arm can"); Expect(Knee < 0.02f, "no knee bends backwards"); Expect(Ankle < 80.f, "no ankle folds");
	Expect(Spin[0] < 36.f && Spin[1] < 48.f && Spin[2] < 40.f, "no joint turns over between two frames");
}
/** An archer's hands stay on her bow and string, she draws to the jaw, and nothing jumps on the way. */
static void Archery()
{
	for (float Speed : {0.f, 1.6f, 7.f})
	{
		Animator A; A.bFootwork = A.bArcher = A.bBlunt = true; A.Style = EStyle::One;
		Motion M; M.Speed = M.Forward = Speed;
		RigPose R, Prev; float Off = 0, Fast = 0, Slack = 0, Full = 0, Bend = 0;
		for (int i = 0; i < 1800; ++i)
		{
			M.Guard = i > 600 && i < 1200 ? 1.f : 0.f;
			const BodyPose& P = A.Step(1.f / 120, M); SolveRig(RangerRig, P, R);
			const Vec Arrow = R.WeaponTurn * Vec(0, 0, 1), Limb = R.ShieldTurn * Vec(0, 1, 0);
			const float Draw = Length(R.ShieldAt - R.WeaponAt);
			if (i > 300)
			{
				Off = std::max(Off, Length(R.ShieldAt + Limb * 0.052f - R.WeaponAt - Arrow * Dot(R.ShieldAt + Limb * 0.052f - R.WeaponAt, Arrow)));
				for (int B : {BHandL, BHandR, BForearmL, BForearmR, BHead}) Fast = std::max(Fast, Length((R.At[B] - R.At[BChest]) - (Prev.At[B] - Prev.At[BChest])) * 120);
				Bend = std::max(Bend, std::fabs(Dot(Arrow, Limb)));
			}
			if (i == 600) Slack = Draw;
			if (i == 1190) Full = Draw;
			Prev = R;
		}
		std::printf("archery at %.0f: string %.0f cm from the bow, drawn to %.0f, arrow %.1f cm off its rest, arms up to %.1f m/s\n", static_cast<double>(Speed), static_cast<double>(Slack * 100), static_cast<double>(Full * 100), static_cast<double>(Off * 100), static_cast<double>(Fast));
		Expect(Slack > 0.12f && Slack < 0.2f && Full > 0.5f && Full < 0.7f, "the bow draws from slack to the jaw"); Expect(Off < 0.03f, "the arrow stays on her hand"); Expect(Fast < 3.5f, "nothing jumps as she draws"); Expect(Bend < 0.25f, "the bow stands across the arrow");
	}
}

/** A jump: he gathers, stretches, tucks, reaches for the floor and takes the weight, with nothing snapping and no foot through the floor. */
/** The warden: his cleaver stays in his hand and clear of his own body and the floor, his feet stay put, and nothing snaps. */
static void Brutes()
{
	// Shortest distance from a point to a line between two joints.
	const auto Gap = [](const Vec& P, const Vec& A, const Vec& B) { const Vec D = B - A; const float K = std::max(0.f, std::min(1.f, Dot(P - A, D) / Dot(D, D))); return Length(P - A - D * K); };
	for (const char* Blow : {"", "haul", "slam", "swat", "club", "held haul", "held slam"})
		for (float Speed : {0.f, 2.f, 5.f})
		{
			Animator A; A.bFootwork = true; A.Style = EStyle::Brute; A.Scale = 1.25f; Motion M; M.Speed = M.Forward = Speed; M.Guard = 1;
			RigMemory Mem; RigPose R, Prev; float Loose = 0, Off = 0, Low = 9, Leg = 9, Trunk = 9, Fast = 0, Slip = 0, Sole = 9; int LegAt = 0, TrunkAt = 0, FastAt = 0, FastBone = 0, LowAt = 0; const std::string Name = Blow; const bool bHeld = Name.find("held") == 0; bool bWasDown[2] = {false, false}; float Drag[2] = {0, 0};
			for (int i = 0; i < 900; ++i)
			{
				const float Dt = 1.f / 240;
				if (i == 300 && !Name.empty()) { if (bHeld) A.WindUp(Name.substr(5), 1.8f); else A.Strike(Name); }
				if (i == 730 && bHeld) A.Strike();
				const BodyPose& P = A.Step(Dt, M); SolveRig(WardenRig, P, R, &Mem, Dt);
				if (i > 200)
				{
					Loose = std::max(Loose, Length(R.At[BHandR] + R.Turn[BHandR] * WardenRig.Grip[1] - R.WeaponAt));
					if (P.Two > 0.98f) Off = std::max(Off, Length(R.At[BHandL] + R.Turn[BHandL] * WardenRig.Grip[0] - R.WeaponAt - R.WeaponTurn * Vec(0, 0, -0.19f)));
					for (int H = 0; H < 5; ++H) for (int K = 0; K < 8; ++K)
					{
						const Vec Q = R.WeaponAt + R.WeaponTurn * Vec(0, 0.05f - 0.105f * static_cast<float>(H), 0.24f + 0.14f * static_cast<float>(K));
						if (Q.Y < Low) { Low = Q.Y; LowAt = i; }
						for (int S = 0; S < 2; ++S) { const int T = S ? BThighR : BThighL; const float D = std::min(Gap(Q, R.At[T], R.At[T + 1]), Gap(Q, R.At[T + 1], R.At[T + 2])); if (D < Leg) { Leg = D; LegAt = i; } }
						const float D = Gap(Q, R.At[BHips], R.At[BHead]); if (D < Trunk) { Trunk = D; TrunkAt = i; }
					}
					for (int B = 0; B < BoneCount; ++B) { const float V = Length((R.At[B] - R.At[BHips]) - (Prev.At[B] - Prev.At[BHips])) / Dt; if (V > Fast) { Fast = V; FastAt = i; FastBone = B; } }
					for (int S = 0; S < 2; ++S)
					{
						const int B = S ? BToeR : BToeL;
						Drag[S] = P.Foot[S].bDown && bWasDown[S] ? Drag[S] + R.At[B].Z - Prev.At[B].Z + Speed / 1.25f * Dt : 0.f; Slip = std::max(Slip, std::fabs(Drag[S]));
						bWasDown[S] = P.Foot[S].bDown; Sole = std::min(Sole, R.At[B].Y);
					}
				}
				Prev = R;
			}
			const std::string At = "warden " + (Name.empty() ? "on guard" : Name) + " at " + std::to_string(static_cast<int>(Speed));
			std::printf("%s: grip %.1f cm, left %.1f, blade %.0f cm off the floor (%d), %.0f from his legs (%d), %.0f from his middle (%d), %s at up to %.0f m/s (%d), feet slip %.1f cm\n", At.c_str(), static_cast<double>(Loose * 100), static_cast<double>(Off * 100), static_cast<double>(Low * 100), LowAt, static_cast<double>(Leg * 100), LegAt, static_cast<double>(Trunk * 100), TrunkAt, BoneNames[FastBone], static_cast<double>(Fast), FastAt, static_cast<double>(Slip * 100));
			Expect(Loose < 0.005f && Off < 0.03f, ("his hands stay on the handle: " + At).c_str()); Expect(Low > 0.02f, ("the cleaver clears the floor: " + At).c_str()); Expect(Leg > 0.12f, ("the cleaver clears his legs: " + At).c_str()); Expect(Trunk > 0.3f, ("the cleaver clears his body: " + At).c_str());
			Expect(Fast < (Name.empty() ? 9.f : 26.f), ("nothing snaps: " + At).c_str()); Expect(Slip < 0.03f && Sole > 0.03f, ("his feet stay put: " + At).c_str());
		}
}

/** The castle guard: a sword, which unlike a hammer can thrust, and a round shield. */
static void Swordsman()
{
	const auto Gap = [](const Vec& P, const Vec& A, const Vec& B) { const Vec D = B - A; const float K = std::max(0.f, std::min(1.f, Dot(P - A, D) / Dot(D, D))); return Length(P - A - D * K); };
	for (const char* Blow : {"", "slash", "backhand", "chop", "thrust", "rise", "bash", "held bash"})
		for (float Speed : {0.f, 4.f, 7.f})
		{
			Animator A; A.bFootwork = true; A.Style = EStyle::One; Motion M; M.Speed = M.Forward = Speed; M.Guard = 1; const std::string Name = Blow; const bool bHeld = Name.find("held") == 0;
			RigPose R, Prev; float Loose = 0, Low = 9, Leg = 9, Trunk = 9, Fast = 0, Wall = 9, Out = -9; int LegAt = 0, TrunkAt = 0, FastAt = 0, Through = 0, ThroughAt = 0; int FastBone = 0;
			for (int i = 0; i < 900; ++i)
			{
				const float Dt = 1.f / 240;
				if (i >= 300 && !Name.empty()) { if (i == 300) { if (bHeld) A.WindUp(Name.substr(5), 1.f); else A.Strike(Name); } if (i == 540 && bHeld) A.Strike(); }
				SolveRig(GuardRig, A.Step(Dt, M), R);
				if (i > 200)
				{
					Loose = std::max(Loose, std::max(Length(R.At[BHandR] + R.Turn[BHandR] * GuardRig.Grip[1] - R.WeaponAt), Length(R.At[BHandL] + R.Turn[BHandL] * GuardRig.Grip[0] - R.ShieldAt)));
					Out = std::max(Out, R.ShieldAt.Z - R.At[BHips].Z);
					for (int K = 0; K < 14; ++K)
					{
						const Vec Q = R.WeaponAt + R.WeaponTurn * Vec(0, 0, 0.15f + 0.05f * static_cast<float>(K));
						Low = std::min(Low, Q.Y);
						for (int L = 0; L < 2; ++L) { const int T = L ? BThighR : BThighL; const float D = std::min(Gap(Q, R.At[T], R.At[T + 1]), Gap(Q, R.At[T + 1], R.At[T + 2])); if (D < Leg) { Leg = D; LegAt = i; } }
						const float D = Gap(Q, R.At[BHips], R.At[BHead]); if (D < Trunk) { Trunk = D; TrunkAt = i; }
					}
					const Quat In = R.ShieldTurn.Inverse(); const Vec P = In * (R.WeaponAt + R.WeaponTurn * Vec(0, 0, 0.8f) - R.ShieldAt), Q = In * (R.WeaponAt - R.WeaponTurn * Vec(0, 0, 0.14f) - R.ShieldAt);
					if ((P.Z - 0.1f) * (Q.Z - 0.1f) < 0) { const Vec Cut = Q + (P - Q) * ((0.1f - Q.Z) / (P.Z - Q.Z)); const float D = std::hypot(Cut.X, Cut.Y); Wall = std::min(Wall, D); if (D < 0.3f) { ++Through; ThroughAt = i; } }
					for (int B = 0; B < BoneCount; ++B) { const float V = Length((R.At[B] - R.At[BHips]) - (Prev.At[B] - Prev.At[BHips])) / Dt; if (V > Fast) { Fast = V; FastAt = i; FastBone = B; } }
				}
				Prev = R;
			}
			const std::string At = "guard " + (Name.empty() ? "on guard" : Name) + " at " + std::to_string(static_cast<int>(Speed));
			std::printf("%s: grip %.1f cm, sword %.0f cm off the floor, %.0f from his legs (%d), %.0f from his middle (%d), through his shield for %d (%d), %s at up to %.0f m/s (%d), shield %.0f out\n", At.c_str(), static_cast<double>(Loose * 100), static_cast<double>(Low * 100), static_cast<double>(Leg * 100), LegAt, static_cast<double>(Trunk * 100), TrunkAt, Through, ThroughAt, BoneNames[FastBone], static_cast<double>(Fast), FastAt, static_cast<double>(Out * 100));
			Expect(Loose < 0.02f, ("he keeps hold: " + At).c_str()); Expect(Low > 0.05f, ("the sword clears the floor: " + At).c_str()); Expect(Leg > 0.1f, ("the sword clears his legs: " + At).c_str()); Expect(Trunk > 0.2f, ("the sword clears his body: " + At).c_str()); Expect(Through == 0, ("the sword misses his own shield: " + At).c_str());
			Expect(Fast < (Name.empty() ? 9.f : 26.f), ("nothing snaps: " + At).c_str());
		}
}

static void Jumping()
{
	const float Dt = 1.f / 120;
	float Snap = 0, Sunk = 0, StepDip = 0; std::string SnapAt, SunkAt;
	for (const RigBind* Bind : {&WarriorRig, &PaladinRig})
		for (float Speed : {0.f, 1.6f, 3.f, 7.f, -4.f})
			for (int Guard : {0, 1})
				for (const char* Blow : {"", "slash", "overhead"})
					for (int Start = 0; Start < (Blow[0] ? 2 : 5); ++Start)
						for (float Up : {5.2f, 0.f}) // a jump, or a step off a low edge
						{
							if (Blow[0] && Up <= 0.f) continue;
							Animator A; A.bFootwork = true; A.Style = Bind == &WarriorRig ? EStyle::Two : EStyle::One;
							Motion M; M.Guard = static_cast<float>(Guard); M.Forward = Speed; M.Speed = std::fabs(Speed);
							for (int i = 0; i < 200 + Start * 21; ++i) A.Step(Dt, M);
							RigPose R, Prev; float H = 0, V = 0, Stand = 0, Gathered = 0, Straight = 9, Tucked = 0, Landing = 9, Taken = 0, After = 0; bool bUp = false, bDone = false; int LandedAt = 0;
							const std::string At = std::string(Bind == &WarriorRig ? "warrior" : "paladin") + " at " + std::to_string(Speed).substr(0, 4) + (Guard ? " ready " : " relaxed ") + Blow;
							const int Leave = Up > 0.f ? 12 : 1;
							for (int i = 0; i < 260; ++i)
							{
								M.Crouch = i > 0 && i < Leave && Up > 0.f ? 1.f : 0.f;
								if (i == Leave) { bUp = true; V = Up; if (Up <= 0.f) H = 0.04f; }
								if (bUp) { V -= 14.7f * Dt; H += V * Dt; if (H <= 0.f && V < 0.f) { H = 0; bUp = false; bDone = true; LandedAt = i; } }
								M.Air = bUp ? 1.f : 0.f; M.Rise = V; M.Height = H;
								if (Blow[0] && i == 40) A.Strike(Blow);
								const BodyPose& P = A.Step(Dt, M); SolveRig(*Bind, P, R);
								if (i == 0) Stand = P.HipDrop;
								const float Fold = (Length(R.At[BHips] - R.At[BFootL]) + Length(R.At[BHips] - R.At[BFootR])) * 0.5f;
								if (i < Leave) Gathered = std::max(Gathered, P.HipDrop - Stand);
								else if (bUp) { if (V > 3.f) Straight = std::min(Straight, -Fold); else if (std::fabs(V) < 1.f) Tucked = std::max(Tucked, -Fold + 2.f); else if (V < 0.f) Landing = Fold; }
								else if (bDone && i < LandedAt + 40) Taken = std::max(Taken, P.HipDrop - Stand);
								if (i == 259) After = std::fabs(P.HipDrop - Stand);
								if (i && !Blow[0]) for (int B = 0; B < BoneCount; ++B) { const float J = Length(R.At[B] - Prev.At[B]); if (!(J <= Snap)) { Snap = J; SnapAt = At + " bone " + std::to_string(B) + " step " + std::to_string(i); } }
								for (int F = 0; F < 2; ++F) { const float Deep = -(P.Foot[F].Y + H); if (!(Deep <= Sunk)) { Sunk = Deep; SunkAt = At; } }
								for (int B = 0; B < BoneCount; ++B) if (!(Length(R.At[B]) < 4.f)) { Expect(false, ("every bone stays on him: " + At).c_str()); break; }
								Prev = R;
							}
							if (Up <= 0.f) { if (Speed == 0.f && !Blow[0]) StepDip = std::max(StepDip, Taken); continue; }
							if (Speed == 0.f && !Blow[0])
							{
								Expect(Gathered > 0.06f, ("he bends his knees before a jump: " + At).c_str());
								Expect(-Straight > 0.8f && 2.f - Tucked < -Straight - 0.12f, ("legs stretch, then tuck: " + At).c_str());
								Expect(Landing > 0.78f, ("legs reach for the floor: " + At).c_str());
								Expect(Taken > 0.08f && After < 0.05f, ("he takes the landing in his knees and stands up again: " + At).c_str());
							}
						}
	std::printf("jump: quickest joint %.1f cm in 1/120 s (%s), feet %.1f cm under the floor (%s), a small step dips him %.1f cm\n", static_cast<double>(Snap * 100), SnapAt.c_str(), static_cast<double>(Sunk * 100), SunkAt.c_str(), static_cast<double>(StepDip * 100));
	Expect(Snap < 0.12f, "nothing snaps in a jump"); Expect(Sunk < 0.03f, "feet stay above the floor in a jump"); Expect(StepDip < 0.05f, "a small step is not a landing");
}

/** The paladin holds himself more stiffly than the warrior: upright, feet together and still. */
static void Bearing()
{
	for (int Guard : {0, 1})
	{
		float Lean[2] = {0, 0}, Wide[2] = {0, 0}, Sway[2] = {0, 0}, Tall[2] = {0, 0};
		for (int Who : {0, 1})
		{
			Animator A; A.bFootwork = true; A.Style = Who ? EStyle::One : EStyle::Two; Motion M; M.Guard = static_cast<float>(Guard);
			float Left = 9, Right = -9; const int Count = 3000;
			for (int i = 0; i < 600 + Count; ++i)
			{
				const BodyPose& P = A.Step(1.f / 120, M); if (i < 600) continue;
				Lean[Who] += P.TorsoX / Count; Tall[Who] -= P.HipDrop / Count; Wide[Who] = std::hypot(P.Foot[0].X - P.Foot[1].X, P.Foot[0].Z - P.Foot[1].Z);
				Left = std::min(Left, P.HipX); Right = std::max(Right, P.HipX);
			}
			Sway[Who] = Right - Left;
		}
		Expect(Lean[1] < Lean[0] - 0.05f && Wide[1] < Wide[0] - 0.04f && Tall[1] > Tall[0] && Sway[1] < Sway[0] * 0.6f, Guard ? "the paladin is the sterner on guard" : "the paladin is the sterner at rest");
	}
}

/** The left arm: elbow tucked in and low, and the hand on the end of the forearm the right way round. */
static void LeftArm()
{
	float Out = 0, High = -9, Free = -9, Wrist = 0, Roll = 0; std::string OutAt, HighAt;
	for (const RigBind* Bind : {&WarriorRig, &PaladinRig})
		for (float Speed : {0.f, 1.6f, 4.f, 7.f, -4.f})
			for (int Guard : {0, 1})
			{
				Animator A; A.bFootwork = true; A.Style = Bind == &WarriorRig ? EStyle::Two : EStyle::One; Motion M; M.Guard = static_cast<float>(Guard); M.Forward = Speed; M.Speed = std::fabs(Speed); RigPose R;
				for (int i = 0; i < 360; ++i)
				{
					SolveRig(*Bind, A.Step(1.f / 120, M), R);
					if (i < 180) continue;
					const Vec Elbow = R.Turn[BChest].Inverse() * (R.At[BForearmL] - R.At[BArmL]), Upper = R.At[BForearmL] - R.At[BArmL], Fore = R.At[BHandL] - R.At[BForearmL];
					const std::string At = std::string(Bind == &WarriorRig ? "warrior" : "paladin") + " speed " + std::to_string(static_cast<int>(Speed)) + (Guard ? " ready" : " relaxed");
					if (Elbow.X > Out) { Out = Elbow.X; OutAt = At; }
					if (!Guard) Free = std::max(Free, Elbow.Y);
					if (Elbow.Y > High) { High = Elbow.Y; HighAt = At; }
					Wrist = std::max(Wrist, 114.6f * std::acos(std::min(1.f, std::fabs((R.Turn[BForearmL].Inverse() * R.Turn[BHandL]).W))));
					// The models' elbows point straight back at rest, so that side of the upper arm has to be the outside of the bend.
					const Vec Along = Upper * (1.f / Length(Upper)), Rest = R.Turn[BArmL] * Vec(0, 0, -1), Turned = Along - Fore * (1.f / Length(Fore)), Back = Rest - Along * Dot(Rest, Along), Bent = Turned - Along * Dot(Turned, Along);
					if (Length(Bent) > 0.3f) Roll = std::max(Roll, 57.3f * std::acos(std::max(-1.f, std::min(1.f, Dot(Back, Bent) / (Length(Back) * Length(Bent))))));
				}
			}
	std::printf("left arm: elbow at most %.0f cm out (%s) and %.0f cm below the shoulder (%s), wrist turned %.0f, elbow %.0f off its bend\n", static_cast<double>(Out * 100), OutAt.c_str(), static_cast<double>(-High * 100), HighAt.c_str(), static_cast<double>(Wrist), static_cast<double>(Roll));
	Expect(Out < 0.12f && High < -0.06f && Free < -0.12f, "the left elbow stays tucked in"); Expect(Wrist < 40.f && Roll < 40.f, "the left hand is on the right way round");
}

static void Body()
{
	const float Dt = 1.f / 120; float Slip = 0, Sunk = 0, Jump = 0, Inside = 0, Through = 0; std::string ThroughAt, SlipAt, SunkAt, JumpAt, InsideAt;
	for (const char* Name : {"", "slash", "backhand", "chop", "thrust", "rise", "cleave", "recleave", "overhead", "sweep", "kick", "whirl"})
		for (float Speed : {0.f, 3.f, 7.f, -4.f})
		{
			Animator A; A.Style = EStyle::Two; A.bFootwork = true; Motion M; M.Guard = 1; M.Speed = std::fabs(Speed); M.Forward = Speed;
			RigPose Prev, R; bool bFirst = true;
			for (int i = 0; i < 360; ++i)
			{
				if (i == 60 && *Name) A.Strike(Name);
				if (i == 200) A.Strike();
				const BodyPose& P = A.Step(Dt, M);
				const bool bBoth = P.Two > 0.999f;
				SolveRig(WarriorRig, P, R);
				const std::string At = std::string(Name) + " at " + std::to_string(i) + " speed " + std::to_string(static_cast<int>(Speed));
				const auto Worst = [&At](float V, float& Most, std::string& Where) { if (!(V <= Most)) { Most = V; Where = At; } };
				const Vec Haft = R.WeaponTurn * Vec(0, 0, 1), Left = R.At[BHandL] + R.Turn[BHandL] * WarriorRig.Grip[0] - R.WeaponAt;
				if (bBoth) Worst(Length(Left - Haft * Dot(Left, Haft)), Slip, SlipAt);
				Worst(std::max(-R.At[BToeL].Y, -R.At[BToeR].Y), Sunk, SunkAt);
				for (int H : {BHandL, BHandR}) { const Vec L = R.Turn[BChest].Inverse() * (R.At[H] + R.Turn[H] * WarriorRig.Grip[H == BHandR] - R.At[BChest]); if (L.Y < 0.05f) Worst(1.f - std::sqrt(L.X * L.X / 0.0576f + L.Z * L.Z / 0.04f), Inside, InsideAt); }
				if (bBoth) for (float K : {0.f, 0.25f, 0.5f, 0.75f, 1.f}) { const Vec L = R.Turn[BChest].Inverse() * (R.At[BForearmL] + (R.At[BHandL] - R.At[BForearmL]) * K - R.At[BChest]); if (L.Y < 0.05f) Worst(1.f - std::sqrt(L.X * L.X / 0.0484f + L.Z * L.Z / 0.0324f), Through, ThroughAt); }
				const bool bLetGo = A.LastMove() == "kick" || A.LastMove() == "whirl";
				if (!bFirst && !bLetGo) for (int B = 0; B < BoneCount; ++B) Worst(Length(R.At[B] - Prev.At[B]) - Length(R.WeaponAt - Prev.WeaponAt), Jump, JumpAt);
				Prev = R; bFirst = false;
			}
		}
	std::printf("body: hand slips %.1f cm (%s), feet sink %.1f cm (%s), fists inside body %.2f (%s), a limb outruns the weapon by %.1f cm (%s)\n", static_cast<double>(Slip * 100), SlipAt.c_str(), static_cast<double>(Sunk * 100), SunkAt.c_str(), static_cast<double>(Inside), InsideAt.c_str(), static_cast<double>(Jump * 100), JumpAt.c_str());
	std::printf("lower arm inside body %.2f (%s)\n", static_cast<double>(Through), ThroughAt.c_str());
	Expect(Through < 0.1f, "the lower arm stays out of the body"); Expect(Slip < 0.03f, "both hands stay on the handle"); Expect(Sunk < 0.03f, "feet stay above the floor"); Expect(Jump < 0.09f, "no limb jumps"); Expect(Inside < 0.25f, "fists stay outside the body");
}

static void Abilities()
{
	for (int i = 0; i < static_cast<int>(EAbility::Count); ++i) // damage, sound and sparks come from the rules, the sword from the animator: they must agree
	{
		const EAbility Id = static_cast<EAbility>(i); if (Id == EAbility::Charge || Id == EAbility::Reckoning) continue;
		const bool bHero = Id < EAbility::BarCount; const EStyle Style = bHero ? EStyle::Two : EStyle::One; const float Haste = bHero ? 1.f : 0.72f;
		Animator A; A.Style = Style; Motion M; A.StrikeAbility(GetAbility(Id).Id, GetAbility(Id).Wind, Haste); float T = 0; while (A.Phase() != 2 && T < 2) { A.Step(0.002f, M); T += 0.002f; }
		Expect(std::fabs(T - AbilityContact(Style, Id, Haste)) < 0.01f, GetAbility(Id).Name);
	}
	Battle B; B.FoeDamageScale = 0; B.Reset(0, 0, 0); B.AddWarden(2.4f, 0, 3.14f); Fighter &P = B.Units[0], &W = B.Units[1]; std::vector<float> Hits; std::vector<float> At; int Stops = 0;
	B.OnEvent = [&](const Event& E) { if (E.Type == EEvent::Hit && E.Source == 0 && E.Ability != EAbility::Count) { Hits.push_back(E.Amount / (E.bCrit ? 1.6f : 1.f)); At.push_back(B.Time); } if (E.Type == EEvent::Interrupt) ++Stops; };
	const auto Run = [&](float S) { for (int i = 0; i < static_cast<int>(S * 100); ++i) B.Step(0.01f); };
	P.Rage = 100; Expect(!B.Use(EAbility::Heroic) && Hits.empty(), "nothing lands on the key press"); Run(0.5f); Expect(Hits.size() == 1, "it lands with the sword");
	Run(3); P.Rage = 100; B.Use(EAbility::Mortal); Run(1.f); const float Ready = B.Time + P.Gcd; Expect(P.Gcd > 0 && !B.Press(EAbility::Heroic) && P.Queued == EAbility::Heroic, "an early press is kept"); Run(1.f);
	Expect(Hits.size() == 3 && std::fabs(At[2] - Ready - AbilityContact(EStyle::Two, EAbility::Heroic)) < 0.04f, "and used the moment it can be"); Expect(Hits.size() == 3 && Hits[2] > Hits[0] * 1.3f, "Mortal Strike opens the way for Heroic Strike");
	bool bKicked = false; for (int i = 0; i < 4000 && !bKicked; ++i) { B.Step(0.01f); if (W.Cast && !W.Cast->bCone && !P.Cooldown[static_cast<int>(EAbility::Pummel)]) { bKicked = !B.Use(EAbility::Pummel); Run(0.3f); } } Expect(bKicked && Stops == 1 && !W.Cast, "Pummel stops a Haymaker");
}

static void Sounds()
{
	const auto Energy = [](const std::vector<short>& S) { double E = 0; for (short V : S) E += static_cast<double>(V) * V; return E; };
	Rng R; double Light = 0, Heavy = 0, Last = 0;
	for (int i = 0; i < static_cast<int>(ESound::Count); ++i)
	{
		const std::vector<short> S = MakeSound(static_cast<ESound>(i), R); int Peak = 0, Tail = 0; for (size_t k = 0; k < S.size(); ++k) { Peak = std::max(Peak, std::abs(static_cast<int>(S[k]))); if (k + 200 > S.size()) Tail = std::max(Tail, std::abs(static_cast<int>(S[k]))); }
		Expect(Peak > 900 && Peak < 32000, "sound is audible and does not clip"); Expect(Tail < 500, "sound ends without a click"); Expect(S.size() < 2 * SoundRate, "sound is short");
		if (i == static_cast<int>(ESound::Hit)) Light = Energy(S); if (i == static_cast<int>(ESound::Crunch)) Heavy = Energy(S); if (i == static_cast<int>(ESound::Finisher)) Last = Energy(S);
	}
	Expect(Heavy > Light * 2 && Last > Heavy * 1.3, "bigger hits sound bigger");
}

/** A simple player: closes in, uses what is ready, and steps out of the cone if bDodge. */
static bool Fight(unsigned Seed, bool bDodge, float& Seconds, float& HealthLeft)
{
	Battle B; B.Random.State = Seed; B.Reset(0, 0, 0); B.AddWarden(15, 0, 3.14f);
	std::map<int, float> SwingAt; bool bContactOk = true; float DashX = 0, DashY = 0; bool bDash = false; int Casts = 0;
	B.OnEvent = [&](const Event& E) { if (E.Type == EEvent::Swing) SwingAt[E.Source] = B.Time; if (E.Type == EEvent::Dash) { bDash = true; DashX = E.X; DashY = E.Y; } if (E.Type == EEvent::CastStart) ++Casts; if (E.Type == EEvent::Hit && E.Amount <= 0) bContactOk = false; };
	const float Dt = 1.f / 60;
	while (B.Time < 240 && B.Units[0].bAlive && B.Units[1].bAlive)
	{
		Fighter &P = B.Units[0], &W = B.Units[1];
		for (int i = 0; i < static_cast<int>(EAbility::BarCount); ++i) B.Use(static_cast<EAbility>(i));
		if (bDash) { P.X = DashX; P.Y = DashY; bDash = false; }
		const float A = std::atan2(W.Y - P.Y, W.X - P.X), D = std::hypot(W.X - P.X, W.Y - P.Y); float VX = 0, VY = 0;
		if (bDodge && W.Cast && W.Cast->bCone && Battle::InCone(W, *W.Cast, P.X, P.Y)) { VX = std::cos(W.CastDir + 1.57f); VY = std::sin(W.CastDir + 1.57f); }
		else if (D > 2.6f && !(bDodge && W.Cast)) { VX = std::cos(A); VY = std::sin(A); }
		P.X += VX * P.Stats.Speed * Dt; P.Y += VY * P.Stats.Speed * Dt; W.X += W.WantX * W.Stats.Speed * Dt; W.Y += W.WantY * W.Stats.Speed * Dt;
		B.Step(Dt);
	}
	Expect(bContactOk, "hits do damage"); Expect(Casts > 0, "the warden uses its big attacks"); Seconds = B.Time; HealthLeft = B.Units[0].Health / B.Units[0].Stats.Health; return !B.Units[1].bAlive;
}

/** The same player with the paladin along. Pillar puts something solid in the way. */
struct PartyResult { bool bWon; float Seconds, Hero, Paladin, Held, Aside, TankCones, HeroCones, Taunts, Bashes; };
static PartyResult Party(unsigned Seed, bool bDodge, bool bWarrior, int Wardens = 1, int Guards = 0, int BossAt = -1, int Pack = 0)
{
	Battle B; B.Random.State = Seed; B.Reset(0, 0, 0); if (Wardens > 0) B.AddWarden(Guards ? 26.5f : 15, 0, 3.14f); for (int i = 0; i < Guards; ++i) B.AddGuard(13.5f, i % 2 ? -1.8f : 1.8f, 3.14f, 1); if (Wardens > 1) B.AddWarden(17, 3, 3.14f); if (BossAt >= 0) B.AddBoss(BossAt, 15, 0, 3.14f);
	float MidX = 0, MidY = 0; int Stood = 0;
	for (int i = 0; i < SpotCount(); ++i) if (Spot(i).Pack == Pack) { MidX += Spot(i).X; MidY += Spot(i).Y; ++Stood; }
	for (int i = 0; i < SpotCount(); ++i) if (Spot(i).Pack == Pack) B.AddMob(FindMob(Spot(i).Mob), 15 + Spot(i).X - MidX / static_cast<float>(Stood), Spot(i).Y - MidY / static_cast<float>(Stood), 3.14f, Pack);
	const size_t Pal = static_cast<size_t>(B.AddPaladin(-1, 2.7f, 0)); PartyResult R{}; float Fighting = 0, Apart = 0, DashX = 0, DashY = 0; bool bDash = false;
	B.OnEvent = [&](const Event& E)
	{
		if (E.Type == EEvent::Dash) { bDash = true; DashX = E.X; DashY = E.Y; }
		if (E.Type == EEvent::Hit && E.Cast && E.Cast->bCone) (E.Target == 0 ? R.HeroCones : R.TankCones) += 1;
		if (E.Type == EEvent::Ability && E.Ability == EAbility::Reckoning) R.Taunts += 1;
		if (E.Type == EEvent::Ability && E.Ability == EAbility::Dawn) R.Bashes += 1;
		if (E.Type == EEvent::Hit && !(E.Cast && E.Cast->Kind() == EShape::Mend)) Expect(B.Units[static_cast<size_t>(E.Source)].bAlly != B.Units[static_cast<size_t>(E.Target)].bAlly, "nobody hits his own side"); // a mending is a hit for less than nothing
	};
	const float Dt = 1.f / 60;
	while (B.Time < 240 && (B.Units[0].bAlive || B.Units[Pal].bAlive))
	{
		int Foe = -1; for (const Fighter& F : B.Units) if (!F.bAlly && F.bAlive && (Foe < 0 || (F.Style == EStyle::One && B.Units[static_cast<size_t>(Foe)].Style != EStyle::One))) Foe = F.Id; // the guards come first
		if (Foe < 0) { R.bWon = true; break; }
		Fighter &P = B.Units[0], &W = B.Units[static_cast<size_t>(Foe)];
		if (P.bAlive)
		{
			if (bWarrior) { B.Select(Foe); for (int i = 0; i < static_cast<int>(EAbility::BarCount); ++i) B.Use(static_cast<EAbility>(i)); }
			if (bDash) { P.X = DashX; P.Y = DashY; bDash = false; }
			const float A = std::atan2(W.Y - P.Y, W.X - P.X), D = std::hypot(W.X - P.X, W.Y - P.Y); float VX = 0, VY = 0;
			if (bDodge && W.Cast && W.Cast->bCone && Battle::InCone(W, *W.Cast, P.X, P.Y)) { VX = std::cos(W.CastDir + 1.57f); VY = std::sin(W.CastDir + 1.57f); }
			else if (bDodge && W.Cast && W.CastT > 0.35f && Battle::InDanger(W, P.X, P.Y)) // straight out of a ring or a spot
			{ const bool bSpot = W.Cast->Kind() == EShape::Spot; const float CX = bSpot ? W.SpotX : W.X, CY = bSpot ? W.SpotY : W.Y, Out = std::hypot(P.X - CX, P.Y - CY) > 0.2f ? std::atan2(P.Y - CY, P.X - CX) : A + 3.14f; VX = std::cos(Out); VY = std::sin(Out); }
			else if (D > (bWarrior ? 2.6f : 6.f) && !(bDodge && W.Cast)) { VX = std::cos(A); VY = std::sin(A); }
			P.X += VX * P.Stats.Speed * Dt; P.Y += VY * P.Stats.Speed * Dt; P.Dir = A;
		}
		for (Fighter& F : B.Units) if (!F.bPlayer) { F.X += F.WantX * F.Stats.Speed * Dt; F.Y += F.WantY * F.Stats.Speed * Dt; }
		B.Step(Dt);
		if (W.bEngaged && B.Time - W.EngagedAt > 3 && B.Units[Pal].bAlive) { Fighting += Dt; if (W.Target == static_cast<int>(Pal)) R.Held += Dt; if (std::fabs(WrapAngle(std::atan2(P.Y - W.Y, P.X - W.X) - W.Dir)) > 0.75f) Apart += Dt; }
	}
	R.Seconds = B.Time; R.Hero = B.Units[0].Health / B.Units[0].Stats.Health; R.Paladin = B.Units[Pal].Health / B.Units[Pal].Stats.Health; R.Held /= std::max(0.01f, Fighting); R.Aside = Apart / std::max(0.01f, Fighting);
	return R;
}
static void Bosses()
{
	int Reckless = 0;
	for (int Which = 0; Which < BossCount(); ++Which)
	{
		const int N = 60; int Wins = 0, Careless = 0; double Seconds = 0, Hero = 0, Pal = 0;
		for (int i = 0; i < N; ++i)
		{
			const PartyResult R = Party(static_cast<unsigned>(i) * 7919u + 1u, true, true, 0, 0, Which); Wins += R.bWon; Seconds += R.Seconds; Hero += R.Hero; Pal += R.Paladin;
			const bool bWon = Skirmish(static_cast<unsigned>(i) * 7919u + 1u, 0.f, 0, Which, HeroBuild(), 1).bWon; Careless += bWon; Reckless += bWon;
		}
		const BossDef& B = Boss(Which);
		std::printf("boss %s: careful %d of %d, %.0f s, hero %.0f%% paladin %.0f%% left; heeding nothing %d of %d\n", B.Title, Wins, N, Seconds / N, Hero / N * 100, Pal / N * 100, Careless, N);
		Expect(Wins > N * 9 / 10, "a careful party beats every boss");
	}
	Expect(Reckless < 60 * BossCount() * 2 / 5, "one who heeds nothing mostly dies to the masters");
}
static void Mobs()
{
	std::map<std::string, std::pair<int, float>> Worst; // by what the pack is made of: how many fights were won, and the longest
	int Packs = 0;
	for (int i = 0; i < SpotCount(); ++i) { Expect(FindMob(Spot(i).Mob) >= 0, "every enemy on the map is known"); Packs = std::max(Packs, Spot(i).Pack); }
	for (int i = 0; i < SpotCount(); ++i) Expect(Spot(i).Z > -30.f || Spot(i).X > -37.6f, "nobody is put outside the drains, where the undercroft has no floor");
	for (int i = 0; i < MobCount(); ++i) Expect(std::string(Mob(i).Model) == "Curdle" || (Mob(i).Style == EStyle::Beast ? HoundNamed(Mob(i).Model) != nullptr : RigNamed(Mob(i).Model) != nullptr), "every enemy has a body to wear");
	for (int i = 0; i < MobCount(); ++i) if (Mob(i).Split) Expect(FindMob(Mob(i).Split) >= 0, "what it breaks into is known");
	// How a fight with each pack goes for someone who heeds none, half, most or nearly all of the warnings.
	const float Heed[4] = {0.f, 0.5f, 0.8f, 0.95f}; int Won[4] = {0, 0, 0, 0}, Deadly = 0; const int N = 20; float Seconds = 0;
	for (int Pack = 1; Pack <= Packs; ++Pack)
	{
		int Here[4] = {0, 0, 0, 0}; std::string Made;
		for (int i = 0; i < SpotCount(); ++i) if (Spot(i).Pack == Pack) Made += std::string(" ") + Spot(i).Mob;
		for (int q = 0; q < 4; ++q) for (int i = 0; i < N; ++i) { const Outcome R = Skirmish(static_cast<unsigned>(i) * 7919u + static_cast<unsigned>(Pack), Heed[q], Pack, -1, HeroBuild(), 1); Here[q] += R.bWon; Won[q] += R.bWon; if (q == 3) Seconds += R.Seconds; }
		Deadly += Here[0] * 2 < N;
		std::printf("pack %d:%s: won %d, %d, %d, %d of %d\n", Pack, Made.c_str(), Here[0], Here[1], Here[2], Here[3], N);
		Expect(Here[3] * 10 >= N * 6, "every pack can be beaten by someone who pays attention");
	}
	const int All = Packs * N;
	std::printf("packs: heeding nothing wins %d of %d and is likelier to die than not against %d of %d packs; half the warnings %d, most %d, nearly all %d; %.0f s a fight\n", Won[0], All, Deadly, Packs, Won[1], Won[2], Won[3], static_cast<double>(Seconds) / All);
	Expect(Won[0] * 5 < All * 2 && Deadly * 3 > Packs * 2, "pulling a pack and heeding nothing is usually death");
	Expect(Won[1] > Won[0] && Won[2] > Won[1] && Won[3] > Won[2], "the more warnings heeded the better");
	Expect(Won[3] * 10 > All * 9, "paying attention wins");

	{ // a mastiff marks the floor, is there as the blow lands, and can be stepped out of the way of
		for (bool bStay : {true, false})
		{
			Battle B; B.Reset(0, 0, 0); B.AddMob(FindMob("mastiff"), 9, 0, 3.14f, 1); B.Units[1].Stats.Speed = 0; float Left = -1, Done = -1, Gap = -1; bool bHit = false;
			B.OnEvent = [&](const Event& E)
			{
				if (E.Type == EEvent::CastStart && !bStay) B.Units[0].Y = 5;
				if (E.Type == EEvent::Dash) { Left = B.Time; Gap = std::hypot(E.X - B.Units[1].SpotX, E.Y - B.Units[1].SpotY); B.Units[1].X = E.X; B.Units[1].Y = E.Y; }
				if (E.Type == EEvent::CastDone && Done < 0) Done = B.Time;
				if (E.Type == EEvent::Hit && E.Source == 1 && E.Cast) bHit = true;
			};
			for (int i = 0; i < 60 * 15 && Done < 0; ++i) B.Step(1.f / 60);
			Expect(Left > 0 && Done - Left > 0.25f && Done - Left < 0.45f && Gap > 1 && Gap < 2, "a mastiff sets off in time to arrive with the blow"); Expect(bHit == bStay, "being bowled over can be avoided");
		}
	}
	{ // a slime breaks into its pieces, and they fight on
		Battle B; B.Reset(0, 0, 0); B.AddMob(FindMob("greatsludge"), 2, 0, 3.14f, 1);
		Expect(B.Units.size() == 1u + 1u + 2u + 6u, "a great sludge holds two sludges of three sludgelings each");
		int Alive = 0; for (const Fighter& F : B.Units) Alive += !F.bAlly && F.bAlive;
		Expect(Alive == 1, "the pieces are not out yet");
		int Spawned = 0; B.OnEvent = [&](const Event& E) { Spawned += E.Type == EEvent::Spawn; };
		B.FoeDamageScale = 0; B.Select(1);
		for (int i = 0; i < 60 * 120 && (B.Units[1].bAlive || B.InCombat()); ++i)
		{
			for (int Foe = 1; Foe < static_cast<int>(B.Units.size()); ++Foe) if (B.Units[static_cast<size_t>(Foe)].bAlive && !B.Units[static_cast<size_t>(B.Units[0].Target < 0 ? 0 : B.Units[0].Target)].bAlive) B.Select(Foe);
			for (int A = 0; A < static_cast<int>(EAbility::BarCount); ++A) B.Use(static_cast<EAbility>(A));
			for (Fighter& F : B.Units) if (!F.bPlayer && F.bAlive) { F.X = B.Units[0].X + 2; F.Y = B.Units[0].Y; }
			B.Units[0].Dir = 0; B.Step(1.f / 60);
		}
		Alive = 0; for (const Fighter& F : B.Units) Alive += !F.bAlly && F.bAlive;
		Expect(Spawned == 8 && Alive == 0, "eight pieces come out, and every one can be killed");
	}
	{ // Brannoc has two hounds at his side, calls three more twice, and they fall with him or go back when he does
		for (int Way = 0; Way < 3; ++Way) // he is worn down, killed outright, or led too far
		{
			Battle B; B.Reset(0, 0, 0); const int Master = B.AddBoss(2, 8, 0, 3.14f); const size_t M = static_cast<size_t>(Master);
			const auto Up = [&B] { int N = 0; for (const Fighter& F : B.Units) N += F.Mob >= 0 && F.bAlive; return N; };
			Expect(B.Units.size() == 1u + 1u + 8u && Up() == 2, "two hounds stand by him and six wait");
			int Came = 0, Left = 0, Casts = 0, Fell = 0; bool bMaster = false;
			B.OnEvent = [&](const Event& E) { Came += E.Type == EEvent::Spawn; Left += E.Type == EEvent::Recall; Casts += E.Type == EEvent::CastStart && E.Cast->Kind() == EShape::Call; if (E.Type == EEvent::Death && E.Target == Master) bMaster = true; else if (E.Type == EEvent::Death) Fell += bMaster; };
			B.FoeDamageScale = 0; B.Step(1.f / 60); B.Units[0].bAuto = false;
			const auto Wait = [&B, M](float For, float Share) { B.Units[M].Health = B.Units[M].Stats.Health * Share; for (int i = 0; i < static_cast<int>(For * 60); ++i) B.Step(1.f / 60); };
			for (const Fighter& F : B.Units) Expect(F.bAlly || !F.bAlive || F.bEngaged, "wake him and you wake them");
			Wait(12, 0.9f); Expect(Came == 0 && Casts == 0, "nobody is called before he is hurt");
			if (Way != 1) { Wait(12, 0.6f); Expect(Came == 3 && Casts == 1 && Up() == 5, "three come at two thirds"); }
			if (Way == 0) { Wait(12, 0.3f); Expect(Came == 6 && Casts == 2 && Up() == 8, "and three more at one third"); Wait(12, 0.2f); Expect(Casts == 2, "and then there are none left to call"); }
			if (Way == 2)
			{
				B.Units[M].X = B.Units[M].HomeX + Battle::Leash + 1; B.Units[0].X = -200; B.Step(1.f / 60);
				for (int i = 0; i < 60 * 20; ++i) { for (Fighter& F : B.Units) if (!F.bPlayer) { F.X += F.WantX * F.Stats.Speed / 60; F.Y += F.WantY * F.Stats.Speed / 60; } B.Step(1.f / 60); }
				Expect(Left == 3 && Up() == 2 && B.Units[M].Health == B.Units[M].Stats.Health, "the called go back when he does");
				continue;
			}
			B.Units[M].Health = 1; B.Units[0].X = B.Units[M].X - 2; B.Units[0].Y = B.Units[M].Y; B.Select(Master);
			for (int i = 0; i < 60 * 20 && !bMaster; ++i) { B.Units[0].Rage = 100; B.Use(EAbility::Heroic); B.Step(1.f / 60); }
			Expect(bMaster && Fell == (Way == 0 ? 6 : 0) && Came == (Way == 0 ? 6 : 0) && Up() == 2, "those he called fall with him, those he had not never come, and his own two fight on");
		}
	}
	{ // a chaplain mends whoever is worst hurt, and can be stopped
		Battle B; B.Reset(100, 0, 0); B.AddMob(FindMob("chaplain"), 0, 0, 0, 1); B.AddMob(FindMob("footman"), 1, 0, 0, 1);
		B.Units[0].X = 8; B.FoeDamageScale = 0; B.Units[2].Health = B.Units[2].Stats.Health * 0.3f; B.Units[2].Stats.Speed = 0;
		bool bCast = false, bMended = false;
		B.OnEvent = [&](const Event& E)
		{
			if (E.Type == EEvent::CastStart && E.Cast && E.Cast->Kind() == EShape::Mend) bCast = E.Target == 2;
			if (E.Type == EEvent::Hit && E.Cast && E.Cast->Kind() == EShape::Mend) bMended = E.Target == 2 && E.Amount < 0;
		};
		for (int i = 0; i < 60 * 12; ++i) B.Step(1.f / 60);
		Expect(bCast && bMended && B.Units[2].Health > B.Units[2].Stats.Health * 0.5f, "the hurt footman is healed");
	}
}
static void Tank()
{
	{ // the shield goes out in a bash and the hammer up in a challenge
		Animator A; A.bFootwork = true; A.Style = EStyle::One; Motion M; M.Guard = 1; RigPose R; for (int i = 0; i < 240; ++i) A.Step(1.f / 120, M);
		SolveRig(PaladinRig, A.Step(1.f / 120, M), R); const float Rest = R.ShieldAt.Z - R.At[BHips].Z; float Out = -9, Up = -9;
		A.Strike("bash", false, 0.72f); for (int i = 0; i < 160; ++i) { SolveRig(PaladinRig, A.Step(1.f / 120, M), R); if (A.Phase() == 2) Out = std::max(Out, R.ShieldAt.Z - R.At[BHips].Z); }
		A.Strike("roar", false, 0.72f); for (int i = 0; i < 160; ++i) { SolveRig(PaladinRig, A.Step(1.f / 120, M), R); Up = std::max(Up, R.At[BHandR].Y - R.At[BHead].Y); }
		std::printf("paladin: the bash drives the shield %.0f cm further out, the challenge lifts his hand %.0f cm over the base of his skull\n", static_cast<double>((Out - Rest) * 100), static_cast<double>(Up * 100));
		Expect(Out > Rest + 0.15f, "a bash drives the shield out"); Expect(Up > 0.1f, "a challenge raises the hammer");
	}
	{ // a long run of blows, standing and moving: the hammer never goes through his own shield
		int Through = 0, Steps = 0; std::string Where;
		for (float Speed : {0.f, 4.f, 7.f})
		{
			Animator A; A.bFootwork = A.bBlunt = true; A.Style = EStyle::One; Motion M; M.Guard = 1; M.Speed = M.Forward = Speed; RigPose R; for (int i = 0; i < 480; ++i) A.Step(1.f / 240, M);
			for (int n = 0; n < 60; ++n)
			{
				if (n % 7 == 5) A.Strike("bash", false, 0.72f); else A.Strike("", false, 0.72f);
				for (int i = 0; i < (n % 2 ? 210 : 300); ++i, ++Steps)
				{
					SolveRig(PaladinRig, A.Step(1.f / 240, M), R);
					const Quat In = R.ShieldTurn.Inverse(); const Vec P = In * (R.WeaponAt + R.WeaponTurn * Vec(0, 0, 0.5f) - R.ShieldAt), Q = In * (R.WeaponAt - R.WeaponTurn * Vec(0, 0, 0.1f) - R.ShieldAt);
					if ((P.Z - 0.06f) * (Q.Z - 0.06f) > 0) continue;
					const Vec Cut = Q + (P - Q) * ((0.06f - Q.Z) / (P.Z - Q.Z)); if (std::fabs(Cut.X) < 0.24f && Cut.Y > -0.4f && Cut.Y < 0.28f) { ++Through; Where += (Where.size() < 60 ? A.LastMove() + std::to_string(A.Phase()) + " " : ""); }
				}
			}
		}
		std::printf("paladin: hammer through his own shield in %d of %d steps %s\n", Through, Steps, Where.c_str()); Expect(Through < Steps / 1000, "his hammer misses his own shield");
	}
	struct Case { const char* Name; bool bDodge, bWarrior; int Wardens, Guards; };
	for (const Case& C : {Case{"careful", true, true, 1, 0}, Case{"standing in everything", false, true, 1, 0}, Case{"hero does nothing", false, false, 1, 0}, Case{"two wardens", true, true, 2, 0}, Case{"two guards", true, true, 0, 2}, Case{"two guards, then the warden", true, true, 1, 2}})
	{
		const int N = 150; int Wins = 0, Fell = 0; PartyResult T{};
		for (int i = 0; i < N; ++i) { const PartyResult R = Party(static_cast<unsigned>(i) * 7919u + 1u, C.bDodge, C.bWarrior, C.Wardens, C.Guards); Wins += R.bWon; Fell += R.Paladin <= 0; T.Seconds += R.Seconds; T.Hero += R.Hero; T.Paladin += R.Paladin; T.Held += R.Held; T.Aside += R.Aside; T.TankCones += R.TankCones; T.HeroCones += R.HeroCones; T.Taunts += R.Taunts; T.Bashes += R.Bashes; }
		const double K = 1.0 / N;
		std::printf("party, %s: %d of %d won, %.0f s, hero %.0f%% paladin %.0f%% left, held %.0f%%, hero out of its line %.0f%%, cones on tank %.1f hero %.1f, taunts %.1f, bashes %.1f, he fell %d times\n", C.Name, Wins, N, static_cast<double>(T.Seconds) * K, static_cast<double>(T.Hero) * K * 100, static_cast<double>(T.Paladin) * K * 100, static_cast<double>(T.Held) * K * 100, static_cast<double>(T.Aside) * K * 100, static_cast<double>(T.TankCones) * K, static_cast<double>(T.HeroCones) * K, static_cast<double>(T.Taunts) * K, static_cast<double>(T.Bashes) * K, Fell);
		if (C.Guards) { Expect(Wins == N && Fell < (C.Wardens ? N / 2 : N / 20), "the two of them get past the guards"); continue; } // nobody in this test kicks
		if (C.Wardens > 1) continue; // more than there is in the game yet
		Expect(T.Held > 0.95f * N && T.Aside > 0.9f * N, "the paladin holds the warden and turns it away from the hero"); Expect(T.TankCones + (C.bDodge ? T.HeroCones : 0.f) < N * 0.2f, "he steps out of the red");
		if (C.bWarrior) Expect(Wins == N && Fell < N / 20 && T.Bashes > N, "the two of them win"); else Expect(Wins < N / 10, "he needs the hero to win");
	}
	Animator Hammer; Hammer.Style = EStyle::One; Hammer.bBlunt = true; bool bPoked = false; for (int i = 0; i < 400; ++i) { Hammer.Strike(); bPoked |= Hammer.LastMove() == "thrust"; } Expect(!bPoked, "nobody thrusts with a hammer");
	// Out of a fight he keeps up, stops when the hero stops, and gets round a pillar.
	Battle B; B.Reset(0, 0, 0); const size_t Pal = static_cast<size_t>(B.AddPaladin(-1, 2.7f, 0)); const float Dt = 1.f / 60; float Far = 0, Moved = 0;
	for (int i = 0; i < 60 * 14; ++i)
	{
		Fighter &P = B.Units[0], &U = B.Units[Pal]; const float T = static_cast<float>(i) * Dt;
		if (T > 2 && T < 8) P.X += 7 * Dt;
		float X = U.X + U.WantX * U.Stats.Speed * Dt, Y = U.Y + U.WantY * U.Stats.Speed * Dt;
		if (std::hypot(X - 20, Y - 2.7f) < 1.3f) { X = U.X; Y = U.Y; } // a pillar he cannot even slide along
		if (T > 11) Moved += std::hypot(X - U.X, Y - U.Y);
		U.X = X; U.Y = Y; B.Step(Dt); Far = std::max(Far, std::hypot(U.X - P.X, U.Y - P.Y));
	}
	const float End = std::hypot(B.Units[Pal].X - B.Units[0].X, B.Units[Pal].Y - B.Units[0].Y);
	std::printf("following: never more than %.1f m away, ends %.1f m away\n", static_cast<double>(Far), static_cast<double>(End));
	Expect(Far < 11 && End > 1.5f && End < 4.5f && Moved < 0.05f, "the paladin follows, round pillars too, and settles beside the hero");
	B.AddWarden(B.Units[0].X + 6, 0, 3.14f); B.SelectNext(0); Expect(B.Units[0].Target == 2, "Tab does not pick the paladin"); B.Select(static_cast<int>(Pal)); Expect(B.Units[0].Target == 2, "nor does a click"); Expect(B.Use(EAbility::Hammer) != nullptr, "the hero cannot use his abilities");
}

int main()
{
	Parity(); Swings(); Body(); Edges(); Wrists(); Elbows(); LongSteps(); Footing(); Gait(); Joints(); Archery(); Brutes(); Swordsman(); Jumping(); Bearing(); LeftArm(); Abilities(); Sounds(); Tank(); Bosses(); Mobs();
	{ // damage lands at contact, not when the arm starts moving
		Battle B; B.Reset(0, 0, 0); B.AddWarden(2, 0, 3.14f); float Swing = -1, Hit = -1; B.OnEvent = [&](const Event& E) { if (E.Source == 0 && E.Type == EEvent::Swing && Swing < 0) Swing = B.Time; if (E.Source == 0 && E.Type == EEvent::Hit && Hit < 0) Hit = B.Time; };
		B.Units[0].Target = 1; B.Units[0].bAuto = true; for (int i = 0; i < 200; ++i) B.Step(0.01f); Expect(Swing >= 0 && std::fabs(Hit - Swing - ContactTime(EStyle::Two)) < 0.02f, "damage lands on contact");
		Expect(B.Use(EAbility::Execute) != nullptr, "execute needs a wounded target"); Expect(std::strcmp(B.Use(EAbility::Charge), "Too close") == 0, "charge has a minimum range");
	}
	for (bool bDodge : {true, false})
	{
		int Wins = 0; float Time = 0, Left = 0; const int N = 200;
		for (int i = 0; i < N; ++i) { float S, H; if (Fight(static_cast<unsigned>(i) * 7919u + 1u, bDodge, S, H)) ++Wins; Time += S; Left += H; }
		std::printf("%s: %d of %d won, %.0f s a fight, %.0f%% health left\n", bDodge ? "stepping out of the cone" : "standing in everything", Wins, N, static_cast<double>(Time / N), static_cast<double>(Left / N * 100));
		if (bDodge) Expect(Wins > N * 9 / 10, "a careful player wins"); else Expect(Wins < N, "a careless one can lose");
	}
	std::printf(Failures ? "%d checks failed\n" : "core ok\n", Failures);
	return Failures ? 1 : 0;
}
