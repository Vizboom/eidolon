#include "EidolonHall.h"

#include "Components/DirectionalLightComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SkyLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/TextureCube.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "UObject/ConstructorHelpers.h"

AEidolonHall::AEidolonHall()
{
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Cube(TEXT("/Engine/BasicShapes/Cube.Cube"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Tube(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> PaintAt(TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
	static ConstructorHelpers::FObjectFinder<UTextureCube> Sky(TEXT("/Engine/MapTemplates/Sky/DaylightAmbientCubemap.DaylightAmbientCubemap"));
	Paint = PaintAt.Object;

	// Sizes in centimetres. The hall runs along X.
	const uint32 Stone = 0x8c8478, Floor = 0x5e584f, Trim = 0xa89a80, Red = 0x7a1e22, Gold = 0xb08a40;
	Block(Cube.Object, FVector(0.f, 0.f, -25.f), FVector(3400.f, 2400.f, 50.f), Floor);
	Block(Cube.Object, FVector(0.f, 1225.f, 300.f), FVector(3400.f, 50.f, 600.f), Stone);
	Block(Cube.Object, FVector(0.f, -1225.f, 300.f), FVector(3400.f, 50.f, 600.f), Stone);
	Block(Cube.Object, FVector(1725.f, 0.f, 300.f), FVector(50.f, 2500.f, 600.f), Stone);
	Block(Cube.Object, FVector(-1725.f, 0.f, 300.f), FVector(50.f, 2500.f, 600.f), Stone);
	Block(Cube.Object, FVector(0.f, 0.f, 0.5f), FVector(3300.f, 380.f, 2.f), Red, false);
	Block(Cube.Object, FVector(0.f, 185.f, 1.f), FVector(3300.f, 14.f, 2.4f), Gold, false);
	Block(Cube.Object, FVector(0.f, -185.f, 1.f), FVector(3300.f, 14.f, 2.4f), Gold, false);
	for (int32 i = 0; i < 4; ++i)
	{
		for (int32 Side = -1; Side <= 1; Side += 2)
		{
			const float X = -1200.f + i * 800.f, Y = Side * 850.f;
			Block(Tube.Object, FVector(X, Y, 300.f), FVector(110.f, 110.f, 600.f), Stone);
			Block(Cube.Object, FVector(X, Y, 25.f), FVector(160.f, 160.f, 50.f), Trim);
			Block(Cube.Object, FVector(X, Y, 575.f), FVector(160.f, 160.f, 50.f), Trim);
			Block(Cube.Object, FVector(X + 400.f, Side * 1196.f, 330.f), FVector(150.f, 6.f, 340.f), Red, false);
			UPointLightComponent* Torch = CreateDefaultSubobject<UPointLightComponent>(*FString::Printf(TEXT("Torch%d%d"), i, Side + 1));
			Torch->SetupAttachment(RootComponent);
			Torch->SetRelativeLocation(FVector(X, Side * 740.f, 260.f));
			Torch->SetIntensity(9000.f);
			Torch->SetAttenuationRadius(900.f);
			Torch->SetLightColor(FLinearColor(1.f, 0.62f, 0.3f));
			Torch->SetCastShadows(false);
		}
	}
	UDirectionalLightComponent* Sun = CreateDefaultSubobject<UDirectionalLightComponent>(TEXT("Sun"));
	Sun->SetupAttachment(RootComponent);
	Sun->SetMobility(EComponentMobility::Movable);
	Sun->SetRelativeRotation(FRotator(-58.f, 35.f, 0.f));
	Sun->SetIntensity(2.6f);
	Sun->SetLightColor(FLinearColor(1.f, 0.93f, 0.82f));
	USkyLightComponent* Ambient = CreateDefaultSubobject<USkyLightComponent>(TEXT("Ambient"));
	Ambient->SetupAttachment(RootComponent);
	Ambient->SetMobility(EComponentMobility::Movable);
	Ambient->SourceType = SLS_SpecifiedCubemap;
	Ambient->Cubemap = Sky.Object;
	Ambient->SetIntensity(0.9f);
}

void AEidolonHall::Block(UStaticMesh* Kind, const FVector& Centre, const FVector& Size, uint32 Colour, bool bSolid)
{
	UStaticMeshComponent* C = CreateDefaultSubobject<UStaticMeshComponent>(*FString::Printf(TEXT("Block%d"), Blocks.Num()));
	C->SetupAttachment(RootComponent);
	C->SetStaticMesh(Kind);
	C->SetRelativeLocation(Centre);
	C->SetRelativeScale3D(Size / 100.f);
	if (bSolid) C->SetCollisionProfileName(TEXT("BlockAll")); else C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	if (bSolid && Size.X < 200.f && Size.Y < 200.f) C->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore); // only the outer walls stop the camera
	Blocks.Add(C);
	Colours.Add(FLinearColor(FColor((Colour >> 16) & 255, (Colour >> 8) & 255, Colour & 255)));
}

void AEidolonHall::BeginPlay()
{
	Super::BeginPlay();
	for (int32 i = 0; i < Blocks.Num() && i < Colours.Num(); ++i)
		if (UMaterialInstanceDynamic* Skin = Blocks[i] ? Blocks[i]->CreateDynamicMaterialInstance(0, Paint) : nullptr) Skin->SetVectorParameterValue(TEXT("Color"), Colours[i]);
}
