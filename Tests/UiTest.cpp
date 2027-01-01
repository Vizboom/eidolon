// Drives the interface with a pretend mouse and keyboard, and checks what it asks the game to do.
#include "../Source/Eidolon/Core/EidolonCore.h"
#include "../Source/Eidolon/Core/EidolonUI.h"

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>

using namespace Eidolon::Ui;
namespace Loot = Eidolon::Loot;

static void Expect(bool bOk, const char* What) { if (!bOk) { std::printf("FAIL: %s\n", What); std::exit(1); } }

struct Player
{
	Screen Ui;
	View Game;
	Input Now;
	std::vector<Quad> Drawn;
	Orders Last;
	Player() { Now.Dt = 1.f / 60; }
	Orders Frame()
	{
		Drawn.clear(); Last = Orders();
		Now.Time += Now.Dt;
		Ui.Frame(Now, Game, Drawn, Last);
		Now.Pressed.clear(); Now.MoveX = Now.MoveY = 0;
		return Last;
	}
	Orders Press(const std::string& Key) { Now.Pressed.push_back(Key); return Frame(); }
	void Point(int Id)
	{
		Frame();
		const Screen::Box B = Ui.Find(Id);
		Expect(B.W > 0, ("something to point at, id " + std::to_string(Id)).c_str());
		Now.X = B.X + B.W / 2; Now.Y = B.Y + B.H / 2;
	}
	Orders Click(int Id) { Point(Id); Now.bLeft = true; const Orders O = Press("LeftMouseButton"); Now.bLeft = false; Frame(); return O; }
	Orders RightClick(int Id) { Point(Id); Now.bRight = true; const Orders O = Press("RightMouseButton"); Now.bRight = false; Frame(); return O; }
	/** Press on one thing, carry it to another, and let go. */
	void Drag(int From, int To)
	{
		Point(From); Now.bLeft = true; Press("LeftMouseButton");
		Point(To); Frame(); Now.bLeft = false; Frame(); Frame();
	}
};

static void Saved()
{
	Options A;
	Expect(A.Preset() == 3, "it starts at epic, as the game looked before there were settings");
	for (int i = 0; i < 4; ++i) { A.SetPreset(i); Expect(A.Preset() == i, "each preset is recognised"); }
	A.Shadows = 1; Expect(A.Preset() == -1, "a change by hand is nobody's preset");

	A.Brightness = 135; A.FrameCap = 90; A.bVSync = true; A.Slots[0] = -1; A.Slots[9] = 0; A.Keys[BindJump][0] = Chord{"F", true, false, true};
	A.Keys[BindForward][1] = Chord(); A.PartX[PartBar1] = 0.25f; A.PartY[PartBar1] = 0.75f; A.bSecondBar = true; A.Columns[1] = 2;
	Options B; B.Load(A.Save());
	Expect(B.Save() == A.Save(), "what is saved comes back");
	Expect(B.Keys[BindJump][0].Key == "F" && B.Keys[BindJump][0].bShift && B.Keys[BindJump][0].bAlt && !B.Keys[BindJump][0].bCtrl, "with what was held");
	Expect(A.Save().find('\n') == std::string::npos, "on one line, for the ini file");

	Options C; C.Load("resolution=5000;shadows=-4;slot0=99;nonsense;=;key3.1=|0;part0=abc;part9=1,2;view=");
	Expect(C.Resolution == 100 && C.Shadows == 0 && C.Slots[0] == -1 && C.Keys[3][1].Key.empty(), "a damaged file does no harm");
}

