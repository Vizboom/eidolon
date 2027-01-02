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
#include "Misc/PackageName.h"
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

	/** What each of the ordinary enemies holds (Right and Left are meshes beside his model), how big he is, how far his weapon reaches from his hand, and for a slime its colour. */
	struct FKit { const char* Mob; const TCHAR *Right, *Left; float Size, Reach; bool bBlunt; FLinearColor Tint; };
	const FKit Kits[] = {
		{"gardener", TEXT("Pitchfork"), TEXT(""), 1.f, 115.f, false}, {"groundskeeper", TEXT("WoodArrow"), TEXT("Longbow"), 1.f, 40.f, false}, {"watchman", TEXT("Cutlass"), TEXT(""), 1.f, 75.f, false},
		{"herbalist", TEXT("PlainStaff"), TEXT(""), 0.96f, 95.f, true}, {"rosewright", TEXT("PlainStaff"), TEXT(""), 1.06f, 95.f, true}, {"handler", TEXT("PlainStaff"), TEXT(""), 1.02f, 95.f, true},
		{"potboy", TEXT("IronHammer"), TEXT(""), 0.94f, 58.f, true}, {"housemaid", TEXT("Broom"), TEXT(""), 0.96f, 95.f, true}, {"cellarman", TEXT("CaskMallet"), TEXT(""), 1.12f, 60.f, true},
		{"houseguard", TEXT("GuardSword"), TEXT("GuardShield"), 1.f, 80.f, false}, {"footman", TEXT("BoarSpear"), TEXT(""), 1.02f, 130.f, false}, {"archer", TEXT("WoodArrow"), TEXT("Longbow"), 1.f, 40.f, false},
		{"duellist", TEXT("Cutlass"), TEXT(""), 1.f, 75.f, false}, {"sergeant", TEXT("IronSword"), TEXT(""), 1.1f, 110.f, false}, {"magister", TEXT("CandleStaff"), TEXT(""), 1.02f, 95.f, true},
		{"chaplain", TEXT("Book"), TEXT(""), 1.f, 25.f, true}, {"courtier", TEXT("PlainStaff"), TEXT(""), 1.f, 95.f, true}, {"librarian", TEXT("Book"), TEXT(""), 1.f, 25.f, true},
		{"hookwarden", TEXT("MeatHook"), TEXT(""), 1.3f, 65.f, false}, {"bloatwarden", TEXT("SpikedMaul"), TEXT(""), 1.35f, 70.f, true}, {"fleshwarden", TEXT("Cleaver"), TEXT(""), 1.25f, 120.f, false},
		{"hound", TEXT(""), TEXT(""), 1.f, 0.f, true}, {"loosehound", TEXT(""), TEXT(""), 1.f, 0.f, true}, {"kennelhound", TEXT(""), TEXT(""), 1.f, 0.f, true}, {"terrier", TEXT(""), TEXT(""), 1.f, 0.f, true}, {"mastiff", TEXT(""), TEXT(""), 1.f, 0.f, true},
		{"sludge", TEXT(""), TEXT(""), 1.f, 0.f, true, FLinearColor(0.55f, 1.1f, 0.35f)}, {"sludgeling", TEXT(""), TEXT(""), 1.f, 0.f, true, FLinearColor(0.7f, 1.3f, 0.45f)}, {"greatsludge", TEXT(""), TEXT(""), 1.f, 0.f, true, FLinearColor(0.4f, 0.8f, 0.28f)},
		{"tallow", TEXT(""), TEXT(""), 1.f, 0.f, true, FLinearColor(2.2f, 1.9f, 1.1f)}, {"tallowblob", TEXT(""), TEXT(""), 1.f, 0.f, true, FLinearColor(2.6f, 2.2f, 1.3f)},
		{"offal", TEXT(""), TEXT(""), 1.f, 0.f, true, FLinearColor(1.5f, 0.35f, 0.28f)}, {"gobbet", TEXT(""), TEXT(""), 1.f, 0.f, true, FLinearColor(1.8f, 0.45f, 0.36f)}};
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
	Home = GetActorLocation();
	Model = UEidolonModel::Dress(this, Body, Hand, ModelName, WeaponName, ShieldName);
	Anim.bFootwork = Model != nullptr && !IsHound();
	if (!Model && !ArtKey.IsEmpty()) Art = UEidolonArt::Dress(this, ArtKey, ArtHeight);
	if (Model || Art) for (UStaticMeshComponent* C : Shapes) if (C) C->SetVisibility(false);
}

