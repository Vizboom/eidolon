#include "EidolonHero.h"

#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/InputComponent.h"
#include "EidolonGameMode.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/SpringArmComponent.h"
#include "InputCoreTypes.h"
#include "Misc/ConfigCacheIni.h"

namespace
{
	const float Nearest = 200.f, Farthest = 2200.f;
	const TCHAR* const CameraSection = TEXT("Eidolon.Camera");
}

AEidolonHero::AEidolonHero(const FObjectInitializer& ObjectInitializer) : Super(ObjectInitializer)
{
	Anim.Style = Eidolon::EStyle::Two;
	ModelName = TEXT("Warrior");
	WeaponName = TEXT("IronSword");
	ArtKey = TEXT("Warrior");
	GetCharacterMovement()->MaxWalkSpeed = Eidolon::WarlordStats.Speed * 100.f;
	Skeleton(0.94f, 0.15f, FVector(0.37f, 1.48f, 0.f), FVector(0.f, 1.56f, 0.f), FVector(0.f, -0.64f, 0.05f), 1.f);

	const uint32 Skin = 0xc89878, Steel = 0x8a9099, Cloth = 0x7a2a26, Leather = 0x4a3222, Hair = 0x5a2a1a;
	Shape(Torso, Cube, FVector(0.f, 0.36f, 0.f), FVector(0.5f, 0.5f, 0.28f), Steel);
	Shape(Torso, Cube, FVector(0.f, 0.06f, 0.f), FVector(0.42f, 0.18f, 0.26f), Leather);
	Shape(Torso, Cube, FVector(0.f, -0.12f, 0.12f), FVector(0.24f, 0.3f, 0.04f), Cloth);
	Shape(Head, Ball, FVector(0.f, 0.16f, 0.f), FVector(0.32f, 0.38f, 0.34f), Skin);
	Shape(Head, Ball, FVector(0.f, 0.23f, -0.04f), FVector(0.36f, 0.32f, 0.36f), Hair);
	for (int32 i = 0; i < 2; ++i)
	{
		USceneComponent* Arm = i ? ArmL : ArmR;
		Shape(Arm, Ball, FVector(i ? 0.04f : -0.04f, 0.03f, 0.f), FVector(0.36f, 0.28f, 0.36f), Steel);
		Shape(Arm, Tube, FVector(0.f, -0.2f, 0.f), FVector(0.17f, 0.4f, 0.17f), Skin);
		Shape(Arm, Tube, FVector(0.f, -0.46f, 0.02f), FVector(0.19f, 0.28f, 0.19f), Leather);
		Shape(Arm, Ball, FVector(0.f, -0.65f, 0.03f), FVector(0.16f), Skin);
		USceneComponent* Leg = i ? LegL : LegR;
		Shape(Leg, Tube, FVector(0.f, -0.24f, 0.f), FVector(0.22f, 0.5f, 0.24f), Cloth);
		Shape(Leg, Tube, FVector(0.f, -0.66f, 0.f), FVector(0.2f, 0.42f, 0.22f), Leather);
		Shape(Leg, Cube, FVector(0.f, -0.89f, 0.06f), FVector(0.18f, 0.1f, 0.34f), Leather);
	}
	Shape(Hand, Cube, FVector(0.f, 0.f, -0.12f), FVector(0.05f, 0.05f, 0.5f), Leather);
	Shape(Hand, Cube, FVector(0.f, 0.f, 0.15f), FVector(0.06f, 0.36f, 0.06f), 0xb08a40);
	Shape(Hand, Cube, FVector(0.f, 0.f, 0.82f), FVector(0.03f, 0.12f, 1.3f), 0xc8d0d8);

	Boom = CreateDefaultSubobject<USpringArmComponent>(TEXT("Boom"));
	Boom->SetupAttachment(RootComponent);
	Boom->SetRelativeLocation(FVector(0.f, 0.f, 60.f));
	Boom->bUsePawnControlRotation = true;
	Boom->TargetArmLength = Distance;
	Camera = CreateDefaultSubobject<UCameraComponent>(TEXT("Camera"));
	Camera->SetupAttachment(Boom, USpringArmComponent::SocketName);
}

void AEidolonHero::BeginPlay()
{
	Super::BeginPlay();
	GConfig->GetFloat(CameraSection, TEXT("Distance"), Distance, GGameUserSettingsIni);
	Distance = FMath::Clamp(Distance, Nearest, Farthest);
	Boom->TargetArmLength = Distance;
}

void AEidolonHero::EndPlay(const EEndPlayReason::Type Reason)
{
	GConfig->SetFloat(CameraSection, TEXT("Distance"), Distance, GGameUserSettingsIni);
	GConfig->Flush(false, GGameUserSettingsIni);
	Super::EndPlay(Reason);
}

