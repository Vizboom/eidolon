// The ordinary enemies of the two dungeons, after the browser game's src/foes.js. Included by EidolonCore.cpp.
// Health is the browser's number times 65, and power its damage times 130. Those who share a model differ in what they hold and do.
// The dogs go on four legs, which Core/EidolonHound.cpp moves.

static const FoeAbility GTurnTheSoil = {"Turn the Soil", true, 11.0f, 5.0f, 1.8f, 1.2f, 6.0f};
static const FoeAbility GMoveAlong = {"Move Along", false, 10.0f, 4.0f, 1.0f, 1.6f, 0.0f};
static const FoeAbility GPoultice = {"Comfrey Poultice", false, 11.0f, 5.0f, 2.4f, 4.0f, 0.0f, EShape::Mend};
static const FoeAbility GNettleSting = {"Nettle Sting", false, 7.0f, 2.0f, 1.9f, 1.3f, 0.0f, EShape::Bolt};
static const FoeAbility GBriarPatch = {"Briar Patch", false, 11.0f, 4.0f, 2.0f, 1.2f, 3.4f, EShape::Spot};
static const FoeAbility GThornDart = {"Thorn Dart", false, 7.0f, 2.0f, 1.8f, 1.3f, 0.0f, EShape::Bolt};
static const FoeAbility GCrackTheLead = {"Crack the Lead", true, 10.0f, 5.0f, 1.7f, 1.2f, 6.5f};
static const FoeAbility GCleanSweep = {"Clean Sweep", true, 10.0f, 4.0f, 1.7f, 1.2f, 6.0f};
static const FoeAbility GBungHammer = {"Bung Hammer", false, 10.0f, 4.0f, 1.1f, 1.7f, 0.0f};
static const FoeAbility GSweepingHaft = {"Sweeping Haft", true, 10.0f, 5.0f, 1.8f, 1.3f, 7.0f};
static const FoeAbility GBarrage = {"Barrage", false, 11.0f, 5.0f, 2.0f, 1.3f, 3.5f, EShape::Spot};
static const FoeAbility GLunge = {"Lunge", false, 13.0f, 5.0f, 1.6f, 1.3f, 0.0f};
static const FoeAbility GRiposte = {"Riposte", false, 11.0f, 8.0f, 1.0f, 1.7f, 0.0f};
static const FoeAbility GCleavingArc = {"Cleaving Arc", true, 9.0f, 4.0f, 1.8f, 1.6f, 8.0f};
static const FoeAbility GMailedFist = {"Mailed Fist", false, 12.0f, 8.0f, 1.4f, 2.0f, 0.0f};
static const FoeAbility GCandleflame = {"Candleflame", false, 6.0f, 2.0f, 1.8f, 1.4f, 0.0f, EShape::Bolt};
static const FoeAbility GSpilledLamp = {"Spilled Lamp", false, 12.0f, 6.0f, 2.0f, 1.2f, 3.6f, EShape::Spot};
static const FoeAbility GGrace = {"Grace Before Meals", false, 10.0f, 4.0f, 2.4f, 5.0f, 0.0f, EShape::Mend};
static const FoeAbility GRebuke = {"Rebuke", false, 7.0f, 2.0f, 1.8f, 1.3f, 0.0f, EShape::Bolt};
static const FoeAbility GColdRegard = {"Cold Regard", false, 7.0f, 3.0f, 1.9f, 1.4f, 0.0f, EShape::Bolt};
static const FoeAbility GHush = {"Hush", false, 6.0f, 2.0f, 1.9f, 1.4f, 0.0f, EShape::Bolt};
static const FoeAbility GFallingShelves = {"Falling Shelves", false, 13.0f, 6.0f, 2.0f, 1.3f, 3.8f, EShape::Spot};
static const FoeAbility GHookAndDrag = {"Hook and Drag", false, 12.0f, 3.0f, 1.8f, 1.1f, 3.6f, EShape::Spot};
static const FoeAbility GGutHook = {"Gut Hook", false, 10.0f, 7.0f, 1.5f, 1.9f, 0.0f};
static const FoeAbility GBellyFlop = {"Belly Flop", false, 12.0f, 4.0f, 2.4f, 1.5f, 7.0f, EShape::Ring};
static const FoeAbility GLeakingBile = {"Leaking Bile", false, 10.0f, 7.0f, 2.0f, 0.8f, 3.4f, EShape::Spot};
static const FoeAbility GSlopOver = {"Slop Over", false, 11.0f, 4.0f, 2.2f, 0.9f, 5.5f, EShape::Ring};
static const FoeAbility GThrownCrock = {"Thrown Crock", false, 9.0f, 3.0f, 1.8f, 1.1f, 3.2f, EShape::Spot};
static const FoeAbility GSpit = {"Spit", false, 10.0f, 3.0f, 1.9f, 1.3f, 3.2f, EShape::Spot};
static const FoeAbility GBurst = {"Burst", false, 11.0f, 4.0f, 2.0f, 1.3f, 4.5f, EShape::Ring};
static const FoeAbility GPinningShot = {"Pinning Shot", false, 9.0f, 3.0f, 1.9f, 1.2f, 3.0f, EShape::Spot};
static const FoeAbility GHotFat = {"Hot Fat", false, 12.0f, 5.0f, 2.0f, 0.9f, 3.0f, EShape::Spot};
static const FoeAbility GBowlOver = {"Bowl Over", false, 13.0f, 6.0f, 1.8f, 1.3f, 3.0f, EShape::Spot, 1.f, true};