void AEidolonFighter::Wear(int32 Who, const Eidolon::Loot::Thing* Worn)
{
	if (Model) Model->Wear(Who, Worn);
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
	Anim.bFootwork = Model != nullptr && Style != Eidolon::EStyle::Beast;
	if (Model) Model->StartAgain();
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
	Home = Where;
	LastVelocity = Lean = FVector::ZeroVector;
	GetCharacterMovement()->StopMovementImmediately();
	GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Pawn, ECR_Block);
	SetActorLocationAndRotation(Where, FRotator(0.f, Yaw, 0.f), false, nullptr, ETeleportType::TeleportPhysics);
}

void AEidolonFighter::GoBack()
{
	UE_LOG(LogTemp, Error, TEXT("Eidolon: %s fell out of the world near %s, and has been put back"), *GetName(), *GetActorLocation().ToString());
	GetCharacterMovement()->StopMovementImmediately();
	SetActorLocation(Home, false, nullptr, ETeleportType::TeleportPhysics);
}

void AEidolonFighter::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	const float Dt = FMath::Min(DeltaSeconds, bFighting || bAlert || bFallen ? 0.05f : 0.12f); // far-off idlers are thought about less often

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
			if (Anim.IsHolding() && !IsHound()) Anim.Strike(); // the blow carried through the charge comes down on arrival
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

	float Facing = GetActorRotation().Yaw;
	if (bFallen) YawSpeed = 0.f;
	else Eidolon::TurnToward(Facing, YawSpeed, WantYaw, Dt);
	SetActorRotation(FRotator(0.f, Facing, 0.f));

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
	Eidolon::BodyPose Pose = Anim.Step(Dt, Move);
	// His eyes go to what he watches, unless it is behind him. The animator measures to the left, Unreal to the right.
	float Turned = 0.f;
	if (bWatching && !bFallen)
	{
		const float Off = FMath::FindDeltaAngleDegrees(GetActorRotation().Yaw, (Watched - GetActorLocation()).Rotation().Yaw);
		if (FMath::Abs(Off) < 120.f) Turned = -FMath::DegreesToRadians(FMath::Clamp(Off, -65.f, 65.f));
	}
	HeadTurn = FMath::FInterpTo(HeadTurn, Turned, Dt, 6.f);
	Pose.HeadY += HeadTurn;
	// Posing is the costly part, and there are very many enemies. It is skipped for whoever stands idle where nobody can see.
	if (Model && (Posed < 3 || bFighting || bAlert || bFallen || WasRecentlyRendered(0.3f)))
	{
		if (Model->IsHound()) Model->Run(Dt, Move, Anim, Pose, HeadTurn, IsDashing());
		else Model->Pose(Pose, Dt);
		++Posed;
	}
	else if (!Model) ApplyPose(Pose);
	if (Model && FlashLeft > 0.f)
	{
		FlashLeft = FMath::Max(0.f, FlashLeft - DeltaSeconds * 7.f);
		Model->Glow(FlashColour * FlashLeft * FlashLeft);
	}

	Fall = FMath::FInterpConstantTo(Fall, bFallen ? 1.f : 0.f, Dt, 1.6f);
	Body->SetRelativeRotation(IsHound() ? FQuat::Identity : TurnX(-1.5f * Fall * Fall)); // a dog goes over on its side by itself
	if (Art)
	{
		Art->Drive(Dt, Anim, Move);
		// Leaning and being hit still rock the whole model. Character packs face sideways, hence the quarter turn.
		const float Topple = Art->HasDeath() ? 0.f : -1.5f * Fall * Fall;
		GetMesh()->SetRelativeRotation(EulerXYZ(Pose.RigPitch + Topple, 0.f, Pose.RigRoll) * FQuat(FVector(0.f, 0.f, 1.f), -HALF_PI));
	}
}

