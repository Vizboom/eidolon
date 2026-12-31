#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "EidolonHUD.generated.h"

UCLASS()
class AEidolonHUD : public AHUD
{
	GENERATED_BODY()

public:
	virtual void DrawHUD() override;

private:
	void Bar(float X, float Y, float W, float H, float Fill, const FLinearColor& Colour, const FString& Label);
	/** Redden the edges of the screen, by Strength from 0 to 1. */
	void Wound(float Strength);
	float LastHealth = 0.f, Hurt = 0.f;
	void Centred(const FString& Text, float X, float Y, const FLinearColor& Colour, float Scale = 1.f);
};
