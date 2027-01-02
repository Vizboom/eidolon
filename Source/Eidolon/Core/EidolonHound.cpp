#include "EidolonHound.h"

#include <algorithm>
#include <cmath>
#include <cstring>

namespace Eidolon
{
	namespace
	{
#include "Hound.inl"
#include "Terrier.inl"
#include "Mastiff.inl"
		const float Pi = 3.14159265f;
		/** How far a mouth opens. */
		const float Wide = 0.55f;
		float Mix(float A, float B, float K) { return A + (B - A) * K; }
		Vec Mix(const Vec& A, const Vec& B, float K) { return A + (B - A) * K; }
		float Hold(float V, float Lo, float Hi) { return std::min(Hi, std::max(Lo, V)); }
		float Ease(float K) { K = Hold(K, 0, 1); return K * K * (3 - 2 * K); }
		/** How much of the way to go in Dt, for something that closes in at Rate a second. */
		float Near(float Rate, float Dt) { return 1 - std::exp(-Rate * Dt); }
		float Frac(float V) { return V - std::floor(V); }
		Quat TurnX(float A) { return Quat(std::sin(A / 2), 0, 0, std::cos(A / 2)); }
		Quat TurnY(float A) { return Quat(0, std::sin(A / 2), 0, std::cos(A / 2)); }
		Quat TurnZ(float A) { return Quat(0, 0, std::sin(A / 2), std::cos(A / 2)); }
		/** At right angles to both. */
		Vec Square(const Vec& A, const Vec& B) { return Vec(A.Y * B.Z - A.Z * B.Y, A.Z * B.X - A.X * B.Z, A.X * B.Y - A.Y * B.X); }
		Vec Unit(const Vec& V) { const float L = Length(V); return L > 1e-6f ? V * (1 / L) : Vec(0, 1, 0); }
		/** The rotation whose z runs along Along and whose y is as near to Up as that allows. */
		Quat Facing(const Vec& Along, const Vec& Up)
		{
			const Vec Z = Unit(Along), X = Unit(Square(Up, Z)), Y = Square(Z, X);
			const float S = X.X + Y.Y + Z.Z;
			if (S > 0) { const float K = std::sqrt(S + 1) * 2; return Quat((Y.Z - Z.Y) / K, (Z.X - X.Z) / K, (X.Y - Y.X) / K, K / 4); }
			if (X.X > Y.Y && X.X > Z.Z) { const float K = std::sqrt(1 + X.X - Y.Y - Z.Z) * 2; return Quat(K / 4, (Y.X + X.Y) / K, (Z.X + X.Z) / K, (Y.Z - Z.Y) / K); }
			if (Y.Y > Z.Z) { const float K = std::sqrt(1 + Y.Y - X.X - Z.Z) * 2; return Quat((Y.X + X.Y) / K, K / 4, (Z.Y + Y.Z) / K, (Z.X - X.Z) / K); }
			const float K = std::sqrt(1 + Z.Z - X.X - Y.Y) * 2; return Quat((Z.X + X.Z) / K, (Z.Y + Y.Z) / K, K / 4, (X.Y - Y.X) / K);
		}
		/** The bones of each leg from the top down, in the order that IsPlanted has them. The blade comes before a foreleg's. */
		const int Chain[4][4] = {{HArmL, HForearmL, HPasternL, HForePawL}, {HArmR, HForearmR, HPasternR, HForePawR}, {HThighL, HShinL, HHockL, HHindPawL}, {HThighR, HShinR, HHockR, HHindPawR}};
		/** How far behind the left hind paw each of the others comes down, as a share of a stride: walking, trotting and galloping. */
		const float Order[3][4] = {{0.25f, 0.75f, 0.f, 0.5f}, {0.5f, 1.f, 0.f, 0.5f}, {0.46f, 0.6f, 0.f, 0.14f}};
		float After(int Leg, float Gait) { return Gait < 1 ? Mix(Order[0][Leg], Order[1][Leg], Gait) : Leg == 1 ? Mix(1.f, 0.6f, Gait - 1) : Mix(Order[1][Leg], Order[2][Leg], Gait - 1); }
	}