bool AEidolonFighter::TakeFootfall()
{
	const bool bStep = Anim.TakeFootfall();
	return IsHound() && Model ? Model->TakeFootfall() : bStep;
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
	if (bStill) { bAlert = false; Practice = 4.f; }
	else if (Anim.bArcher && (Practice -= DeltaSeconds) <= 0.f)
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
	BuildWarning();
}

AEidolonDummy::AEidolonDummy(const FObjectInitializer& ObjectInitializer) : Super(ObjectInitializer)
{
	Title = TEXT("Practice Dummy");
	Skeleton(0.94f, 0.13f, FVector(0.33f, 1.46f, 0.f), FVector(0.f, 1.56f, 0.f), FVector(0.f, -0.64f, 0.05f), 1.f);

	// All of it hangs from Body, whose own place is the floor, so that it rocks about its foot.
	const uint32 Wooden = 0x5a3a22, Dark = 0x3a2616, Straw = 0xc8a860, Sack = 0xb89868, Rope = 0x6a4a2a;
	Shape(Body, Tube, FVector(0.f, 0.04f, 0.f), FVector(0.7f, 0.08f, 0.7f), Dark);
	Shape(Body, Tube, FVector(0.f, 0.55f, 0.f), FVector(0.14f, 1.1f, 0.14f), Wooden);
	Shape(Body, Ball, FVector(0.f, 1.12f, 0.f), FVector(0.52f, 0.72f, 0.4f), Straw);
	Shape(Body, Tube, FVector(0.f, 0.94f, 0.f), FVector(0.49f, 0.06f, 0.38f), Rope);
	Shape(Body, Ball, FVector(0.f, 1.64f, 0.f), FVector(0.34f, 0.36f, 0.34f), Sack);
	Shape(Body, Tube, FVector(0.f, 1.46f, 0.f), FVector(0.2f, 0.05f, 0.2f), Rope);
	Shape(Body, Cube, FVector(0.f, 1.34f, 0.f), FVector(1.1f, 0.09f, 0.09f), Wooden);
	for (const float X : {-0.55f, 0.55f}) Shape(Body, Ball, FVector(X, 1.34f, 0.f), FVector(0.17f, 0.17f, 0.17f), Straw);
	const FVector Facing(PI / 2.f, 0.f, 0.f);
	Shape(Body, Tube, FVector(0.f, 1.18f, 0.2f), FVector(0.24f, 0.02f, 0.24f), 0x8a1a14, Facing);
	Shape(Body, Tube, FVector(0.f, 1.18f, 0.208f), FVector(0.15f, 0.02f, 0.15f), 0xe8e0d0, Facing);
	Shape(Body, Tube, FVector(0.f, 1.18f, 0.216f), FVector(0.07f, 0.02f, 0.07f), 0x8a1a14, Facing);
}

void AEidolonDummy::BeginPlay()
{
	Super::BeginPlay();
	// Nothing shoves it about.
	GetCharacterMovement()->DisableMovement();
}

void AEidolonDummy::Tick(float DeltaSeconds)
{
	// Not AEidolonFighter's, which is for whoever has limbs to move.
	ACharacter::Tick(DeltaSeconds);
	// A blow sets it rocking on its post.
	FlashLeft = FMath::Max(0.f, FlashLeft - DeltaSeconds * 1.6f);
	Body->SetRelativeRotation(FRotator(FlashLeft * FlashLeft * 9.f * FMath::Sin(FlashLeft * 22.f), 0.f, 0.f));
}

void AEidolonFighter::SetDormant(bool bDormant)
{
	bAsleep = bDormant;
	SetActorHiddenInGame(bDormant);
	SetActorEnableCollision(!bDormant);
	SetActorTickEnabled(!bDormant);
	GetCharacterMovement()->SetComponentTickEnabled(!bDormant);
}