static void Keys()
{
	Player P;
	Expect(P.Press("One").Use == std::vector<int>{0}, "1 uses the first button");
	P.Ui.Chosen.Slots[0] = 3;
	Expect(P.Press("One").Use == std::vector<int>{3}, "whatever is on it");
	P.Now.bShift = true;
	Expect(P.Press("Two").Use == std::vector<int>{1}, "with shift held and no second bar, 2 still works");
	P.Ui.Chosen.bSecondBar = true; P.Ui.Chosen.Slots[7] = 5;
	Expect(P.Press("Two").Use == std::vector<int>{5}, "shift and 2 is the second bar's");
	P.Now.bShift = false;
	Expect(P.Press("SpaceBar").bJump && P.Press("Tab").bNextTarget && P.Press("T").bTravel && P.Press("R").bRestart, "the other keys");
	Expect(P.Press("G").bChanged && !P.Ui.Chosen.bRays, "G turns ray tracing off");

	P.Press("O");
	Expect(P.Ui.IsOpen() && P.Press("One").Use.empty() && !P.Press("SpaceBar").bJump, "in the options, game keys do nothing");
	P.Press("O");
	Expect(!P.Ui.IsOpen(), "O closes them again");
	P.Press("O"); P.Press("Escape");
	Expect(!P.Ui.IsOpen(), "so does escape");

	// Giving a key.
	P.Press("O"); P.Click(Screen::IdTab + TabControls);
	P.Click(Screen::IdKey + BindJump * 2);
	Expect(P.Ui.Capturing() == BindJump * 2, "it waits for a key");
	bool bAll = false;
	for (const std::string& K : P.Ui.Watched()) bAll = bAll || K == "Q";
	Expect(bAll, "and listens to every key meanwhile");
	P.Press("Q");
	Expect(P.Ui.Capturing() < 0 && P.Ui.Chosen.Keys[BindJump][0].Key == "Q", "Q now jumps");
	P.Click(Screen::IdKey + BindJump * 2); P.Press("One");
	Expect(P.Ui.Chosen.Keys[BindJump][0].Key == "One" && P.Ui.Chosen.Keys[BindSlot][0].Key.empty(), "a key does one thing only");
	P.Click(Screen::IdKey + BindTarget * 2 + 1); P.Now.bCtrl = true; P.Press("LeftControl"); P.Press("E"); P.Now.bCtrl = false; P.Frame();
	Expect(P.Ui.Chosen.Keys[BindTarget][1].Key == "E" && P.Ui.Chosen.Keys[BindTarget][1].bCtrl, "ctrl and E together");
	P.Click(Screen::IdKey + BindTravel * 2); P.Now.bShift = true; P.Press("LeftShift"); P.Now.bShift = false; P.Frame();
	Expect(P.Ui.Chosen.Keys[BindTravel][0].Key == "LeftShift" && !P.Ui.Chosen.Keys[BindTravel][0].bShift, "shift alone, once let go");
	P.RightClick(Screen::IdKey + BindTravel * 2);
	Expect(P.Ui.Chosen.Keys[BindTravel][0].Key.empty(), "right click clears");
	P.Click(Screen::IdKey + BindTravel * 2); P.Press("Escape");
	Expect(P.Ui.Capturing() < 0 && P.Ui.IsOpen() && P.Ui.Chosen.Keys[BindTravel][0].Key.empty(), "escape gives up without closing");
	P.Press("O");
	Expect(P.Press("One").bJump && !P.Press("Q").bJump, "the new key works in the game");
}

static void Settings()
{
	Player P;
	P.Press("O");
	Expect(P.Click(Screen::IdPreset + 0).bChanged && P.Ui.Chosen.Preset() == 0, "the low preset");
	// Drag the resolution slider from one end to the other.
	P.Frame(); const Screen::Box S = P.Ui.Find(Screen::IdSlider + 0);
	P.Now.X = S.X + S.W / 2; P.Now.Y = S.Y + S.H / 2; P.Now.bLeft = true; P.Press("LeftMouseButton");
	P.Now.X = S.X + S.W + 300; P.Frame();
	Expect(P.Ui.Chosen.Resolution == 100, "dragged past the end stops at the end");
	P.Now.X = S.X - 300; P.Now.Y += 200; P.Frame();
	Expect(P.Ui.Chosen.Resolution == 50, "and it stays held off the track");
	P.Now.bLeft = false; P.Frame(); P.Now.X = S.X + S.W; P.Frame();
	Expect(P.Ui.Chosen.Resolution == 50, "until it is let go");
	P.Click(Screen::IdToggle + 0);
	Expect(P.Ui.Chosen.bRays, "ray tracing back on");
	P.Click(Screen::IdButton + 4);
	Expect(P.Ui.Chosen.Preset() == 3, "default graphics");
	P.Click(Screen::IdButton + 6);
	Expect(!P.Ui.IsOpen(), "back to the game");
}