	const char* const HoundBoneNames[HoundBoneCount] = {"Hips", "Loin", "Ribs", "Neck", "Head", "Jaw", "LeftEar", "RightEar", "Tail1", "Tail2", "Tail3", "Tail4",
		"LeftBlade", "LeftArm", "LeftForearm", "LeftPastern", "LeftForePaw", "LeftThigh", "LeftShin", "LeftHock", "LeftHindPaw",
		"RightBlade", "RightArm", "RightForearm", "RightPastern", "RightForePaw", "RightThigh", "RightShin", "RightHock", "RightHindPaw"};
	const DogBind* HoundNamed(const char* Name)
	{
		return !std::strcmp(Name, "Hound") ? &HoundBind : !std::strcmp(Name, "Terrier") ? &TerrierBind : !std::strcmp(Name, "Mastiff") ? &MastiffBind : nullptr;
	}

	HoundGait::HoundGait(const DogBind& InBind) : Bind(&InBind)
	{
		Hind = InBind.At[HThighL].Y - InBind.At[HHindPawL].Y; Fore = InBind.At[HArmL].Y - InBind.At[HForePawL].Y; Size = InBind.At[HLoin].Y / 0.612f; // by its height: a terrier is long for its legs
		for (int i = 0; i < 4; ++i) Legs[i].Paw = Legs[i].From = Stand(i);
		for (int i = 0; i < HoundBoneCount; ++i) Out.At[i] = InBind.At[i];
	}

	Vec HoundGait::Stand(int Leg) const
	{
		// The models stand for their portraits with the hind legs stretched out behind.
		Vec At = Bind->At[Chain[Leg][3]]; if (Leg > 1) At.Z = std::max(At.Z, Bind->At[Chain[Leg][0]].Z - 0.1f * Hind);
		return At;
	}

	const HoundPose& HoundGait::Step(float Dt, const Motion& Move, const Animator& Anim, const BodyPose& Blow, float Look, bool bLeap)
	{
		const int N = std::max(1, static_cast<int>(std::ceil(Dt * 120 - 0.01f))); // a terrier's paw is down for a thirtieth of a second
		for (int i = 0; i < N; ++i) Advance(Dt / static_cast<float>(N), Move, Anim, Blow, Look, bLeap);
		Solve(Dt, Move, Blow);
		return Out;
	}

