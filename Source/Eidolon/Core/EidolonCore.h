// Eidolon's combat rules and swing motion, with no Unreal types, so they can be compiled and tested anywhere (see Tests/run.sh).
// Distances are metres, angles radians, time seconds. The Unreal layer converts.
#pragma once

#include <functional>
#include <string>
#include <vector>

namespace Eidolon
{
	enum class EStyle { One, Two, Pole, Fist, Brute, Beast };

	/** 0 twist, 1 lean, 2 roll | 3-5 right arm raise, swing, spread | 6 wrist | 7-9 left arm | 10 lunge, 11 crouch, 12 kick, 13 spin */
	struct PoseRow { float V[14]; };
	/** End of the wind-up, moment of contact, end of the follow-through. */
	struct MoveDef { const char* Name; PoseRow Key[3]; };
	struct FighterStats { float Health, Power, Armour, Crit, Speed, Radius; };
	/** Where a big attack lands: on whoever it is aimed at, in a cone ahead, all round the caster, on a spot of floor, from afar, or on everyone. Mend heals a friend, and Call brings help. */
	enum class EShape { Blow, Cone, Ring, Spot, Bolt, Raid, Mend, Call };
	struct FoeAbility
	{
		const char* Name; bool bCone; float Every, First, Cast, Coef, Range;
		EShape Shape = EShape::Blow;
		/** Only used once health is below this fraction. */
		float Below = 1.f;
		/** Goes to the spot himself, to be there as it lands. */
		bool bRush = false;
		EShape Kind() const { return bCone ? EShape::Cone : Shape; }
		/** Whether a kick stops it. The rest have to be stepped out of. */
		bool Interruptible() const { const EShape K = Kind(); return K == EShape::Blow || K == EShape::Bolt || K == EShape::Raid || K == EShape::Mend; }
	};
	/** Those who fight for a master: at his side from the start, or called once his health is below a fraction, for which he needs an attack of the shape Call. */
	struct Helpers { const char* Mob = nullptr; int Count = 0; float Below = 0; };
	/** A master of one of the dungeons. Where he stands and what he holds are the Unreal layer's business. */
	struct BossDef
	{
		const char* Model; const char* Title; EStyle Style; FighterStats Stats;
		/** Below this fraction of health he hits harder and moves faster. 0 for never. */
		float EnrageAt;
		const FoeAbility* Kit[4];
		const char* Pull; const char* Die;
		Helpers Help[3] = {};
	};
	int BossCount();
	const BossDef& Boss(int Index);
	/** One of the ordinary enemies. */
	struct MobDef
	{
		/** The browser game's name for it, which is what maps list. */
		const char* Id;
		const char* Model; const char* Title; EStyle Style; FighterStats Stats;
		/** How far off it attacks from, or 0 for hand to hand. */
		float Reach;
		const FoeAbility* Kit[2];
		/** What it breaks into when killed, or nullptr. */
		const char* Split; int Pieces;
	};
	int MobCount();
	const MobDef& Mob(int Index);
	/** -1 if there is none of that name. */
	int FindMob(const char* Id);
	/** Where one of the ordinary enemies stands, in Unreal's axes but in metres. */
	struct MobSpot { const char* Mob; float X, Y, Z, Yaw; int Pack; };
	int SpotCount();
	const MobSpot& Spot(int Index);

	const MoveDef* FindMove(const std::string& Name);
	/** Seconds of wind-up, strike, follow-through, recovery. */
	const float* TempoOf(EStyle Style);
	/** Delay between starting a basic attack and it connecting. */
	float ContactTime(EStyle Style, float Haste = 1.f);
	extern const FighterStats& WarlordStats;
	extern const FighterStats& WardenStats;
	extern const FighterStats& PaladinStats;
	extern const FighterStats& GuardStats;

	struct Rng
	{
		unsigned State = 7;
		float Next();
	};

