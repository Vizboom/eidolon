#include "EidolonArmory.h"

#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/PackageName.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
	/** What something of this colour is made of. */
	const TCHAR* StuffOf(uint32 Colour)
	{
		switch (Colour)
		{
		case 0x8c8078: case 0x4a4442: return TEXT("Stone");
		case 0x6a6058: case 0x58504a: return TEXT("Flag");
		case 0x6a4428: case 0x3a2616: case 0x5a3a20: case 0x7a5030: case 0x4a3018: return TEXT("Wood");
		case 0x8a8e96: case 0xb08a40: case 0x2a2a2e: return TEXT("Metal");
		case 0x3060c0: case 0x40a050: case 0xc03030: case 0x2050d0: case 0x20b060: case 0xc02030: case 0xe0a020: return TEXT("Metal"); // glass and cut stones, which shine as much
		case 0xffa030: case 0xff7a20: case 0x9ac8ff: case 0xc0a0ff: case 0x9af07a: return TEXT("Glow");
		default: return TEXT("Cloth");
		}
	}
}

AEidolonArmory::AEidolonArmory()
{
	using namespace Eidolon::Loot;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	RootComponent->SetMobility(EComponentMobility::Static);
	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeAt(TEXT("/Engine/BasicShapes/Cube.Cube"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> TubeAt(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> BallAt(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> PaintAt(TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
	Cube = CubeAt.Object; Tube = TubeAt.Object; Ball = BallAt.Object; Paint = PaintAt.Object;

	const uint32 Stone = 0x8c8078, Dark = 0x4a4442, Flag = 0x6a6058, Wooden = 0x6a4428, Beam = 0x3a2616, Ironwork = 0x8a8e96, Gold = 0xb08a40, Red = 0x7a1a1e,
		Straw = 0xb89a58, Cloth = 0xcabfa8, Blue = 0x2a3a6a, Green = 0x3a5a34, Flame = 0xffa030, Black = 0x2a2a2e, Sheet = 0x8a8478;

	// The room. The heroes look towards -X, and the camera that looks at them stands at X -490.
	Block(Cube, FVector(-150.f, 0.f, -25.f), FVector(1350.f, 1650.f, 50.f), Dark, true);
	for (int32 i = 0; i < 6; ++i)
		for (int32 j = 0; j < 8; ++j)
			Block(Cube, FVector(-700.f + i * 220.f, -770.f + j * 220.f, -0.5f), FVector(212.f, 212.f, 2.f), (i + j) % 2 ? Flag : 0x58504a);
	Block(Cube, FVector(545.f, 0.f, 260.f), FVector(50.f, 1700.f, 520.f), Stone, true);
	Block(Cube, FVector(-845.f, 0.f, 260.f), FVector(50.f, 1700.f, 520.f), Stone, true);
	Block(Cube, FVector(-150.f, 845.f, 260.f), FVector(1440.f, 50.f, 520.f), Stone, true);
	Block(Cube, FVector(-150.f, -845.f, 260.f), FVector(1440.f, 50.f, 520.f), Stone, true);
	Block(Cube, FVector(-150.f, 0.f, 545.f), FVector(1440.f, 1740.f, 50.f), Beam, true);
	// Courses of stone across the far wall, and beams overhead.
	for (int32 Row = 0; Row < 8; ++Row) Block(Cube, FVector(519.f, 0.f, 62.f * Row + 62.f), FVector(3.f, 1640.f, 4.f), Dark);
	for (int32 i = 0; i < 5; ++i) Block(Cube, FVector(-620.f + i * 260.f, 0.f, 505.f), FVector(40.f, 1640.f, 40.f), Wooden);
	for (float Side : {-1.f, 1.f})
	{
		Block(Tube, FVector(470.f, Side * 370.f, 260.f), FVector(60.f, 60.f, 520.f), Dark, true);
		Block(Cube, FVector(515.f, Side * 240.f, 230.f), FVector(5.f, 100.f, 230.f), Red);
		Block(Cube, FVector(508.f, Side * 240.f, 350.f), FVector(8.f, 128.f, 10.f), Gold);
		Block(Ball, FVector(508.f, Side * 240.f, 260.f), FVector(4.f, 44.f, 44.f), Gold);
		// A torch beside each pillar.
		Block(Cube, FVector(490.f, Side * 440.f, 190.f), FVector(40.f, 10.f, 10.f), Ironwork);
		Block(Tube, FVector(470.f, Side * 440.f, 205.f), FVector(10.f, 10.f, 40.f), Beam);
		Block(Ball, FVector(470.f, Side * 440.f, 234.f), FVector(12.f, 12.f, 22.f), Flame);
		Lamp(FVector(440.f, Side * 440.f, 250.f), 5000.f, FLinearColor(1.f, 0.55f, 0.22f), false);
		Lamp(FVector(-150.f, Side * 650.f, 360.f), 4500.f, FLinearColor(1.f, 0.72f, 0.45f), false);
		Lamp(FVector(-620.f, Side * 420.f, 360.f), 3000.f, FLinearColor(1.f, 0.72f, 0.45f), false);
	}
	// The dais, with a light in front of and above whoever stands on it.
	Block(Tube, FVector(0.f, 0.f, 3.f), FVector(170.f, 170.f, 6.f), Stone, true);
	Block(Tube, FVector(0.f, 0.f, 6.5f), FVector(144.f, 144.f, 2.f), Dark);
	Lamp(FVector(-260.f, -170.f, 300.f), 6000.f, FLinearColor(1.f, 0.9f, 0.78f), true);
	Lamp(FVector(140.f, 220.f, 260.f), 2500.f, FLinearColor(0.55f, 0.65f, 1.f), false);

	// The board of bounties, on the far wall between the banners: a frame, a little roof, and what is pinned up.
	{
		const FVector At(510.f, 0.f, 175.f);
		Block(Cube, At, FVector(10.f, 210.f, 130.f), Wooden);
		for (float Side : {-1.f, 1.f})
		{
			Block(Cube, At + FVector(-4.f, Side * 108.f, -35.f), FVector(16.f, 12.f, 280.f), Beam);
			Block(Cube, At + FVector(-4.f, 0.f, Side * 66.f), FVector(16.f, 226.f, 10.f), Beam);
		}
		Block(Cube, At + FVector(-14.f, 0.f, 100.f), FVector(50.f, 250.f, 8.f), Wooden, false, -1, false, FRotator(-18.f, 0.f, 0.f));
		const float Notes[6][4] = {{-72.f, 22.f, 44.f, 3.f}, {-20.f, 26.f, 38.f, -4.f}, {34.f, 20.f, 46.f, 2.f}, {78.f, 28.f, 34.f, -6.f}, {-50.f, -32.f, 42.f, -3.f}, {12.f, -34.f, 50.f, 5.f}};
		for (const auto& Note : Notes)
		{
			Block(Cube, At + FVector(-6.f, Note[0], Note[1]), FVector(2.f, Note[2], Note[2] * 1.15f), Cloth, false, -1, false, FRotator(0.f, 0.f, Note[3]));
			Block(Ball, At + FVector(-8.f, Note[0], Note[1] + Note[2] * 0.48f), FVector(4.f, 6.f, 6.f), Red);
		}
		Block(Tube, At + FVector(-7.f, 66.f, -34.f), FVector(28.f, 28.f, 3.f), Gold, false, -1, false, FRotator(90.f, 0.f, 0.f)); // the seal of whoever pays
		Lamp(At + FVector(-90.f, 0.f, 90.f), 1400.f, FLinearColor(1.f, 0.78f, 0.45f), false);
	}

	// A ledge under the floor, where whoever is not wanted yet waits.
	Block(Cube, FVector(0.f, 0.f, -525.f), FVector(200.f, 200.f, 50.f), Dark, true);

	// The stations, each there once it is built. Until then a dust sheet stands where it will be.
	for (int32 i = 0; i < StationCount; ++i)
	{
		if (i == StationDummies) continue;
		const FVector At = StationAt(i);
		Block(Cube, At + FVector(0.f, 0.f, 30.f), FVector(80.f, 80.f, 60.f), Sheet, true, i, true);
		Block(Ball, At + FVector(-6.f, 8.f, 58.f), FVector(74.f, 70.f, 40.f), Sheet, false, i, true);
		Block(Cube, At + FVector(0.f, 0.f, 2.f), FVector(110.f, 110.f, 4.f), Dark, false, i, true);
	}
	const auto Table = [&](const FVector& At, int32 Which)
	{
		Block(Cube, At + FVector(0.f, 0.f, 76.f), FVector(130.f, 80.f, 10.f), Wooden, true, Which);
		for (float Dx : {-55.f, 55.f}) for (float Dy : {-30.f, 30.f}) Block(Cube, At + FVector(Dx, Dy, 36.f), FVector(10.f, 10.f, 72.f), Beam, false, Which);
	};

	// The stash, on the right wall: shelves of boxes with a chest in front.
	{
		const FVector At = StationAt(StationStash);
		for (float X : {-115.f, 115.f}) Block(Cube, At + FVector(X, 75.f, 115.f), FVector(12.f, 60.f, 230.f), Beam, true, StationStash);
		for (int32 i = 0; i < 3; ++i)
		{
			Block(Cube, At + FVector(0.f, 75.f, 60.f + i * 72.f), FVector(240.f, 60.f, 8.f), Wooden, false, StationStash);
			for (int32 j = 0; j < 3; ++j)
				Block(Cube, At + FVector(-66.f + j * 66.f, 73.f, 85.f + i * 72.f), FVector(44.f, 40.f, 40.f), j == 1 ? Blue : j == 2 ? 0x5a3a20 : Wooden, false, StationStash);
		}
		Block(Cube, At + FVector(0.f, -5.f, 24.f), FVector(90.f, 52.f, 46.f), Wooden, true, StationStash);
		Block(Cube, At + FVector(0.f, -5.f, 50.f), FVector(94.f, 56.f, 10.f), Beam, false, StationStash);
		Block(Cube, At + FVector(0.f, -33.f, 36.f), FVector(14.f, 6.f, 18.f), Gold, false, StationStash);
	}
	// The forge, against the far wall: a furnace with its fire and chimney, an anvil, a quenching trough and a rack of blades.
	{
		const FVector At = StationAt(StationForge);
		Block(Cube, At + FVector(75.f, -70.f, 55.f), FVector(90.f, 110.f, 110.f), Stone, true, StationForge);
		Block(Cube, At + FVector(29.f, -70.f, 60.f), FVector(6.f, 60.f, 44.f), 0x140c08, false, StationForge);
		Block(Ball, At + FVector(30.f, -70.f, 52.f), FVector(8.f, 46.f, 26.f), Flame, false, StationForge);
		Block(Cube, At + FVector(75.f, -70.f, 140.f), FVector(80.f, 96.f, 60.f), Dark, false, StationForge);
		Block(Cube, At + FVector(85.f, -70.f, 340.f), FVector(60.f, 60.f, 360.f), Dark, false, StationForge);
		Block(Tube, At + FVector(-20.f, 0.f, 22.f), FVector(46.f, 46.f, 44.f), Beam, true, StationForge);
		Block(Cube, At + FVector(-20.f, 0.f, 55.f), FVector(26.f, 40.f, 22.f), Black, false, StationForge);
		Block(Cube, At + FVector(-20.f, 0.f, 72.f), FVector(36.f, 72.f, 14.f), Black, false, StationForge);
		Block(Tube, At + FVector(-20.f, 48.f, 72.f), FVector(14.f, 14.f, 30.f), Black, false, StationForge, false, FRotator(0.f, 0.f, 90.f));
		Block(Cube, At + FVector(-22.f, -6.f, 83.f), FVector(8.f, 60.f, 5.f), 0xff7a20, false, StationForge); // the work, still hot
		Block(Cube, At + FVector(40.f, 75.f, 28.f), FVector(50.f, 90.f, 56.f), Wooden, true, StationForge);
		Block(Cube, At + FVector(40.f, 75.f, 57.f), FVector(40.f, 80.f, 2.f), Blue, false, StationForge);
		for (float Z : {120.f, 180.f}) Block(Cube, At + FVector(92.f, 70.f, Z), FVector(10.f, 130.f, 8.f), Wooden, false, StationForge);
		for (int32 i = 0; i < 4; ++i)
		{
			Block(Cube, At + FVector(84.f, 20.f + i * 34.f, 155.f), FVector(4.f, 7.f, 100.f), Ironwork, false, StationForge);
			Block(Cube, At + FVector(84.f, 20.f + i * 34.f, 106.f), FVector(6.f, 24.f, 5.f), Gold, false, StationForge);
		}
		Lamp(At + FVector(10.f, -70.f, 90.f), 1600.f, FLinearColor(1.f, 0.42f, 0.12f), false, StationForge);
	}
	// The enchanting table, opposite: a dark stone with a crystal hanging over it, candles and an open book.
	{
		const FVector At = StationAt(StationEnchant);
		Block(Tube, At + FVector(0.f, 0.f, 40.f), FVector(46.f, 46.f, 80.f), Dark, true, StationEnchant);
		Block(Tube, At + FVector(0.f, 0.f, 84.f), FVector(130.f, 130.f, 12.f), 0x2a2438, true, StationEnchant);
		Block(Tube, At + FVector(0.f, 0.f, 91.f), FVector(100.f, 100.f, 2.f), 0x6a48c0, false, StationEnchant);
		Block(Tube, At + FVector(0.f, 0.f, 92.f), FVector(86.f, 86.f, 2.f), 0x2a2438, false, StationEnchant);
		Block(Cube, At + FVector(-20.f, -8.f, 97.f), FVector(34.f, 24.f, 5.f), Cloth, false, StationEnchant, false, FRotator(0.f, 20.f, 0.f));
		Block(Cube, At + FVector(-12.f, 16.f, 97.f), FVector(34.f, 24.f, 5.f), Cloth, false, StationEnchant, false, FRotator(0.f, 20.f, 0.f));
		Block(Cube, At + FVector(0.f, 0.f, 150.f), FVector(26.f, 26.f, 26.f), 0x9ac8ff, false, StationEnchant, false, FRotator(45.f, 0.f, 45.f));
		for (int32 i = 0; i < 5; ++i)
		{
			const float A = i * 2.f * PI / 5.f + 0.4f;
			const FVector Round(FMath::Cos(A) * 52.f, FMath::Sin(A) * 52.f, 0.f);
			Block(Tube, At + Round + FVector(0.f, 0.f, 100.f), FVector(7.f, 7.f, 20.f), Cloth, false, StationEnchant);
			Block(Ball, At + Round + FVector(0.f, 0.f, 114.f), FVector(5.f, 5.f, 9.f), 0xc0a0ff, false, StationEnchant);
		}
		Lamp(At + FVector(-10.f, 0.f, 170.f), 1400.f, FLinearColor(0.5f, 0.35f, 1.f), false, StationEnchant);
	}
	// The loom, on the left wall: an upright frame strung with thread, half a length of cloth on it, and bolts and a bag beside.
	{
		const FVector At = StationAt(StationLoom);
		for (float X : {-65.f, 65.f})
		{
			Block(Cube, At + FVector(X, 0.f, 95.f), FVector(12.f, 14.f, 190.f), Wooden, true, StationLoom);
			Block(Cube, At + FVector(X, 0.f, 5.f), FVector(16.f, 70.f, 10.f), Beam, false, StationLoom);
		}
		for (float Z : {45.f, 180.f}) Block(Tube, At + FVector(0.f, 0.f, Z), FVector(14.f, 14.f, 140.f), Beam, false, StationLoom, false, FRotator(90.f, 0.f, 0.f));
		for (int32 i = 0; i < 13; ++i) Block(Cube, At + FVector(-54.f + i * 9.f, 0.f, 133.f), FVector(1.5f, 1.5f, 92.f), Cloth, false, StationLoom);
		Block(Cube, At + FVector(0.f, 0.f, 68.f), FVector(116.f, 4.f, 40.f), Red, false, StationLoom);
		Block(Cube, At + FVector(0.f, 3.f, 80.f), FVector(116.f, 4.f, 6.f), Gold, false, StationLoom);
		for (int32 i = 0; i < 3; ++i) Block(Tube, At + FVector(105.f, 5.f, 14.f + i * 24.f), FVector(24.f, 24.f, 70.f), i == 0 ? Blue : i == 1 ? Green : Red, false, StationLoom, false, FRotator(0.f, 90.f, 90.f));
		Block(Ball, At + FVector(-105.f, 15.f, 22.f), FVector(48.f, 44.f, 46.f), 0x7a5030, false, StationLoom);
		Block(Cube, At + FVector(-105.f, 15.f, 46.f), FVector(26.f, 24.f, 8.f), 0x4a3018, false, StationLoom);
	}
	// The cauldron, over its fire, with a shelf of bottles.
	{
		const FVector At = StationAt(StationCauldron);
		for (int32 i = 0; i < 3; ++i)
		{
			const float A = i * 2.f * PI / 3.f;
			Block(Cube, At + FVector(FMath::Cos(A) * 30.f, FMath::Sin(A) * 30.f, 12.f), FVector(12.f, 12.f, 24.f), Black, false, StationCauldron);
			Block(Tube, At + FVector(0.f, 0.f, 6.f), FVector(12.f, 12.f, 70.f), Beam, false, StationCauldron, false, FRotator(90.f, i * 60.f, 0.f));
		}
		Block(Ball, At + FVector(0.f, 0.f, 16.f), FVector(34.f, 34.f, 24.f), Flame, false, StationCauldron);
		Block(Ball, At + FVector(0.f, 0.f, 54.f), FVector(96.f, 96.f, 74.f), Black, true, StationCauldron);
		Block(Tube, At + FVector(0.f, 0.f, 86.f), FVector(82.f, 82.f, 10.f), Black, false, StationCauldron);
		Block(Tube, At + FVector(0.f, 0.f, 91.5f), FVector(72.f, 72.f, 2.f), 0x4ac84a, false, StationCauldron);
		for (int32 i = 0; i < 4; ++i) Block(Ball, At + FVector(-18.f + i * 13.f, (i % 2 ? 10.f : -12.f), 95.f), FVector(9.f, 9.f, 7.f), 0x9af07a, false, StationCauldron);
		Block(Cube, At + FVector(110.f, -50.f, 110.f), FVector(90.f, 24.f, 6.f), Wooden, false, StationCauldron);
		for (float X : {70.f, 150.f}) Block(Cube, At + FVector(X, -50.f, 55.f), FVector(8.f, 20.f, 110.f), Beam, false, StationCauldron);
		for (int32 i = 0; i < 5; ++i)
		{
			const uint32 Brew = i % 3 == 0 ? 0xc03030 : i % 3 == 1 ? 0x3060c0 : 0x40a050;
			Block(Ball, At + FVector(78.f + i * 17.f, -50.f, 121.f), FVector(13.f, 13.f, 16.f), Brew, false, StationCauldron);
			Block(Tube, At + FVector(78.f + i * 17.f, -50.f, 132.f), FVector(4.f, 4.f, 8.f), Cloth, false, StationCauldron);
		}
		Lamp(At + FVector(0.f, 0.f, 130.f), 1000.f, FLinearColor(0.45f, 1.f, 0.4f), false, StationCauldron);
	}
	// The jeweler's table: a lamp, a pair of fine scales, a velvet cloth and stones.
	{
		const FVector At = StationAt(StationJeweler);
		Table(At, StationJeweler);
		Block(Cube, At + FVector(-5.f, -4.f, 82.f), FVector(66.f, 46.f, 2.f), 0x3a1a4a, false, StationJeweler);
		const uint32 Stones[4] = {0xc02030, 0x2050d0, 0x20b060, 0xe0a020};
		for (int32 i = 0; i < 4; ++i) Block(Cube, At + FVector(-26.f + i * 14.f, -10.f + (i % 2) * 14.f, 87.f), FVector(7.f, 7.f, 7.f), Stones[i], false, StationJeweler, false, FRotator(45.f, 30.f, 45.f));
		Block(Tube, At + FVector(40.f, 10.f, 104.f), FVector(4.f, 4.f, 46.f), Gold, false, StationJeweler);
		Block(Cube, At + FVector(40.f, 10.f, 126.f), FVector(56.f, 4.f, 4.f), Gold, false, StationJeweler);
		for (float Dx : {-26.f, 26.f}) Block(Tube, At + FVector(40.f + Dx, 10.f, 108.f), FVector(20.f, 20.f, 2.f), Gold, false, StationJeweler);
		Block(Tube, At + FVector(-50.f, 20.f, 96.f), FVector(8.f, 8.f, 30.f), Gold, false, StationJeweler);
		Block(Ball, At + FVector(-50.f, 20.f, 118.f), FVector(14.f, 14.f, 18.f), Flame, false, StationJeweler);
		Lamp(At + FVector(-30.f, -20.f, 150.f), 900.f, FLinearColor(1.f, 0.78f, 0.45f), false, StationJeweler);
	}
	// The practice ground, at the near end: straw mats and painted marks where the dummies stand.
	for (int32 i = 0; i < DummyCount; ++i)
	{
		const FVector At = DummyAt(i);
		Block(Tube, At + FVector(0.f, 0.f, 1.5f), FVector(96.f, 96.f, 2.f), Straw, false, StationDummies);
		Block(Tube, At + FVector(0.f, 0.f, 2.f), FVector(62.f, 62.f, 2.f), i == 2 ? Red : Wooden, false, StationDummies);
	}
}

FVector AEidolonArmory::StationAt(int32 Which)
{
	using namespace Eidolon::Loot;
	switch (Which)
	{
	case StationStash: return FVector(40.f, 705.f, 0.f);
	case StationLoom: return FVector(-40.f, -750.f, 0.f);
	case StationDummies: return FVector(-650.f, -260.f, 0.f);
	case StationForge: return FVector(420.f, -580.f, 0.f);
	case StationCauldron: return FVector(-390.f, -720.f, 0.f);
	case StationEnchant: return FVector(420.f, 580.f, 0.f);
	default: return FVector(-390.f, 720.f, 0.f);
	}
}

FVector AEidolonArmory::DummyAt(int32 Which)
{
	// Two stand close enough to be cut down together, and one apart, already all but finished.
	return Which == 0 ? FVector(-650.f, -330.f, 0.f) : Which == 1 ? FVector(-665.f, -190.f, 0.f) : FVector(-650.f, 330.f, 0.f);
}

void AEidolonArmory::Block(UStaticMesh* Kind, const FVector& Centre, const FVector& Size, uint32 Colour, bool bSolid, int32 Which, bool bCover, const FRotator& Turn)
{
	UStaticMeshComponent* C = CreateDefaultSubobject<UStaticMeshComponent>(*FString::Printf(TEXT("Block%d"), Blocks.Num()));
	C->SetMobility(EComponentMobility::Static);
	C->SetupAttachment(RootComponent);
	C->SetStaticMesh(Kind);
	C->SetRelativeLocation(Centre);
	C->SetRelativeRotation(Turn);
	C->SetRelativeScale3D(Size / 100.f);
	Solid.Add(bSolid);
	if (bSolid) C->SetCollisionProfileName(TEXT("BlockAll")); else C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	// Only the walls and the ceiling hold the camera in.
	if (bSolid && FMath::Max(Size.X, Size.Y) < 1000.f) C->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);
	Blocks.Add(C);
	Colours.Add(FLinearColor(FColor((Colour >> 16) & 255, (Colour >> 8) & 255, Colour & 255)));
	Stuffs.Add(StuffOf(Colour));
	Belongs.Add(Which);
	Covers.Add(bCover);
}

void AEidolonArmory::Lamp(const FVector& Where, float Intensity, const FLinearColor& Colour, bool bShadows, int32 Which)
{
	UPointLightComponent* Light = CreateDefaultSubobject<UPointLightComponent>(*FString::Printf(TEXT("Lamp%d"), Lamps++));
	Light->SetupAttachment(RootComponent);
	Light->SetRelativeLocation(Where);
	Light->SetIntensity(Intensity);
	Light->SetAttenuationRadius(1100.f);
	Light->SetLightColor(Colour);
	Light->SetCastShadows(bShadows);
	if (Which < 0) return;
	Lights.Add(Light);
	LightOf.Add(Which);
}

void AEidolonArmory::BeginPlay()
{
	Super::BeginPlay();
	for (int32 i = 0; i < Blocks.Num() && i < Colours.Num(); ++i)
	{
		const FString Name = FString(TEXT("M_Paint")) + Stuffs[i], Package = FString(TEXT("/Game/Eidolon/Castle/")) + Name;
		UMaterialInterface* Look = FPackageName::DoesPackageExist(Package) ? LoadObject<UMaterialInterface>(nullptr, *(Package + TEXT(".") + Name)) : nullptr;
		if (UMaterialInstanceDynamic* Skin = Blocks[i] ? Blocks[i]->CreateDynamicMaterialInstance(0, Look ? Look : Paint) : nullptr) Skin->SetVectorParameterValue(TEXT("Color"), Colours[i]);
	}
}

void AEidolonArmory::Show(const bool* Built)
{
	for (int32 i = 0; i < Blocks.Num(); ++i)
	{
		if (Belongs[i] < 0 || !Blocks[i]) continue;
		const bool bGone = Built[Belongs[i]] == Covers[i];
		Blocks[i]->SetHiddenInGame(bGone);
		if (Solid[i]) Blocks[i]->SetCollisionEnabled(bGone ? ECollisionEnabled::NoCollision : ECollisionEnabled::QueryAndPhysics); // what is not there is not in the way
	}
	for (int32 i = 0; i < Lights.Num(); ++i) if (Lights[i]) Lights[i]->SetVisibility(Built[LightOf[i]]);
}