static void Bars()
{
	Player P;
	P.Press("O"); P.Click(Screen::IdTab + TabBars);
	const auto Count = [&](int Ability) { int N = 0; for (int i = 0; i < SlotCount; ++i) N += P.Ui.Chosen.Slots[i] == Ability; return N; };
	P.Drag(Screen::IdSlot + 0, Screen::IdSlot + 1);
	Expect(P.Ui.Chosen.Slots[0] == 1 && P.Ui.Chosen.Slots[1] == 0, "dragging one onto another swaps them");
	P.Drag(Screen::IdSlot + 0, Screen::IdSlot + 8);
	Expect(P.Ui.Chosen.Slots[0] == -1 && P.Ui.Chosen.Slots[8] == 1, "onto an empty button moves it");
	P.Drag(Screen::IdBook + 4, Screen::IdSlot + 0);
	Expect(P.Ui.Chosen.Slots[0] == 4 && P.Ui.Chosen.Slots[4] == -1 && Count(4) == 1, "from the list, without doubles");
	P.Drag(Screen::IdSlot + 0, Screen::IdTab + TabBars);
	Expect(P.Ui.Chosen.Slots[0] == 4, "dropped nowhere, it goes back");
	P.RightClick(Screen::IdSlot + 0);
	Expect(P.Ui.Chosen.Slots[0] == -1, "right click empties");
	P.Click(Screen::IdShape + 1);
	Expect(P.Ui.Chosen.Columns[0] == 3, "three across");
	P.Click(Screen::IdButton + 3);
	Expect(P.Ui.Chosen.bSecondBar, "second bar");

	// Moving things about the screen.
	P.Click(Screen::IdButton + 5);
	Expect(P.Ui.IsArranging() && P.Ui.IsOpen(), "arranging, with the game waiting");
	P.Frame();
	const Screen::Box Before = P.Ui.Find(Screen::IdPart + PartFriend);
	P.Now.X = Before.X + Before.W - 8; P.Now.Y = Before.Y + 8; P.Now.bLeft = true; P.Press("LeftMouseButton");
	P.Now.X += 700; P.Now.Y += 300; P.Frame(); P.Now.bLeft = false; P.Frame(); P.Frame();
	const Screen::Box After = P.Ui.Find(Screen::IdPart + PartFriend);
	Expect(std::abs(After.X - Before.X - 700) < 2 && std::abs(After.Y - Before.Y - 300) < 2, "a frame goes where it is dragged");
	P.Now.X = After.X + After.W - 8; P.Now.Y = After.Y + 8; P.Now.bLeft = true; P.Press("LeftMouseButton");
	P.Now.X = 9000; P.Now.Y = -900; P.Frame(); P.Now.bLeft = false; P.Frame(); P.Frame();
	const Screen::Box Edge = P.Ui.Find(Screen::IdPart + PartFriend);
	Expect(Edge.X + Edge.W <= P.Now.Width + 0.5f && Edge.Y >= 0, "but never off it");
	P.Drag(Screen::IdSlot + 1, Screen::IdSlot + 2);
	Expect(P.Ui.Chosen.Slots[2] == 0, "abilities can be dragged here too");
	P.Click(Screen::IdButton + 2);
	Expect(P.Ui.Chosen.PartX[PartFriend] < 0 && P.Ui.Chosen.Slots[0] == 0 && P.Ui.Chosen.Columns[0] == 6, "put it all back");
	P.Click(Screen::IdButton + 1);
	Expect(P.Ui.IsMenu(), "done returns to the options");
}

static void Mouse()
{
	Player P;
	P.Now.X = 400; P.Now.Y = 400; P.Now.bLeft = true;
	Orders O = P.Press("LeftMouseButton"); P.Now.bLeft = false;
	Expect(O.bSelect && !O.bSelectKeeps && O.SelectX == 400 && O.Use.empty(), "a left click picks in the world");

	P.Now.bRight = true; O = P.Press("RightMouseButton");
	Expect(!O.bSelect, "a right button just down is not yet a click");
	P.Now.bRight = false; O = P.Frame();
	Expect(O.bSelect && O.bSelectKeeps && O.SelectX == 400 && O.SelectY == 400, "let go quickly, it picks too");

	P.Now.bRight = true; P.Press("RightMouseButton");
	for (int i = 0; i < 30; ++i) { P.Now.MoveX = 0.5f; P.Now.X = 600; P.Frame(); }
	P.Now.bRight = false;
	Expect(!P.Frame().bSelect, "a right drag only turns the camera");

	P.Point(Screen::IdSlot + 2); P.Now.bLeft = true; O = P.Press("LeftMouseButton"); P.Now.bLeft = false;
	Expect(O.Use == std::vector<int>{2} && !O.bSelect, "a click on a button uses it and picks nothing");
	P.Now.bRight = true; P.Press("RightMouseButton"); P.Now.bRight = false;
	Expect(!P.Frame().bSelect, "nor does a right click on the bar");
	P.Click(Screen::IdButton);
	Expect(P.Ui.IsMenu(), "the options button");
}

static Loot::Thing Gear(int Slot, Loot::EArmour Armour = Loot::EArmour::Plate, int Rarity = Loot::Common, unsigned Seed = 5)
{
	Loot::Thing T; T.Slot = Slot; T.Armour = static_cast<int>(Armour); T.Rarity = Rarity; T.Level = 10; T.Seed = Seed;
	return T;
}