	/** How the body is moving this frame. */
	struct Motion
	{
		float Speed = 0, Forward = 0, Side = 0, Air = 0, Guard = 0, LeanX = 0, LeanZ = 0, Turn = 0; // Turn is radians a second, positive to the left
		/** In the air: upward speed in metres a second, and how far the feet are above the floor. Crouch is 1 while gathering for a jump. */
		float Rise = 0, Height = 1, Crouch = 0;
		bool bAlive = true;
	};
	/** One foot of a body with knees, relative to the character. X, Y and Z are the ball of the foot, with Y above the floor. Pitch lifts the heel. */
	struct FootPose { float X, Y, Z, Pitch, Yaw; bool bDown; };
	/** Joint rotations use the browser game's axes: x pitches down, y turns left, z rolls the left side up. Offsets are unscaled metres. */
	struct BodyPose
	{
		PoseRow Row;
		float RigY, RigZ, RigPitch, RigRoll, TorsoX, TorsoY, TorsoZ, TorsoDrop, HeadX, HeadY;
		float LegRX, LegRZ, LegLX, LegLZ;
		/** For bodies with knees and elbows: how far the arms stretch into a blow, 0 to 1. Ready is 1 between blows. */
		float Reach, Ready;
		/** Only filled in when bFootwork is on. Left foot, then right. */
		FootPose Foot[2];
		float HipX, HipDrop, HipYaw, HipRoll;
		/** Two is how firmly the left hand holds the weapon, Carry is 1 with the weapon resting on the shoulder. ArmSwing runs -1 to 1, forward to back for the left arm. */
		float Two, Carry, ArmSwing, Jog;
		/** One is 1 for a fighter with a weapon in the right hand and a shield on the left arm. Wary goes from 0 to 1 as they come on guard. */
		float One, Wary;
		/** Shove drives the shield out in front, or draws it in below 0. Hail holds the weapon up high to call an enemy over. */
		float Shove, Hail;
		/** The arms in a jump: thrown up at 1, swung down and back at -1. */
		float Loft;
		/** An archer, with a bow in the left hand and the string in the right. Aim lifts the bow from low across the body, 0, to level with the eye, 1, then Pull draws the string from slack to the jaw. */
		bool bArcher;
		float Aim, Pull;
		/** 1 with the shield swung aside, to let the weapon across in front of him. */
		float Open;
		/** 1 standing about with nothing to fight. */
		float Rest;
		/** The wrists stay locked: the weapon keeps the angle Cock to the leading forearm, laid back from the way the blow travels. Lag turns that round the forearm: 0 is up, positive to his left. */
		float Lag, Cock;
		/** How far the leading hand is carried ahead round the body as a sideways cut lands, so that the lower hand follows it through. Positive to his left. */
		float Lead;
		/** From the moment a blow is let go until its follow-through is over. */
		bool bLoosed;
		/** How far round the blade is gripped, so that its edge leads. */
		float Roll;
		/** The wind-up: 1 with the blade drawn back over his left shoulder, -1 over his right. */
		float Draw;
		/** 1 while a blow should travel flat at the height of the waist. */
		float Level;
		/** 1 for a hulking fighter with a great weapon in one hand. Fist is 1 while the blow comes from his empty left hand. */
		float Brute, Fist;
		/** How long his legs are beside a hero's. Feet and hips are in a hero's metres, for the rig to stretch. */
		float Legs;
	};

	/** Plays blows on a biped. Same clock and curves as src/motion.js. */
	/** Turn a body towards where it wants to face. Angles are in degrees, and Speed is kept between calls. */
	void TurnToward(float& Yaw, float& Speed, float Want, float Dt);

	class Animator
	{
	public:
		EStyle Style = EStyle::Two;
		float Scale = 1.f;
		/** Plant and step the feet, for bodies with knees and elbows. */
		bool bFootwork = false;
		/** Holds something with no point to it, so never thrusts. */
		bool bBlunt = false;
		/** Carries a bow. Coming on guard is taking aim. Use with style One. */
		bool bArcher = false;
		Rng Random;

		/** Start a blow. Leave Name empty to let the last one flow into the next. bQuick is for abilities that land at once. */
		void Strike(const std::string& Name = "", bool bQuick = false, float Haste = 1.f);
		/** Strike with the move that belongs to an ability, or any move if it has none. Wind is how much of the full wind-up to take. */
		void StrikeAbility(const std::string& Ability, float Wind = 0.3f, float Haste = 1.f);
		/** Hold a blow at the top of its wind-up until the next Strike. */
		void WindUp(const std::string& Name, float CastTime);
		void CancelWindUp();
		/** Hit-stop. Waits for contact if the weapon has not arrived. */
		void Bite(float Seconds);
		/** Rock back from a blow travelling in direction Dir relative to the facing. */
		void Flinch(float Dir, float Force);
		void Freeze(float Seconds);
		const BodyPose& Step(float Dt, const Motion& Move);

