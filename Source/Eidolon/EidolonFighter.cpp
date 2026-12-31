#include "EidolonFighter.h"
#include "EidolonArt.h"
#include "EidolonModel.h"

#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "CollisionQueryParams.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
	// The browser game is right-handed with x left, y up, z forward. Unreal is left-handed with X forward, Y right, Z up.
	FVector ToUnreal(const FVector& V) { return FVector(V.Z, -V.X, V.Y) * 100.f; }
	FQuat TurnX(float A) { return FQuat(FVector(0.f, 1.f, 0.f), A); }
	FQuat TurnY(float A) { return FQuat(FVector(0.f, 0.f, -1.f), A); }
	FQuat TurnZ(float A) { return FQuat(FVector(-1.f, 0.f, 0.f), A); }
	FQuat EulerXYZ(float X, float Y, float Z) { return TurnX(X) * TurnY(Y) * TurnZ(Z); }
	FQuat EulerYXZ(float X, float Y, float Z) { return TurnY(Y) * TurnX(X) * TurnZ(Z); }
	const float WarningHalfAngle = 0.75f; // matches Battle::InCone
	const int32 ArcParts = 10;
}

AEidolonFighter::AEidolonFighter(const FObjectInitializer& ObjectInitializer) : Super(ObjectInitializer)
{
	PrimaryActorTick.bCanEverTick = true;
	bUseControllerRotationYaw = false;
	GetCapsuleComponent()->InitCapsuleSize(45.f, 95.f);
	GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore); // fighters never push the camera in
	GetMesh()->SetHiddenInGame(true);

	UCharacterMovementComponent* Walker = GetCharacterMovement();
	Walker->bOrientRotationToMovement = false;
	Walker->bRunPhysicsWithNoController = true; // wardens are steered by the battle, not by a controller
	Walker->MaxAcceleration = 2600.f;
	Walker->BrakingDecelerationWalking = 1400.f;
	Walker->GroundFriction = 6.f;
	Walker->JumpZVelocity = 520.f;
	Walker->GravityScale = 1.5f;
	Walker->AirControl = 0.35f;

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeAt(TEXT("/Engine/BasicShapes/Cube.Cube"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> BallAt(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> TubeAt(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> SpikeAt(TEXT("/Engine/BasicShapes/Cone.Cone"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> PaintAt(TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
	Cube = CubeAt.Object; Ball = BallAt.Object; Tube = TubeAt.Object; Spike = SpikeAt.Object; Paint = PaintAt.Object;

	const auto Joint = [this](const TCHAR* Name, USceneComponent* Parent)
	{
		USceneComponent* C = CreateDefaultSubobject<USceneComponent>(Name);
		C->SetupAttachment(Parent);
		return C;
	};
	Body = Joint(TEXT("Body"), RootComponent);
	Rig = Joint(TEXT("Rig"), Body);
	Torso = Joint(TEXT("Torso"), Rig);
	Head = Joint(TEXT("Head"), Torso);
	ArmR = Joint(TEXT("ArmR"), Torso);
	ArmL = Joint(TEXT("ArmL"), Torso);
	Hand = Joint(TEXT("Hand"), ArmR);
	LegR = Joint(TEXT("LegR"), Rig);
	LegL = Joint(TEXT("LegL"), Rig);
}

void AEidolonFighter::Skeleton(float HipHeight, float LegSpread, const FVector& Shoulder, const FVector& HeadAt, const FVector& HandAt, float Size)
{
	Hip = HipHeight * 100.f;
	Anim.Scale = Size;
	Body->SetRelativeScale3D(FVector(Size));
	Body->SetRelativeLocation(FVector(0.f, 0.f, -GetCapsuleComponent()->GetUnscaledCapsuleHalfHeight()));
	Torso->SetRelativeLocation(FVector(0.f, 0.f, Hip));
	const FVector Down(0.f, HipHeight, 0.f);
	Head->SetRelativeLocation(ToUnreal(HeadAt - Down));
	ArmR->SetRelativeLocation(ToUnreal(FVector(-Shoulder.X, Shoulder.Y, Shoulder.Z) - Down));
	ArmL->SetRelativeLocation(ToUnreal(Shoulder - Down));
	Hand->SetRelativeLocation(ToUnreal(HandAt));
	LegR->SetRelativeLocation(ToUnreal(FVector(-LegSpread, HipHeight, 0.f)));
	LegL->SetRelativeLocation(ToUnreal(FVector(LegSpread, HipHeight, 0.f)));
}

void AEidolonFighter::Shape(USceneComponent* Joint, UStaticMesh* Kind, const FVector& Centre, const FVector& Size, uint32 Colour, const FVector& Turn)
{
	UStaticMeshComponent* C = CreateDefaultSubobject<UStaticMeshComponent>(*FString::Printf(TEXT("Shape%d"), Shapes.Num()));
	C->SetupAttachment(Joint);
	C->SetStaticMesh(Kind);
	C->SetRelativeLocation(ToUnreal(Centre));
	C->SetRelativeRotation(EulerXYZ(Turn.X, Turn.Y, Turn.Z));
	C->SetRelativeScale3D(FVector(Size.Z, Size.X, Size.Y));
	C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	C->SetGenerateOverlapEvents(false);
	Shapes.Add(C);
	Colours.Add(FLinearColor(FColor((Colour >> 16) & 255, (Colour >> 8) & 255, Colour & 255)));
}

void AEidolonFighter::BeginPlay()
{
	Super::BeginPlay();
	for (int32 i = 0; i < Shapes.Num() && i < Colours.Num(); ++i)
	{
		if (!Shapes[i]) continue;
		if (UMaterialInstanceDynamic* Skin = Shapes[i]->CreateDynamicMaterialInstance(0, Paint)) Skin->SetVectorParameterValue(TEXT("Color"), Colours[i]);
	}
	WantYaw = GetActorRotation().Yaw;
	Model = UEidolonModel::Dress(this, Body, Hand, ModelName, WeaponName, ShieldName);
	Anim.bFootwork = Model != nullptr;
	if (!Model && !ArtKey.IsEmpty()) Art = UEidolonArt::Dress(this, ArtKey, ArtHeight);
	if (Model || Art) for (UStaticMeshComponent* C : Shapes) if (C) C->SetVisibility(false);
}

void AEidolonFighter::DashTo(const FVector& Where)
{
	DashGoal = FVector(Where.X, Where.Y, GetActorLocation().Z);
	DashLeft = 1.2f;
}

void AEidolonFighter::Push(const FVector& Way, float Speed)
{
	GetCharacterMovement()->AddImpulse(Way.GetSafeNormal2D() * Speed, true);
}

void AEidolonFighter::SetOutlined(bool bOn)
{
	if (bOn == bOutlined) return;
	bOutlined = bOn;
	TArray<UPrimitiveComponent*> Parts;
	GetComponents<UPrimitiveComponent>(Parts);
	for (UPrimitiveComponent* Part : Parts)
	{
		Part->SetCustomDepthStencilValue(1);
		Part->SetRenderCustomDepth(bOn && Part->IsVisible());
	}
}

bool AEidolonFighter::StartJump(float After)
{
	if (JumpIn > 0.f || JumpAfter > 0.f || bFallen || IsDashing() || !GetCharacterMovement()->IsMovingOnGround()) return false;
	if (After > 0.f) JumpAfter = After;
	else JumpIn = GetVelocity().Size2D() > 250.f ? 0.05f : 0.1f; // less of a crouch at a run, where the stride has already loaded a leg
	return true;
}

void AEidolonFighter::ResetBody(const FVector& Where, float Yaw)
{
	const float Size = Anim.Scale;
	const Eidolon::EStyle Style = Anim.Style;
	const bool bBlunt = Anim.bBlunt, bArcher = Anim.bArcher;
	Anim = Eidolon::Animator();
	Anim.bFootwork = Model != nullptr;
	Anim.bBlunt = bBlunt;
	Anim.bArcher = bArcher;
	Anim.Style = Style; Anim.Scale = Size; Anim.Random.State = static_cast<unsigned>(FMath::Rand()) + 1u;
	DashLeft = YawSpeed = Fall = 0.f;
	JumpAfter = JumpIn = 0.f;
	bFallen = bFighting = bAlert = false;
	FlashLeft = 0.f;
	if (Model) Model->Glow(FLinearColor::Black);
	SwingImpact = 0.f;
	WantYaw = Yaw;
	LastVelocity = Lean = FVector::ZeroVector;
	GetCharacterMovement()->StopMovementImmediately();
	GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Pawn, ECR_Block);
	SetActorLocationAndRotation(Where, FRotator(0.f, Yaw, 0.f), false, nullptr, ETeleportType::TeleportPhysics);
}

void AEidolonFighter::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	const float Dt = FMath::Min(DeltaSeconds, 0.05f);

	if (DashLeft > 0.f)
	{
		DashLeft -= Dt;
		const FVector Here = GetActorLocation(), Goal(DashGoal.X, DashGoal.Y, Here.Z);
		FHitResult Blocked;
		SetActorLocation(FMath::VInterpConstantTo(Here, Goal, Dt, 3000.f), true, &Blocked);
		if (Blocked.bBlockingHit || FVector::Dist2D(GetActorLocation(), Goal) < 5.f) DashLeft = 0.f;
		if (DashLeft <= 0.f)
		{
			GetCharacterMovement()->StopMovementImmediately();
			if (Anim.IsHolding()) Anim.Strike(); // the blow carried through the charge comes down on arrival
		}
	}

	if (JumpAfter > 0.f)
	{
		JumpAfter -= Dt;
		if (JumpAfter <= 0.f) { JumpAfter = 0.f; StartJump(); }
	}
	else if (JumpIn > 0.f)
	{
		JumpIn -= Dt;
		if (bFallen || IsDashing()) JumpIn = 0.f;
		else if (JumpIn <= 0.f) Jump();
	}

	// The body turns on a damped spring, so it swings round rather than snapping.
	const float Before = GetActorRotation().Yaw;
	YawSpeed += (FMath::FindDeltaAngleDegrees(Before, WantYaw) * 220.f - YawSpeed * 28.f) * Dt;
	if (bFallen) YawSpeed = 0.f;
	SetActorRotation(FRotator(0.f, Before + YawSpeed * Dt, 0.f));

	const FVector Velocity = GetVelocity(), Push = Dt > 0.f ? (Velocity - LastVelocity) / Dt : FVector::ZeroVector;
	LastVelocity = Velocity;
	Lean = FMath::VInterpTo(Lean, Push, Dt, 10.f);
	const FVector Ahead = GetActorForwardVector(), Right = GetActorRightVector();
	Eidolon::Motion Move;
	Move.Speed = (IsDashing() ? 1200.f : Velocity.Size2D()) / 100.f;
	if (Move.Speed < 0.15f) Move.Speed = 0.f;
	Move.Forward = IsDashing() ? Move.Speed : FVector::DotProduct(Velocity, Ahead) / 100.f;
	Move.Side = -FVector::DotProduct(Velocity, Right) / 100.f; // positive to the left
	Move.Air = GetCharacterMovement()->IsFalling() ? 1.f : 0.f;
	Move.Crouch = JumpIn > 0.f ? 1.f : 0.f;
	if (Move.Air > 0.f)
	{
		// How far off the floor he is, so that his legs can reach for it in time.
		const FVector Sole = GetActorLocation() - FVector(0.f, 0.f, GetCapsuleComponent()->GetScaledCapsuleHalfHeight());
		FHitResult Ground;
		FCollisionQueryParams Others;
		Others.AddIgnoredActor(this);
		Move.Rise = Velocity.Z / 100.f;
		Move.Height = GetWorld()->LineTraceSingleByChannel(Ground, Sole + FVector(0.f, 0.f, 20.f), Sole - FVector(0.f, 0.f, 300.f), ECC_Visibility, Others) ? FMath::Max(0.f, (Sole.Z - Ground.ImpactPoint.Z) / 100.f) : 3.f;
	}
	Move.Guard = (bFighting || bAlert) && !bFallen ? 1.f : 0.f;
	Move.LeanX = FMath::Clamp(FVector::DotProduct(Lean, Ahead) * 0.00008f, -0.2f, 0.2f);
	Move.LeanZ = FMath::Clamp(FMath::DegreesToRadians(YawSpeed) * Move.Speed * 0.009f, -0.22f, 0.22f);
	Move.Turn = bFallen ? 0.f : -FMath::DegreesToRadians(YawSpeed);
	Move.bAlive = !bFallen;
	const Eidolon::BodyPose& Pose = Anim.Step(Dt, Move);
	if (Model) Model->Pose(Pose);
	else ApplyPose(Pose);
	if (Model && FlashLeft > 0.f)
	{
		FlashLeft = FMath::Max(0.f, FlashLeft - DeltaSeconds * 7.f);
		Model->Glow(FlashColour * FlashLeft * FlashLeft);
	}

	Fall = FMath::FInterpConstantTo(Fall, bFallen ? 1.f : 0.f, Dt, 1.6f);
	Body->SetRelativeRotation(TurnX(-1.5f * Fall * Fall));
	if (Art)
	{
		Art->Drive(Dt, Anim, Move);
		// Leaning and being hit still rock the whole model. Character packs face sideways, hence the quarter turn.
		const float Topple = Art->HasDeath() ? 0.f : -1.5f * Fall * Fall;
		GetMesh()->SetRelativeRotation(EulerXYZ(Pose.RigPitch + Topple, 0.f, Pose.RigRoll) * FQuat(FVector(0.f, 0.f, 1.f), -HALF_PI));
	}
}

bool AEidolonFighter::HoldsWithBothHands() const { return Anim.Style == Eidolon::EStyle::Two && !(Anim.IsSwinging() && Anim.LastMove() == "kick"); }

void AEidolonFighter::ApplyPose(const Eidolon::BodyPose& P)
{
	const float* V = P.Row.V;
	Rig->SetRelativeLocationAndRotation(FVector(P.RigZ, 0.f, P.RigY) * 100.f, EulerXYZ(P.RigPitch, V[13], P.RigRoll));
	Torso->SetRelativeLocationAndRotation(FVector(0.f, 0.f, Hip - P.TorsoDrop * 100.f), EulerYXZ(P.TorsoX, P.TorsoY, P.TorsoZ));
	Head->SetRelativeRotation(EulerXYZ(P.HeadX, P.HeadY, 0.f));
	LegR->SetRelativeRotation(EulerXYZ(P.LegRX, 0.f, P.LegRZ));
	LegL->SetRelativeRotation(EulerXYZ(P.LegLX, 0.f, P.LegLZ));
	const FQuat Right = EulerYXZ(V[3], V[4], V[5]), Wrist = TurnX(V[6]);
	ArmR->SetRelativeRotation(Right);
	Hand->SetRelativeRotation(Wrist);

	FQuat Left = EulerYXZ(V[7], V[8], V[9]);
	if (HoldsWithBothHands()) // keep the left hand on the haft
	{
		const FVector Haft = ArmR->GetRelativeLocation() + Right.RotateVector(Hand->GetRelativeLocation() + Wrist.RotateVector(FVector(-24.f, 0.f, 0.f)));
		Left = FQuat::FindBetweenNormals(FVector(0.f, 0.f, -1.f), (Haft - ArmL->GetRelativeLocation()).GetSafeNormal());
	}
	ArmL->SetRelativeRotation(Left);
}

AEidolonPaladin::AEidolonPaladin(const FObjectInitializer& ObjectInitializer) : Super(ObjectInitializer)
{
	Anim.Style = Eidolon::EStyle::One;
	Anim.bBlunt = true;
	WeaponReach = 58.f;
	GetCharacterMovement()->MaxWalkSpeed = Eidolon::PaladinStats.Speed * 100.f;
	Title = TEXT("Paladin");
	ModelName = TEXT("Paladin");
	WeaponName = TEXT("IronHammer");
	ShieldName = TEXT("WoodShield");
	Skeleton(0.94f, 0.13f, FVector(0.33f, 1.46f, 0.f), FVector(0.f, 1.56f, 0.f), FVector(0.f, -0.64f, 0.05f), 1.f);

	// Plain shapes, for when his model has not been imported.
	const uint32 Skin = 0xd8a888, Linen = 0xe8e2d4, Grey = 0x6a6a6a, Leather = 0x5a3a26, Hair = 0xd8b060;
	Shape(Torso, Cube, FVector(0.f, 0.26f, 0.f), FVector(0.46f, 0.66f, 0.27f), Linen);
	Shape(Head, Ball, FVector(0.f, 0.16f, 0.f), FVector(0.3f, 0.38f, 0.34f), Skin);
	Shape(Head, Ball, FVector(0.f, 0.23f, -0.05f), FVector(0.35f, 0.34f, 0.36f), Hair);
	for (int32 i = 0; i < 2; ++i)
	{
		Shape(i ? ArmL : ArmR, Tube, FVector(0.f, -0.2f, 0.f), FVector(0.19f, 0.42f, 0.19f), Linen);
		Shape(i ? ArmL : ArmR, Tube, FVector(0.f, -0.5f, 0.02f), FVector(0.14f, 0.3f, 0.14f), Skin);
		Shape(i ? LegL : LegR, Tube, FVector(0.f, -0.25f, 0.f), FVector(0.2f, 0.5f, 0.2f), Grey);
		Shape(i ? LegL : LegR, Tube, FVector(0.f, -0.7f, 0.f), FVector(0.19f, 0.46f, 0.19f), Leather);
	}
	Shape(Hand, Cube, FVector(0.f, 0.f, 0.2f), FVector(0.04f, 0.04f, 0.7f), Leather);
	Shape(Hand, Cube, FVector(0.f, 0.f, 0.48f), FVector(0.08f, 0.2f, 0.1f), 0x5c5e62);
	Shape(ArmL, Cube, FVector(0.1f, -0.5f, 0.06f), FVector(0.04f, 0.6f, 0.44f), Leather);
}

AEidolonGuard::AEidolonGuard(const FObjectInitializer& ObjectInitializer) : Super(ObjectInitializer)
{
	Anim.Style = Eidolon::EStyle::One;
	Title = TEXT("Hall Guard");
	WeaponReach = 80.f;
	GetCharacterMovement()->MaxWalkSpeed = Eidolon::GuardStats.Speed * 100.f;
	ModelName = TEXT("Guard");
	WeaponName = TEXT("GuardSword");
	ShieldName = TEXT("GuardShield");
	Skeleton(0.94f, 0.13f, FVector(0.33f, 1.46f, 0.f), FVector(0.f, 1.56f, 0.f), FVector(0.f, -0.64f, 0.05f), 1.f);

	// Plain shapes, for when his model has not been imported.
	const uint32 Steel = 0x9aa0a8, Red = 0x7a2430, Linen = 0xd8ccb4, Leather = 0x4a3226;
	Shape(Torso, Cube, FVector(0.f, 0.32f, 0.f), FVector(0.46f, 0.52f, 0.27f), Steel);
	Shape(Torso, Cube, FVector(0.f, -0.1f, 0.f), FVector(0.44f, 0.42f, 0.28f), Red);
	Shape(Head, Ball, FVector(0.f, 0.16f, 0.f), FVector(0.3f, 0.38f, 0.34f), 0xd8a888);
	Shape(Head, Ball, FVector(0.f, 0.24f, -0.03f), FVector(0.36f, 0.34f, 0.38f), Steel);
	for (int32 i = 0; i < 2; ++i)
	{
		Shape(i ? ArmL : ArmR, Tube, FVector(0.f, -0.2f, 0.f), FVector(0.19f, 0.42f, 0.19f), Linen);
		Shape(i ? ArmL : ArmR, Tube, FVector(0.f, -0.5f, 0.02f), FVector(0.14f, 0.3f, 0.14f), Leather);
		Shape(i ? LegL : LegR, Tube, FVector(0.f, -0.25f, 0.f), FVector(0.2f, 0.5f, 0.2f), 0x5a5c60);
		Shape(i ? LegL : LegR, Tube, FVector(0.f, -0.7f, 0.f), FVector(0.19f, 0.46f, 0.19f), Leather);
	}
	Shape(Hand, Cube, FVector(0.f, 0.f, 0.f), FVector(0.04f, 0.04f, 0.24f), Leather);
	Shape(Hand, Cube, FVector(0.f, 0.f, 0.45f), FVector(0.02f, 0.06f, 0.7f), Steel);
	Shape(ArmL, Cube, FVector(0.1f, -0.5f, 0.06f), FVector(0.04f, 0.56f, 0.56f), Steel);
}

AEidolonCompanion::AEidolonCompanion(const FObjectInitializer& ObjectInitializer) : Super(ObjectInitializer)
{
	Anim.Style = Eidolon::EStyle::One;
	Anim.bBlunt = true;
	Skeleton(0.94f, 0.13f, FVector(0.33f, 1.46f, 0.f), FVector(0.f, 1.56f, 0.f), FVector(0.f, -0.64f, 0.05f), 1.f);
}

void AEidolonCompanion::Become(const FString& Who, const FString& Right, const FString& Left)
{
	ModelName = Who;
	WeaponName = Right;
	ShieldName = Left;
	Anim.bArcher = Left == TEXT("Longbow");
	Anim.Random.State = static_cast<unsigned>(FMath::Rand()) + 1u; // so that they do not breathe in step
}

void AEidolonCompanion::Tick(float DeltaSeconds)
{
	if (Anim.bArcher && (Practice -= DeltaSeconds) <= 0.f)
	{
		bAlert = !bAlert;
		Practice = bAlert ? 5.f : 7.f;
	}
	Super::Tick(DeltaSeconds);
}

void AEidolonCompanion::BeginPlay()
{
	Super::BeginPlay();
	if (HasModel()) return;
	UE_LOG(LogTemp, Error, TEXT("Eidolon: the %s has not been imported. Run the updater again."), *ModelName);
	Destroy(); // rather than leave something unseen in the way
}

AEidolonWarden::AEidolonWarden(const FObjectInitializer& ObjectInitializer) : Super(ObjectInitializer)
{
	GetCapsuleComponent()->InitCapsuleSize(62.f, 135.f);
	GetCharacterMovement()->MaxWalkSpeed = Eidolon::WardenStats.Speed * 100.f;
	GetCharacterMovement()->MaxAcceleration = 1500.f;
	Anim.Style = Eidolon::EStyle::Brute;
	Title = TEXT("Undercroft Warden");
	ModelName = TEXT("Warden");
	WeaponName = TEXT("Cleaver");
	WeaponReach = 120.f;
	ArtKey = TEXT("Warden"); // only if his own model is missing
	ArtHeight = 290.f;
	const FVector Wrist(-0.05f, -1.2f, 0.08f);
	Skeleton(0.84f, 0.34f, FVector(0.78f, 1.88f, 0.05f), FVector(0.08f, 2.02f, 0.42f), Wrist, 1.25f);

	// Plain shapes, for when his model has not been imported.
	const uint32 Skin = 0xa8a080, Pale = 0xb89c84, Dark = 0x7c7a62, Iron = 0x3c3a3a, Bone = 0xd8ceb0;
	Shape(Torso, Ball, FVector(0.f, 0.32f, 0.12f), FVector(1.35f, 1.15f, 1.15f), Skin);
	Shape(Torso, Ball, FVector(0.f, 0.86f, 0.05f), FVector(1.5f, 0.85f, 0.95f), Pale);
	Shape(Torso, Tube, FVector(0.f, 0.02f, 0.05f), FVector(1.15f, 0.16f, 1.f), 0x3a2618);
	Shape(Torso, Cube, FVector(0.f, -0.2f, 0.42f), FVector(0.6f, 0.5f, 0.05f), 0x5a4030);
	Shape(Head, Ball, FVector(0.f, 0.12f, 0.f), FVector(0.46f, 0.48f, 0.46f), Dark);
	Shape(Head, Cube, FVector(0.f, -0.06f, 0.12f), FVector(0.36f, 0.18f, 0.3f), Dark);
	Shape(Head, Tube, FVector(0.f, 0.26f, 0.f), FVector(0.54f, 0.24f, 0.54f), Iron);
	Shape(Head, Cube, FVector(0.f, -0.03f, 0.28f), FVector(0.22f, 0.06f, 0.03f), Bone);
	Shape(Head, Ball, FVector(-0.1f, 0.12f, 0.22f), FVector(0.08f), 0xf0e060);
	Shape(Head, Ball, FVector(0.1f, 0.12f, 0.22f), FVector(0.06f), 0xf0e060);
	for (int32 i = 0; i < 2; ++i)
	{
		USceneComponent* Arm = i ? ArmL : ArmR;
		const float S = i ? 0.8f : 1.f, X = i ? 0.05f : -0.05f;
		Shape(Arm, Ball, FVector(X, 0.02f, 0.f), FVector(0.66f, 0.6f, 0.62f) * S, i ? Dark : Pale);
		Shape(Arm, Tube, FVector(X, -0.4f, 0.f), FVector(0.38f * S, 0.72f, 0.38f * S), Skin);
		Shape(Arm, Tube, FVector(X, -0.86f, 0.04f), FVector(0.44f * S, 0.5f, 0.44f * S), i ? Skin : Dark);
		Shape(Arm, Tube, FVector(X, -0.76f, 0.04f), FVector(0.5f * S, 0.1f, 0.5f * S), Iron);
		Shape(Arm, Ball, FVector(X, -1.18f, 0.06f), FVector(0.4f, 0.38f, 0.4f) * S, Skin);
		USceneComponent* Leg = i ? LegL : LegR;
		Shape(Leg, Tube, FVector(0.f, -0.22f, 0.f), FVector(0.5f, 0.5f, 0.52f), i ? Skin : Pale);
		Shape(Leg, Tube, FVector(0.f, -0.58f, 0.f), FVector(0.38f, 0.42f, 0.4f), Dark);
		Shape(Leg, Ball, FVector(0.f, -0.74f, 0.1f), FVector(0.42f, 0.2f, 0.58f), Skin);
	}
	Shape(Hand, Cube, FVector(0.f, 0.f, 0.1f), FVector(0.1f, 0.1f, 0.6f), 0x4a3018);
	Shape(Hand, Cube, FVector(0.f, 0.16f, 0.86f), FVector(0.06f, 0.66f, 1.05f), 0x7e7a74);
	Shape(Hand, Cube, FVector(0.f, 0.49f, 0.86f), FVector(0.03f, 0.06f, 1.05f), 0xb8b0a4);
	Shape(Hand, Cube, FVector(0.f, 0.3f, 1.1f), FVector(0.07f, 0.3f, 0.4f), 0x5a1a14);

	// The warning lies on the floor and must not turn with the body, so it is placed in world space each frame.
	Warning = CreateDefaultSubobject<USceneComponent>(TEXT("Warning"));
	Warning->SetupAttachment(RootComponent);
	WarningFill = CreateDefaultSubobject<USceneComponent>(TEXT("WarningFill"));
	WarningFill->SetupAttachment(Warning);
	const auto Strip = [this](USceneComponent* Parent, const FVector2D& From, const FVector2D& To, float Width)
	{
		UStaticMeshComponent* C = CreateDefaultSubobject<UStaticMeshComponent>(*FString::Printf(TEXT("Warning%d"), WarningParts.Num()));
		const FVector2D Mid = (From + To) * 0.5f, Along = To - From;
		C->SetupAttachment(Parent);
		C->SetStaticMesh(Cube);
		C->SetRelativeLocation(FVector(Mid.X, Mid.Y, 0.f));
		C->SetRelativeRotation(FRotator(0.f, FMath::RadiansToDegrees(FMath::Atan2(Along.Y, Along.X)), 0.f));
		C->SetRelativeScale3D(FVector(Along.Size() / 100.f, Width, 0.03f));
		C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		C->SetCastShadow(false);
		C->SetVisibility(false);
		WarningParts.Add(C);
	};
	// Built at a range of one metre and scaled to fit.
	const auto Edge = [](float K) { const float A = FMath::Lerp(-WarningHalfAngle, WarningHalfAngle, K); return FVector2D(FMath::Cos(A), FMath::Sin(A)) * 100.f; };
	Strip(Warning, FVector2D::ZeroVector, Edge(0.f), 0.015f);
	Strip(Warning, FVector2D::ZeroVector, Edge(1.f), 0.015f);
	for (int32 i = 0; i < ArcParts; ++i)
	{
		const float A = float(i) / ArcParts, B = float(i + 1) / ArcParts;
		Strip(Warning, Edge(A), Edge(B), 0.015f);
		Strip(WarningFill, Edge(A), Edge(B), 0.04f);
	}
}

void AEidolonWarden::BeginPlay()
{
	Super::BeginPlay();
	for (UStaticMeshComponent* C : WarningParts)
		if (UMaterialInstanceDynamic* Skin = C ? C->CreateDynamicMaterialInstance(0, Paint) : nullptr) Skin->SetVectorParameterValue(TEXT("Color"), FLinearColor(1.f, 0.06f, 0.03f));
}

void AEidolonWarden::ShowWarning(bool bShow, float Yaw, float Range, float Progress)
{
	for (UStaticMeshComponent* C : WarningParts) if (C) C->SetVisibility(bShow);
	if (!bShow) return;
	const FVector Floor = GetActorLocation() - FVector(0.f, 0.f, GetCapsuleComponent()->GetScaledCapsuleHalfHeight() - 4.f);
	Warning->SetWorldLocationAndRotation(Floor, FRotator(0.f, Yaw, 0.f));
	Warning->SetWorldScale3D(FVector(Range, Range, 1.f));
	const float K = FMath::Clamp(Progress, 0.02f, 1.f);
	WarningFill->SetRelativeScale3D(FVector(K, K, 1.f));
}