static void Bag()
{
	Player P;
	P.Game.Bag = {Loot::Plain(0), Gear(Loot::SlotHelm)};
	P.Frame();
	Expect(P.Ui.Find(Screen::IdBag).W == 0, "the bag starts shut");
	P.Press("B");
	Expect(P.Ui.IsBag() && !P.Ui.IsOpen(), "B opens it, and the game goes on");
	Expect(P.Press("One").Use == std::vector<int>{0} && P.Press("SpaceBar").bJump, "keys still work with it open");
	Orders O = P.Click(Screen::IdBag + 1);
	Expect(O.BagDrop < 0 && O.Wear < 0 && O.Use.empty() && !O.bSelect, "nothing is worn out there, and the click goes no further");
	Expect(P.RightClick(Screen::IdBag + 0).BagDrop == 0, "a right click puts a thing down");
	O = P.RightClick(Screen::IdBag + 20);
	Expect(O.BagDrop < 0 && !O.bSelect, "nothing to do with a locked place");
	P.Game.SlotPrice = 100000; P.Game.Level = 45; P.Game.Capacity = 24; P.Game.Bank = 50;
	Expect(!P.Click(Screen::IdButton + 8).bBuySlot, "cannot buy without the money");
	P.Game.Bank = 200000;
	Expect(P.Click(Screen::IdButton + 8).bBuySlot, "can with it");
	P.Press("Escape");
	Expect(!P.Ui.IsBag(), "escape shuts it");
	P.Click(Screen::IdButton + 7);
	Expect(P.Ui.IsBag(), "so there is a button for it");
	P.Click(Screen::IdButton + 9);
	Expect(!P.Ui.IsBag(), "and a cross");
	P.Press("I"); P.Press("O");
	Expect(P.Ui.IsOpen() && !P.Ui.IsBag(), "the options put it away");
	P.Press("O");

	// An old file of saved keys keeps its places, and gets the new ones.
	Options Old; Old.Load("key10.0=Q|0;key21.0=E|0;key23.0=H|0;slot3=9;slot4=12");
	Expect(Old.Keys[BindSlot][0].Key == "Q" && Old.Keys[BindSlot + 11][0].Key == "E" && Old.Keys[BindBag][0].Key == "B", "saved keys from before still fit");
	Expect(Old.Slots[3] == 9 && Old.Slots[4] == -1, "and saved buttons hold only abilities there are");
}

/** In the armory, with a few things to hand. */
static void Stocked(Player& P, Loot::Progress& Career)
{
	Career.Level = 30; Career.Bank = 100000;
	Career.Built[Loot::StationStash] = true;
	Career.Stash = {Gear(Loot::SlotHelm), Gear(Loot::SlotHelm, Loot::EArmour::Cloth), Gear(Loot::SlotNeck), Loot::Plain(Loot::Iron), Loot::Plain(Loot::Iron), Loot::Plain(Loot::Iron), Loot::Plain(Loot::Wood), Loot::Plain(Loot::Wood), Loot::Plain(1), Gear(Loot::SlotPants, Loot::EArmour::Plate, Loot::Rare)};
	P.Game.Career = &Career;
	P.Game.bArmory = true;
	P.Game.Level = Career.Level;
	P.Frame();
}
/** Do as the game does: click, apply, and show what that leaves. */
static Orders Act(Player& P, Loot::Progress& Career, int Id, bool bRight = false)
{
	const Orders O = bRight ? P.RightClick(Id) : P.Click(Id);
	Eidolon::Rng Dice;
	Apply(Career, O, Dice);
	return O;
}