		bool IsSwinging() const { return Move != nullptr; }
		bool IsHolding() const { return bHold; }
		/** 0 none, 1 striking, 2 following through. */
		int Phase() const { return Move ? CurPhase : 0; }
		const std::string& LastMove() const { return Last; }
		/** Goes up by one with every blow started. */
		int SwingCount() const { return Swings; }
		/** Where a recorded clip should be, 0 to 1, if its blow connects at ContactAt. Follows wind-ups, holds and hit-stop. */
		float ClipPosition(float ContactAt) const;
		/** True once for each swing (when the weapon starts to travel) and each footfall. */
		bool TakeWhoosh() { const bool b = bWhoosh; bWhoosh = false; return b; }
		bool TakeFootfall() { const bool b = bFoot; bFoot = false; return b; }

	private:
		void Advance(float Dt, const Motion& Mv);
		void Pace(float Dt, const Motion& Mv);
		void LockWrists(float Dt);
		void Footwork(float Dt, const Motion& Mv, const PoseRow& Row);
		PoseRow ActPose(const PoseRow& Base, float Dt);
		const MoveDef* Move = nullptr;
		std::string Last;
		float ActT = 0, Dur[4] = {0, 0, 0, 0}, Stop = 0, FreezeT = 0;
		PoseRow From{}, Cur{};
		bool bHold = false, bWent = false, bContact = false, bWhoosh = false, bFoot = false, bHasCur = false;
		int CurPhase = 0, Swings = 0;
		float Behind = 0; // how far the arms and chest still trail the stride, after it started afresh
		float T = 0, Walk = 0, Amt = 0, Run = 0, GuardK = 0, Head = 0, SwayX = 0, SwayZ = 0, SwayVX = 0, SwayVZ = 0;
		BodyPose Out{};
		/** bStride: swinging with the walk or run, Off away from its path. Otherwise a foot is planted, or U of the way through a step from where it left the floor. */
		struct Tread { float X, Y, Z, Pitch, Yaw, FromX, FromY, FromZ, FromPitch, FromYaw, TanX, TanZ, ToX, ToZ, High, U, Time, OffX, OffY, OffZ, OffPitch, OffYaw; bool bStep, bAimed, bStride; };
		Tread Feet[2] = {};
		float Cycle = 0, Cadence = 1, Duty = 0.6f, Drop = 0, Fast = 0, CarryK = 0, TwoK = 1, Lag = 0, LagFrom = 0, Cock = 1, CockFrom = 1, Roll = 0, RollFrom = 0, Shoulders = 0, Draw = 0, DrawFrom = 0, Lead = 0, Give = 0, GiveV = 0;
		/** A jump: time in the air, last upward speed, how hard and how long ago he landed, and how far into the crouch he is. Ahead is the foot that lands first. */
		float AirT = 0, LastRise = 0, LandT = 9, Impact = 0, Crouch = 0, Stoop = 0, Loft = 0, Upright = 0;
		int Ahead = 0;
		bool bSprang = false; // jumped, rather than stepping off an edge
		bool bAloft = false;
		float Shove = 0, Hail = 0, Open = 0, Sight = 0, Fist = 0;
		int WristSwing = 0;
		bool bPlaced = false, bPlacedArms = false, bPacing = false, bCarry = false;
	};

	/** The player's bar comes first, the last four of them learnt as talents, then what the paladin uses by himself. Count also stands for a basic attack. */
	enum class EAbility { Mortal, Heroic, Charge, Pummel, Whirlwind, Execute, Recklessness, Bladestorm, LastStand, Shockwave, BarCount, Hammer = BarCount, Dawn, Reckoning, Count };
	struct AbilityDef { const char* Id; const char* Name; float Coef, Range, MinRange, Cooldown, Cost, Gain, Below; bool bOffGlobal, bAround; float Wind, Impact; };
	/** Wind is the share of a full wind-up it takes; Impact, 0 to 1, is how hard it should look, sound and feel. */
	const AbilityDef& GetAbility(EAbility Id);
	/** Delay between using an ability and the weapon arriving. */
	float AbilityContact(EStyle Style, EAbility Id, float Haste = 1.f);

