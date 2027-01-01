#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "Core/EidolonUI.h"
#include "EidolonHUD.generated.h"

class AEidolonGameMode;
class APlayerController;
class UTexture2D;

/** Feeds Eidolon::Ui::Screen the mouse, the keys and the state of the fight, draws what it asks for, and does what the player asks. */
UCLASS()
class AEidolonHUD : public AHUD
{
	GENERATED_BODY()

public:
	virtual void DrawHUD() override;
	/** The player's keys and settings. */
	const Eidolon::Ui::Options& Choices() const { return Face.Chosen; }

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;

private:
	void Listen(APlayerController& Player, Eidolon::Ui::Input& In) const;
	void Look(AEidolonGameMode& Game, Eidolon::Ui::View& View);
	/** The belt of potions, and in the armory the station he stands by and how the practice goes. */
	void LookAtHome(AEidolonGameMode& Game, Eidolon::Ui::View& View);
	/** The money, the bag, what lies about and the way out. */
	void LookAtLoot(AEidolonGameMode& Game, Eidolon::Ui::View& View);
	void Obey(AEidolonGameMode& Game, APlayerController& Player, const Eidolon::Ui::Orders& Do);
	/** Put the graphics settings into force. Only what has changed is touched. */
	void Apply(AEidolonGameMode& Game, APlayerController& Player, bool bSayRays);
	void Keep();

	Eidolon::Ui::Screen Face;
	/** The picture everything is drawn from, UI/Atlas.png. */
	UPROPERTY() UTexture2D* Atlas;
	float LastHealth = 0.f, Hurt = 0.f, MouseX = -1.f, MouseY = -1.f;
	int32 Applied[11];
	/** How the console variables the options change stood before play, to be put back after. */
	TArray<FString> Before;
	bool bApplied = false, bUnsaved = false, bWasOpen = false, bPointerFree = false;
};
