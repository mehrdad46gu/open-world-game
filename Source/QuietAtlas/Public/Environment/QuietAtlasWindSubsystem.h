#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "QuietAtlasWindSubsystem.generated.h"

/**
 * Ambient, smoothly varying world wind source consumed by character animation.
 * Weather regions may override it, then return control to the ambient field.
 */
UCLASS(BlueprintType)
class QUIETATLAS_API UQuietAtlasWindSubsystem final : public UTickableWorldSubsystem
{
    GENERATED_BODY()

public:
    virtual void Tick(float DeltaTime) override;
    virtual TStatId GetStatId() const override;
    virtual bool IsTickable() const override;

    /** Set a manual weather target; changes are smoothed over time. */
    UFUNCTION(BlueprintCallable, Category = "Environment|Wind")
    void SetWind(const FVector& WorldDirection, float Strength);

    /** Return control to the world subsystem's ambient wind and gusts. */
    UFUNCTION(BlueprintCallable, Category = "Environment|Wind")
    void ClearWindOverride();

    UFUNCTION(BlueprintPure, Category = "Environment|Wind")
    FVector GetWindDirection() const { return WindDirection; }

    UFUNCTION(BlueprintPure, Category = "Environment|Wind")
    float GetWindStrength() const { return WindStrength; }

    /** Short-lived gust envelope, separate from the slower background wind. */
    UFUNCTION(BlueprintPure, Category = "Environment|Wind")
    float GetWindGustStrength() const { return WindGustStrength; }

    UFUNCTION(BlueprintPure, Category = "Environment|Wind")
    bool IsWindOverridden() const { return bManualOverride; }

private:
    UPROPERTY(Transient, BlueprintReadOnly, Category = "Environment|Wind", meta = (AllowPrivateAccess = "true"))
    FVector WindDirection = FVector(1.0f, 0.0f, 0.0f);

    UPROPERTY(Transient, BlueprintReadOnly, Category = "Environment|Wind", meta = (AllowPrivateAccess = "true"))
    float WindStrength = 0.12f;

    UPROPERTY(Transient, BlueprintReadOnly, Category = "Environment|Wind", meta = (AllowPrivateAccess = "true"))
    float WindGustStrength = 0.0f;

    FVector TargetWindDirection = FVector(1.0f, 0.0f, 0.0f);
    float TargetWindStrength = 0.12f;
    float TargetWindGustStrength = 0.0f;
    float ElapsedTime = 0.0f;
    bool bManualOverride = false;
};