FVector AEidolonFighter::Focus() const
{
	if (IsHound()) return GetActorLocation() + GetActorForwardVector() * 60.f + FVector(0.f, 0.f, GetCapsuleComponent()->GetScaledCapsuleHalfHeight() * 0.6f);
	if (Anim.bArcher) return GetActorLocation() + GetActorForwardVector() * 55.f + FVector(0.f, 0.f, 45.f);
	return Hand ? Hand->GetComponentTransform().TransformPosition(FVector(WeaponReach * 0.85f, 0.f, 0.f)) : GetActorLocation() + FVector(0.f, 0.f, 45.f);
}

void AEidolonFighter::MakeWarning()
{
	// The warnings lie on the floor and must not turn with the body, so they are placed in world space each time.
	const auto Root = [this](USceneComponent* Parent)
	{
		USceneComponent* C = NewObject<USceneComponent>(this);
		C->SetupAttachment(Parent);
		C->RegisterComponent();
		return C;
	};
	Wedge = Root(RootComponent);
	WedgeFill = Root(Wedge);
	Circle = Root(RootComponent);
	CircleFill = Root(Circle);
	const auto Strip = [this](USceneComponent* Parent, TArray<UStaticMeshComponent*>& Into, const FVector2D& From, const FVector2D& To, float Width)
	{
		UStaticMeshComponent* C = NewObject<UStaticMeshComponent>(this);
		const FVector2D Mid = (From + To) * 0.5f, Along = To - From;
		C->SetupAttachment(Parent);
		C->SetStaticMesh(Cube);
		C->SetRelativeLocation(FVector(Mid.X, Mid.Y, 0.f));
		C->SetRelativeRotation(FRotator(0.f, FMath::RadiansToDegrees(FMath::Atan2(Along.Y, Along.X)), 0.f));
		C->SetRelativeScale3D(FVector(Along.Size() / 100.f, Width, 0.03f));
		C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		C->SetCastShadow(false);
		C->SetVisibility(false);
		C->RegisterComponent();
		if (UMaterialInstanceDynamic* Red = C->CreateDynamicMaterialInstance(0, Paint)) Red->SetVectorParameterValue(TEXT("Color"), FLinearColor(1.f, 0.06f, 0.03f));
		Into.Add(C);
	};
	// Built at a range of one metre and scaled to fit.
	const auto Arc = [](float A) { return FVector2D(FMath::Cos(A), FMath::Sin(A)) * 100.f; };
	Strip(Wedge, WedgeParts, FVector2D::ZeroVector, Arc(-WarningHalfAngle), 0.015f);
	Strip(Wedge, WedgeParts, FVector2D::ZeroVector, Arc(WarningHalfAngle), 0.015f);
	for (int32 i = 0; i < ArcParts; ++i)
	{
		const float A = FMath::Lerp(-WarningHalfAngle, WarningHalfAngle, float(i) / ArcParts), B = FMath::Lerp(-WarningHalfAngle, WarningHalfAngle, float(i + 1) / ArcParts);
		Strip(Wedge, WedgeParts, Arc(A), Arc(B), 0.015f);
		Strip(WedgeFill, WedgeParts, Arc(A), Arc(B), 0.04f);
	}
	for (int32 i = 0; i < 4 * ArcParts; ++i)
	{
		const float A = 2.f * PI * i / (4 * ArcParts), B = 2.f * PI * (i + 1) / (4 * ArcParts);
		Strip(Circle, CircleParts, Arc(A), Arc(B), 0.015f);
		Strip(CircleFill, CircleParts, Arc(A), Arc(B), 0.04f);
	}
}

