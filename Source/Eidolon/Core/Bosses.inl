// The masters of the two dungeons, after the browser game's src/foes.js. Included by EidolonCore.cpp.
// Name, on the one it is aimed at or in a cone, every, first after, cast time, how hard, how far, shape, only below this health.

// Gatewarden Rusk
static const FoeAbility GGateSplitter = {"Gate Splitter", true, 11.0f, 6.0f, 2.2f, 2.0f, 9.0f};
static const FoeAbility GSkullcracker = {"Skullcracker", false, 13.0f, 10.0f, 1.5f, 2.2f, 0.0f};
// Cellarer Gristle
static const FoeAbility GSourVintage = {"Sour Vintage", false, 9.0f, 4.0f, 2.0f, 1.5f, 4.5f, EShape::Spot};
static const FoeAbility GBarrelSlam = {"Barrel Slam", false, 15.0f, 11.0f, 2.6f, 2.2f, 7.0f, EShape::Ring};
// Houndmaster Brannoc
static const FoeAbility GLooseTheHounds = {"Loose the Hounds", false, 3.0f, 0.0f, 1.2f, 0.0f, 0.0f, EShape::Call};
static const FoeAbility GBarbedNet = {"Barbed Net", false, 10.0f, 5.0f, 1.9f, 1.2f, 4.0f, EShape::Spot};
static const FoeAbility GBoarSpear = {"Boar Spear", false, 12.0f, 9.0f, 1.5f, 2.2f, 0.0f};
static const FoeAbility GPackSweep = {"Pack Sweep", true, 14.0f, 14.0f, 1.9f, 1.6f, 8.0f};
// Dame Ysolde
static const FoeAbility GHighNote = {"The High Note", false, 15.0f, 7.0f, 2.8f, 1.2f, 0.0f, EShape::Raid};
static const FoeAbility GWinterAria = {"Winter Aria", false, 9.0f, 4.0f, 2.0f, 1.4f, 4.0f, EShape::Spot};
static const FoeAbility GTuningFork = {"Tuning Fork", false, 12.0f, 10.0f, 1.5f, 2.0f, 0.0f, EShape::Bolt};
// Lord Malreth
static const FoeAbility GHollowCleave = {"Hollow Cleave", true, 12.0f, 6.0f, 2.0f, 2.0f, 11.0f};
static const FoeAbility GKingsfall = {"Kingsfall", false, 14.0f, 11.0f, 1.6f, 2.3f, 0.0f};
static const FoeAbility GVoidRift = {"Void Rift", false, 11.0f, 9.0f, 2.1f, 1.6f, 4.0f, EShape::Spot};
static const FoeAbility GCrownOfRuin = {"Crown of Ruin", false, 17.0f, 3.0f, 3.0f, 2.6f, 10.0f, EShape::Ring, 0.6f};
// Mudgett
static const FoeAbility GSlopBucket = {"Slop Bucket", false, 8.0f, 4.0f, 2.0f, 1.4f, 4.2f, EShape::Spot};
static const FoeAbility GTurnTheHeap = {"Turn the Heap", true, 11.0f, 7.0f, 2.0f, 1.9f, 9.0f};
// Warden Grole
static const FoeAbility GJointTheMeat = {"Joint the Meat", true, 11.0f, 8.0f, 2.0f, 1.8f, 10.0f};
static const FoeAbility GGroleBlow = {"Haymaker", false, 13.0f, 11.0f, 1.6f, 2.1f, 0.0f};
static const FoeAbility GDropHooks = {"Drop the Hooks", false, 12.0f, 5.0f, 2.1f, 1.3f, 3.6f, EShape::Spot};
// Head Warden Harrow
static const FoeAbility GShackles = {"Shackles", false, 12.0f, 5.0f, 1.9f, 1.0f, 3.6f, EShape::Spot};
static const FoeAbility GStamp = {"Stamp", false, 13.0f, 8.0f, 2.5f, 2.0f, 8.5f, EShape::Ring};
static const FoeAbility GFinalCount = {"Final Count", false, 12.0f, 11.0f, 1.6f, 2.3f, 0.0f};
// Sexton Vael
static const FoeAbility GGraveBolt = {"Grave Bolt", false, 8.0f, 3.0f, 1.9f, 1.6f, 0.0f, EShape::Bolt};
static const FoeAbility GGraspingDead = {"Grasping Dead", false, 11.0f, 6.0f, 2.1f, 1.3f, 4.0f, EShape::Spot};
static const FoeAbility GHarvestSouls = {"Harvest Souls", false, 20.0f, 14.0f, 3.0f, 1.3f, 0.0f, EShape::Raid};
static const FoeAbility GCircleOfGraves = {"Circle of Graves", false, 22.0f, 6.0f, 3.2f, 2.0f, 9.0f, EShape::Ring, 0.6f};
// The Curdle
static const FoeAbility GBoilOver = {"Boil Over", false, 9.0f, 4.0f, 2.0f, 1.4f, 4.2f, EShape::Spot};
static const FoeAbility GHeave = {"Heave", false, 13.0f, 8.0f, 2.6f, 2.0f, 8.5f, EShape::Ring};
static const FoeAbility GChurn = {"Churn", false, 18.0f, 12.0f, 2.8f, 1.2f, 0.0f, EShape::Raid};