	/** What can be drunk, or put to the blade, for a while. Loot::FirstPotion and on are these, in order. */
	enum EPotion { PotionFury, PotionStoneskin, PotionQuicksilver, PotionRage, PotionWhetstone, PotionCount };
	constexpr float PotionEvery = 30.f;

	struct Fighter
	{
		int Id = 0;
		FighterStats Stats{};
		EStyle Style = EStyle::Two;
		float X = 0, Y = 0, Dir = 0, HomeX = 0, HomeY = 0;
		float Health = 0, Rage = 0, Gcd = 0, SwingT = 0, StunT = 0;
		float Cooldown[static_cast<int>(EAbility::Count)] = {};
		int Target = -1;
		/** bAlly is anyone on the player's side, the player included. */
		bool bPlayer = false, bAlly = false, bAlive = true, bEngaged = false, bAuto = false;
		/** A master of a dungeon, who cannot be knocked down. */
		bool bBoss = false;
		/** Below 1 for a weapon that takes longer to swing. */
		float Haste = 1.f;
		// A basic attack on its way to landing.
		float BlowT = -1;
		int BlowTarget = -1;
		// An ability on its way to landing, and one pressed a moment too early.
		EAbility Pending = EAbility::Count, Queued = EAbility::Count;
		float PendingT = 0, QueuedT = 0;
		int PendingTarget = -1;
		/** Left open by Mortal Strike: the next Heroic Strike hits harder. */
		float ExposedT = 0;
		/** What is left of Recklessness, Last Stand, the guard Mortal Strike leaves, and Bladestorm with its next blow. */
		float RecklessT = 0, LastStandT = 0, BraceT = 0, StormT = 0, StormTick = 0;
		// Bleed from Mortal Strike.
		float BleedT = 0, BleedTick = 0;
		// What is left of each potion's good, and until another can be taken.
		float FuryT = 0, StoneT = 0, QuickT = 0, WhetT = 0, PotionWait = 0;
		/** A practice dummy: never moves or strikes, and is held at this share of its health. IdleT is how long since it was hit. */
		bool bDummy = false;
		float Hold = 1.f, IdleT = 0;
		// Enemy casting.
		const FoeAbility* Cast = nullptr;
		/** Has left for the spot that his rush is aimed at. */
		bool bRushed = false;
		const FoeAbility* Kit[4] = {nullptr, nullptr, nullptr, nullptr}; // what an enemy can do besides swing
		/** Height of the floor he stands on, so that nobody notices a fight a storey away. */
		float Z = 0;
		/** Where a Spot attack in the casting will land. */
		float SpotX = 0, SpotY = 0;
		float EnrageAt = 0;
		bool bEnraged = false;
		/** Has been drawn too far from home and is walking back. */
		bool bReturning = false;
		/** Enemies with the same number above 0 stand together: fight one and you fight them all. */
		int Pack = 0;
		/** Which of Mob() he is, or -1. */
		int Mob = -1;
		/** How far off an enemy attacks from, or 0 for hand to hand. */
		float Reach = 0;
		/** A piece of a slime that is not out yet, and the unit whose death lets it out. */
		bool bDormant = false; int Parent = -1;
		/** For one who is called by Parent instead: the share of health at which that happens. */
		float CallBelow = 0;
		float CastT = 0, CastDir = 0, NextAbility = 0, EngagedAt = 0, AbilityT[4] = {0, 0, 0, 0};
		int CastTarget = 0;
		/** How angry an enemy is with each unit. It goes for whoever tops the list, except for FixT seconds after a taunt. */
		std::vector<float> Threat;
		int FixOn = -1;
		float FixT = 0;
		/** Behind the Shield of Dawn: takes less damage. */
		float ShieldT = 0;
		/** Blows that could have been stepped out of and were not. Each makes everything hurt more, until BatteredT runs out. */
		int Battered = 0;
		/** All of those since the battle began. */
		int Caught = 0;
		float BatteredT = 0;
		// How a companion gets about: which way round he steps, and what to do when something is in the way.
		float Round = 1, WasX = 0, WasY = 0, StuckT = 0, AroundT = 0;
		bool bFollowing = false, bClosing = false, bSidling = false;
		/** Where the body should walk, as a vector of length 0 to 1. The Unreal layer moves it and writes X, Y and Dir back. */
		float WantX = 0, WantY = 0;
	};

