#include "EidolonRig.h"

#include <algorithm>
#include <cmath>

namespace Eidolon
{
	const char* const BoneNames[BoneCount] = {
		"Hips", "Spine02", "Spine01", "Spine", "neck", "Head",
		"LeftShoulder", "LeftArm", "LeftForeArm", "LeftHand", "RightShoulder", "RightArm", "RightForeArm", "RightHand",
		"LeftUpLeg", "LeftLeg", "LeftFoot", "LeftToeBase", "RightUpLeg", "RightLeg", "RightFoot", "RightToeBase",
		"LeftForeArmRoll", "RightForeArmRoll"};

#include "Warrior.inl"
#include "Paladin.inl"
#include "Priest.inl"
#include "Mage.inl"
#include "Druid.inl"
#include "Ranger.inl"
#include "Warden.inl"
#include "Guard.inl"
#include "Rusk.inl"
#include "Gristle.inl"
#include "Brannoc.inl"
#include "Ysolde.inl"
#include "Malreth.inl"
#include "Mudgett.inl"
#include "Grole.inl"
#include "Harrow.inl"
#include "Vael.inl"
#include "Watchman.inl"
#include "Gardener.inl"
#include "Groundskeeper.inl"
#include "Potboy.inl"
#include "Housemaid.inl"
#include "Footman.inl"
#include "Sergeant.inl"
#include "Magister.inl"
#include "Chaplain.inl"
#include "Hookwarden.inl"
#include "Bloatwarden.inl"
	const RigBind &WarriorRig = WarriorBind, &PaladinRig = PaladinBind, &PriestRig = PriestBind, &MageRig = MageBind, &DruidRig = DruidBind, &RangerRig = RangerBind, &WardenRig = WardenBind, &GuardRig = GuardBind;
	const RigBind* RigNamed(const char* Name)
	{
		const struct { const char* Name; const RigBind* Bind; } All[] = {{"Warrior", &WarriorBind}, {"Paladin", &PaladinBind}, {"Priest", &PriestBind}, {"Mage", &MageBind}, {"Druid", &DruidBind}, {"Ranger", &RangerBind}, {"Warden", &WardenBind}, {"Guard", &GuardBind},
			{"Rusk", &RuskBind}, {"Gristle", &GristleBind}, {"Brannoc", &BrannocBind}, {"Ysolde", &YsoldeBind}, {"Malreth", &MalrethBind}, {"Mudgett", &MudgettBind}, {"Grole", &GroleBind}, {"Harrow", &HarrowBind}, {"Vael", &VaelBind},
			{"Watchman", &WatchmanBind}, {"Gardener", &GardenerBind}, {"Groundskeeper", &GroundskeeperBind}, {"Potboy", &PotboyBind}, {"Housemaid", &HousemaidBind}, {"Footman", &FootmanBind}, {"Sergeant", &SergeantBind}, {"Magister", &MagisterBind}, {"Chaplain", &ChaplainBind}, {"Hookwarden", &HookwardenBind}, {"Bloatwarden", &BloatwardenBind}};
		for (const auto& One : All) if (std::string(One.Name) == Name) return One.Bind;
		return nullptr;
	}

	Quat Quat::operator*(const Quat& O) const
	{
		return Quat(W * O.X + X * O.W + Y * O.Z - Z * O.Y, W * O.Y - X * O.Z + Y * O.W + Z * O.X, W * O.Z + X * O.Y - Y * O.X + Z * O.W, W * O.W - X * O.X - Y * O.Y - Z * O.Z);
	}
	static Vec Cross(const Vec& A, const Vec& B) { return Vec(A.Y * B.Z - A.Z * B.Y, A.Z * B.X - A.X * B.Z, A.X * B.Y - A.Y * B.X); }
	float Dot(const Vec& A, const Vec& B) { return A.X * B.X + A.Y * B.Y + A.Z * B.Z; }
	float Length(const Vec& V) { return std::sqrt(Dot(V, V)); }
	Vec Quat::operator*(const Vec& V) const { const Vec Q(X, Y, Z), T = Cross(Q, V) * 2.f; return V + T * W + Cross(Q, T); }

	namespace
	{
		const float StandInHip = 0.94f, StandInShoulder = 0.37f, StandInShoulderY = 1.48f, SecondHand = -0.19f;