	void HoundGait::Advance(float Dt, const Motion& Move, const Animator& Anim, const BodyPose& Blow, float Look, bool bLeap)
	{
		if (Dt <= 0) return;
		T += Dt;
		// A blow: gather and bare the teeth, throw the weight forward so that the jaws shut as it lands, worry at it, and draw back.
		const float Contact = 0.45f, Clip = Anim.IsSwinging() ? Anim.ClipPosition(Contact) : 1.f;
		float Gather = 0, Throw = 0, Open = 0, Worry = 0;
		if (Anim.IsSwinging())
		{
			if (Swing != Anim.SwingCount()) { Swing = Anim.SwingCount(); Side = (Swing % 2) ? 1.f : -1.f; StrikeFrom = 0; }
			if (Anim.Phase() == 0) { Gather = Ease(Clip / (Contact * 0.7f)) * (Anim.IsHolding() ? 1.35f : 1.f); Open = Gather; StrikeFrom = Clip; }
			else if (Anim.Phase() == 1) { const float K = Hold((Clip - StrikeFrom) / std::max(0.01f, Contact - StrikeFrom), 0, 1); Throw = K; Gather = 1 - Ease(K); Open = K < 0.65f ? 1.25f : 1.25f * (1 - (K - 0.65f) / 0.35f); }
			else { const float K = (Clip - Contact) / (1 - Contact); Throw = 1 - Ease(K / 0.8f); Worry = Hold(1 - K * 1.8f, 0, 1); }
		}
		const bool bQuick = Anim.Phase() == 1; // nothing may lag behind the blow itself
		Coil = Mix(Coil, Gather, Near(bQuick ? 60.f : 18.f, Dt)); Lunge = Mix(Lunge, Throw, Near(bQuick ? 200.f : 22.f, Dt)); Snap = Mix(Snap, Open, Near(bQuick || Worry > 0 ? 90.f : 16.f, Dt)); Shake = Mix(Shake, Worry, Near(25, Dt));
		Rear = Mix(Rear, Anim.IsSwinging() && Anim.LastMove() == "overhead" ? 1.f : 0.f, Near(12, Dt));
		Wary = Mix(Wary, Move.bAlive ? Move.Guard : 0.f, Near(5, Dt));
		Leap = Mix(Leap, bLeap && Move.bAlive ? 1.f : 0.f, Near(bLeap ? 22.f : 12.f, Dt));
		const bool bAir = Move.bAlive && (bLeap || Move.Air > 0.5f);
		Aloft = Hold(Aloft + (bAir ? 9.f : -14.f) * Dt, 0, 1);
		Turned = Mix(Turned, Move.bAlive ? Hold(Look, -1.3f, 1.3f) : 0.f, Near(9, Dt));
		Bend = Mix(Bend, Hold(Move.Turn * 0.12f, -0.3f, 0.3f), Near(8, Dt));
		if (Move.bAlive) Dead = 0;
		else { if (Dead <= 0) Side = Blow.RigRoll < 0 ? 1.f : -1.f; Dead = std::min(1.f, Dead + Dt / 0.75f); }
		const bool bPant = Move.bAlive && Wary < 0.5f;
		Gape = Mix(Gape, Dead > 0 ? 0.6f : bPant ? 0.55f + 0.12f * std::sin(T * 17) : 0.22f + 0.05f * std::sin(T * 23), Near(6, Dt));

		// The faster, compared with the length of its legs, the livelier the gait.
		const float Pace = Move.bAlive && Aloft < 0.01f ? std::hypot(Move.Forward, Move.Side) : 0.f, Brisk = Pace / std::sqrt(9.8f * Hind);
		Gait += Hold((Brisk < 1.25f ? Ease((Brisk - 0.3f) / 0.4f) : 1 + Ease((Brisk - 1.25f) / 0.5f)) - Gait, -2.5f * Dt, 2.5f * Dt);
		Going = Mix(Going, Hold(Brisk / 0.4f, 0, 1), Near(10, Dt));
		Beat = (0.95f + 1.1f * std::min(Brisk, 1.25f) + 0.45f * std::max(0.f, Brisk - 1.25f)) * std::sqrt(0.535f / Hind);
		// A paw is down for no longer than the leg can follow it.
		const float Share = Gait < 1 ? Mix(0.64f, 0.46f, Gait) : Mix(0.46f, 0.28f, Gait - 1);
		Duty = std::min(Share, Fore * 0.76f * Beat / std::max(0.1f, Pace));
		Tread(Dt, Move, Throw);

		// The ears are thrown about by the head.
		const float Rise = (Out.At[HHead].Y - LastY) / std::max(Dt, 1e-4f); LastY = Out.At[HHead].Y;
		FlopV += ((Hold(Rise * 0.5f, -0.5f, 0.5f) + 0.35f * std::max(0.f, Gait - 1) + 0.5f * Wary + 0.7f * Lunge - Flop) * 160 - FlopV * 14) * Dt; Flop = Hold(Flop + FlopV * Dt, -0.5f, 1.1f);
	}