static void Armoury()
{
	Player P;
	Loot::Progress Career;
	Stocked(P, Career);
	Expect(P.Ui.Find(Screen::IdSlot).W == 0 && P.Ui.Find(Screen::IdSetOut).W > 0, "no action bars at home, but a way out");
	Expect(P.Press("One").Use.empty() && P.Press("T").bTravel == false && P.Press("SpaceBar").bJump, "nothing to fight, but room to jump");
	P.Press("B");
	Expect(P.Ui.Pane() == PaneGear && !P.Ui.IsOpen() && !P.Ui.IsBag(), "B shows the gear, and the game goes on");
	Expect(!P.Press("SpaceBar").bJump, "but he holds still");
	P.Press("Escape");
	Expect(P.Ui.Pane() == PaneNone && !P.Ui.IsMenu(), "escape puts it away");

	Act(P, Career, Screen::IdPane + 0);
	Expect(P.Ui.Pane() == PaneGear, "or a tab does");
	// The stash shows the warrior's helm, neck and legs, not the cloth circlet.
	P.Frame();
	Expect(P.Ui.Find(Screen::IdCell + 2).W > 0 && P.Ui.Find(Screen::IdCell + 3).W == 0, "only what he can wear");
	Act(P, Career, Screen::IdCell + 0);
	Expect(Career.Worn[0][Loot::WornHelm].IsSet() && Career.Stash.size() == 9, "a click puts a helm on him");
	Act(P, Career, Screen::IdWorn + Loot::WornHelm, true);
	Expect(!Career.Worn[0][Loot::WornHelm].IsSet() && Career.Stash.size() == 10, "a right click takes it off");
	Act(P, Career, Screen::IdWorn + Loot::WornPants);
	P.Frame();
	Expect(P.Ui.Find(Screen::IdCell + 0).W > 0 && P.Ui.Find(Screen::IdCell + 1).W == 0, "picking a place shows what goes there");
	Act(P, Career, Screen::IdFilter);
	// Dragging beside the hero turns them.
	P.Now.X = P.Now.Width * 0.5f; P.Now.Y = P.Now.Height * 0.5f; P.Now.bLeft = true;
	P.Press("LeftMouseButton");
	P.Now.X += 200;
	Expect(P.Frame().Turn > 0.2f, "a drag turns the hero");
	P.Now.bLeft = false; P.Frame();

	const Orders Picked = Act(P, Career, Screen::IdHero + Loot::HeroMage);
	Expect(Picked.PickHero == Loot::HeroMage && Career.Hero == Loot::HeroMage, "another hero can be looked at");
	P.Frame();
	Expect(P.Ui.Find(Screen::IdCell + 0).W > 0 && P.Ui.Find(Screen::IdCell + 2).W == 0, "and wears cloth");
	Expect(!Act(P, Career, Screen::IdSetOut).bSetOut, "only the warrior sets out");
	Act(P, Career, Screen::IdHero + Loot::HeroWarrior);
	Expect(Act(P, Career, Screen::IdSetOut).bSetOut, "who does");

	Act(P, Career, Screen::IdPane + 1);
	Act(P, Career, Screen::IdTalent + 8);
	Expect(Career.Talents[0][8] == 1, "a talent is learnt");
	Act(P, Career, Screen::IdTalent + 15);
	Expect(Career.Talents[0][15] == 0, "not one far down the tree");
	Act(P, Career, Screen::IdForget);
	Expect(Loot::TalentSpent(Career, 0) == 0, "and it can all be started over");

	Act(P, Career, Screen::IdPane + 2);
	Act(P, Career, Screen::IdKind + 2);
	P.Frame();
	Expect(P.Ui.Find(Screen::IdCell + 1).W > 0 && P.Ui.Find(Screen::IdCell + 2).W == 0, "materials are heaped by kind");
	const long long Before = Career.Bank;
	Act(P, Career, Screen::IdCell + 0);
	Act(P, Career, Screen::IdSell);
	Expect(Career.Count(Loot::Iron) == 2 && Career.Bank == Before + 30, "one is sold");
	Act(P, Career, Screen::IdSellTreasure);
	Expect(Career.Count(1) == 0 && Career.Bank == Before + 110, "and all the treasure at once");

	Act(P, Career, Screen::IdPane + 3);
	Expect(P.Ui.Pane() == PaneWorkshop, "the workshop");
	const auto Give = [&](int Item, int Count) { for (int i = 0; i < Count; ++i) Career.Stash.push_back(Loot::Plain(Item)); };
	Act(P, Career, Screen::IdStation + Loot::StationForge);
	Act(P, Career, Screen::IdUnlock);
	Expect(!Career.Built[Loot::StationForge], "nothing to build it with");
	Give(Loot::Iron, 30); Give(Loot::Wood, 20); Give(Loot::FirstTrophy, 1);
	Act(P, Career, Screen::IdUnlock);
	Expect(Career.Built[Loot::StationForge], "the forge is built");
	const size_t Held = Career.Stash.size();
	Act(P, Career, Screen::IdMake + Loot::SlotWeapon);
	Expect(Career.Stash.size() == Held - 7 + 1 && Career.Stash.back().Slot == Loot::SlotWeapon, "a weapon is made");
	Career.Wear(static_cast<int>(Career.Stash.size()) - 1, Loot::HeroWarrior, Loot::WornWeapon);
	P.Frame();
	Act(P, Career, Screen::IdPick + 0);
	Act(P, Career, Screen::IdRaise);
	Expect(Career.Worn[0][Loot::WornWeapon].Plus == 1, "and raised where it is worn");
	// A stored piece stays picked though paying for it moves what is stored about.
	Career.Stash.clear();
	Give(Loot::Iron, 30);
	Career.Stash.push_back(Gear(Loot::SlotHelm, Loot::EArmour::Plate, Loot::Common, 99));
	P.Frame();
	Act(P, Career, Screen::IdPick + 1);
	Act(P, Career, Screen::IdRaise);
	Act(P, Career, Screen::IdRaise);
	Expect(Career.Stash.back().Plus == 2 && Career.Count(Loot::Iron) == 25, "twice running");

	Give(Loot::Linen, 20); Give(Loot::Wood, 20);
	Act(P, Career, Screen::IdStation + Loot::StationLoom);
	Act(P, Career, Screen::IdUnlock);
	Act(P, Career, Screen::IdSew);
	Expect(Career.Bags == 1, "a bag is sewn");
	Act(P, Career, Screen::IdWeave + 3 + 2);
	Expect(Career.Stash.back().Slot == Loot::SlotHat, "and a hat woven");

	Give(Loot::Jelly, 10); Give(Loot::FirstTrophy + 1, 1);
	Act(P, Career, Screen::IdStation + Loot::StationCauldron);
	Act(P, Career, Screen::IdUnlock);
	Act(P, Career, Screen::IdBrew + Eidolon::PotionFury);
	Act(P, Career, Screen::IdBelt + Eidolon::PotionFury);
	Expect(Career.Count(Loot::FirstPotion) == Loot::Brewed && Career.Belt[0] == Loot::FirstPotion, "potions are brewed and taken");

	Career.Level = 45;
	Give(Loot::Wax, 40); Give(Loot::Stitching, 10); Give(Loot::FirstTrophy + 3, 1); Give(Loot::Dust, 3);
	Act(P, Career, Screen::IdStation + Loot::StationEnchant);
	Act(P, Career, Screen::IdUnlock);
	Act(P, Career, Screen::IdPick + 0);
	Act(P, Career, Screen::IdEnchant + Loot::Keen);
	Expect(Career.Worn[0][Loot::WornWeapon].Enchant == Loot::Keen, "the weapon is enchanted");
	Give(Loot::Iron, 20); Give(Loot::FirstTrophy + 4, 1); Give(Loot::FirstGem, 1);
	Act(P, Career, Screen::IdStation + Loot::StationJeweler);
	Act(P, Career, Screen::IdUnlock);
	Act(P, Career, Screen::IdPick + 0);
	Act(P, Career, Screen::IdGem + 0);
	Expect(Career.Worn[0][Loot::WornWeapon].Gem == 1, "and set with a ruby");
	Act(P, Career, Screen::IdMake + Loot::SlotNeck);
	Expect(Career.Stash.back().Slot == Loot::SlotNeck, "a necklace is made");

	// By a station, the use key opens it.
	P.Press("Escape");
	P.Game.NearStation = Loot::StationForge;
	P.Frame();
	P.Press("E");
	Expect(P.Ui.Pane() == PaneWorkshop && P.Ui.Find(Screen::IdMake + Loot::SlotWeapon).W > 0, "E opens the forge");
	P.Press("Escape");
	P.Game.NearStation = -1;

	// With dummies and no screen up, he can fight in here.
	P.Game.bTraining = true;
	P.Game.Potion[0] = Loot::FirstPotion; P.Game.PotionsLeft[0] = 3;
	P.Frame();
	Expect(P.Ui.Find(Screen::IdSlot).W > 0 && P.Ui.Find(Screen::IdPotion).W > 0 && P.Ui.Find(Screen::IdSetOut).W > 0, "bars and potions at the dummies");
	Expect(P.Press("One").Use.size() == 1 && P.Press("H").Drink == 0 && P.Press("Tab").bNextTarget && !P.Press("T").bTravel, "to fight with");
	Expect(P.Click(Screen::IdPotion).Drink == 0, "or a click");
	Expect(P.Click(Screen::IdSlot).Use.size() == 1, "and the buttons");
	P.Now.X = P.Now.Width * 0.5f; P.Now.Y = P.Now.Height * 0.55f;
	Expect(P.Press("LeftMouseButton").bSelect, "a click picks a dummy");
	P.Game.Dummies.bShown = true; P.Game.Dummies.Total = 100; P.Game.Dummies.By = {{0, 100.f}};
	P.Frame();
	P.Press("B");
	Expect(P.Ui.Find(Screen::IdSlot).W == 0 && P.Press("One").Use.empty(), "not with a screen up");
	P.Press("Escape");

	P.Game.bArmory = false; P.Frame();
	Expect(P.Ui.Pane() == PaneNone && P.Ui.Find(Screen::IdSlot).W > 0, "out on a run the bars are back");

	// A newly learnt ability takes a free button.
	Player Q;
	Q.Game.Abilities[9].bKnown = false;
	Q.Frame();
	Q.Game.Abilities[9].bKnown = true;
	Expect(Q.Frame().bChanged && Q.Ui.Chosen.Slots[BarSlots] == 9 && Q.Ui.Chosen.bSecondBar, "on the second bar, which appears");
}