// Id, model, title, style, {health, power, armour, critical chance, speed, radius}, how far off it attacks from (0 for hand to hand),
// its attacks, and what it breaks into when killed, and how many.
static const MobDef GMobs[] = {
	{"gardener", "Gardener", "Hollowmoor Gardener", EStyle::Two, {715.0f, 98.0f, 0.08f, 0.0f, 5.6f, 0.5f}, 0.0f, {&GTurnTheSoil, nullptr}, nullptr, 0},
	{"groundskeeper", "Groundskeeper", "Groundskeeper", EStyle::One, {520.0f, 91.0f, 0.04f, 0.0f, 5.6f, 0.5f}, 13.0f, {&GPinningShot, nullptr}, nullptr, 0},
	{"watchman", "Watchman", "Garden Watchman", EStyle::One, {845.0f, 110.0f, 0.08f, 0.0f, 6.0f, 0.5f}, 0.0f, {&GMoveAlong, nullptr}, nullptr, 0},
	{"herbalist", "Housemaid", "Kitchen Herbalist", EStyle::One, {585.0f, 85.0f, 0.0f, 0.0f, 5.2f, 0.5f}, 12.0f, {&GPoultice, &GNettleSting}, nullptr, 0},
	{"rosewright", "Gardener", "Rosewright", EStyle::One, {585.0f, 91.0f, 0.0f, 0.0f, 5.2f, 0.5f}, 12.0f, {&GBriarPatch, &GThornDart}, nullptr, 0},
	{"handler", "Watchman", "Dog Handler", EStyle::One, {780.0f, 104.0f, 0.08f, 0.0f, 6.0f, 0.5f}, 0.0f, {&GCrackTheLead, nullptr}, nullptr, 0},
	{"hound", "Hound", "Garden Hound", EStyle::Beast, {520.0f, 85.0f, 0.0f, 0.0f, 7.0f, 0.45f}, 0.0f, {nullptr, nullptr}, nullptr, 0},
	{"loosehound", "Hound", "Loosed Hound", EStyle::Beast, {195.0f, 42.0f, 0.0f, 0.0f, 7.0f, 0.45f}, 0.0f, {nullptr, nullptr}, nullptr, 0}, // Brannoc calls these, and keeps the next at his side
	{"kennelhound", "Hound", "Kennel Hound", EStyle::Beast, {520.0f, 50.0f, 0.0f, 0.0f, 7.0f, 0.45f}, 0.0f, {nullptr, nullptr}, nullptr, 0},
	{"terrier", "Terrier", "Ratting Terrier", EStyle::Beast, {390.0f, 65.0f, 0.0f, 0.0f, 7.0f, 0.3f}, 0.0f, {nullptr, nullptr}, nullptr, 0},
	{"mastiff", "Mastiff", "Library Mastiff", EStyle::Beast, {780.0f, 110.0f, 0.0f, 0.0f, 6.4f, 0.55f}, 0.0f, {&GBowlOver, nullptr}, nullptr, 0},
	{"potboy", "Potboy", "Cellar Lad", EStyle::One, {585.0f, 91.0f, 0.04f, 0.0f, 6.2f, 0.45f}, 0.0f, {&GThrownCrock, nullptr}, nullptr, 0},
	{"housemaid", "Housemaid", "Housemaid", EStyle::Two, {650.0f, 98.0f, 0.04f, 0.0f, 5.6f, 0.5f}, 0.0f, {&GCleanSweep, nullptr}, nullptr, 0},
	{"cellarman", "Potboy", "Cellarman", EStyle::One, {910.0f, 117.0f, 0.08f, 0.0f, 5.4f, 0.55f}, 0.0f, {&GBungHammer, nullptr}, nullptr, 0},
	{"houseguard", "Guard", "House Guard", EStyle::One, {910.0f, 117.0f, 0.12f, 0.0f, 6.2f, 0.5f}, 0.0f, {&GShieldBash, nullptr}, nullptr, 0},
	{"footman", "Footman", "Hall Footman", EStyle::Two, {845.0f, 110.0f, 0.1f, 0.0f, 6.0f, 0.5f}, 0.0f, {&GSweepingHaft, nullptr}, nullptr, 0},
	{"archer", "Groundskeeper", "Gallery Archer", EStyle::One, {585.0f, 98.0f, 0.06f, 0.0f, 5.6f, 0.5f}, 14.0f, {&GBarrage, nullptr}, nullptr, 0},
	{"duellist", "Watchman", "Court Duellist", EStyle::One, {780.0f, 123.0f, 0.1f, 0.0f, 6.8f, 0.5f}, 0.0f, {&GLunge, &GRiposte}, nullptr, 0},
	{"sergeant", "Sergeant", "Household Sergeant", EStyle::Two, {1300.0f, 143.0f, 0.2f, 0.0f, 5.4f, 0.6f}, 0.0f, {&GCleavingArc, &GMailedFist}, nullptr, 0},
	{"magister", "Magister", "Court Magister", EStyle::One, {650.0f, 91.0f, 0.0f, 0.0f, 5.0f, 0.5f}, 13.0f, {&GCandleflame, &GSpilledLamp}, nullptr, 0},
	{"chaplain", "Chaplain", "House Chaplain", EStyle::One, {650.0f, 85.0f, 0.0f, 0.0f, 5.0f, 0.5f}, 13.0f, {&GGrace, &GRebuke}, nullptr, 0},
	{"courtier", "Watchman", "Lady-in-Waiting", EStyle::One, {650.0f, 91.0f, 0.0f, 0.0f, 5.0f, 0.5f}, 12.0f, {&GColdRegard, nullptr}, nullptr, 0},
	{"librarian", "Magister", "Royal Librarian", EStyle::One, {585.0f, 91.0f, 0.0f, 0.0f, 5.0f, 0.5f}, 13.0f, {&GHush, &GFallingShelves}, nullptr, 0},
	{"hookwarden", "Hookwarden", "Hook Warden", EStyle::Brute, {2860.0f, 560.0f, 0.08f, 0.0f, 5.0f, 0.75f}, 0.0f, {&GHookAndDrag, &GGutHook}, nullptr, 0},
	{"bloatwarden", "Bloatwarden", "Bloated Warden", EStyle::Brute, {2990.0f, 430.0f, 0.04f, 0.0f, 4.4f, 0.85f}, 0.0f, {&GBellyFlop, &GLeakingBile}, nullptr, 0},
	{"fleshwarden", "Warden", "Undercroft Warden", EStyle::Brute, {3870.0f, 560.0f, 0.08f, 0.0f, 5.0f, 0.625f}, 0.0f, {&GHaymaker, &GWideChop}, nullptr, 0},
	{"sludge", "Curdle", "Sludge", EStyle::Brute, {490.0f, 78.0f, 0.0f, 0.0f, 4.6f, 0.6f}, 0.0f, {&GSpit, nullptr}, "sludgeling", 3},
	{"sludgeling", "Curdle", "Sludgeling", EStyle::Brute, {143.0f, 26.0f, 0.0f, 0.0f, 5.6f, 0.3f}, 0.0f, {nullptr, nullptr}, nullptr, 0},
	{"greatsludge", "Curdle", "Great Sludge", EStyle::Brute, {910.0f, 124.0f, 0.0f, 0.0f, 4.0f, 1.0f}, 0.0f, {&GSlopOver, nullptr}, "sludge", 2},
	{"tallow", "Curdle", "Tallow Slime", EStyle::Brute, {715.0f, 85.0f, 0.0f, 0.0f, 3.8f, 0.7f}, 0.0f, {&GHotFat, nullptr}, "tallowblob", 4},
	{"tallowblob", "Curdle", "Tallow Blob", EStyle::Brute, {156.0f, 26.0f, 0.0f, 0.0f, 4.8f, 0.3f}, 0.0f, {nullptr, nullptr}, nullptr, 0},
	{"offal", "Curdle", "Offal Slime", EStyle::Brute, {455.0f, 85.0f, 0.0f, 0.0f, 5.8f, 0.55f}, 0.0f, {&GBurst, nullptr}, "gobbet", 3},
	{"gobbet", "Curdle", "Gobbet", EStyle::Brute, {130.0f, 29.0f, 0.0f, 0.0f, 6.2f, 0.3f}, 0.0f, {nullptr, nullptr}, nullptr, 0},
};
