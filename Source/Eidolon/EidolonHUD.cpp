#include "EidolonHUD.h"

#include "Components/CapsuleComponent.h"
#include "EidolonFighter.h"
#include "EidolonGameMode.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/Font.h"
#include "Engine/World.h"

void AEidolonHUD::Centred(const FString& Text, float X, float Y, const FLinearColor& Colour, float Scale)
{
	UFont* Font = GEngine->GetMediumFont();
	float W = 0.f, H = 0.f;
	GetTextSize(Text, W, H, Font, Scale);
	DrawText(Text, FLinearColor(0.f, 0.f, 0.f, Colour.A), X - W / 2.f + 1.5f, Y - H / 2.f + 1.5f, Font, Scale);
	DrawText(Text, Colour, X - W / 2.f, Y - H / 2.f, Font, Scale);
}

void AEidolonHUD::Bar(float X, float Y, float W, float H, float Fill, const FLinearColor& Colour, const FString& Label)
{
	DrawRect(FLinearColor(0.f, 0.f, 0.f, 0.7f), X - 2.f, Y - 2.f, W + 4.f, H + 4.f);
	DrawRect(Colour, X, Y, W * FMath::Clamp(Fill, 0.f, 1.f), H);
	Centred(Label, X + W / 2.f, Y + H / 2.f, FLinearColor::White);
}

void AEidolonHUD::Wound(float Strength)
{
	const int32 Bands = 16;
	const float W = Canvas->ClipX, H = Canvas->ClipY, Thick = H * 0.011f;
	for (int32 i = 0; i < Bands; ++i)
	{
		const FLinearColor Red(0.45f, 0.f, 0.f, Strength * 0.6f * FMath::Square(1.f - float(i) / Bands));
		const float In = i * Thick;
		DrawRect(Red, In, In, W - 2.f * In, Thick);
		DrawRect(Red, In, H - In - Thick, W - 2.f * In, Thick);
		DrawRect(Red, In, In + Thick, Thick, H - 2.f * (In + Thick));
		DrawRect(Red, W - In - Thick, In + Thick, Thick, H - 2.f * (In + Thick));
	}
}