/** The armory's screens stay on the screen and clear of one another at any size. */
static void ArmouryFits()
{
	const float Sizes[][2] = {{1920, 1080}, {1280, 650}, {1024, 576}, {2560, 1440}, {3840, 2160}, {2560, 1080}, {1280, 1024}, {1440, 900}};
	// Each kind of control, and how many of it there can be.
	const int Bases[][2] = {{Screen::IdPane, 5}, {Screen::IdTakeQuest, 4}, {Screen::IdDropQuest, 3}, {Screen::IdClaimQuest, 3}, {Screen::IdClaimStory, 1}, {Screen::IdHero, 6}, {Screen::IdSetOut, 1}, {Screen::IdWorn, 11}, {Screen::IdFilter, 1}, {Screen::IdPrev, 1}, {Screen::IdNext, 1}, {Screen::IdForget, 1},
		{Screen::IdSell, 1}, {Screen::IdSellStack, 1}, {Screen::IdSellTreasure, 1}, {Screen::IdKind, 4}, {Screen::IdStation, 7}, {Screen::IdUnlock, 1}, {Screen::IdMake, 10}, {Screen::IdRaise, 1}, {Screen::IdBreak, 1}, {Screen::IdOpenStash, 1}, {Screen::IdSew, 1},
		{Screen::IdEnchant, 6}, {Screen::IdGem, 4}, {Screen::IdWeave, 6}, {Screen::IdBrew, 5}, {Screen::IdBelt, 5}, {Screen::IdPick, 30}, {Screen::IdPickPrev, 1}, {Screen::IdPickNext, 1},
		{Screen::IdPotion, 2}, {Screen::IdTalent, 16}, {Screen::IdCell, 66}, {Screen::IdButton, 1}};
	for (const auto& Size : Sizes)
		// Each screen, then each station of the workshop, built and with everything to hand.
		for (int Pane = PaneNone; Pane <= PaneQuests + Loot::StationCount; ++Pane)
		{
			Player P;
			Loot::Progress Career;
			P.Now.Width = Size[0]; P.Now.Height = Size[1];
			Stocked(P, Career);
			for (int i = 0; i < 80; ++i) Career.Stash.push_back(Gear(Loot::SlotBelt, Loot::EArmour::Plate, Loot::Common, static_cast<unsigned>(i)));
			Career.FillBoard(); Career.Take(0); Career.Take(0); Career.Taken[1].Have = Career.Taken[1].Need;
			if (Pane > PaneQuests)
			{
				const int Station = Pane - PaneQuests - 1;
				for (bool& b : Career.Built) b = true;
				Career.Level = 60;
				for (int i = 0; i < 40; ++i) for (const int Item : {static_cast<int>(Loot::Iron), static_cast<int>(Loot::Wax), static_cast<int>(Loot::Dust), static_cast<int>(Loot::Linen)}) Career.Stash.push_back(Loot::Plain(Item));
				P.Game.NearStation = Station; P.Game.Level = 60;
				P.Frame(); P.Press("E");
				if (P.Ui.Pane() == PaneWorkshop) { P.Frame(); if (P.Ui.Find(Screen::IdPick).W > 0) P.Click(Screen::IdPick); }
				P.Game.NearStation = -1;
			}
			else P.Ui.ShowPane(Pane);
			P.Frame();
			std::vector<Screen::Box> Boxes;
			for (const auto& Base : Bases)
				for (int i = 0; i < Base[1]; ++i)
				{
					const Screen::Box B = P.Ui.Find(Base[0] + i);
					if (B.W <= 0) continue;
					Expect(B.X >= -0.5f && B.Y >= -0.5f && B.X + B.W <= Size[0] + 0.5f && B.Y + B.H <= Size[1] + 0.5f, "everything in the armory is on the screen");
					for (const Screen::Box& Other : Boxes)
						Expect(B.X + B.W <= Other.X + 0.5f || Other.X + Other.W <= B.X + 0.5f || B.Y + B.H <= Other.Y + 0.5f || Other.Y + Other.H <= B.Y + 0.5f, "and nothing covers anything else");
					Boxes.push_back(B);
				}
			Expect(Boxes.size() >= 12, "with its controls");
		}
}

