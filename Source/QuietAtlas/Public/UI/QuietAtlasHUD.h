#pragma once
#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "QuietAtlasHUD.generated.h"

/** Lightweight native HUD used before the project has authored widget assets. */
UCLASS()
class QUIETATLAS_API AQuietAtlasHUD : public AHUD
{
    GENERATED_BODY()

protected:
    virtual void DrawHUD() override;
};
