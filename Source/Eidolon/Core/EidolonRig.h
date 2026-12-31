// Turns the animator's simple pose into a full body: bending knees and elbows, a twisting spine and hands that hold the weapon.
// No Unreal types. Same axes as the animator: x to the character's left, y up, z forward, metres, right-handed.
#pragma once

#include "EidolonCore.h"

namespace Eidolon
{
	struct Vec
	{
		float X = 0, Y = 0, Z = 0;
		Vec() {}
		Vec(float InX, float InY, float InZ) : X(InX), Y(InY), Z(InZ) {}
		Vec operator+(const Vec& O) const { return Vec(X + O.X, Y + O.Y, Z + O.Z); }
		Vec operator-(const Vec& O) const { return Vec(X - O.X, Y - O.Y, Z - O.Z); }
		Vec operator*(float K) const { return Vec(X * K, Y * K, Z * K); }
	};
	struct Quat
	{
		float X = 0, Y = 0, Z = 0, W = 1;
		Quat() {}
		Quat(float InX, float InY, float InZ, float InW) : X(InX), Y(InY), Z(InZ), W(InW) {}
		Quat operator*(const Quat& O) const;
		Vec operator*(const Vec& V) const;
		Quat Inverse() const { return Quat(-X, -Y, -Z, W); }
	};
	float Dot(const Vec& A, const Vec& B);
	float Length(const Vec& V);

	enum EBone
	{
		BHips, BSpine1, BSpine2, BChest, BNeck, BHead,
		BShoulderL, BArmL, BForearmL, BHandL, BShoulderR, BArmR, BForearmR, BHandR,
		BThighL, BShinL, BFootL, BToeL, BThighR, BShinR, BFootR, BToeR,
		/** The elbow half of each forearm, which turns with the upper arm so that the hand's turn is spread along the arm. A model may do without. */
		BRollL, BRollR, BoneCount
	};
	/** What the bones are called in the model files. */
	extern const char* const BoneNames[BoneCount];

	/** The body as it was modelled, arms held away from the sides. */
	struct RigBind
	{
		Vec At[BoneCount];
		/** For each closed fist, left then right: middle of the handle from the wrist, along the handle to the thumb side, and out along the hand. */
		Vec Grip[2], Haft[2], Along[2];
	};
	extern const RigBind &WarriorRig, &PaladinRig, &PriestRig, &MageRig, &DruidRig, &RangerRig, &WardenRig, &GuardRig;
	/** The bind of the model called Name, or null. */
	const RigBind* RigNamed(const char* Name);
	/** Where each bone is and how far it has turned from the way it was modelled. */
	struct RigPose
	{
		Vec At[BoneCount];
		Quat Turn[BoneCount];
		/** Middle of the right hand's grip. The weapon points along its own z, with its edge along y. */
		Vec WeaponAt;
		Quat WeaponTurn;
		/** An archer's right hand holds the string, with the arrow's nock at WeaponAt, and her bow is where a shield would be. */
		/** Middle of the left hand's grip, for a shield. It faces along its own z, with its top along y. */
		Vec ShieldAt;
		Quat ShieldTurn;
	};
	/** Needs a pose from an Animator with bFootwork on. */
	void SolveRig(const RigBind& Bind, const BodyPose& Pose, RigPose& Out);
}