static void Board()
{
	Player P;
	Loot::Progress Career;
	Stocked(P, Career);
	Career.FillBoard();
	P.Game.bNearBoard = true;
	P.Frame(); P.Press("E");
	Expect(P.Ui.Pane() == PaneQuests, "E reads the board");
	P.Game.bNearBoard = false;
	P.Frame();
	for (int i = 0; i < Loot::BoardSize; ++i) Expect(P.Ui.Find(Screen::IdTakeQuest + i).W > 0, "four bounties");
	for (int i = 0; i < 4; ++i) Act(P, Career, Screen::IdTakeQuest);
	Expect(static_cast<int>(Career.Taken.size()) == Loot::MostTaken && Career.Offers.size() == 1, "three are taken and no more");
	Act(P, Career, Screen::IdDropQuest + 2);
	Expect(Career.Taken.size() == 2, "one is given up");
	Career.Taken[0].Have = Career.Taken[0].Need;
	P.Frame();
	const long long Bank = Career.Bank;
	Act(P, Career, Screen::IdClaimQuest);
	Expect(Career.Taken.size() == 1 && Career.Bank > Bank && Career.Renown > 0, "one is paid for");
	Act(P, Career, Screen::IdClaimStory);
	Expect(Career.Chapter == 0, "the story is not done yet");
	Career.ChapterHave = 99;
	Act(P, Career, Screen::IdClaimStory);
	Expect(Career.Chapter == 1 && Career.ChapterHave == 0, "and now it is");
	Career.Chapter = Loot::ChapterCount();
	P.Frame();
	Expect(P.Ui.Find(Screen::IdClaimStory).W == 0 && P.Ui.Pane() == PaneQuests, "after the last there is nothing to claim");
}