void AEidolonFighter::ShowWarning(Eidolon::EShape Shape, const FVector& Centre, float Yaw, float Range, float Progress)
{
	const bool bWedge = Shape == Eidolon::EShape::Cone, bCircle = Shape == Eidolon::EShape::Ring || Shape == Eidolon::EShape::Spot;
	if (bCanWarn && !Wedge && (bWedge || bCircle)) MakeWarning();
	for (UStaticMeshComponent* C : WedgeParts) if (C) C->SetVisibility(bWedge);
	for (UStaticMeshComponent* C : CircleParts) if (C) C->SetVisibility(bCircle);
	if (!Wedge || (!bWedge && !bCircle)) return;
	USceneComponent *Drawn = bWedge ? Wedge : Circle, *Fill = bWedge ? WedgeFill : CircleFill;
	const float Floor = GetActorLocation().Z - GetCapsuleComponent()->GetScaledCapsuleHalfHeight() + 4.f;
	Drawn->SetWorldLocationAndRotation(FVector(Centre.X, Centre.Y, Floor), FRotator(0.f, Yaw, 0.f));
	Drawn->SetWorldScale3D(FVector(Range, Range, 1.f));
	const float K = FMath::Clamp(Progress, 0.02f, 1.f);
	Fill->SetRelativeScale3D(FVector(K, K, 1.f));
}

void AEidolonFighter::HideWarning() { ShowWarning(Eidolon::EShape::Blow, FVector::ZeroVector, 0.f, 0.f, 0.f); }

AEidolonBoss::AEidolonBoss(const FObjectInitializer& ObjectInitializer) : Super(ObjectInitializer)
{
	GetCharacterMovement()->MaxAcceleration = 1800.f;
	Skeleton(0.94f, 0.13f, FVector(0.33f, 1.46f, 0.f), FVector(0.f, 1.56f, 0.f), FVector(0.f, -0.64f, 0.05f), 1.f);
	BuildWarning();
}

bool AEidolonBoss::IsImported(int32 Which)
{
	const FString Model = ANSI_TO_TCHAR(Eidolon::Boss(Which).Model);
	return FPackageName::DoesPackageExist(FString(TEXT("/Game/Eidolon")) / Model / Model);
}

void AEidolonBoss::Become(int32 Which, float InSize, const FString& Weapon, float Reach, bool bBlunt)
{
	const Eidolon::BossDef& B = Eidolon::Boss(Which);
	Size = InSize;
	Anim.Style = B.Style;
	Anim.bBlunt = bBlunt;
	Anim.Random.State = static_cast<unsigned>(FMath::Rand()) + 1u;
	Title = ANSI_TO_TCHAR(B.Title);
	WeaponName = Weapon;
	WeaponReach = Reach;
	GetCharacterMovement()->MaxWalkSpeed = B.Stats.Speed * 100.f;
	const FString Name = ANSI_TO_TCHAR(B.Model);
	const bool bHeap = Name == TEXT("Curdle");
	if (bHeap) HeapName = Name;
	else ModelName = Name;
	GetCapsuleComponent()->SetCapsuleSize(bHeap ? 130.f : FMath::Min(70.f, 45.f * Size), bHeap ? 130.f : 95.f * Size);
	Skeleton(0.94f, 0.13f, FVector(0.33f, 1.46f, 0.f), FVector(0.f, 1.56f, 0.f), FVector(0.f, -0.64f, 0.05f), Size);
}

bool AEidolonBoss::IsMobImported(int32 Which)
{
	const FString Model = ANSI_TO_TCHAR(Eidolon::Mob(Which).Model);
	return FPackageName::DoesPackageExist(FString(TEXT("/Game/Eidolon")) / Model / Model);
}