// Model, title, style, {health, power, armour, critical chance, speed, radius}, enrage, attacks, words when pulled and when slain, and who helps: how many at his side, or called below what health.
static const BossDef GBosses[] = {
	{"Rusk", "Gatewarden Rusk", EStyle::Two, {5400.0f, 480.0f, 0.1f, 0.0f, 5.6f, 0.7f}, 0.0f, {&GGateSplitter, &GSkullcracker, nullptr, nullptr},
		"The gardens are closed. The gardens are always closed.", "Take the key, then. I never... once... used it."},
	{"Gristle", "Cellarer Gristle", EStyle::Brute, {5800.0f, 450.0f, 0.08f, 0.0f, 4.4f, 0.9f}, 0.0f, {&GSourVintage, &GBarrelSlam, nullptr, nullptr},
		"Nobody drinks before the king! And the king never drinks!", "Forty years... it will all be vinegar..."},
	{"Brannoc", "Houndmaster Brannoc", EStyle::Two, {4950.0f, 385.0f, 0.1f, 0.0f, 6.0f, 0.7f}, 0.0f, {&GLooseTheHounds, &GBarbedNet, &GBoarSpear, &GPackSweep},
		"Strangers on the lawn! Up, my beauties, UP!", "Good dogs... stay...", {{"kennelhound", 2, 0.0f}, {"loosehound", 3, 0.66f}, {"loosehound", 3, 0.33f}}},
	{"Ysolde", "Dame Ysolde", EStyle::One, {6400.0f, 430.0f, 0.06f, 0.0f, 5.0f, 0.55f}, 0.0f, {&GHighNote, &GWinterAria, &GTuningFork, nullptr},
		"You are late, and you are not on the list. Sit.", "Oh... it is quiet now..."},
	{"Malreth", "Lord Malreth", EStyle::Two, {7800.0f, 440.0f, 0.12f, 0.0f, 5.6f, 0.85f}, 0.3f, {&GHollowCleave, &GKingsfall, &GVoidRift, &GCrownOfRuin},
		"You climbed all this way to kneel. So kneel.", "The crown... was always... empty..."},
	{"Mudgett", "Mudgett the Nightsoil Man", EStyle::Two, {5600.0f, 470.0f, 0.08f, 0.0f, 5.4f, 0.75f}, 0.0f, {&GSlopBucket, &GTurnTheHeap, nullptr, nullptr},
		"Mind where you tread! That is forty years of work, that is!", "Bury me... deep... no. No, he would never allow it."},
	{"Grole", "Warden Grole", EStyle::Brute, {6800.0f, 440.0f, 0.1f, 0.0f, 5.5f, 0.95f}, 0.0f, {&GDropHooks, &GJointTheMeat, &GGroleBlow, nullptr},
		"Fresh. Fresh! Hang them with the others!", "Put me... back... where you found me..."},
	{"Harrow", "Head Warden Harrow", EStyle::Brute, {7000.0f, 440.0f, 0.14f, 0.0f, 5.2f, 0.95f}, 0.3f, {&GShackles, &GStamp, &GFinalCount, nullptr},
		"Count is short. Count is SHORT. Three to replace.", "All present... all... correct..."},
	{"Vael", "Sexton Vael", EStyle::One, {8000.0f, 425.0f, 0.08f, 0.0f, 4.8f, 0.7f}, 0.25f, {&GGraveBolt, &GGraspingDead, &GHarvestSouls, &GCircleOfGraves},
		"The king said nobody leaves. I am the one who saw to it.", "Who will... keep them... now..."},
	{"Curdle", "The Curdle", EStyle::Brute, {7600.0f, 440.0f, 0.04f, 0.0f, 3.8f, 1.3f}, 0.0f, {&GBoilOver, &GHeave, &GChurn, nullptr},
		"(The vats boil over. Something heaves itself upright.)", "(It slackens, and runs away down the drains.)"},
};
