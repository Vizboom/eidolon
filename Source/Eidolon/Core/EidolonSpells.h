#pragma once

// Everything that glows, burns, bursts or hangs in the air, as particles and flat pictures. Plain C++ like the rest of Core, so that it can be tested and
// looked at without Unreal. AEidolonEffects draws what Draw gives it, cut from Art/Fx/Spells.png.
// Places are in Unreal's terms: centimetres, x ahead, y to the right, z up, and angles in radians.

#include "EidolonCore.h"
#include "EidolonSound.h"

#include <vector>

namespace Eidolon
{
namespace Spells
{
	struct Vec
	{
		float X = 0, Y = 0, Z = 0;
		Vec() {}
		Vec(float InX, float InY, float InZ) : X(InX), Y(InY), Z(InZ) {}
		Vec operator+(const Vec& V) const { return {X + V.X, Y + V.Y, Z + V.Z}; }
		Vec operator-(const Vec& V) const { return {X - V.X, Y - V.Y, Z - V.Z}; }
		Vec operator*(float K) const { return {X * K, Y * K, Z * K}; }
		float Length() const;
		/** One long, or straight up if it has no length. */
		Vec Unit() const;
	};
	struct Tint { float R, G, B; };

	/** What a spell is made of. */
	enum class ESchool { Steel, Fire, Frost, Void, Holy, Thorn, Grave, Filth, Song, Blood, Count };
	/** The pictures on the sheet, four to a row, as Art/Tools/spells.py paints them. */
	enum ELook { Glow, Flare, Streak, Smoke, Flame, Shard, Leaf, Glob, Ring, Sigil, Sun, Briar, Cracks, Wisp, Slash, Band, LookCount };
	/** Which way a picture faces: the eye; the eye, drawn out along the way it moves; upright on its foot; or flat on the floor. */
	enum class EFace { Eye, Along, Upright, Floor };
	/** What hangs about someone for as long as it lasts. */
	enum class EAura { Fury, Stoneskin, Quicksilver, Whetstone, Reckless, LastStand, Shield, Enraged, Battered, Storm };

	struct Palette { Tint Hot, Body, Smoke; /** Drawn under whoever casts it, or LookCount for none. */ ELook Circle; };
	const Palette& Colours(ESchool School);
	ESchool SchoolOf(const FoeAbility& Ability);
	/** Of what an enemy shoots or throws between its abilities. */
	ESchool SchoolOf(const Fighter& Foe);
	/** What it sounds like when it lands. */
	ESound SoundOf(ESchool School);

	struct Mote
	{
		Vec Where, Speed;
		Tint Colour{1, 1, 1};
		/** Seconds until it is seen, and how long it is seen for. */
		float Wait = 0, Life = 1, Age = 0;
		/** Across, in centimetres, and how fast that grows. Tall is how many times longer than wide. */
		float Size = 10, Grow = 0, Tall = 1;
		float Gravity = 0, Drag = 0, Sway = 0, Turn = 0, Spin = 0;
		/** How bright, above 1 to bloom; how solid; and how far from a wall it begins to fade into it. */
		float Heat = 1, Alpha = 1, Soft = 25;
		ELook Look = Glow;
		EFace Face = EFace::Eye;
		/** Smoke hides what is behind it. Everything else adds light. */
		bool bSmoke = false;
		/** Flares up at once and dies slowly, rather than fading in. */
		bool bSudden = false;
	};
	/** A flat picture, ready to draw: its corners, in order round it, and the piece of the sheet on it. */
	struct Quad { Vec P[4]; float U0, V0, U1, V1; Tint Colour; float Alpha, Heat, Soft; };
	/** A light for a spell to throw on the walls. */
	struct Lamp { Vec At; Tint Colour; float Power, Reach, Life, Age; };

	class Stage
	{
	public:
		/** When there are this many, old ones make way for new. */
		int Most = 2200;
		/** How much of everything to show, for slower PCs, from 0.2 to 1. */
		float Detail = 1.f;