void AEidolonBoss::BecomeMob(int32 Which)
{
	const Eidolon::MobDef& M = Eidolon::Mob(Which);
	const FKit* Kit = &Kits[0];
	for (const FKit& One : Kits) if (!FCStringAnsi::Strcmp(One.Mob, M.Id)) Kit = &One;
	Anim.Style = M.Style;
	Anim.bBlunt = Kit->bBlunt;
	Anim.Random.State = static_cast<unsigned>(FMath::Rand()) + 1u;
	Title = ANSI_TO_TCHAR(M.Title);
	WeaponName = Kit->Right;
	ShieldName = Kit->Left;
	Anim.bArcher = ShieldName == TEXT("Longbow");
	WeaponReach = Kit->Reach;
	GetCharacterMovement()->MaxWalkSpeed = M.Stats.Speed * 100.f;
	const FString Name = ANSI_TO_TCHAR(M.Model);
	if (Name == TEXT("Curdle"))
	{
		// A slime is the Curdle's heap made small and given its own colour. The mesh is a little under a metre from middle to edge.
		HeapName = Name;
		Tint = Kit->Tint;
		Size = M.Stats.Radius * 1.25f;
		GetCapsuleComponent()->SetCapsuleSize(M.Stats.Radius * 100.f, M.Stats.Radius * 100.f);
	}
	else
	{
		ModelName = Name;
		Size = Kit->Size;
		if (M.Style == Eidolon::EStyle::Beast) GetCapsuleComponent()->SetCapsuleSize(M.Stats.Radius * 90.f, M.Stats.Radius * 100.f); // as round as it is high
		else GetCapsuleComponent()->SetCapsuleSize(FMath::Clamp(M.Stats.Radius * 90.f, 40.f, 70.f), 95.f * Size);
	}
	Skeleton(0.94f, 0.13f, FVector(0.33f, 1.46f, 0.f), FVector(0.f, 1.56f, 0.f), FVector(0.f, -0.64f, 0.05f), Size);
}

void AEidolonBoss::BeginPlay()
{
	Super::BeginPlay();
	if (HeapName.IsEmpty()) return;
	const FString Folder = FString(TEXT("/Game/Eidolon")) / HeapName;
	UStaticMesh* Lump = LoadObject<UStaticMesh>(nullptr, *(Folder / HeapName + TEXT(".") + HeapName));
	if (!Lump) return;
	Heap = NewObject<UStaticMeshComponent>(this);
	Heap->SetStaticMesh(Lump);
	Heap->SetupAttachment(Body);
	Heap->SetRelativeRotation(FRotator(0.f, -90.f, 0.f)); // it was modelled facing sideways, as Unreal sees it
	Heap->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Heap->bReceivesDecals = false;
	if (UMaterialInterface* Look = LoadObject<UMaterialInterface>(nullptr, *(Folder / (TEXT("M_") + HeapName) + TEXT(".M_") + HeapName))) HeapSkin = Heap->CreateDynamicMaterialInstance(0, Look);
	if (HeapSkin) HeapSkin->SetVectorParameterValue(TEXT("Tint"), Tint);
	Heap->RegisterComponent();
}

FVector AEidolonBoss::Focus() const { return Heap ? GetActorLocation() + FVector(0.f, 0.f, GetCapsuleComponent()->GetScaledCapsuleHalfHeight() * 0.9f) : Super::Focus(); }

void AEidolonBoss::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (!Heap) return;
	// It breathes, heaves itself up before a big blow, lurches as one lands, and slumps into a puddle when it dies.
	const float Time = GetWorld()->GetTimeSeconds(), Going = FMath::Min(1.f, GetVelocity().Size2D() / 300.f);
	Rear = FMath::FInterpTo(Rear, Anim.IsHolding() ? 1.f : 0.f, DeltaSeconds, 3.f);
	Lurch = FMath::FInterpTo(Lurch, Anim.IsSwinging() && !Anim.IsHolding() ? 1.f : 0.f, DeltaSeconds, 12.f);
	const float Breath = FMath::Sin(Time * (2.f + 5.f * Going)) * (0.035f + 0.05f * Going) * (1.f - Fall);
	const float Tall = (1.f + Breath + 0.35f * Rear - 0.22f * Lurch) * (1.f - 0.82f * Fall), Wide = 1.f - 0.5f * Breath - 0.12f * Rear + 0.14f * Lurch + 0.45f * Fall;
	Body->SetRelativeRotation(FQuat::Identity);
	Body->SetRelativeScale3D(FVector(Wide, Wide, Tall) * Size);
	if (HeapSkin && FlashLeft > 0.f)
	{
		FlashLeft = FMath::Max(0.f, FlashLeft - DeltaSeconds * 7.f);
		HeapSkin->SetVectorParameterValue(TEXT("Flash"), FlashColour * FlashLeft * FlashLeft);
	}
}
