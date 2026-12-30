#include "Environment/QuietAtlasWindSubsystem.h"

void UQuietAtlasWindSubsystem::SetWind(const FVector& WorldDirection, const float Strength)
{
    WindStrength = FMath::Clamp(Strength, 0.0f, 1.0f);
    WindDirection = WindStrength > KINDA_SMALL_NUMBER
        ? WorldDirection.GetSafeNormal()
        : FVector::ZeroVector;

    if (WindDirection.IsNearlyZero())
    {
        WindStrength = 0.0f;
    }
}