	enum class EEvent { Swing, Ability, Hit, CastStart, CastDone, CastStop, Interrupt, Dash, Death, Engage, Enrage, Spawn, Recall };
	struct Event { EEvent Type; int Source, Target; float Amount; bool bCrit; EAbility Ability; const FoeAbility* Cast; float X, Y; bool bBleed; };

	/** What gear, talents and the armory add to the hero. Nothing, to begin with. */
	struct HeroBuild
	{
		/** Added to his own health and power, and shares added on top of those. */
		float Health = 0, Power = 0, HealthShare = 0, PowerShare = 0;
		/** Added to armour and the chance of a critical blow. Haste makes his swings quicker. */
		float Armour = 0, Crit = 0, Haste = 0, CritDamage = 0;
		/** Damage turned aside, and how much more notice enemies take of him. */
		float Ward = 0, Threat = 0;
		/** Shares added to what some abilities do, the guard Mortal Strike leaves him. */
		float Bleed = 0, Whirlwind = 0, Execute = 0, Shockwave = 0, Brace = 0;
		bool bRecklessness = false, bBladestorm = false, bLastStand = false, bShockwave = false;
		bool Knows(EAbility Id) const;
	};

	/** The damage done to practice dummies, from the first blow until they have been left alone a while. */
	struct DamageMeter
	{
		/** After the abilities, Count stands for basic attacks and Bleeding for what Mortal Strike leaves. */
		static constexpr int Bleeding = static_cast<int>(EAbility::Count) + 1, Kinds = Bleeding + 1;
		static constexpr float Rest = 5.f;
		bool bRunning = false;
		/** Seconds from the first blow to the last, and what was done in them. */
		float Total = 0, Seconds = 0, By[Kinds] = {};
		/** What the time before came to, a second, or 0 if there was none. */
		float Before = 0;
		void Hit(int Kind, float Amount);
		void Step(float Dt);
		float PerSecond() const { return Total / (Seconds > 1.f ? Seconds : 1.f); }

	private:
		float Since = 0;
	};

	/** The hero, and perhaps a paladin at his side, against any number of enemies. */
	class Battle
	{
	public:
		std::vector<Fighter> Units; // Units[0] is the hero
		/** Set before Reset. */
		HeroBuild Build;
		std::function<void(const Event&)> OnEvent;
		/** Whether one can see the other, for whoever has walls. Nobody notices or shoots anyone through one. Everyone sees everyone if it is not set. */
		std::function<bool(const Fighter&, const Fighter&)> CanSee;
		Rng Random;
		/** The hero has no healer in this slice, so enemies are eased and the hero is hardier. 1 and 1 are the real numbers. */
		float FoeDamageScale = 0.42f, HeroHealthScale = 3.f;
		/** With the paladin beside him enemies hit harder, since someone is there to take it. These replace the two above, and the last keeps a fight as long as it was. */
		float PartyDamageScale = 0.7f, PartyHeroScale = 1.6f, PaladinHealthScale = 2.9f, PartyFoeHealth = 1.3f;
		/** How much harder than they look on paper: attacks marked on the floor, which can be stepped out of, and heavy blows and spells, which can be stopped. */
		float RedScale = 2.1f, HeavyScale = 1.5f;
		/** The same for ordinary enemies, whose plain blows are light (the wardens' are not); how much longer they last, and how much sooner they are ready with the next. */
		/** How fast anyone who rushes goes, in metres a second. AEidolonFighter::DashTo moves the body at the same rate. */
		static constexpr float RushSpeed = 30.f;
		float MobRedScale = 10.f, MobHeavyScale = 4.5f, MobHealthScale = 1.6f, MobHurry = 0.6f;
		/** Set before enemies are added. They keep pace with a hero of this level in ordinary gear for it. */
		int FoeLevel = 1;
		static float FoeHealthAt(int Level);
		static float FoePowerAt(int Level);
		/** Each blow taken needlessly adds this much to whatever lands in the next BatteredFor seconds, up to MostBattered times. */
		static constexpr float BatteredShare = 0.25f, BatteredFor = 12.f;
		static constexpr int MostBattered = 4;
		/** A boss and his helpers are a pack with this added to his place in Boss(). The maps count theirs from 1. */
		static constexpr int HelperPack = 1000;
		float Time = 0;

