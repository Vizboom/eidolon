#include "EidolonHUD.h"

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

void AEidolonHUD::DrawHUD()
{
	Super::DrawHUD();
	const AEidolonGameMode* Game = GetWorld()->GetAuthGameMode<AEidolonGameMode>();
	if (!Game || !Canvas || Game->Battle.Units.size() < 2) return;
	const Eidolon::Fighter &Me = Game->Battle.Units[0], &Foe = Game->Battle.Units[1];
	const float W = Canvas->ClipX, H = Canvas->ClipY, Mid = W / 2.f;

	Bar(Mid - 200.f, H - 150.f, 400.f, 18.f, Me.Health / Me.Stats.Health, FLinearColor(0.1f, 0.5f, 0.12f), FString::Printf(TEXT("%d / %d"), FMath::RoundToInt(Me.Health), FMath::RoundToInt(Me.Stats.Health)));
	Bar(Mid - 200.f, H - 126.f, 400.f, 14.f, Me.Rage / 100.f, FLinearColor(0.6f, 0.06f, 0.05f), FString::Printf(TEXT("%d rage"), FMath::RoundToInt(Me.Rage)));
	const int32 Count = static_cast<int32>(Eidolon::EAbility::Count);
	for (int32 i = 0; i < Count; ++i)
	{
		const Eidolon::AbilityDef& A = Eidolon::GetAbility(static_cast<Eidolon::EAbility>(i));
		const float Size = 110.f, X = Mid + (i - Count / 2.f) * (Size + 6.f), Y = H - 98.f, Left = FMath::Max(Me.Cooldown[i], A.bOffGlobal ? 0.f : Me.Gcd);
		const bool bWounded = A.Below <= 0.f || (Foe.bAlive && Foe.Health / Foe.Stats.Health <= A.Below);
		const bool bReady = Left <= 0.f && Me.Rage >= A.Cost && bWounded;
		DrawRect(bReady ? FLinearColor(0.16f, 0.07f, 0.03f, 0.9f) : FLinearColor(0.03f, 0.03f, 0.03f, 0.85f), X, Y, Size, 56.f);
		const FLinearColor Ink = bReady ? FLinearColor(1.f, 0.85f, 0.55f) : FLinearColor(0.5f, 0.5f, 0.5f);
		Centred(FString::Printf(TEXT("%d"), i + 1), X + Size / 2.f, Y + 14.f, Ink);
		Centred(Left > 0.f && Me.Cooldown[i] > 0.f ? FString::Printf(TEXT("%.1f"), Me.Cooldown[i]) : FString(ANSI_TO_TCHAR(A.Name)), X + Size / 2.f, Y + 38.f, Ink);
	}

	if (Foe.bEngaged || Me.Target == 1 || !Foe.bAlive)
	{
		Bar(Mid - 220.f, 40.f, 440.f, 22.f, Foe.Health / Foe.Stats.Health, FLinearColor(0.55f, 0.05f, 0.04f), FString::Printf(TEXT("Undercroft Warden  %d%%"), FMath::CeilToInt(Foe.Health / Foe.Stats.Health * 100.f)));
		if (Foe.Cast) Bar(Mid - 160.f, 70.f, 320.f, 16.f, Foe.CastT / Foe.Cast->Cast, FLinearColor(0.6f, 0.4f, 0.08f), ANSI_TO_TCHAR(Foe.Cast->Name));
	}
	for (const FEidolonFloater& F : Game->Floaters)
	{
		const FVector At = Project(F.Where + FVector(0.f, 0.f, F.Age * 90.f));
		if (At.Z > 0.f) Centred(F.Text, At.X, At.Y, FLinearColor(F.Colour.R, F.Colour.G, F.Colour.B, 1.f - FMath::Square(F.Age / 1.1f)), 1.5f);
	}
	if (Game->NoticeLeft > 0.f) Centred(Game->Notice, Mid, H * 0.3f, FLinearColor(1.f, 0.4f, 0.3f), 1.3f);
	if (!Me.bAlive || !Foe.bAlive) Centred(Me.bAlive ? TEXT("The warden falls. Press R to fight again.") : TEXT("You have died. Press R to try again."), Mid, H * 0.4f, FLinearColor(1.f, 0.85f, 0.5f), 2.f);
	Centred(TEXT("WASD move   Hold right mouse to turn camera   Wheel zoom   Space jump   1-6 abilities   R restart"), Mid, H - 18.f, FLinearColor(0.75f, 0.75f, 0.75f));
}