/** Everything that can be clicked is on the screen, and nothing covers anything else. */
static void Fits()
{
	const float Sizes[][2] = {{1920, 1080}, {1280, 650}, {1024, 576}, {2560, 1440}, {3840, 2160}, {2560, 1080}, {1280, 1024}};
	for (const auto& Size : Sizes)
		for (int Tab = 0; Tab < TabCount; ++Tab)
		{
			Player P;
			P.Now.Width = Size[0]; P.Now.Height = Size[1];
			P.Ui.Open(static_cast<ETab>(Tab));
			P.Frame();
			std::vector<Screen::Box> Boxes;
			const int Ids[] = {Screen::IdTab, Screen::IdPreset, Screen::IdSlider, Screen::IdToggle, Screen::IdKey, Screen::IdButton + 1, Screen::IdSlot, Screen::IdBook, Screen::IdShape};
			for (const int Base : Ids)
				for (int i = 0; i < 64; ++i)
				{
					const Screen::Box B = P.Ui.Find(Base + i);
					if (B.W <= 0 || (Base == Screen::IdButton + 1 && i > 6)) continue;
					Expect(B.X >= 0 && B.Y >= 0 && B.X + B.W <= Size[0] && B.Y + B.H <= Size[1], "everything is on the screen");
					for (const Screen::Box& Other : Boxes)
						Expect(B.X + B.W <= Other.X + 0.5f || Other.X + Other.W <= B.X + 0.5f || B.Y + B.H <= Other.Y + 0.5f || Other.Y + Other.H <= B.Y + 0.5f, "no two overlap");
					Boxes.push_back(B);
				}
			Expect(Boxes.size() >= 10, "the window has its controls");
		}
	for (const auto& Size : Sizes)
	{
		Player P;
		P.Now.Width = Size[0]; P.Now.Height = Size[1];
		P.Press("B");
		P.Game.SlotPrice = 100000;
		P.Frame();
		const Screen::Box Shut = P.Ui.Find(Screen::IdButton + 9), Buy = P.Ui.Find(Screen::IdButton + 8), Sack = P.Ui.Find(Screen::IdButton + 7);
		for (const Screen::Box& B : {Shut, Buy, Sack}) Expect(B.W > 0 && B.X >= 0 && B.Y >= 0 && B.X + B.W <= Size[0] && B.Y + B.H <= Size[1], "the bag is on the screen");
		for (int i = 0; i < Loot::MostSlots; ++i)
		{
			const Screen::Box B = P.Ui.Find(Screen::IdBag + i);
			Expect(B.W > 0 && B.X >= 0 && B.Y >= 0 && B.X + B.W <= Size[0] && B.Y + B.H <= Size[1], "all of its places are too");
			Expect(B.Y + B.H <= Buy.Y && B.Y >= Shut.Y + Shut.H && B.Y + B.H <= Sack.Y, "clear of its buttons");
		}
	}
	for (const auto& Size : Sizes)
	{
		Player P;
		P.Now.Width = Size[0]; P.Now.Height = Size[1];
		P.Ui.Chosen.bSecondBar = true;
		P.Ui.Arrange(); P.Frame();
		const Screen::Box Gear{Size[0] - 168 * Size[1] / 1080, Size[1] - 130 * Size[1] / 1080, 168 * Size[1] / 1080, 130 * Size[1] / 1080}; // the corner the options and bag buttons live in
		for (int i = 0; i < PartCount; ++i)
		{
			const Screen::Box A = P.Ui.Find(Screen::IdPart + i);
			Expect(Size[1] < 0.66f * 1080 || A.X + A.W <= Gear.X || A.Y + A.H <= Gear.Y, "nothing starts on the bag button");
		}
		for (int i = 0; i < PartCount; ++i)
			for (int j = i + 1; j < PartCount; ++j)
			{
				const Screen::Box A = P.Ui.Find(Screen::IdPart + i), B = P.Ui.Find(Screen::IdPart + j);
				Expect(A.W > 0 && B.W > 0 && (A.X + A.W <= B.X + 0.5f || B.X + B.W <= A.X + 0.5f || A.Y + A.H <= B.Y + 0.5f || B.Y + B.H <= A.Y + 0.5f), "no part of the screen starts on top of another");
			}
	}
}

int main()
{
	Saved();
	Keys();
	Settings();
	Bars();
	Mouse();
	Bag();
	Fits();
	Armoury();
	Board(); ArmouryFits();
	std::printf("ui ok\n");
	return 0;
}
