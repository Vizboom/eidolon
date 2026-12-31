// Checks the C++ port against motion recorded from the browser game, then plays whole fights.
#include "../Source/Eidolon/Core/EidolonCore.h"

#include <cmath>
#include <cstdio>
#include <cstring>
#include <map>
#include <set>

using namespace Eidolon;
struct GoldenCase { EStyle Style; const char* Move; float Speed, Scale; std::vector<std::vector<float>> Rows; };
#include "Golden.inl"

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
		for (int i = 0; i < static_cast<int>(EAbility::Count); ++i) B.Use(static_cast<EAbility>(i));
		if (bDash) { P.X = DashX; P.Y = DashY; bDash = false; }
		const float A = std::atan2(W.Y - P.Y, W.X - P.X), D = std::hypot(W.X - P.X, W.Y - P.Y); float VX = 0, VY = 0;
		if (bDodge && W.Cast && W.Cast->bCone && Battle::InCone(W, *W.Cast, P.X, P.Y)) { VX = std::cos(W.CastDir + 1.57f); VY = std::sin(W.CastDir + 1.57f); }
		else if (D > 2.6f && !(bDodge && W.Cast)) { VX = std::cos(A); VY = std::sin(A); }
		P.X += VX * P.Stats.Speed * Dt; P.Y += VY * P.Stats.Speed * Dt; W.X += W.WantX * W.Stats.Speed * Dt; W.Y += W.WantY * W.Stats.Speed * Dt;
		B.Step(Dt);
	}
	Expect(bContactOk, "hits do damage"); Expect(Casts > 0, "the warden uses its big attacks"); Seconds = B.Time; HealthLeft = B.Units[0].Health / B.Units[0].Stats.Health; return !B.Units[1].bAlive;
}

int main()
{
	Parity(); Swings();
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