		// Casting. Called every frame while it lasts, K being how far through it is, from 0 to 1.
		/** Power drawn into the hands, and the circle under the feet. Size is 1 for a man. */
		void Gather(ESchool School, const Vec& Hands, const Vec& Feet, float K, float Size, float Dt);
		/** Where a marked attack will land: a wedge, or a ring or a spot about Centre. */
		void Warn(EShape Shape, ESchool School, const Vec& Centre, float Yaw, float Range, float K);
		/** What hangs about someone, from his feet to this height. */
		void Aura(EAura Kind, const Vec& Feet, float Height, float Dt);

		// Things that fly.
		/** Leaves From after Delay and bursts at To. Arch is how high it is thrown, and Owner whose it is. */
		void Throw(ESchool School, const Vec& From, const Vec& To, float Delay, float Time, float Size, float Arch = 0, int Owner = -1, bool bQuiet = false);
		/** Whatever Owner has in the air comes to nothing. */
		void Douse(int Owner);

		// Things that land.
		void Struck(ESchool School, const Vec& At, const Vec& Way, float Power);
		void Erupt(ESchool School, const Vec& Floor, float Radius);
		void Sweep(ESchool School, const Vec& Feet, float Yaw, float Range);
		void Roar(ESchool School, const Vec& Feet, float Radius);
		void Mend(const Vec& Feet, float Height);
		void Fizzle(ESchool School, const Vec& Hands);
		/** The hero or the paladin using an ability, and it landing. Reach is how far his weapon is from his hand. */
		void Act(EAbility Ability, const Vec& Feet, float Yaw, const Vec& Goal);
		void Land(EAbility Ability, const Vec& At, const Vec& Way, const Vec& Floor, bool bCrit);

		// The pieces the rest are made of.
		void Emit(const Mote& M);
		void Sparks(const Vec& At, const Vec& Way, float Power, const Tint& Colour);
		void Wave(const Vec& Floor, float Radius, const Tint& Colour, float Time = 0.45f, float Heat = 2.5f);
		void Shine(const Vec& At, const Tint& Colour, float Power, float Reach, float Time);
		/** For this frame only. */
		void Show(const Quad& Q, bool bSmoke = false) { (bSmoke ? NowSmoke : Now).push_back(Q); }
		void Glint(const Vec& At, const Tint& Colour, float Power, float Reach) { NowLamps.push_back({At, Colour, Power, Reach, 1, 0}); }
		/** A piece of the sheet's Band between two edges, bright along the first. */
		static Quad Strip(const Vec& EdgeA, const Vec& EdgeB, const Vec& InB, const Vec& InA, const Tint& Colour, float Alpha, float Heat, float Soft);

		void Step(float Dt);
		/** Everything to be drawn for an eye at Eye looking along Ahead, the smoke furthest first. Forgets what was for one frame only. */
		void Draw(const Vec& Eye, const Vec& Ahead, std::vector<Quad>& Lights, std::vector<Quad>& Smokes, std::vector<Lamp>& Lamps);
		void Clear();
		int Count() const { return static_cast<int>(Motes.size()); }
		int Flying() const { return static_cast<int>(Flyers.size()); }

	private:
		struct Flyer { ESchool School; Vec From, To, Was; float Delay, Time, Age, Size, Arch; int Owner; bool bQuiet; };
		float Between(float A, float B) { return A + (B - A) * Random.Next(); }
		/** Somewhere on a ball one across. */
		Vec Anyhow();
		/** How many this frame, at so many a second. */
		int Due(float Rate, float Dt) { return static_cast<int>(Rate * Detail * Dt + Random.Next()); }
		int Some(float Count) { const int N = static_cast<int>(Count * Detail + 0.5f); return N < 1 ? 1 : N; }
		static Vec Along(const Flyer& F, float K);
		void Trail(Flyer& F, float Dt);
		Mote Make(ELook Look, const Vec& Where, const Vec& Speed, const Tint& Colour, float Life, float Size);
		void Flat(ELook Look, const Vec& Centre, float Radius, float Turn, const Tint& Colour, float Alpha, float Heat);
		void Dust(const Vec& Floor, float Radius, const Tint& Colour, float Count, float Alpha);

		std::vector<Mote> Motes;
		std::vector<Flyer> Flyers;
		std::vector<Lamp> Lit, NowLamps;
		std::vector<Quad> Now, NowSmoke;
		size_t Oldest = 0;
		float Clock = 0;
		Rng Random;
	};
}
}
