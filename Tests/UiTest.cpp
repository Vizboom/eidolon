// Drives the interface with a pretend mouse and keyboard, and checks what it asks the game to do.
#include "../Source/Eidolon/Core/EidolonCore.h"
#include "../Source/Eidolon/Core/EidolonLoot.h"
#include "../Source/Eidolon/Core/EidolonUI.h"

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>

using namespace Eidolon::Ui;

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

static void Bag()
{
	using Eidolon::Loot::ItemBandage;
	Player P;
	P.Game.Bag = {0, ItemBandage};
	P.Frame();
	Expect(P.Ui.Find(Screen::IdBag).W == 0, "the bag starts shut");
	P.Press("B");
	Expect(P.Ui.IsBag() && !P.Ui.IsOpen(), "B opens it, and the game goes on");
	Expect(P.Press("One").Use == std::vector<int>{0} && P.Press("SpaceBar").bJump, "keys still work with it open");
	Orders O = P.Click(Screen::IdBag + 0);
	Expect(O.BagUse < 0 && O.BagDrop < 0 && O.Use.empty() && !O.bSelect, "treasure is not used, and the click goes no further");
	Expect(P.Click(Screen::IdBag + 1).BagUse == 1, "a click uses a bandage");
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
	Expect(P.Press("H").bHeal, "H heals");

	// An old file of saved keys keeps its places, and gets the new ones.
	Options Old; Old.Load("key10.0=Q|0;key21.0=E|0");
	Expect(Old.Keys[BindSlot][0].Key == "Q" && Old.Keys[BindSlot + 11][0].Key == "E" && Old.Keys[BindBag][0].Key == "B", "saved keys from before still fit");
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
		for (int i = 0; i < 36; ++i)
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
	std::printf("ui ok\n");
	return 0;
}