		float Bound(float V, float Lo, float Hi) { return std::max(Lo, std::min(Hi, V)); }
		Vec Unit(const Vec& V, const Vec& Or) { const float L = Length(V); return L > 1e-5f ? V * (1.f / L) : Or; }
		Quat Unit(const Quat& Q) { const float L = std::sqrt(Q.X * Q.X + Q.Y * Q.Y + Q.Z * Q.Z + Q.W * Q.W); return Quat(Q.X / L, Q.Y / L, Q.Z / L, Q.W / L); }
		Quat About(const Vec& Axis, float A) { const float S = std::sin(A * 0.5f); return Quat(Axis.X * S, Axis.Y * S, Axis.Z * S, std::cos(A * 0.5f)); }
		Quat Rx(float A) { return About(Vec(1, 0, 0), A); }
		Quat Ry(float A) { return About(Vec(0, 1, 0), A); }
		Quat Rz(float A) { return About(Vec(0, 0, 1), A); }
		Quat Mix(const Quat& A, const Quat& B, float K)
		{
			const float S = A.X * B.X + A.Y * B.Y + A.Z * B.Z + A.W * B.W < 0 ? -K : K, J = 1.f - K;
			return Unit(Quat(A.X * J + B.X * S, A.Y * J + B.Y * S, A.Z * J + B.Z * S, A.W * J + B.W * S));
		}
		/** Shortest turn from one direction to another. */
		Quat Between(const Vec& A, const Vec& B)
		{
			const float D = Dot(A, B);
			if (D < -0.9999f) return About(Vec(1, 0, 0), 3.14159265f);
			const Vec C = Cross(A, B);
			return Unit(Quat(C.X, C.Y, C.Z, 1.f + D));
		}
		/** The part of V square to Axis. */
		Vec Square(const Vec& V, const Vec& Axis, const Vec& Or) { return Unit(V - Axis * Dot(V, Axis), Or); }
		/** The turn that takes direction A to B while keeping side vector SA on SB. The sides need not be square to the directions. */
		Quat Align(const Vec& A, const Vec& SA, const Vec& B, const Vec& SB)
		{
			// Go by way of a third direction if the two are nearly opposite, where the shortest turn is not certain.
			const Vec Mid = Square(SA, A, Vec(1, 0, 0));
			const Quat First = Dot(A, B) < -0.8f ? Between(Mid, B) * Between(A, Mid) : Between(A, B);
			const Vec Now = Square(First * SA, B, Vec(1, 0, 0)), Want = Square(SB, B, Now);
			return About(B, std::atan2(Dot(Cross(Now, Want), B), Dot(Now, Want))) * First;
		}
		/**
		 * Which way an elbow points for an arm lying along Dir: back when it hangs, down when it reaches out, forward when it is overhead.
		 * Any such rule has to flip somewhere. This one flips where the hand would be inside the back.
		 */
		Vec ElbowWay(const Vec& Dir, float Side) { return Between(Vec(Side * 0.503f, 0.503f, 0.704f), Dir) * Vec(Side * 0.45f, -0.89f, 0.f); }
		/** Middle joint of a two-part limb reaching from A towards End, which is pulled in if it is too far away. */
		Vec Bend(const Vec& A, Vec& End, float Upper, float Lower, const Vec& Way, float Most = 0.998f)
		{
			const Vec To = End - A;
			// Muscle stops a limb from folding quite shut: 143 degrees is as far as an elbow or a knee will go.
			const float Far = Upper + Lower, D = Bound(Length(To), std::sqrt(Upper * Upper + Lower * Lower - 1.597f * Upper * Lower), Far * Most);
			const Vec Dir = Unit(To, Vec(0, -1, 0));
			End = A + Dir * D;
			const float Along = (Upper * Upper - Lower * Lower + D * D) / (2.f * D), Out = std::sqrt(std::max(0.f, Upper * Upper - Along * Along));
			return A + Dir * Along + Square(Way, Dir, Vec(0, 0, 1)) * Out;
		}
	}

	/** From ankle to ball of the foot, flat on the floor. Under a long robe the modeller could not see the feet and sometimes pointed the toes inwards or sideways: then go by the other foot, or by most people's. */
	static Vec ToeOf(const RigBind& Bind, int Foot)
	{
		const auto Sound = [&](int i) { const Vec T = Bind.At[i ? BToeR : BToeL] - Bind.At[i ? BFootR : BFootL]; const float Out = std::atan2(i ? -T.X : T.X, T.Z); return Out > -0.05f && Out < 0.7f && std::hypot(T.X, T.Z) > 0.05f; };
		const Vec Own = Bind.At[Foot ? BToeR : BToeL] - Bind.At[Foot ? BFootR : BFootL];
		if (Sound(Foot)) return Own;
		const Vec Other = Bind.At[Foot ? BToeL : BToeR] - Bind.At[Foot ? BFootL : BFootR];
		return Sound(1 - Foot) ? Vec(-Other.X, Other.Y, Other.Z) : Vec(Foot ? -0.022f : 0.022f, Own.Y, 0.1f);
	}