		void Reset(float X, float Y, float Dir);
		/** Give the hero what Build says, keeping him as whole as he was. */
		void Arm();
		int AddWarden(float X, float Y, float Dir);
		/** A man of the castle guard, with a sword and shield. See Fighter::Pack. */
		int AddGuard(float X, float Y, float Dir, int Pack = 0);
		/** One of the bosses, by its place in Boss(). His helpers are added after him, those he has yet to call not yet alive. */
		int AddBoss(int Which, float X, float Y, float Dir, bool bHelpers = true);
		/** One of the ordinary enemies, by its place in Mob(). Whatever it will break into is added after it, not yet alive. */
		int AddMob(int Which, float X, float Y, float Dir, int Pack = 0);
		/** Call once, after the enemies are in. He tanks: follows the hero, then holds the enemy's attention and turns it away. */
		int AddPaladin(float X, float Y, float Dir);
		/** Something to practise on, held at Share of its health so that a killing blow can be tried. */
		int AddDummy(float X, float Y, float Share = 1.f);
		DamageMeter Meter;
		/** Drinks an EPotion. Returns nullptr if it worked, otherwise why not. Whether there is one to drink is the caller's business. */
		const char* Drink(int Potion);
		void Step(float Dt);
		/** Uses an ability. Returns nullptr if it worked, otherwise why not. */
		const char* Use(EAbility Id);
		/** Like Use, but a press up to QueueWindow early is remembered and used the moment it can be. */
		const char* Press(EAbility Id);
		/** Pick an enemy without attacking it, or -1 for none. Nothing can be let go in the middle of a fight. */
		void Select(int Index);
		/** Pick the next enemy, starting with the nearest one in the direction the player is looking and going round them all before starting again. */
		void SelectNext(float View, float Range = 45.f);
		std::vector<int> Seen;
		static constexpr float QueueWindow = 0.4f, ExposedBonus = 1.5f, TankThreat = 5.f, DawnGuard = 0.4f, Leash = 42.f, Storey = 4.f;
		bool InCombat() const;
		int NearestFoe(const Fighter& From, float Range) const;
		static bool InCone(const Fighter& Caster, const FoeAbility& Ability, float X, float Y);
		/** Whether the floor at X, Y is in the way of a cone, ring or spot that Caster is winding up. */
		static bool InDanger(const Fighter& Caster, float X, float Y);

	private:
		void Emit(EEvent Type, int Source, int Target, float Amount = 0, bool bCrit = false, EAbility Ability = EAbility::Count, const FoeAbility* Cast = nullptr, float X = 0, float Y = 0, bool bBleed = false);
		void Damage(int Source, int Target, float Coef, bool bCanCrit, EAbility Ability = EAbility::Count, const FoeAbility* Cast = nullptr, bool bBleed = false);
		void Land(int Index);
		void Break(int Dead, int Killer);
		float Due(int Master) const;
		void Call(int Master, int Prey);
		void Recall(int Master);
		int Hurt(int Healer) const;
		int AddFoe(const FighterStats& Stats, EStyle Style, float X, float Y, float Dir, const FoeAbility* First, const FoeAbility* Second);
		void Release(int Index, int Prey);
		void Engage(int Foe, int By);
		void PickTarget(int Foe);
		void Escort(int Index, float Dt);
		bool Help(int Index, EAbility Id, int Target);
		void AutoAttack(int Index, float Dt);
		void Think(int Index, float Dt);
		void StopCast(int Index);
		void Storm(float Dt);
	};

	float WrapAngle(float A);
}