	void HoundGait::Tread(float Dt, const Motion& Move, float Lunging)
	{
		const Vec Going_(Move.Side, 0, Move.Forward); const Quat Swept = TurnY(-Move.Turn * Dt);
		const float Pace = Length(Going_); const bool bWas = bMoving; bMoving = Move.bAlive && Pace > 0.25f;
		if (bMoving && !bWas) // set off: whichever paws are due to be down carry on, and the rest lift
			for (int i = 0; i < 4; ++i) if (!Legs[i].bSwing) Legs[i].Phase = Frac(1 - After(i, Gait) + Duty * 0.5f);
		const auto Lift = [](Limb& L) { L.bSwing = true; L.From = L.Paw; L.Done = 0; };
		for (int i = 0; i < 4; ++i)
		{
			Limb& L = Legs[i]; const Vec Rest = Stand(i);
			const bool bFore = i < 2;
			if (Dead > 0 || Aloft > 0) // hanging from the body, not standing on the floor
			{
				const float S = bFore ? 1.f : -1.f;
				const Vec Limp = Dead > 0 ? Rest + Vec(0, 0.05f, S * 0.09f) * Size : Rest + (Leap > 0.3f ? Vec(0, bFore ? 0.24f : 0.12f, bFore ? 0.17f : -0.22f) : Vec(0, 0.05f, S * 0.03f)) * Size;
				L.Paw = Mix(L.Paw, Limp, Near(Dead > 0 ? 7.f : 20.f, Dt)); L.Curl = Mix(L.Curl, Dead > 0 ? 0.3f : bFore ? 0.5f : 0.9f, Near(14, Dt)); L.High = 0;
				L.bSwing = true; L.From = L.Paw; L.Done = 0.5f;
				continue;
			}
			const Vec Slid = Swept * (L.Paw - Going_ * Dt); // where the floor has carried it
			Vec Goal = Rest;
			if (bFore) Goal.Z += 0.24f * Size * Lunging;
			float Rate = Beat;
			if (bMoving)
			{
				// Keep the others in step with the left hind paw.
				if (i != 2) { float Off = Frac(Legs[2].Phase - After(i, Gait) - L.Phase + 0.5f) - 0.5f; Rate *= 1 + Hold(Off * 4, -0.6f, 0.6f); }
				const float Ahead = Duty / (2 * Beat); // it lands this long before it is under the body
				Goal.X *= 1 - 0.25f * Hold(Gait - 1, 0, 1); Goal = TurnY(Hold(Move.Turn * Ahead, -0.5f, 0.5f)) * Goal + Going_ * Ahead;
			}
			else
			{
				// Standing: a paw that has been left behind is picked up and put where it belongs, along with the one across from it.
				Rate = (Lunging > 0 || Coil > 0.3f ? 5.f : 1.7f) * std::sqrt(0.535f / Hind);
				if (!L.bSwing)
				{
					L.Phase = 0; Rate = 0;
					const Vec Off = L.Paw - Goal; const int Beside = i ^ 1, Behind = i ^ 2;
					const float Bad = std::hypot(Off.X, Off.Z); const bool bPounce = bFore && Lunging > 0;
					if (Bad > (bPounce ? 0.02f : 0.055f) * Size && (bPounce || (!Legs[Beside].bSwing && !Legs[Behind].bSwing))) L.Phase = Duty;
				}
			}
			if (L.bSwing) { L.Done += Rate * Dt / (1 - Duty); L.Phase = Duty + (1 - Duty) * std::min(1.f, L.Done); }
			else L.Phase += Rate * Dt;
			if (!L.bSwing)
			{
				L.Paw = Slid; L.Paw.Y = Rest.Y; L.Curl = Mix(L.Curl, 0.f, Near(30, Dt)); L.High = 0;
				const Vec Off = L.Paw - Rest;
				if (L.Phase >= Duty || (bMoving && std::hypot(Off.X, Off.Z) > Fore * 0.5f)) { Lift(L); L.Phase = std::max(L.Phase, Duty); }
				continue;
			}
			const float U = Hold(L.Done, 0, 1), Time = bMoving ? (1 - Duty) / Beat : 0.f;
			// It leaves and meets the floor going the floor's way, so it neither scuffs nor stops short.
			L.From = Swept * L.From;
			const float U2 = U * U, U3 = U2 * U, Give = (0.7f * (U3 - 2 * U2 + U) + U3 - U2) * Hold(Time, 0, 0.3f); // rather less as it leaves, or the leg is pulled out straight behind
			L.Paw = Mix(L.From, Goal, 3 * U2 - 2 * U3) - Going_ * Give;
			const float Up = (bMoving ? (Gait < 1 ? Mix(0.055f, 0.085f, Gait) : Mix(0.085f, 0.13f, Gait - 1)) : 0.045f) * Size, Arc = std::sin(Pi * std::pow(U, 0.85f));
			L.High = Arc; L.Paw.Y = Mix(std::max(Rest.Y, L.From.Y), Rest.Y, Ease(U)) + Up * Arc;
			L.Curl = Mix(L.Curl, (bFore ? 0.8f : 0.6f) * 6.75f * U * (1 - U) * (1 - U) * (0.65f + 0.25f * Gait) * std::min(1.f, 3.2f / Beat), Near(70, Dt));
			if (L.Done >= 1) { L.Phase = 0; L.bSwing = false; L.Paw = Goal; L.Paw.Y = Rest.Y; bFoot |= bMoving && (i == 0 || (i == 3 && Gait < 1.5f)); }
		}
	}