bool AEidolonHero::IsLooking() const
{
	const APlayerController* Player = Cast<APlayerController>(GetController());
	return Player && Player->IsInputKeyDown(EKeys::RightMouseButton);
}

void AEidolonHero::Tick(float DeltaSeconds)
{
	const float Facing = GetControlRotation().Yaw;
	if (IsSteering() && !bFallen && !IsDashing())
	{
		const FRotator Yaw(0.f, Facing, 0.f);
		const FVector Want = Yaw.RotateVector(FVector(Ahead, Across, 0.f)).GetClampedToMaxSize(1.f);
		AddMovementInput(Want, Ahead < -0.1f ? 0.65f : 1.f); // slower backing away
		// Running turns the chest part of the way; the legs cover the rest.
		WantYaw = Facing + (FMath::Abs(Ahead) > 0.1f ? FMath::RadiansToDegrees(FMath::Atan2(Across * (Ahead < 0.f ? -1.f : 1.f), 1.f)) * 0.75f : Across * 63.f);
	}
	Super::Tick(DeltaSeconds);

	Boom->TargetArmLength = FMath::FInterpTo(Boom->TargetArmLength, Distance, DeltaSeconds, 16.f); // just enough to smooth each notch of the wheel
	ShakeLeft = FMath::Max(0.f, ShakeLeft - DeltaSeconds * 0.9f);
	Boom->SocketOffset = FMath::VRand() * ShakeLeft * 40.f;
}

void AEidolonHero::SetupPlayerInputComponent(UInputComponent* Input)
{
	Super::SetupPlayerInputComponent(Input);
	if (APlayerController* Player = Cast<APlayerController>(GetController()))
	{
		FInputModeGameAndUI Mode; // the pointer is free until a button is held
		Mode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
		Mode.SetHideCursorDuringCapture(true);
		Player->SetInputMode(Mode);
		Player->bShowMouseCursor = true;
	}
	Input->BindAxis("MoveForward", this, &AEidolonHero::MoveAhead);
	Input->BindAxis("MoveRight", this, &AEidolonHero::MoveAcross);
	Input->BindAxis("Turn", this, &AEidolonHero::LookAcross);
	Input->BindAxis("LookUp", this, &AEidolonHero::LookUpDown);
	Input->BindAxis("Zoom", this, &AEidolonHero::Zoom);
	Input->BindAction("Jump", IE_Pressed, this, &AEidolonHero::Leap);
	// Bound to the keys themselves, so that targeting works whatever the project's input settings say.
	Input->BindKey(EKeys::LeftMouseButton, IE_Pressed, this, &AEidolonHero::Select);
	Input->BindKey(EKeys::Tab, IE_Pressed, this, &AEidolonHero::SelectNext);
	Input->BindKey(EKeys::T, IE_Pressed, this, &AEidolonHero::Travel);
	Input->BindKey(EKeys::G, IE_Pressed, this, &AEidolonHero::ToggleRays);
	Input->BindAction("Restart", IE_Pressed, this, &AEidolonHero::RestartFight);
	for (int32 i = 0; i < static_cast<int32>(Eidolon::EAbility::Count); ++i)
		Input->BindAction<FEidolonAbilityDelegate>(*FString::Printf(TEXT("Ability%d"), i + 1), IE_Pressed, this, &AEidolonHero::UseAbility, i);
}

void AEidolonHero::Zoom(float Value) { if (Value != 0.f) Distance = FMath::Clamp(Distance * (1.f - Value * 0.1f), Nearest, Farthest); }
void AEidolonHero::UseAbility(int32 Slot) { if (AEidolonGameMode* Game = GetWorld()->GetAuthGameMode<AEidolonGameMode>()) Game->UseAbility(Slot); }
void AEidolonHero::Leap()
{
	if (!StartJump()) return;
	if (AEidolonGameMode* Game = GetWorld()->GetAuthGameMode<AEidolonGameMode>()) Game->HeroJumped();
}
void AEidolonHero::Select() { if (AEidolonGameMode* Game = GetWorld()->GetAuthGameMode<AEidolonGameMode>()) Game->SelectAtPointer(Cast<APlayerController>(GetController())); }
void AEidolonHero::SelectNext() { if (AEidolonGameMode* Game = GetWorld()->GetAuthGameMode<AEidolonGameMode>()) Game->SelectNext(GetControlRotation().Yaw); }
void AEidolonHero::RestartFight() { if (AEidolonGameMode* Game = GetWorld()->GetAuthGameMode<AEidolonGameMode>()) Game->ResetFight(); }
void AEidolonHero::ToggleRays() { if (AEidolonGameMode* Game = GetWorld()->GetAuthGameMode<AEidolonGameMode>()) Game->ToggleRayTracing(); }
void AEidolonHero::Travel() { if (AEidolonGameMode* Game = GetWorld()->GetAuthGameMode<AEidolonGameMode>()) Game->Travel(); }