	void SolveRig(const RigBind& Bind, const BodyPose& P, RigPose& Out, RigMemory* Memory, float Dt)
	{
		const bool bRecall = Memory && Memory->bSet && Dt > 0.f && Dt < 0.2f;
		RigMemory Now;
		const Vec* B = Bind.At;
		const float* V = P.Row.V;
		// Between blows a two-handed fighter squares up behind his weapon.
		const float Ward = P.Ready * P.Two * (1.f - P.Brute);
		// A brute's body is wider and far deeper than a hero's.
		const float Big = P.Brute, Wider = 1.f + 0.5f * Big, Deeper = 1.f + 0.75f * Big, Legs = P.Legs > 0.f ? P.Legs : 1.f;
		const float Drawn = std::fabs(P.Draw), Level = P.Level * (1.f - P.Carry) * (1.f - Drawn);
		// Nor does he coil further than lets both hands reach the shoulder he draws back over.
		const float Squared = P.TorsoY + (0.12f - 0.06f * P.ArmSwing - P.TorsoY) * Ward, Aside = P.bArcher ? -0.3f - 0.85f * P.Aim : 0.f, Yaw = Squared + (Bound(Squared, -0.35f, 0.4f) - Squared) * Drawn + Aside; // an archer stands side-on
		const Quat Rig = Rx(P.RigPitch) * Ry(V[13]) * Rz(P.RigRoll), Twist = Ry(Yaw) * Rx(P.TorsoX) * Rz(P.TorsoZ);
		const Vec RigAt = Vec(P.HipX, -P.HipDrop - std::min(0.f, V[11]) * 0.6f, P.RigZ) * Legs;
		const auto Place = [&](int Bone, int Parent, const Quat& Turn) { Out.At[Bone] = Out.At[Parent] + Out.Turn[Parent] * (B[Bone] - B[Parent]); Out.Turn[Bone] = Turn; };

		// Hips and spine. The twist is shared out from the hips to the chest.
		const Quat HipTurn = Ry(Yaw * (P.bArcher ? 0.6f : 0.35f) + P.HipYaw - P.ArmSwing * (0.08f + 0.1f * P.Jog)) * Rx(P.TorsoX * 0.25f) * Rz(P.TorsoZ * 0.3f + P.HipRoll);
		Out.At[BHips] = RigAt + Rig * (B[BHips] - Vec(0, P.TorsoDrop, 0));
		Out.Turn[BHips] = Rig * HipTurn;
		Place(BSpine1, BHips, Rig * Mix(HipTurn, Twist, 0.33f));
		Place(BSpine2, BSpine1, Rig * Mix(HipTurn, Twist, 0.67f));
		const Quat Chest = Rig * Twist;
		Place(BChest, BSpine2, Chest);
		const Quat Look = Rx(P.HeadX) * Ry(P.HeadY - (Yaw - Aside - P.TorsoY) * 0.8f - Aside * (0.85f + 0.1f * P.Aim));
		Place(BNeck, BChest, Chest * Mix(Quat(), Look, 0.4f));
		Place(BHead, BNeck, Chest * Look);

		// Legs bend to put each foot where the footwork has it, rolling over the ball of the foot.
		for (int i = 0; i < 2; ++i)
		{
			const int Thigh = i ? BThighR : BThighL, Shin = Thigh + 1, Foot = Thigh + 2, Toe = Thigh + 3;
			const FootPose& F = P.Foot[i];
			const Vec Ahead(0, 0, 1), Sole = ToeOf(Bind, i), Splay(Sole.X, 0, Sole.Z);
			const Quat Face = Ry(F.Yaw), Flat = Face * Ry(-std::atan2(Splay.X, Splay.Z)); // the model's feet point outwards a little
			Place(Thigh, BHips, Quat());
			const float Upper = Length(B[Shin] - B[Thigh]), Lower = Length(B[Foot] - B[Shin]);
			const Vec Front = Unit(Out.Turn[BHips] * Vec(i ? -0.12f : 0.12f, 0, 1) + Face * Ahead, Ahead);
			// A knee bends about the line across the hips: to the front under him, and upwards once the leg is raised in front.
			const Vec Lateral = Unit(Cross(Vec(0, 1, 0), Front), Vec(1, 0, 0));
			float Pitch = F.Pitch;
			Quat Tilt; Vec At, Knee, Bow;
			for (int Pass = 0; Pass < 4; ++Pass)
			{
				Tilt = Face * Rx(Pitch) * Face.Inverse();
				const Vec Ball(F.X * Legs, B[Foot].Y + Sole.Y + (F.Y + std::max(0.f, -std::sin(Pitch)) * 0.17f) * Legs, F.Z * Legs);
				At = Ball - Tilt * (Flat * Sole);
				Bow = Cross(Unit(At - Out.At[Thigh], Vec(0, -1, 0)), Lateral);
				Knee = Bend(Out.At[Thigh], At, Upper, Lower, Bow, 0.975f);
				// An ankle points the toes 52 degrees down from square, or lifts them 30, and then the heel has to come down or up to suit.
				const float Point = 1.5708f - std::acos(Bound(Dot(Unit(At - Knee, Ahead), Tilt * (Face * Ahead)), -1.f, 1.f)), Over = Point - Bound(Point, -0.52f, 0.91f);
				if (std::fabs(Over) < 0.01f) break;
				Pitch -= Over * 0.8f;
			}
			// Both halves of the leg turn about one hinge. Going by which way is forward instead would spin the shin round as the heel comes up level behind him.
			const Vec Leg = Unit(At - Out.At[Thigh], Vec(0, -1, 0)), Hinge = Unit(Cross(Square(Bow, Leg, Ahead), Leg), Vec(1, 0, 0)), Pin(1, 0, 0);
			Out.Turn[Thigh] = Align(Unit(B[Shin] - B[Thigh], Ahead), Pin, Unit(Knee - Out.At[Thigh], Ahead), Hinge);
			Out.At[Shin] = Knee;
			Out.Turn[Shin] = Align(Unit(B[Foot] - B[Shin], Ahead), Pin, Unit(At - Knee, Ahead), Hinge);
			Out.At[Foot] = At;
			Out.Turn[Foot] = Tilt * Flat;
			const float Curl = Pitch > 0.f ? Pitch * std::min(0.9f, F.Y * 7.f) : Pitch; // toes stay flat on the floor as the heel leaves it
			Place(Toe, Foot, Face * Rx(Curl) * Face.Inverse() * Flat);
		}

		// The weapon goes where the animator swings it, then is drawn in to where both hands can hold it.
		const Vec Waist = RigAt + Rig * Vec(0, StandInHip - P.TorsoDrop, 0);
		const auto Reach = [&](int i) { const int U = i ? BArmR : BArmL; return Length(B[U + 1] - B[U]) + Length(B[U + 2] - B[U + 1]) + Length(Bind.Grip[i]) * 1.f; };
		const Quat ArmTurn[2] = {Ry(V[8]) * Rx(V[7]) * Rz(V[9]), Ry(V[4]) * Rx(V[3]) * Rz(V[5])};
		Vec Goal[2];
		// An archer's bow and string: the middle of the grip, the way the arrow points, the way the top limb points, and where the string is held.
		Vec Aim, Limb;
		const auto Bow = [&](const Vec& Shoulder)
		{
			const float K = P.Aim, W = P.ArmSwing * (1.f - K);
			// At rest it hangs low across her, arrow on the string and pointing at the ground. To shoot it comes up level with her eye.
			Aim = Unit(Vec(0.15f, -0.6f, 0.78f) * (1.f - K) + Vec(0, 0.02f, 1) * K, Vec(0, 0, 1));
			Limb = Square(Vec(-0.75f, 0.9f, 0.f) * (1.f - K) + Vec(-0.1f, 1, 0) * K, Aim, Vec(0, 1, 0));
			const Vec Off = Limb * 0.052f + Cross(Limb, Aim) * 0.019f; // the arrow lies over her hand, against the left side of the bow
			const Vec Jaw = Rig.Inverse() * (Out.At[BHead] - RigAt) + Vec(-0.05f, 0.012f, 0.105f), S = Rig.Inverse() * (Shoulder - RigAt);
			// The bow arm goes out straight along the line of the arrow.
			const Vec From = Jaw - Off - S; const float Long = Reach(0) * 0.95f, B1 = Dot(From, Aim), Far = -B1 + std::sqrt(std::max(0.f, B1 * B1 - Dot(From, From) + Long * Long));
			const Vec Low = Rig.Inverse() * (Out.At[BHips] - RigAt) + Vec(0.14f, 0.06f + 0.012f * std::fabs(W) + 0.1f * P.Loft, 0.38f + 0.03f * W);
			const Vec High = Jaw + Aim * Far - Off;
			const Vec At = Low + (High - Low) * K + Vec(0, 0, 0.08f) * (4.f * K * (1.f - K));
			const Vec Slack = At + Limb * 0.052f - Aim * 0.146f, Full = High + Off - Aim * Far;
			const Vec Tug = Slack + (Full - Slack) * P.Pull;
			Aim = Rig * Unit(At + Off - Tug, Aim); Limb = Rig * Limb;
			Limb = Square(Limb, Aim, Limb);
			Goal[0] = RigAt + Rig * At; Goal[1] = RigAt + Rig * Tug;
		};
		for (int i = 0; i < 2; ++i)
		{
			const float Side = i ? -1.f : 1.f;
			const int Collar = i ? BShoulderR : BShoulderL;
			Goal[i] = Waist + Chest * (Vec(Side * StandInShoulder, StandInShoulderY - StandInHip, 0) + ArmTurn[i] * Vec(0, -0.64f, 0.05f));
			if (Big > 0.f) Goal[i] = Out.At[BChest] + Chest * (B[Collar + 1] - B[BChest] + ArmTurn[i] * Vec(0, -0.84f, 0.06f));
			if (P.bArcher) Bow(i ? Out.At[BArmL] : Out.At[BChest] + Chest * (B[BArmL] - B[BChest]));
			// The collar bone follows a raised arm part of the way.
			const Vec Rest = Chest * Vec(Side, 0, 0);
			const Vec Way = Unit(Goal[i] - (Out.At[BChest] + Chest * (B[Collar + 1] - B[BChest])), Rest);
			const Quat Shrug = Mix(Quat(), Between(Rest, Unit(Rest + Way * (0.35f + 0.3f * P.Two) + Chest * Vec(0, 0.12f, 0), Rest)), 0.8f);
			Place(Collar, BChest, Shrug * Chest);
			Out.At[Collar + 1] = Out.At[Collar] + Out.Turn[Collar] * (B[Collar + 1] - B[Collar]);
		}
		// Arms fold in the wind-up and whip out straight into the blow.
		const float Stretch = 0.78f + std::max(0.22f * P.Reach, 0.18f * P.Ready);
		Vec Held = Out.At[BArmR] + Rig * (Ry(P.Lead) * (Rig.Inverse() * (Goal[1] - Out.At[BArmR]))) * Stretch;
		if (Ward > 0.f)
		{
			// On guard the sword stands straight out in front, splitting him down the middle, and rides his stride.
			const Vec At = RigAt + Rig * Vec(-RigAt.X, 1.18f - 0.03f * std::fabs(P.ArmSwing) + 0.1f * P.Loft, 0.46f + 0.02f * P.ArmSwing);
			Held = Held + (At - Held) * Ward;
		}
		if (P.Carry > 0.f)
		{
			const Vec At = Out.At[BArmR] + Chest * Vec(-0.02f, -0.17f - 0.012f * std::fabs(P.ArmSwing) + 0.03f * P.Loft, 0.33f + 0.025f * P.ArmSwing);
			Held = Held + (At - Held) * P.Carry;
		}
		// With a shield: arms easy at his sides, or the shield up in front and the weapon cocked by the shoulder.
		const float Solo = std::max(P.One * P.Ready, Big * std::max(P.Ready, P.Fist));
		const auto Stance = [&](const Vec& Easy, const Vec& Wary) { return Easy + (Wary - Easy) * P.Wary; };
		if (Solo > 0.f)
		{
			const float K = P.ArmSwing * (1.f - 0.6f * P.Wary);
			const Vec At = Out.At[BArmR] + Chest * (Big > 0.f ? Stance(Vec(-0.24f, -0.74f, 0.14f + 0.1f * K), Vec(-0.24f, -0.42f, 0.4f + 0.05f * K)) : Stance(Vec(-0.1f, -0.38f, 0.26f + 0.05f * K), Vec(-0.2f, -0.1f, 0.37f + 0.04f * K)));
			Held = Held + (At + Chest * (Vec(-0.06f, 0.5f, -0.12f) * P.Hail + (P.Loft > 0.f ? Vec(-0.15f, 0.1f, 0.2f) : Vec(0.03f, 0.f, 0.22f)) * P.Loft) - Held) * Solo;
		}
		if (Drawn > 0.f)
		{
			// Wound up: hands by the shoulder he draws back over.
			const Vec At = P.Draw > 0.f ? Out.At[BArmL] + Chest * (Vec(-0.03f, 0.2f, 0.13f) + Vec(-0.04f, -0.07f, 0.13f) * P.One + Vec(-0.12f, -0.18f, 0.4f) * Big) : Out.At[BArmR] + Chest * (Vec(-0.02f, 0.27f, 0.05f) + Vec(-0.1f, 0.05f, 0.f) * Big);
			Held = Held + (At - Held) * Drawn;
		}
		Held.Y += (RigAt.Y + 1.1f - Held.Y) * Level;
		if (Big > 0.f && P.Two < 1.f)
		{
			// So long a blade must finish above and in front of the leg he steps out on.
			const float Low = std::max(0.f, RigAt.Y + 1.36f - Held.Y) * (1.f - P.Two) * (1.f - Solo);
			const float Back = Solo * (1.f - Solo) * 4.f; // and be lifted over his knees on its way back
			Held = Held + Vec(0, Low + 0.2f * Back, Low * 0.6f + 0.12f * Back);
		}

		// Wrists are locked, so the leading forearm decides where the sword points.
		Vec Haft, Palm;
		const auto Point = [&](const Vec& Fore)
		{
			const Quat Lean = Between(Vec(0, 0, 1), Chest.Inverse() * Fore);
			const Vec Up = Chest * (Lean * Vec(0, 1, 0)), Left = Chest * (Lean * Vec(1, 0, 0));
			float Lag = P.Lag + ((P.Draw > 0.f ? 0.8f : 0.f) - P.Lag) * Drawn;
			if (Level > 0.f)
			{
				// Of the ways the blade can lie at that angle to the arm, take the one that is flat to the ground.
				const float Tall = std::sqrt(Up.Y * Up.Y + Left.Y * Left.Y) + 1e-4f, Turned = std::acos(Bound(-Fore.Y / (std::tan(P.Cock) * Tall), -1.f, 1.f));
				Lag += (std::atan2(Left.Y, Up.Y) + (Lag < 0.f ? -Turned : Turned) - Lag) * Level;
			}
			const Vec Side = Up * std::cos(Lag) + Left * std::sin(Lag);
			Vec Way = Fore * std::cos(P.Cock) + Side * std::sin(P.Cock);
			if (Big > 0.f && Way.Y < -0.12f) Way = Unit(Vec(Way.X, 0, Way.Z), Vec(0, 0, 1)) * 0.98f + Vec(0, -0.12f - 0.1f * (1.f - std::exp((Way.Y + 0.12f) * 4.f)), 0); // nor may it go through the floor
			const Vec Flat = Unit(Vec(Way.Z, 0, -Way.X), Side); // a level cut needs the blade gripped level too
			Out.WeaponTurn = Align(Vec(0, 0, 1), Vec(0, 1, 0), Way, Side + (Flat * (Dot(Flat, Side) < 0.f ? -1.f : 1.f) - Side) * Level) * Rz(P.Roll);
			if (Ward > 0.f) Out.WeaponTurn = Mix(Out.WeaponTurn, Rig * Rx(-0.6f - 0.05f * P.ArmSwing), Ward);
			if (Solo > 0.f)
			{
				const Vec Way1 = Unit(Big > 0.f ? Stance(Vec(0.05f, -0.3f, 0.95f), Vec(0.2f, 0.72f, 0.62f)) : Stance(Vec(-0.06f, 0.97f, 0.1f), Vec(0.08f, 0.93f, -0.05f)), Vec(0, 0, 1));
				Out.WeaponTurn = Mix(Out.WeaponTurn, Chest * Align(Vec(0, 0, 1), Vec(0, 1, 0), Way1, Big > 0.f ? Vec(0, 1, -0.4f) : Vec(0, 0.2f, -1)), Solo);
			}
			if (P.Carry > 0.f)
			{
				// Resting on the right shoulder: hand in front of the chest, blade up and back over the collar.
				const Vec Back = Unit(Vec(-0.1f, 0.6f, -0.78f), Vec());
				Out.WeaponTurn = Mix(Out.WeaponTurn, Chest * Align(Vec(0, 0, 1), Vec(0, 1, 0), Back, Square(Vec(0, 1, 0), Back, Vec())) * Rz(0.9f), P.Carry);
			}
			if (bRecall)
			{
				// Steel has weight: it only whips round once a blow is let go.
				const Quat Before = Chest * Memory->Weapon, Off = Before.Inverse() * Out.WeaponTurn;
				const float Angle = 2.f * std::acos(Bound(std::fabs(Off.W), 0.f, 1.f)), Most = (P.bLoosed ? 75.f : 34.f) * Dt;
				if (Angle > Most) Out.WeaponTurn = Mix(Before, Out.WeaponTurn, Most / Angle);
			}
			Now.Weapon = Chest.Inverse() * Out.WeaponTurn;
			Haft = Out.WeaponTurn * Vec(0, 0, 1);
			Palm = Side * -1.f + (Out.WeaponTurn * Vec(0, -1, 0) + Side) * Ward; // the way the fists face round the handle
		};
		const auto Within = [&](const Vec& Spot, int i) // how far Spot has to move to be in reach of hand i
		{
			const Vec To = Spot - Out.At[i ? BArmR : BArmL];
			const float D = Length(To), Most = Reach(i) * 0.96f, Least = 0.24f + 0.14f * Big;
			return To * (D > Most ? Most / D - 1.f : D < Least ? Least / std::max(D, 0.01f) - 1.f : 0.f);
		};
		const auto Clear = [&](const Vec& Spot) // how far Spot has to move for a fist there to miss the body
		{
			const Vec L = Chest.Inverse() * (Spot - Out.At[BChest]);
			if (L.Y > 0.12f || L.Y < -0.75f - 0.2f * Big) return Vec();
			const float K = std::sqrt(L.X * L.X / (0.27f * 0.27f * Wider * Wider) + L.Z * L.Z / (0.23f * 0.23f * Deeper * Deeper));
			return K >= 1.f ? Vec() : Chest * (Vec(L.X, 0, L.Z + 0.02f) * (1.f / std::max(K, 0.15f) - 1.f));
		};
		// The left arm has to come round the front of the body to reach the handle, so its hand may not go back past the belly.
		const auto Before = [&](const Vec& Spot)
		{
			const Vec L = Chest.Inverse() * (Spot - Out.At[BChest]);
			const float Low = Bound((0.2f - L.Y) / 0.15f, 0.f, 1.f) * Bound((0.3f - L.X) / 0.15f, 0.f, 1.f);
			Vec Push(0, 0, std::max(0.f, 0.27f * Deeper - L.Z) * Low);
			// Nor may the arm lie across the chest on its way there.
			const Vec S = Chest.Inverse() * (Out.At[BArmL] - Out.At[BChest]);
			for (float K : {0.4f, 0.55f, 0.7f})
			{
				const Vec M = S + (L - S) * K;
				if (M.Y > 0.12f) continue;
				const float Side = Bound(M.X / (0.26f * Wider), -1.f, 1.f), Front = 0.18f * Deeper * std::sqrt(1.f - Side * Side) * Bound((0.12f - M.Y) / 0.08f, 0.f, 1.f);
				Push.Z = std::max(Push.Z, (Front - M.Z) / K);
			}
			return Chest * Push;
		};
		const Vec Wanted = Held, Flung = Out.At[BArmL] + (Goal[0] - Out.At[BArmL]) * 0.85f;
		const auto Settle = [&](const Vec& Fore)
		{
			if (P.bArcher) { Haft = Limb; Palm = Vec(); return; } // both fists close round something upright: the bow, and the string
			Point(Fore);
			Held = Wanted;
			for (int Pass = 0; Pass < 14; ++Pass)
			{
				Held = Held + Clear(Held);
				Held = Held + (Clear(Held + Haft * SecondHand) + Before(Held + Haft * SecondHand) * (1.f - Drawn) * std::min(1.f, (13 - Pass) * 0.12f)) * P.Two; // reach has the last word
				Held = Held + Within(Held, 1);
				Held = Held + Within(Held + Haft * SecondHand, 0) * P.Two;
			}
			if (bRecall)
			{
				const Vec Last = Out.At[BChest] + Chest * Memory->Held, Off = Held - Last;
				const float Far = Length(Off), Most = (P.bLoosed ? 45.f : 10.f) * Dt;
				if (Far > Most) Held = Last + Off * (Most / Far);
			}
			Now.Held = Chest.Inverse() * (Held - Out.At[BChest]);
			Goal[1] = Held;
			{
				// The free left arm: thrown out for balance, or pumping with the stride.
				const float K = P.ArmSwing, Big = 0.75f + 0.25f * P.Jog;
				const Vec Pump = Out.At[BArmL] + Chest * Vec(0.075f - 0.045f * std::max(0.f, -K) * Big + 0.03f * std::max(0.f, K), -0.39f - 0.11f * (1.f - P.Jog) + (0.13f * std::max(0.f, -K) - 0.08f * std::max(0.f, K)) * Big, 0.13f - 0.05f * (1.f - P.Jog) - (K > 0.f ? 0.17f : 0.25f) * K * Big);
				const Vec Hang = Out.At[BArmL] + Vec(0.045f, -0.625f, 0.01f) + Chest * Vec(0, 0, 0.03f);
				const Vec Thrown = Chest * (P.Loft > 0.f ? Vec(0.22f, 0.27f, 0.12f) : Vec(-0.05f, -0.02f, 0.3f)) * P.Loft; // up and out in a jump, back before one
				const Vec Free = Flung + (Pump + (Hang - Pump) * P.Rest + Thrown - Flung) * P.Carry;
				if (P.One > 0.f)
				{
					// The shield arm: bent at his side, or across in front of him.
					const float Pumped = K * (1.f - 0.7f * P.Wary);
					Goal[0] = Out.At[BArmL] + Chest * Stance(Vec(0.13f, -0.4f, 0.25f - 0.1f * Pumped), Vec(-0.1f, -0.2f + 0.14f * P.Jog, 0.4f - 0.03f * Pumped)) + Rig * Vec(0, 0.05f, P.Shove > 0.f ? 0.24f : 0.16f) * P.Shove + Chest * Vec(0, 0.03f, 0.16f) * std::max(0.f, P.TorsoX - 0.1f) + Chest * Vec(0.28f, -0.07f, -0.2f) * P.Open + Chest * Vec(0.08f, 0.12f, 0.f) * P.Loft; // clear of his thigh as he leans into a blow
					return;
				}
				if (Big > 0.f)
				{
					// His empty hand hangs like an ape's, or is held out ready to grab.
					const Vec Easy = Out.At[BArmL] + Chest * (Stance(Vec(0.22f, -0.76f, 0.1f - 0.16f * K), Vec(0.2f, -0.46f, 0.46f - 0.08f * K)) + Vec(0.1f, 0.2f, 0.f) * std::max(0.f, P.Loft));
					const Vec Loose = Flung + (Easy - Flung) * P.Ready;
					Goal[0] = Loose + (Held + Haft * SecondHand - Loose) * P.Two;
					Goal[0] = Goal[0] + Clear(Goal[0]) * (1.f - P.Two);
					return;
				}
				Goal[0] = Free + (Held + Haft * SecondHand - Free) * P.Two;
				Goal[0] = Goal[0] + Clear(Goal[0]) * (1.f - P.Two);
			}
		};

		Quat Spare; // how far the right wrist was kept from bending, which the weapon has to go along with
		const auto Arms = [&]
		{
			for (int i = 0; i < 2; ++i)
			{
				const int Upper = i ? BArmR : BArmL, Fore = Upper + 1, Hand = Upper + 2;
				const float Side = i ? -1.f : 1.f, UL = Length(B[Fore] - B[Upper]), FL = Length(B[Hand] - B[Fore]);
				const Vec Shoulder = Out.At[Upper], Down(0, -1, 0);
				const float Hold = i || P.bArcher ? 1.f : P.Two;
				const Vec Natural = Chest * ElbowWay(Unit(Chest.Inverse() * (Goal[i] - Shoulder), Down), Side);
				// Both elbows go to the side away from the blade, so that neither forearm has to twist.
				const Vec Line = Unit(Goal[i] - Shoulder, Down);
				const Vec Clean = Natural - Square(Haft, Line, Natural) * (Hold * (1.f - P.Carry) * 0.8f * (i ? 1.f - std::min(1.f, std::max(0.f, P.Lag)) * 1.8f : Bound(1.2f - 1.4f * Dot(Haft, Line), 0.f, 1.f)));
				Vec Way = Unit(Clean * (1.f - Drawn) + Chest * (i ? Vec(P.Draw > 0.f ? 0.f : -0.45f, -0.1f, 1.f) : Vec(P.Draw > 0.f ? 0.45f : 0.1f, -0.4f, 1.f)) * Drawn + (Chest * (i ? Vec(-0.35f, -0.93f, -0.1f) : Vec(0.2f, -0.5f, -0.85f)) - Clean) * P.Carry, Natural);
				if (!i && Ward > 0.f) Way = Unit(Way + (Chest * Vec(0.35f, -0.9f, -0.5f) - Way) * (Ward * (1.f - Drawn)), Way); // on guard the left elbow hangs by his ribs, under the handle
				if (P.One > 0.f) Way = Unit(Way + (Chest * (i ? Stance(Vec(-0.35f, -0.1f, -1), Vec(-0.6f, -0.8f, -0.3f)) : Stance(Vec(0.12f, -0.4f, -1), Vec(0.35f, -0.9f, -0.1f)) + Vec(1.f, 0.4f, 0) * std::max(0.f, P.Shove) + Vec(0.2f, 0, -0.6f) * P.Open) - Way) * (i ? Solo : 1.f), Way);
				if (Big > 0.f) Way = Unit(Way + (Chest * (i ? Vec(-0.75f, -0.25f, -0.75f) : Vec(0.4f, -0.7f, -0.6f)) - Way) * (i ? Solo : 1.f - P.Two), Way);
				if (P.bArcher) Way = Unit(i ? Chest * Vec(-0.55f, -0.75f, -0.45f) * (1.f - P.Aim) + Rig * Vec(-0.45f, -0.12f, -1.f) * P.Aim : Chest * Vec(0.55f, -0.7f, -0.45f) * (1.f - P.Aim) + Rig * Vec(1.f, -0.45f, 0.f) * P.Aim, Natural);
				// The wrist depends on how the hand turns and the hand on the forearm, so settle them together.
				Vec Fly = Unit(Goal[i] - Shoulder, Down), Elbow, Wrist;
				Quat Turn;
				// The elbow swings round the line from shoulder to hand no faster than an arm can turn, starting from where that line carried it.
				Vec Was;
				if (bRecall) Was = Square(Between(Chest * Memory->Line[i], Line) * (Chest * Memory->Way[i]), Line, Way);
				const auto Steady = [&]
				{
					Way = Square(Way, Line, Natural);
					if (!bRecall) return;
					const float Off = std::atan2(Dot(Cross(Was, Way), Line), Dot(Was, Way)), Most = (P.bLoosed ? 24.f : 13.f) * Dt;
					if (std::fabs(Off) > Most) Way = About(Line, Bound(Off, -Most, Most)) * Was;
				};
				Steady();
				for (int Pass = 0; Pass < 7; ++Pass)
				{
					if (Hold < 1.f)
					{
						// An empty hand hangs with its thumb to the front, or up once the arm is raised. In line with the arm neither means anything, and the thumb lies opposite the elbow.
						const Vec Thumb = P.One > 0.f ? Chest * Vec(0, 1, 0) : Chest * Vec(-Side * 0.25f * P.Carry, 0.3f + 0.6f * P.Carry, 1), Part = Thumb - Fly * Dot(Thumb, Fly);
						const float K = P.One > 0.f ? 1.f : Bound((Length(Part) - 0.25f) / 0.45f, 0.f, 1.f);
						Turn = Align(Bind.Along[i], Bind.Haft[i], Fly, Unit(Unit(Part, Thumb) * K - Square(Way, Fly, Thumb) * (1.f - K), Thumb));
					}
					if (Hold > 0.f)
					{
						const Vec Across = Fly - Haft * Dot(Fly, Haft);
						// With the handle in line with the forearm the hand could lie any way round it, so the pull of the palm fades out rather than fight the arm over it.
						const float Lined = i ? 0.f : Bound(1.f - Length(Across) / 0.3f, 0.f, 1.f);
						Quat Grasp = Align(Bind.Haft[i], Bind.Along[i], Haft, Across + Palm * (0.15f * (1.f - Lined) * (1.f - P.Carry)));
						if (bRecall)
						{
							// A fist slides round the handle only so fast.
							const Quat Before = Between(Chest * Memory->Haft, Haft) * (Chest * Memory->Grasp[i]);
							const Vec From = Square(Before * Bind.Along[i], Haft, Fly), To = Square(Grasp * Bind.Along[i], Haft, Fly);
							const float Off = std::atan2(Dot(Cross(From, To), Haft), Dot(From, To)), Most = (P.bLoosed ? 30.f : 20.f) * Dt;
							if (std::fabs(Off) > Most) Grasp = About(Haft, Bound(Off, -Most, Most) - Off) * Grasp;
						}
						Now.Grasp[i] = Chest.Inverse() * Grasp;
						// The handle lies slantwise across the palm, which keeps the wrist nearly straight.
						const Vec Points = Grasp * Bind.Along[i];
						const float Off = std::acos(Bound(Dot(Points, Fly), -1.f, 1.f));
						Grasp = Mix(Quat(), Between(Points, Fly), std::min(0.6f, 0.6f / std::max(0.01f, Off)) * Bound((2.7f - Off) / 0.9f, 0.f, 1.f)) * Grasp;
						Turn = Hold < 1.f ? Mix(Turn, Grasp, Hold) : Grasp;
					}
					if (bRecall && Hold < 1.f)
					{
						// A loose hand turns over no quicker than a wrist can.
						const Quat Before = Between(Chest * Memory->Fore[i], Fly) * (Chest * Memory->Hand[i]), Off = Before.Inverse() * Turn;
						const float Angle = 2.f * std::acos(Bound(std::fabs(Off.W), 0.f, 1.f)), Most = (16.f + 60.f * Hold) * Dt;
						if (Angle > Most) Turn = Mix(Before, Turn, Most / Angle);
					}
					{
						// A wrist will not bend much past 50 degrees. Short of that the handle shifts in the fist.
						const Vec Points = Turn * Bind.Along[i];
						const float Off = std::acos(Bound(Dot(Points, Fly), -1.f, 1.f)), Most = 0.7f, Give = 0.25f;
						const Quat Back = Off > Most ? Mix(Quat(), Between(Points, Fly), (Off - Most - Give * std::tanh((Off - Most) / Give)) / Off) : Quat();
						Turn = Back * Turn;
						if (i) Spare = Back;
					}
					Wrist = Goal[i] - Turn * Bind.Grip[i];
					Elbow = Bend(Shoulder, Wrist, UL, FL, Way);
					// Lift the elbow away from the ribs until the whole arm misses the body.
					Vec Push;
					for (const Vec& Point : {Shoulder + (Elbow - Shoulder) * 0.75f, Elbow, Elbow + (Wrist - Elbow) * 0.35f, Elbow + (Wrist - Elbow) * 0.7f})
					{
						const Vec L = Chest.Inverse() * (Point - Out.At[BChest]);
						const float Wide = (0.25f + 0.03f * Hold) * Wider, K = std::sqrt(L.X * L.X / (Wide * Wide) + L.Z * L.Z / (0.235f * 0.235f * Deeper * Deeper)); // a free arm may brush his side
						if (K < 1.f && L.Y < 0.1f) Push = Push + Chest * (Vec(L.X + Side * 0.08f, 0.03f, L.Z + 0.06f) * ((1.f - K) * 14.f));
					}
					Way = Unit(Way + Push, Way);
					Steady();
					Fly = Unit(Fly + Unit(Wrist - Elbow, Down), Down);
				}
				// The models stand with their thumbs forward and their elbows pointing straight back.
				const Vec BindWay = Square(Vec(0, 0, -1), Unit(B[Hand] - B[Upper], Down), Down), Down1 = Unit(Elbow - Shoulder, Down), Down2 = Unit(Wrist - Elbow, Down);
				// Both halves turn about the one hinge. Going by the way the bent arm bulges would turn the forearm over when a long upper arm is folded tight.
				const Vec Span = Unit(Wrist - Shoulder, Down), Elbows = Cross(Span, Square(Way, Span, Way));
				Out.At[Fore] = Elbow;
				const Quat Plain = Align(Unit(B[Hand] - B[Fore], Down), BindWay, Down2, Cross(Elbows, Down2));
				// The whole arm turns to bring the hand round, so that nothing twists at the wrist. An arm turns further one way than the other.
				const Quat Over = Plain.Inverse() * Turn;
				const Vec Bone = Unit(B[Hand] - B[Fore], Down);
				const float Middle = (i ? 1.2f : -1.5f) * Hold, Raw = std::remainder(2.f * std::atan2(Dot(Vec(Over.X, Over.Y, Over.Z), Bone), Over.W), 6.2831853f); // however the wrist is bent, this much of it is a turn about the forearm
				float Twisted = Middle + std::remainder(Raw - Middle, 6.2831853f);
				if (bRecall)
				{
					// Stay with the way round it was going, a little past where it would otherwise change over.
					const float Last = Memory->Twist[i], On = Last + std::remainder(Raw - Last, 6.2831853f);
					if (std::fabs(On - Middle) < 3.7f) Twisted = On;
				}
				// The share of the turn that the upper arm takes, and the forearm. When the way round changes each goes the short way to its new place, rather than the whole arm unwinding.
				float Wound[2] = {Twisted * 0.25f * Hold, Twisted * (0.5f + 0.38f * Hold)};
				for (int Part = 0; Part < 2; ++Part)
				{
					const float Most = (P.bLoosed ? 44.f : 22.f) * Dt;
					if (bRecall) Wound[Part] = Memory->Wound[i][Part] + Bound(std::remainder(Wound[Part] - Memory->Wound[i][Part], 6.2831853f), -Most, Most);
					Now.Wound[i][Part] = Wound[Part];
				}
				Now.Line[i] = Chest.Inverse() * Line; Now.Way[i] = Chest.Inverse() * Square(Way, Line, Natural); Now.Hand[i] = Chest.Inverse() * Turn; Now.Twist[i] = Twisted; Now.Fore[i] = Chest.Inverse() * Down2;
				Out.Turn[Upper] = About(Down1, Wound[0]) * Align(Unit(B[Fore] - B[Upper], Down), BindWay, Down1, Cross(Elbows, Down1));
				Out.Turn[Fore] = About(Down2, Wound[1]) * Plain;
				Out.At[i ? BRollR : BRollL] = Elbow;
				Out.Turn[i ? BRollR : BRollL] = About(Down2, Wound[0]) * Plain; // as far round as the upper arm, so the elbow only bends
				Out.At[Hand] = Wrist;
				Out.Turn[Hand] = Turn;
			}
		};
		if (P.bArcher) Bow(Out.At[BArmL]);
		const Vec Toward = Unit(Wanted - Out.At[BArmR], Vec(0, 0, 1));
		Vec Fore = Unit(Toward + (Chest * Vec(P.Draw > 0.f ? 0.3f : 0.f, 0.5f, -0.85f) - Toward) * Drawn, Toward);
		for (int Round = 0; Round < 12; ++Round)
		{
			Settle(Fore);
			Arms();
			Fore = Unit(Fore + Unit(Out.At[BHandR] - Out.At[BForearmR], Fore), Fore);
		}
		Settle(Fore);
		// Angled wrists shorten an arm. If either hand falls short of the handle, bring the handle to it and settle again.
		for (int Try = 0; Try < 4; ++Try)
		{
			Arms();
			const Vec Short = (Goal[0] - Out.At[BHandL] - Out.Turn[BHandL] * Bind.Grip[0] + Goal[1] - Out.At[BHandR] - Out.Turn[BHandR] * Bind.Grip[1]) * P.Two;
			if (Length(Short) < 0.004f) break;
			for (Vec& G : Goal) G = G - Short;
		}
		if (Memory) { *Memory = Now; Memory->Haft = Chest.Inverse() * Haft; Memory->bSet = true; }
		if (!P.bArcher) Out.WeaponTurn = Mix(Spare, Quat(), P.Two) * Out.WeaponTurn;
		Out.WeaponAt = Out.At[BHandR] + Out.Turn[BHandR] * Bind.Grip[1];
		Out.ShieldAt = Out.At[BHandL] + Out.Turn[BHandL] * Bind.Grip[0];
		const Vec Top = Out.Turn[BHandL] * Bind.Haft[0];
		Out.ShieldTurn = Align(Vec(0, 1, 0), Vec(0, 0, 1), Top, Cross(Top, Unit(Out.At[BHandL] - Out.At[BForearmL], Vec(0, 0, 1)))) * Ry(-0.2f); // it lies along the forearm, just clear of it
		if (P.bArcher)
		{
			const Vec Way = Unit(Out.ShieldAt + Limb * 0.052f + Cross(Limb, Aim) * 0.019f - Out.WeaponAt, Aim);
			Out.ShieldTurn = Align(Vec(0, 0, 1), Vec(0, 1, 0), Aim, Limb);
			Out.WeaponTurn = Align(Vec(0, 0, 1), Vec(0, 1, 0), Way, Limb);
		}
	}
}