	void HoundGait::Solve(float Dt, const Motion& Move, const BodyPose& Blow)
	{
		const Vec* B = Bind->At; const float Two = 2 * Pi, Beat_ = Legs[2].Phase, Gallop = Hold(Gait - 1, 0, 1) * Going, Trot = Hold(1 - std::fabs(Gait - 1), 0, 1) * Going, Still = 1 - Going, Limp = Ease(Dead), Live = 1 - Limp;
		const float Crouch = (0.085f * Coil - 0.02f * Lunge + 0.03f * Wary * Still + 0.06f * Ease(Move.Crouch)) * Live;
		// Galloping, the back closes up as the hind legs come through and opens as they drive.
		const float Flex = (0.17f * Gallop * std::cos(Two * (Beat_ + 0.06f)) + 0.1f * Coil - 0.1f * Lunge - 0.14f * Leap) * Live;
		const float Nod = 0.07f * Gallop * std::sin(Two * (Beat_ - 0.05f));
		const float Pitch = ((-0.05f * Coil - 0.02f * Lunge - 0.22f * Rear * Lunge) * (1 - Going * 0.5f) + Nod + Blow.RigPitch * 0.7f - 0.12f * Leap * (1 - 0.5f * Aloft)) * Live, Roll = (Blow.RigRoll * 0.7f + 0.025f * (1 - Gait * 0.5f) * Going * std::sin(Two * Beat_)) * Live;
		const float Bob = (0.016f * Trot * std::sin(2 * Two * (Beat_ - 0.1f)) + 0.022f * Gallop * std::sin(Two * (Beat_ + 0.1f)) + 0.0035f * Still * std::sin(T * 2.2f) - Crouch + 0.32f * Ease(Leap) * Aloft + 0.012f * Gallop + 0.05f * Rear * Lunge) * Size;
		const Quat Whole = TurnX(Pitch) * TurnZ(Roll), Rear_ = TurnY(Bend * -0.5f) * TurnX(-Flex), Front = TurnY(Bend * 0.5f) * TurnX(Flex);
		Vec Middle = B[HLoin] + Vec(0, Bob, (-0.09f * Coil + 0.26f * Lunge) * Size * Live);
		const auto Lay = [&]()
		{
			Out.At[HLoin] = Middle; Out.Turn[HLoin] = Whole;
			Out.Turn[HHips] = Whole * Rear_; Out.At[HHips] = Middle + Out.Turn[HHips] * (B[HHips] - B[HLoin]);
			Out.Turn[HRibs] = Whole * Front; Out.At[HRibs] = Middle + Whole * (Front * (B[HRibs] - B[HLoin]));
			for (int i = 0; i < 4; ++i)
			{
				const int Top = Chain[i][0]; const float Dz = Legs[i].Paw.Z - B[Chain[i][3]].Z - (Middle.Z - B[HLoin].Z);
				if (i > 1) { Out.At[Top] = Out.At[HHips] + Out.Turn[HHips] * (B[Top] - B[HHips]); continue; }
				// A dog has no collar bone: the whole blade swings with the leg.
				const int Blade = Top - 1; Out.At[Blade] = Out.At[HRibs] + Out.Turn[HRibs] * (B[Blade] - B[HRibs]);
				Out.Turn[Blade] = Out.Turn[HRibs] * TurnX(Hold(-0.65f * Dz / Fore, -0.34f, 0.42f)); Out.At[Top] = Out.At[Blade] + Out.Turn[Blade] * (B[Top] - B[Blade]);
			}
		};
		Lay();
		// Come down far enough for every paw on the floor to reach it.
		float Short = 0;
		for (int i = 0; i < 4; ++i)
		{
			const int* C = Chain[i]; const float Most = 0.96f * (Length(B[C[1]] - B[C[0]]) + Length(B[C[2]] - B[C[1]]) + Length(B[C[3]] - B[C[2]]));
			const Vec D = Out.At[C[0]] - Legs[i].Paw; const float Flat = D.X * D.X + D.Z * D.Z, High = std::sqrt(std::max(0.01f * Most * Most, Most * Most - Flat));
			const float Weight = Legs[i].bSwing ? 1 - Ease(Legs[i].High * 1.5f) : 1.f; Short = std::max(Short, (D.Y - High) * Weight * (1 - Aloft) * Live);
		}
		Short = std::max(0.f, Short); Sink = Short > Sink ? Mix(Sink, Short, Near(50, Dt)) : Mix(Sink, Short, Near(7, Dt));
		Middle.Y -= Sink; Lay();

		for (int i = 0; i < 4; ++i)
		{
			const int* C = Chain[i]; const bool bFore = i < 2; const float A = Length(B[C[1]] - B[C[0]]), F = Length(B[C[2]] - B[C[1]]), P = Length(B[C[3]] - B[C[2]]);
			const Vec Top = Out.At[C[0]]; Vec Paw = Legs[i].Paw; const Vec Line = Top - Paw; const float Far = Length(Line), All = A + F + P;
			if (Far > 0.995f * All) Paw = Top - Line * (0.995f * All / Far);
			// The last bone lies as it was modelled, tipped as the paw curls, and comes into line with the rest as the leg is stretched.
			const Vec As = B[C[2]] - B[C[3]]; const float Was = Length(B[C[0]] - B[C[3]]) / All, Stretch = Hold((std::min(Far / All, 1.f) - Was) / (1 - Was), 0, 1);
			const Vec Lean = Unit(TurnX(Legs[i].Curl) * As), Way = Unit(Mix(Lean, Unit(Line), 1 - std::pow(1 - Stretch, 1.2f)));
			const Vec Ankle = Paw + Way * P;
			const Vec Gap = Ankle - Top; const float D = Hold(Length(Gap), std::fabs(A - F) + 0.01f * Size, (A + F) * 0.9995f); const Vec Down = Unit(Gap);
			// Elbows point back and knees forward, in line with the body.
			const Quat& Trunk = Out.Turn[bFore ? HRibs : HHips]; const Vec Across = Trunk * Vec(1, 0, 0);
			Vec Pole = Square(Across, Down); if (!bFore) Pole = Pole * -1.f; Pole = Unit(Pole);
			const float Along = (A * A + D * D - F * F) / (2 * D), Out_ = std::sqrt(std::max(0.f, A * A - Along * Along));
			const Vec Joint = Top + Down * Along + Pole * Out_, End = Top + Down * D;
			Out.At[C[1]] = Joint; Out.At[C[2]] = End; Out.At[C[3]] = End - Way * P;
			const auto Turn = [&](int Bone, const Vec& Now, const Vec& Before) { Out.Turn[Bone] = Facing(Now, Across) * Facing(Before, Vec(1, 0, 0)).Inverse(); };
			Turn(C[0], Joint - Top, B[C[1]] - B[C[0]]); Turn(C[1], End - Joint, B[C[2]] - B[C[1]]); Turn(C[2], Way * -1.f, B[C[3]] - B[C[2]]);
			Out.Turn[C[3]] = TurnX(Hold(Legs[i].Curl * 1.1f, 0, 1.2f));
		}

		// The head is held level and looks where it is going, whatever the back does.
		const float Level = -0.75f * (Pitch + Flex), Low = (0.34f * Wary * Still + 0.42f * Gallop + 0.16f * Trot + 0.30f * Coil + 0.15f * Lunge * (1 - Rear) - 0.35f * Leap) * Live;
		const float Worry = Shake * std::sin(T * 46) * 0.35f * Live, Aside = (Turned + Bend) * (1 - 0.6f * Lunge), Glance = 0.1f * Still * (1 - Wary) * std::sin(T * 0.6f) * Live, Tilt = (0.28f * Side * Lunge + 0.5f * Worry) * Live;
		const Quat NeckTurn = TurnY(Aside * 0.45f + Worry * 0.4f) * TurnX(Level * 0.5f + Low + 0.02f * std::sin(T * 2.2f) + 0.1f * Limp);
		Out.Turn[HNeck] = Out.Turn[HRibs] * NeckTurn * TurnY(-0.28f * Side * Limp); Out.At[HNeck] = Out.At[HRibs] + Out.Turn[HRibs] * (B[HNeck] - B[HRibs]);
		Out.Turn[HHead] = Out.Turn[HNeck] * TurnY(Aside * 0.55f + Worry + Glance + 0.26f * Side * Limp) * TurnX(Level * 0.5f - Low * 0.85f + 0.2f * Coil - 0.25f * Lunge + 0.12f * Wary * Still - 0.1f * Snap) * TurnZ(Tilt);
		Out.At[HHead] = Out.At[HNeck] + Out.Turn[HNeck] * (B[HHead] - B[HNeck]);
		const auto Hang = [&](int Bone, int From, const Quat& Turn) { Out.At[Bone] = Out.At[From] + Out.Turn[From] * (B[Bone] - B[From]); Out.Turn[Bone] = Out.Turn[From] * Turn; };
		Hang(HJaw, HHead, TurnX(Wide * std::max(Gape * (1 - Hold(Lunge * 1.4f, 0, 1)), Snap * 1.15f)));
		const float Ear = Flop * 0.55f, Prick = 0.05f * std::sin(T * 1.7f) * Still;
		Hang(HEarL, HHead, TurnX(Ear) * TurnZ(0.25f * std::fabs(Flop) + Prick)); Hang(HEarR, HHead, TurnX(Ear) * TurnZ(-0.25f * std::fabs(Flop) + Prick));
		// The tail wags at its ease, and is held out stiff in a fight.
		const float Wag = (0.22f * Still * (1 - Wary) * std::sin(T * 7) + 0.07f * Going * std::sin(Two * Beat_) + 0.05f * Wary * std::sin(T * 11)) * Live - Bend * 0.4f, Lift = (0.16f * Wary + 0.13f * Gallop + 0.08f * Trot + 0.1f * Lunge + 0.18f * Leap) * Live;
		int From = HHips;
		for (int i = 0; i < 4; ++i)
		{
			const float K = static_cast<float>(i);
			Hang(HTail1 + i, From, TurnY(Wag * (0.7f + 0.3f * K) + 0.2f * Side * Limp) * TurnX(Lift * (i < 2 ? 1.25f : 0.5f) + 0.06f * Gallop * std::sin(Two * Beat_ - K))); From = HTail1 + i;
		}
		if (Dead <= 0) return;
		// It goes over on its side about the middle of its back, and lies as thick as it is.
		const float Over = Hold(Dead * Dead * 1.15f, 0, 1), Lie = Over < 1 ? Over : 1.f, Turn = Side * 1.52f * Lie; const Quat Topple = TurnZ(Turn); const Vec Centre = Middle, At(Centre.X - std::sin(Turn) * 0.2f * Size, Mix(Centre.Y, Bind->Girth * 1.02f, Ease(Lie)), Centre.Z);
		for (int i = 0; i < HoundBoneCount; ++i) { Out.At[i] = At + Topple * (Out.At[i] - Centre); Out.Turn[i] = Topple * Out.Turn[i]; }
		// Whatever would hang through the floor lies along it instead.
		for (Vec& P : Out.At) P.Y = std::max(P.Y, 0.022f * Size * Lie);
	}
}
