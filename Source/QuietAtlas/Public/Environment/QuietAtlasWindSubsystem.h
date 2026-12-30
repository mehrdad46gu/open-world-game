#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "QuietAtlasWindSubsystem.generated.h"

/** World-level wind source consumed by character animation. */
UCLASS(BlueprintType)
class QUIETATLAS_API UQuietAtlasWindSubsystem final : public UWorldSubsystem
{
    GENERATED_BODY()

public:
    /** Direction the wind travels in world space; strength is normalized to 0..1. */
    UFUNCTION(BlueprintCallable, Category = "Environment|Wind")
    void SetWind(const FVector& WorldDirection, float Strength);

    UFUNCTION(BlueprintPure, Category = "Environment|Wind")
    FVector GetWindDirection() const { return WindDirection; }

    UFUNCTION(BlueprintPure, Category = "Environment|Wind")
    float GetWindStrength() const { return WindStrength; }

private:
    UPROPERTY(Transient, BlueprintReadOnly, Category = "Environment|Wind", meta = (AllowPrivateAccess = "true"))
    FVector WindDirection = FVector::ZeroVector;

    UPROPERTY(Transient, BlueprintReadOnly, Category = "Environment|Wind", meta = (AllowPrivateAccess = "true"))
    float WindStrength = 0.0f;
};