void AEidolonHUD::DrawHUD()
{
	Super::DrawHUD();
	const AEidolonGameMode* Game = GetWorld()->GetAuthGameMode<AEidolonGameMode>();
	if (!Game || !Canvas || Game->Battle.Units.size() < 3 || !Game->BodyOf(Game->FriendIndex())) return;
	const Eidolon::Fighter &Me = Game->Battle.Units[0], &Friend = Game->Battle.Units[Game->FriendIndex()];
	const float W = Canvas->ClipX, H = Canvas->ClipY, Mid = W / 2.f;

	// A pulse for each blow taken, and a steady throb when near death.
	const float Health = Me.Health / Me.Stats.Health;
	if (Health < LastHealth - 0.005f) Hurt = FMath::Min(1.f, Hurt + (LastHealth - Health) * 5.f);
	LastHealth = Health;
	Hurt = FMath::Max(0.f, Hurt - GetWorld()->GetDeltaSeconds() * 1.8f);
	const float Low = Me.bAlive && Health < 0.35f ? (0.35f - Health) / 0.35f * (0.75f + 0.25f * FMath::Sin(GetWorld()->GetTimeSeconds() * 5.f)) + 0.15f : 0.f;
	if (FMath::Max(Hurt, Low) > 0.01f) Wound(FMath::Min(1.f, FMath::Max(Hurt, Low)));

	Bar(Mid - 200.f, H - 150.f, 400.f, 18.f, Me.Health / Me.Stats.Health, FLinearColor(0.1f, 0.5f, 0.12f), FString::Printf(TEXT("%d / %d"), FMath::RoundToInt(Me.Health), FMath::RoundToInt(Me.Stats.Health)));
	Bar(Mid - 200.f, H - 126.f, 400.f, 14.f, Me.Rage / 100.f, FLinearColor(0.6f, 0.06f, 0.05f), FString::Printf(TEXT("%d rage"), FMath::RoundToInt(Me.Rage)));
	// The paladin, with a gold edge while his shield is up.
	if (Friend.ShieldT > 0.f) DrawRect(FLinearColor(1.f, 0.8f, 0.25f, 0.9f), 35.f, 35.f, 250.f, 30.f);
	Bar(40.f, 40.f, 240.f, 20.f, Friend.Health / Friend.Stats.Health, FLinearColor(0.62f, 0.32f, 0.42f), Friend.bAlive ? FString::Printf(TEXT("Paladin  %d%%"), FMath::CeilToInt(Friend.Health / Friend.Stats.Health * 100.f)) : FString(TEXT("Paladin  fallen")));
	if (const AEidolonFighter* Body = Friend.bAlive ? Game->BodyOf(Game->FriendIndex()) : nullptr)
	{
		const FVector Name = Project(Body->GetActorLocation() + FVector(0.f, 0.f, 135.f));
		if (Name.Z > 0.f) Centred(TEXT("Paladin"), Name.X, Name.Y, FLinearColor(0.55f, 0.9f, 0.55f));
	}
	const AEidolonFighter* Myself = Game->BodyOf(0);
	for (const AEidolonCompanion* One : Game->GetCompanions())
	{
		if (!One || !One->HasModel() || !Myself || FVector::Dist2D(One->GetActorLocation(), Myself->GetActorLocation()) > 2500.f) continue;
		const FVector Name = Project(One->GetActorLocation() + FVector(0.f, 0.f, 135.f));
		if (Name.Z > 0.f) Centred(One->GetWho(), Name.X, Name.Y, FLinearColor(0.55f, 0.9f, 0.55f));
	}
	const int32 Count = static_cast<int32>(Eidolon::EAbility::BarCount);
	for (int32 i = 0; i < Count; ++i)
	{
		const Eidolon::AbilityDef& A = Eidolon::GetAbility(static_cast<Eidolon::EAbility>(i));
		const bool bReady = Game->IsUsable(i), bTempting = Game->IsTempting(i);
		const float Left = Me.Cooldown[i], Pop = FMath::Max(0.f, 1.f - Game->PressAge[i] / 0.14f), Flash = FMath::Max(0.f, 1.f - Game->ReadyAge[i] / 0.45f);
		const float Step = 116.f, Grow = Flash * 8.f - Pop * 7.f, X = Mid + (i - Count / 2.f) * Step - Grow / 2.f, Y = H - 98.f - Grow / 2.f, Wide = 110.f + Grow, High = 56.f + Grow;
		// A steady glow for a move worth making, and a flash when something comes back.
		if (bTempting) DrawRect(FLinearColor(1.f, 0.55f, 0.08f, 0.55f + 0.35f * FMath::Sin(GetWorld()->GetTimeSeconds() * 9.f)), X - 4.f, Y - 4.f, Wide + 8.f, High + 8.f);
		else if (Flash > 0.f || Me.Queued == static_cast<Eidolon::EAbility>(i)) DrawRect(FLinearColor(1.f, 0.9f, 0.6f, FMath::Max(Flash, 0.6f)), X - 3.f, Y - 3.f, Wide + 6.f, High + 6.f);
		DrawRect(bReady ? FLinearColor(0.2f, 0.08f, 0.03f, 0.95f) : FLinearColor(0.035f, 0.035f, 0.035f, 0.95f), X, Y, Wide, High);
		if (Left > 0.f) DrawRect(FLinearColor(0.16f, 0.09f, 0.04f, 0.95f), X, Y + High * Left / A.Cooldown, Wide, High * (1.f - Left / A.Cooldown)); // fills from the bottom as it returns
		if (Flash > 0.f) DrawRect(FLinearColor(1.f, 0.9f, 0.6f, Flash * 0.7f), X, Y, Wide, High);
		const FLinearColor Ink = bReady ? FLinearColor(1.f, 0.85f, 0.55f) : FLinearColor(0.5f, 0.5f, 0.5f);
		Centred(FString::Printf(TEXT("%d"), i + 1), X + Wide / 2.f, Y + 14.f, Ink);
		Centred(Left > 0.f ? FString::Printf(TEXT("%.1f"), Left) : FString(ANSI_TO_TCHAR(A.Name)), X + Wide / 2.f, Y + 38.f, Ink, Left > 0.f ? 1.3f : 1.f);
	}

	// The enemy he has picked, or else any that is after him or the paladin.
	int32 Shown = Me.Target;
	for (int32 i = 1; i < Game->FriendIndex(); ++i)
	{
		const Eidolon::Fighter& One = Game->Battle.Units[i];
		if (!One.bAlive || !One.bEngaged) continue;
		if (Shown <= 0) Shown = i;
		// A small bar over the head of everyone in the fight, with the wind-up of a big attack under it.
		const AEidolonFighter* Body = Game->BodyOf(i);
		const FVector Over = Project(Body->GetActorLocation() + FVector(0.f, 0.f, Body->GetCapsuleComponent()->GetScaledCapsuleHalfHeight() + 15.f));
		if (Over.Z <= 0.f) continue;
		DrawRect(FLinearColor(0.f, 0.f, 0.f, 0.7f), Over.X - 42.f, Over.Y - 14.f, 84.f, 9.f);
		DrawRect(FLinearColor(0.7f, 0.07f, 0.05f), Over.X - 41.f, Over.Y - 13.f, 82.f * One.Health / One.Stats.Health, 7.f);
		if (One.Cast) DrawRect(FLinearColor(1.f, 0.65f, 0.1f), Over.X - 41.f, Over.Y - 4.f, 82.f * FMath::Min(1.f, One.CastT / One.Cast->Cast), 4.f);
	}
	if (Shown > 0 && Game->BodyOf(Shown))
	{
		const Eidolon::Fighter& Foe = Game->Battle.Units[Shown];
		Bar(Mid - 220.f, 40.f, 440.f, 22.f, Foe.Health / Foe.Stats.Health, FLinearColor(0.55f, 0.05f, 0.04f), FString::Printf(TEXT("%s  %d%%"), *Game->BodyOf(Shown)->Title, FMath::CeilToInt(Foe.Health / Foe.Stats.Health * 100.f)));
		if (Foe.Cast) Bar(Mid - 160.f, 70.f, 320.f, 16.f, Foe.CastT / Foe.Cast->Cast, FLinearColor(0.6f, 0.4f, 0.08f), ANSI_TO_TCHAR(Foe.Cast->Name));
	}
	if (const AEidolonFighter* Body = Me.Target > 0 && Game->Battle.Units[Me.Target].bAlive ? Game->BodyOf(Me.Target) : nullptr)
	{
		// Brackets round the targeted enemy, and an arrow over its head.
		const float Rise = Body->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
		const FVector Middle = Body->GetActorLocation(), Top = Project(Middle + FVector(0.f, 0.f, Rise + 15.f)), Foot = Project(Middle - FVector(0.f, 0.f, Rise));
		if (Top.Z > 0.f && Foot.Z > 0.f)
		{
			const FLinearColor Mark(1.f, 0.16f, 0.08f, 0.95f);
			const float Tall = Foot.Y - Top.Y, Half = Tall * 0.32f, Long = FMath::Max(8.f, Tall * 0.13f), Thick = 3.f, X = (Top.X + Foot.X) / 2.f;
			for (int32 i = 0; i < 4; ++i)
			{
				const bool bRight = (i & 1) != 0, bLow = (i & 2) != 0;
				const float CX = X + (bRight ? Half : -Half), CY = bLow ? Foot.Y : Top.Y;
				DrawRect(Mark, bRight ? CX - Long : CX, bLow ? CY - Thick : CY, Long, Thick);
				DrawRect(Mark, bRight ? CX - Thick : CX, bLow ? CY - Long : CY, Thick, Long);
			}
			const float Bounce = 4.f * FMath::Sin(GetWorld()->GetTimeSeconds() * 5.f);
			for (int32 i = 0; i < 7; ++i) DrawRect(Mark, X - (14.f - i * 2.f), Top.Y - 34.f + Bounce + i * 2.f, 28.f - i * 4.f, 2.f);
		}
	}
	for (const FEidolonFloater& F : Game->Floaters)
	{
		// Numbers land big and settle, then drift away.
		const float Settle = 1.f + 0.9f * FMath::Square(FMath::Max(0.f, 1.f - F.Age / 0.16f));
		const FVector At = Project(F.Where + FVector(0.f, 0.f, FMath::Max(0.f, F.Age - 0.12f) * 100.f));
		if (At.Z > 0.f) Centred(F.Text, At.X, At.Y, FLinearColor(F.Colour.R, F.Colour.G, F.Colour.B, 1.f - FMath::Square(F.Age / 1.1f)), F.Size * Settle);
	}
	if (Game->NoticeLeft > 0.f) Centred(Game->Notice, Mid, H * 0.3f, Game->IsTravelNotice() ? FLinearColor(1.f, 0.86f, 0.55f) : FLinearColor(1.f, 0.4f, 0.3f), 1.3f);
	if (!Me.bAlive || Game->IsWardenDead()) Centred(Game->IsWardenDead() ? TEXT("The warden falls. Press R to fight again.") : TEXT("You have died. Press R to try again."), Mid, H * 0.4f, FLinearColor(1.f, 0.85f, 0.5f), 2.f);
	DrawText(FString(TEXT("Built ")) + ANSI_TO_TCHAR(__DATE__ " " __TIME__), FLinearColor(0.6f, 0.6f, 0.6f), 40.f, 72.f, GEngine->GetSmallFont()); // tells an old build from a new one
	Centred(TEXT("WASD move   Tab or click to target   Hold right mouse to turn camera   Wheel zoom   Space jump   1-6 abilities   T next room   G ray tracing   R fight again"), Mid, H - 18.f, FLinearColor(0.75f, 0.75f, 0.75f));
}
