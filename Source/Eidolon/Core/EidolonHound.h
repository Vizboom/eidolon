// A body on four legs: where every bone of a dog is as it stands, walks, trots, gallops, bites, leaps and falls.
// No Unreal types. Same axes as the rest: x to its left, y up, z ahead, metres, with the floor at 0. The models come from Art/Tools/hound.py.
#pragma once

#include "EidolonRig.h"

namespace Eidolon
{
	enum EHoundBone
	{
		HHips, HLoin, HRibs, HNeck, HHead, HJaw, HEarL, HEarR, HTail1, HTail2, HTail3, HTail4,
		HBladeL, HArmL, HForearmL, HPasternL, HForePawL, HThighL, HShinL, HHockL, HHindPawL,
		HBladeR, HArmR, HForearmR, HPasternR, HForePawR, HThighR, HShinR, HHockR, HHindPawR, HoundBoneCount
	};
	/** What the bones are called in the model files. */
	extern const char* const HoundBoneNames[HoundBoneCount];
	/** A dog as it was modelled, at its own size and with its mouth shut. */
	struct DogBind { Vec At[HoundBoneCount]; Vec Nose, Chin; float Girth; };
	/** The dog called Name, or null. */
	const DogBind* HoundNamed(const char* Name);
	/** Where each bone is and how far it has turned from the way it was modelled. */
	struct HoundPose { Vec At[HoundBoneCount]; Quat Turn[HoundBoneCount]; };

	/** Moves one dog. Its paws are set down and stay where they are until they are lifted again. Blows, flinches and hit-stop come from the same Animator that everyone else has. */
	class HoundGait
	{
	public:
		explicit HoundGait(const DogBind& InBind);
		/** Call after Anim.Step, with what that gave back. Look is how far to turn the head to the left, and bLeap is for being in the middle of a bound. */
		const HoundPose& Step(float Dt, const Motion& Move, const Animator& Anim, const BodyPose& Blow, float Look = 0.f, bool bLeap = false);
		/** True once for each footfall worth hearing. */
		bool TakeFootfall() { const bool b = bFoot; bFoot = false; return b; }
		/** For left fore, right fore, left hind and right hind: whether that paw is on the floor and staying there. */
		bool IsPlanted(int Leg) const { return !Legs[Leg].bSwing && Aloft < 0.01f && Dead <= 0.f; }

	private:
		struct Limb { Vec Paw, From; float Phase = 0, Done = 0, Curl = 0, High = 0; bool bSwing = false; };
		/** Where a paw rests when the dog stands still. */
		Vec Stand(int Leg) const;
		void Advance(float Dt, const Motion& Move, const Animator& Anim, const BodyPose& Blow, float Look, bool bLeap);
		void Tread(float Dt, const Motion& Move, float Lunging);
		void Solve(float Dt, const Motion& Move, const BodyPose& Blow);
		const DogBind* Bind;
		HoundPose Out;
		Limb Legs[4];
		/** Height of the hips, and of the shoulders, above the paws. */
		float Hind, Fore, Size;
		/** Gait runs from 0 for a walk through 1 for a trot to 2 for a gallop. */
		float T = 0, Gait = 0, Going = 0, Duty = 0.65f, Beat = 1;
		float Coil = 0, Lunge = 0, Snap = 0, Shake = 0, Side = 1, StrikeFrom = 0, Wary = 0, Leap = 0, Aloft = 0, Sink = 0, Dead = 0, Turned = 0, Bend = 0, Gape = 0.3f, Flop = 0, FlopV = 0, LastY = 0, Rear = 0;
		int Swing = 0;
		bool bFoot = false, bMoving = false;
	};
}
