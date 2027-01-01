#include "EidolonArmory.h"

#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "UObject/ConstructorHelpers.h"

AEidolonArmory::AEidolonArmory()
{
	using namespace Eidolon::Loot;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeAt(TEXT("/Engine/BasicShapes/Cube.Cube"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> TubeAt(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> BallAt(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> PaintAt(TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
	Cube = CubeAt.Object; Tube = TubeAt.Object; Ball = BallAt.Object; Paint = PaintAt.Object;

	const uint32 Stone = 0x8c8078, Dark = 0x4a4442, Flag = 0x6a6058, Wooden = 0x6a4428, Beam = 0x3a2616, Ironwork = 0x8a8e96, Gold = 0xb08a40, Red = 0x7a1a1e,
		Straw = 0xb89a58, Cloth = 0xcabfa8, Blue = 0x2a3a6a, Green = 0x3a5a34, Flame = 0xffa030;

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

	// A ledge under the floor, where whoever is not wanted yet waits.
	Block(Cube, FVector(0.f, 0.f, -525.f), FVector(200.f, 200.f, 50.f), Dark, true);

	// The weapon rack, left of the far wall.
	for (float Z : {55.f, 125.f}) Block(Cube, FVector(485.f, -600.f, Z), FVector(16.f, 190.f, 10.f), Wooden);
	for (float Y : {-695.f, -505.f}) Block(Cube, FVector(490.f, Y, 80.f), FVector(20.f, 12.f, 160.f), Beam, true);
	for (int32 i = 0; i < 6; ++i)
	{
		const float Y = -675.f + i * 30.f;
		const int32 Rank = 1 + i / 2;
		Block(Cube, FVector(470.f, Y, 100.f), FVector(4.f, 7.f, 130.f), Ironwork, false, UpWeapons, Rank);
		Block(Cube, FVector(470.f, Y, 38.f), FVector(6.f, 26.f, 5.f), Gold, false, UpWeapons, Rank);
		Block(Tube, FVector(470.f, Y, 20.f), FVector(6.f, 6.f, 30.f), Beam, false, UpWeapons, Rank);
	}
	// The armour stand, right of the far wall.
	Block(Tube, FVector(470.f, 600.f, 80.f), FVector(12.f, 12.f, 160.f), Wooden, true);
	Block(Cube, FVector(470.f, 600.f, 130.f), FVector(10.f, 90.f, 10.f), Wooden);
	Block(Cube, FVector(470.f, 600.f, 4.f), FVector(70.f, 70.f, 8.f), Beam);
	Block(Cube, FVector(462.f, 600.f, 112.f), FVector(28.f, 56.f, 64.f), Ironwork, false, UpArmour, 1);
	Block(Ball, FVector(470.f, 600.f, 176.f), FVector(32.f, 32.f, 36.f), Ironwork, false, UpArmour, 2);
	Block(Tube, FVector(440.f, 660.f, 100.f), FVector(70.f, 70.f, 8.f), Red, false, UpArmour, 3, FRotator(90.f, 0.f, 0.f));
	Block(Ball, FVector(434.f, 660.f, 100.f), FVector(12.f, 18.f, 18.f), Gold, false, UpArmour, 3);
	// The training dummy, on the left wall.
	const auto Dummy = [&](float X, int32 Rank)
	{
		const int32 Of = Rank > 0 ? UpTraining : -1;
		Block(Tube, FVector(X, -720.f, 50.f), FVector(12.f, 12.f, 100.f), Wooden, Rank == 0, Of, Rank); // what is not built yet is not in the way
		Block(Tube, FVector(X, -720.f, 118.f), FVector(46.f, 46.f, 64.f), Straw, false, Of, Rank);
		Block(Cube, FVector(X, -720.f, 132.f), FVector(120.f, 10.f, 10.f), Wooden, false, Of, Rank);
		Block(Ball, FVector(X, -720.f, 168.f), FVector(30.f, 30.f, 34.f), Straw, false, Of, Rank);
	};
	Dummy(-40.f, 0);
	Block(Tube, FVector(20.f, -700.f, 128.f), FVector(50.f, 50.f, 6.f), Red, false, UpTraining, 1, FRotator(90.f, 0.f, 0.f));
	Block(Tube, FVector(-40.f, -720.f, 188.f), FVector(38.f, 38.f, 8.f), Ironwork, false, UpTraining, 2);
	Dummy(180.f, 3);
	// Tables: the stitching bench on the left, the merchant's scales on the right and the charts far left.
	const auto Table = [&](float X, float Y)
	{
		Block(Cube, FVector(X, Y, 76.f), FVector(150.f, 80.f, 10.f), Wooden, true);
		for (float Dx : {-65.f, 65.f}) for (float Dy : {-30.f, 30.f}) Block(Cube, FVector(X + Dx, Y + Dy, 36.f), FVector(10.f, 10.f, 72.f), Beam);
	};
	Table(-330.f, -730.f);
	Block(Cube, FVector(-380.f, -730.f, 90.f), FVector(34.f, 50.f, 16.f), Cloth, false, UpSatchel, 1);
	Block(Cube, FVector(-320.f, -720.f, 90.f), FVector(34.f, 50.f, 16.f), Green, false, UpSatchel, 2);
	Block(Ball, FVector(-265.f, -735.f, 98.f), FVector(34.f, 30.f, 32.f), 0x7a5030, false, UpSatchel, 3);
	Table(-330.f, 730.f);
	Block(Tube, FVector(-330.f, 730.f, 110.f), FVector(5.f, 5.f, 60.f), Gold);
	Block(Cube, FVector(-330.f, 730.f, 140.f), FVector(84.f, 5.f, 5.f), Gold);
	for (float Dx : {-40.f, 40.f}) Block(Tube, FVector(-330.f + Dx, 730.f, 116.f), FVector(30.f, 30.f, 3.f), Gold);
	for (int32 i = 0; i < 3; ++i) Block(Tube, FVector(-385.f + i * 28.f, 706.f, 85.f + i * 2.f), FVector(20.f, 20.f, 8.f + i * 4.f), 0xd8a830, false, UpScales, i + 1);
	Table(-560.f, -730.f);
	Block(Cube, FVector(-575.f, -730.f, 82.f), FVector(100.f, 62.f, 2.f), Cloth, false, UpCharts, 1);
	Block(Tube, FVector(-505.f, -700.f, 92.f), FVector(12.f, 12.f, 50.f), Cloth, false, UpCharts, 2, FRotator(0.f, 30.f, 90.f));
	Block(Tube, FVector(-625.f, -755.f, 94.f), FVector(6.f, 6.f, 22.f), Cloth, false, UpCharts, 3);
	Block(Ball, FVector(-625.f, -755.f, 109.f), FVector(5.f, 5.f, 10.f), Flame, false, UpCharts, 3);
	// The stash shelves, on the right wall, with a chest in front.
	for (float X : {-70.f, 160.f}) Block(Cube, FVector(X, 780.f, 115.f), FVector(12.f, 60.f, 230.f), Beam, true);
	for (int32 i = 0; i < 3; ++i) Block(Cube, FVector(45.f, 780.f, 60.f + i * 72.f), FVector(240.f, 60.f, 8.f), Wooden);
	for (int32 Rank = 1; Rank <= 3; ++Rank)
		for (int32 i = 0; i < 3; ++i)
			Block(Cube, FVector(-20.f + i * 66.f, 778.f, 85.f + (Rank - 1) * 72.f), FVector(44.f, 40.f, 40.f), i == 1 ? Blue : i == 2 ? 0x5a3a20 : Wooden, false, UpShelves, Rank);
	Block(Cube, FVector(45.f, 700.f, 24.f), FVector(90.f, 52.f, 46.f), Wooden, true);
	Block(Cube, FVector(45.f, 700.f, 50.f), FVector(94.f, 56.f, 10.f), Beam);
	Block(Cube, FVector(45.f, 672.f, 36.f), FVector(14.f, 6.f, 18.f), Gold);
}

void AEidolonArmory::Block(UStaticMesh* Kind, const FVector& Centre, const FVector& Size, uint32 Colour, bool bSolid, int32 Which, int32 Rank, const FRotator& Turn)
{
	UStaticMeshComponent* C = CreateDefaultSubobject<UStaticMeshComponent>(*FString::Printf(TEXT("Block%d"), Blocks.Num()));
	C->SetupAttachment(RootComponent);
	C->SetStaticMesh(Kind);
	C->SetRelativeLocation(Centre);
	C->SetRelativeRotation(Turn);
	C->SetRelativeScale3D(Size / 100.f);
	if (bSolid) C->SetCollisionProfileName(TEXT("BlockAll")); else C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	// Only the walls and the ceiling hold the camera in.
	if (bSolid && FMath::Max(Size.X, Size.Y) < 1000.f) C->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);
	Blocks.Add(C);
	Colours.Add(FLinearColor(FColor((Colour >> 16) & 255, (Colour >> 8) & 255, Colour & 255)));
	Belongs.Add(Which);
	Ranked.Add(Rank);
}

void AEidolonArmory::Lamp(const FVector& Where, float Intensity, const FLinearColor& Colour, bool bShadows)
{
	UPointLightComponent* Light = CreateDefaultSubobject<UPointLightComponent>(*FString::Printf(TEXT("Lamp%d"), Lamps++));
	Light->SetupAttachment(RootComponent);
	Light->SetRelativeLocation(Where);
	Light->SetIntensity(Intensity);
	Light->SetAttenuationRadius(1100.f);
	Light->SetLightColor(Colour);
	Light->SetCastShadows(bShadows);
}

void AEidolonArmory::BeginPlay()
{
	Super::BeginPlay();
	for (int32 i = 0; i < Blocks.Num() && i < Colours.Num(); ++i)
		if (UMaterialInstanceDynamic* Skin = Blocks[i] ? Blocks[i]->CreateDynamicMaterialInstance(0, Paint) : nullptr) Skin->SetVectorParameterValue(TEXT("Color"), Colours[i]);
}

void AEidolonArmory::Show(const int* Ranks)
{
	for (int32 i = 0; i < Blocks.Num(); ++i)
		if (Belongs[i] >= 0 && Blocks[i]) Blocks[i]->SetHiddenInGame(Ranks[Belongs[i]] < Ranked[i]);
}
