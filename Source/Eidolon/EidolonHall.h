#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "EidolonHall.generated.h"

class UMaterialInterface;
class UStaticMesh;
class UStaticMeshComponent;

/** One stand-in room: a pillared hall with a carpet and torches. */
UCLASS()
class AEidolonHall : public AActor
{
	GENERATED_BODY()

public:
	AEidolonHall();

protected:
	virtual void BeginPlay() override;

private:
	void Block(UStaticMesh* Kind, const FVector& Centre, const FVector& Size, uint32 Colour, bool bSolid = true);
	UPROPERTY() UMaterialInterface* Paint;
	UPROPERTY() TArray<UStaticMeshComponent*> Blocks;
	TArray<FLinearColor> Colours;
};
