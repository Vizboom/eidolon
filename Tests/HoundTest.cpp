// Checks how the dogs move: that their paws stay where they are put, their bones keep their length, and their teeth arrive when the blow does.
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include "../Source/Eidolon/Core/EidolonHound.h"

using namespace Eidolon;
static int Failures = 0;
static void Expect(bool bOk, const std::string& What) { if (!bOk) { ++Failures; std::printf("FAILED: %s\n", What.c_str()); } }
static const int Paws[4] = {HForePawL, HForePawR, HHindPawL, HHindPawR};
static const int Parents[HoundBoneCount] = {-1, HHips, HLoin, HRibs, HNeck, HHead, HHead, HHead, HHips, HTail1, HTail2, HTail3, HRibs, HBladeL, HArmL, HForearmL, HPasternL, HHips, HThighL, HShinL, HHockL, HRibs, HBladeR, HArmR, HForearmR, HPasternR, HHips, HThighR, HShinR, HHockR};

/** One dog in the world, watched as it goes. */
struct Dog
{
	const DogBind& B; HoundGait Gait; Animator Anim; Motion M; HoundPose P; BodyPose Body{}; bool bLeap = false; float Look = 0;
	float X = 0, Z = 0, Yaw = 0; bool bSeen = false; Vec Was[4]; bool bDown[4] = {}; HoundPose Before;
	float Slip = 0, Stretch = 0, Deep = 0, Spin = 0, Jump = 0, High = 0, Low = 9; int Where = -1, Steps = 0; bool bSound = true;
	explicit Dog(const DogBind& InB) : B(InB), Gait(InB) { Anim.Style = EStyle::Beast; }
	Vec World(const Vec& V) const { const float C = std::cos(Yaw), S = std::sin(Yaw); return Vec(X + V.X * C + V.Z * S, V.Y, Z - V.X * S + V.Z * C); }
	Vec Nose() const { return P.At[HHead] + P.Turn[HHead] * (B.Nose - B.At[HHead]); }
	float Mouth() const { const Vec Up = P.Turn[HHead] * (B.Nose - B.At[HJaw]), Down = P.Turn[HJaw] * (B.Chin - B.At[HJaw]); return std::acos(std::min(1.f, Dot(Up, Down) / (Length(Up) * Length(Down)))); }
	void Go(float Dt)
	{
		M.Speed = std::hypot(M.Forward, M.Side);
		Yaw += M.Turn * Dt; const float C = std::cos(Yaw), S = std::sin(Yaw); X += (M.Side * C + M.Forward * S) * Dt; Z += (-M.Side * S + M.Forward * C) * Dt;
		Body = Anim.Step(Dt, M); P = Gait.Step(Dt, M, Anim, Body, Look, bLeap); Steps += Gait.TakeFootfall();
		for (int i = 0; i < HoundBoneCount; ++i)
		{
			const Quat& Q = P.Turn[i]; bSound &= std::isfinite(P.At[i].X + P.At[i].Y + P.At[i].Z) && std::fabs(Q.X * Q.X + Q.Y * Q.Y + Q.Z * Q.Z + Q.W * Q.W - 1) < 0.01f;
			if (Parents[i] >= 0 && M.bAlive) Stretch = std::max(Stretch, std::fabs(Length(P.At[i] - P.At[Parents[i]]) - Length(B.At[i] - B.At[Parents[i]])));
			if (bSeen) { const Quat D = Q * Before.Turn[i].Inverse(); const float A = 2 * std::atan2(std::sqrt(D.X * D.X + D.Y * D.Y + D.Z * D.Z), std::fabs(D.W)) / Dt; if (A > Spin) { Spin = A; Where = i; } Jump = std::max(Jump, Length(P.At[i] - Before.At[i]) / Dt); }
		}
		for (int i = 0; i < 4; ++i)
		{
			const Vec At = World(P.At[Paws[i]]); Deep = std::max(Deep, B.At[Paws[i]].Y - At.Y);
			if (std::getenv("HOUND_LOUD") && bDown[i] && Gait.IsPlanted(i) && std::hypot(At.X - Was[i].X, At.Z - Was[i].Z) > 0.02f) std::printf("  leg %d slips at paw %.2f %.2f, going %.1f %.1f turning %.1f\n", i, static_cast<double>(P.At[Paws[i]].X), static_cast<double>(P.At[Paws[i]].Z), static_cast<double>(M.Side), static_cast<double>(M.Forward), static_cast<double>(M.Turn));
			if (bDown[i] && Gait.IsPlanted(i)) Slip = std::max(Slip, std::hypot(At.X - Was[i].X, At.Z - Was[i].Z));
			bDown[i] = Gait.IsPlanted(i); Was[i] = At;
		}
		const float Tall = P.At[HLoin].Y / B.At[HLoin].Y; High = std::max(High, Tall); Low = std::min(Low, Tall);
		Before = P; bSeen = true;
	}
	void For(float Seconds, float Dt = 1.f / 60) { for (float S = 0; S < Seconds - Dt / 2; S += Dt) Go(Dt); }
};
#ifndef HOUND_SHOW
int main()
{
	for (const char* Name : {"Hound", "Terrier", "Mastiff"})
	{
		const DogBind& B = *HoundNamed(Name); const float Size = B.At[HLoin].Y / 0.612f; const std::string Who = Name;
		for (float Dt : {1.f / 120, 1.f / 60, 1.f / 24})
			for (float Speed : {0.f, 0.8f, 1.6f, 3.f, 4.5f, 7.f})
				for (float Turn : {0.f, 1.5f})
				{
					Dog D(B); D.M.Turn = Turn; while (D.M.Forward < Speed) { D.M.Forward = std::min(Speed, D.M.Forward + 18 * Dt); D.Go(Dt); } D.For(4, Dt); // he gathers speed as the game has him do
					char Say[240]; std::snprintf(Say, sizeof Say, "%s at %.1f m/s turning %.1f, %.0f frames a second: slips %.1f mm, stretches %.2f mm, sinks %.1f mm, spins %.0f rad/s at %s, back %.2f to %.2f, %d footfalls", Name, static_cast<double>(Speed), static_cast<double>(Turn), static_cast<double>(1 / Dt), static_cast<double>(D.Slip * 1000), static_cast<double>(D.Stretch * 1000), static_cast<double>(D.Deep * 1000), static_cast<double>(D.Spin), HoundBoneNames[std::max(0, D.Where)], static_cast<double>(D.Low), static_cast<double>(D.High), D.Steps);
					if (Dt > 0.01f && Dt < 0.02f) std::printf("%s\n", Say);
					Expect(D.bSound, Who + " is never broken"); Expect(D.Slip < 0.012f, std::string("paws stay put: ") + Say); Expect(D.Stretch < 0.001f, std::string("bones keep their length: ") + Say);
					Expect(D.Deep < 0.004f, std::string("paws stay out of the floor: ") + Say); Expect(D.Low > 0.8f && D.High < 1.15f, std::string("the back stays at its height: ") + Say); Expect(D.Spin < 50 / std::sqrt(Size), std::string("nothing snaps round: ") + Say);
				}
		{ // setting off, stopping, turning, backing away and going sideways, one after another
			Dog D(B); Rng R; R.State = 77;
			for (int i = 0; i < 80; ++i) { const float K = R.Next(); const float F = K < 0.3f ? 0.f : K < 0.45f ? -1.5f : K * 7, S = R.Next() < 0.25f ? 2.f : 0.f, W = R.Next() < 0.4f ? R.Next() * 6 - 3 : 0.f; D.M.Guard = R.Next() < 0.5f ? 1.f : 0.f; const int N = 8 + static_cast<int>(R.Next() * 50); for (int k = 0; k < N; ++k) { D.M.Forward += (F - D.M.Forward) * 0.15f; D.M.Side += (S - D.M.Side) * 0.15f; D.M.Turn += (W - D.M.Turn) * 0.15f; D.Go(1.f / 60); } }
			std::printf("%s changing its mind: slips %.1f mm, spins %.0f rad/s at %s, back %.2f to %.2f\n", Name, static_cast<double>(D.Slip * 1000), static_cast<double>(D.Spin), HoundBoneNames[std::max(0, D.Where)], static_cast<double>(D.Low), static_cast<double>(D.High));
			Expect(D.bSound && D.Slip < 0.02f * Size && D.Stretch < 0.001f && D.Deep < 0.004f && D.Spin < 60 / std::sqrt(Size) && D.Low > 0.72f, Who + " copes with any change of pace");
			D.M = Motion(); D.For(2); bool bHome = true; for (int i = 0; i < 4; ++i) { const Vec Off = D.P.At[Paws[i]] - B.At[Paws[i]]; bHome &= D.Gait.IsPlanted(i) && std::hypot(Off.X, Off.Z) < 0.09f * Size; } Expect(bHome, Who + " ends up standing squarely");
		}
		for (float Haste : {1.f, 1.3f}) for (const char* Blow : {"thrust", "hook", "overhead"})
		{ // the jaws open, arrive, and shut as the damage is done
			Dog D(B); D.M.Guard = 1; D.For(1); const float Rest = D.Nose().Z, Contact = ContactTime(EStyle::Beast, Haste); D.Anim.Strike(Blow, false, Haste);
			float Most = -9, When = 0, Wide = 0, Shut = 9, Back = 9; for (float T = 0; T < 1.2f; T += 1.f / 120) { D.Go(1.f / 120); const float At = D.Nose().Z; if (At > Most) { Most = At; When = T; } if (T < Contact) { Wide = std::max(Wide, D.Mouth()); Back = std::min(Back, At); } if (std::fabs(T - Contact) < 0.03f) Shut = std::min(Shut, D.Mouth()); }
			std::printf("%s %s at haste %.1f: draws back %.0f cm, reaches out %.0f cm at %.2f s with contact at %.2f, mouth %.2f then %.2f\n", Name, Blow, static_cast<double>(Haste), static_cast<double>((Rest - Back) * 100), static_cast<double>((Most - Rest) * 100), static_cast<double>(When), static_cast<double>(Contact), static_cast<double>(Wide), static_cast<double>(Shut));
			Expect(Most - Rest > 0.16f * Size && Rest - Back > 0.03f * Size && std::fabs(When - Contact) < 0.06f, Who + "'s " + Blow + " lands on time"); Expect(Wide > Shut + 0.25f, Who + " shuts its jaws on " + Blow);
			Expect(D.bSound && D.Stretch < 0.001f && D.Deep < 0.004f && D.Slip < 0.02f * Size, Who + " keeps its feet through " + Blow); Expect(std::fabs(D.Nose().Z - Rest) < 0.08f * Size, Who + " comes back from " + Blow);
		}
		{ // gathers, bounds and lands
			Dog D(B); D.M.Guard = 1; D.For(0.5f); D.Anim.WindUp("", 1.8f); D.For(1.5f); const float Gathered = D.P.At[HLoin].Y; D.bLeap = true; D.M.Forward = 12; float Top = 0, Clear = 9;
			for (int i = 0; i < 22; ++i) { D.Go(1.f / 60); Top = std::max(Top, D.P.At[HLoin].Y); if (i == 14) for (int p : Paws) Clear = std::min(Clear, D.P.At[p].Y - B.At[p].Y); }
			D.bLeap = false; D.M.Forward = 0; D.Anim.Strike(); D.For(1); bool bDown = true; for (int i = 0; i < 4; ++i) bDown &= D.Gait.IsPlanted(i);
			std::printf("%s bounds: gathers to %.2f, rises to %.2f of %.2f, paws %.2f clear, spins %.0f at %s\n", Name, static_cast<double>(Gathered), static_cast<double>(Top), static_cast<double>(B.At[HLoin].Y), static_cast<double>(Clear), static_cast<double>(D.Spin), HoundBoneNames[D.Where]);
			Expect(Gathered < B.At[HLoin].Y - 0.07f * Size && Top > B.At[HLoin].Y + 0.15f * Size && Clear > 0.1f * Size && bDown && D.bSound && D.Stretch < 0.001f, Who + " gathers, bounds and lands");
		}
		for (float Force : {-4.f, 4.f})
		{ // dies and lies on its side, on the floor and not in it
			Dog D(B); D.M.Forward = 5; D.For(1); D.Anim.Flinch(Force > 0 ? 1.57f : -1.57f, 4); D.For(0.05f); D.M = Motion(); D.M.bAlive = false; D.For(2); float Lowest = 9, Head = D.P.At[HHead].Y; for (const Vec& At : D.P.At) Lowest = std::min(Lowest, At.Y); const Vec Side = D.P.Turn[HRibs] * Vec(1, 0, 0);
			std::printf("%s dead: back at %.2f, head at %.2f, lowest bone %.3f, side %.2f\n", Name, static_cast<double>(D.P.At[HRibs].Y), static_cast<double>(Head), static_cast<double>(Lowest), static_cast<double>(Side.Y));
			Expect(D.bSound && std::fabs(Side.Y) > 0.97f && D.P.At[HRibs].Y < B.Girth * 1.3f && Lowest > 0.005f && Head < 0.2f * Size, Who + " lies down dead");
			D.M.bAlive = true; D.For(1.5f); Expect(D.P.At[HLoin].Y > B.At[HLoin].Y * 0.9f && D.bSound, Who + " can be stood up again");
		}
	}
	std::printf(Failures ? "%d hound checks failed\n" : "hounds ok\n", Failures);
	return Failures ? 1 : 0;
}
#endif
