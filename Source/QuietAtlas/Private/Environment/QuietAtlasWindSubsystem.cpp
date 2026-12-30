#include "Environment/QuietAtlasWindSubsystem.h"

#include "Engine/World.h"

void UQuietAtlasWindSubsystem::Tick(const float DeltaTime)
{
    if (DeltaTime <= 0.0f)
    {
        return;
    }

    ElapsedTime += DeltaTime;

    if (!bManualOverride)
    {
        // Layered low-frequency Perlin signals create slow weather drift and
        // irregular gusts rather than a repetitive sine-wave wind cycle.
        const float BroadVariation = FMath::PerlinNoise1D(ElapsedTime * 0.031f);
        const float GustNoise = FMath::Max(
            0.0f,
            FMath::PerlinNoise1D(ElapsedTime * 0.145f + 37.0f));
        const float GustContribution = FMath::Pow(GustNoise, 2.4f);

        TargetWindStrength = FMath::Clamp(
            0.19f
                + 0.13f * (BroadVariation + 1.0f) * 0.5f
                + 0.46f * GustContribution,
            0.06f,
            0.82f);
        TargetWindGustStrength = GustContribution;

        const float DirectionNoise = FMath::PerlinNoise1D(ElapsedTime * 0.019f + 83.0f);
        const float DirectionAngle = FMath::DegreesToRadians(28.0f + DirectionNoise * 48.0f);
        TargetWindDirection = FVector(
            FMath::Cos(DirectionAngle),
            FMath::Sin(DirectionAngle),
            0.0f).GetSafeNormal();
    }
    else
    {
        TargetWindGustStrength = 0.0f;
    }

    const float StrengthResponse = TargetWindStrength > WindStrength ? 0.72f : 0.24f;
    WindStrength = FMath::FInterpTo(
        WindStrength,
        TargetWindStrength,
        DeltaTime,
        StrengthResponse);

    const float GustResponse = TargetWindGustStrength > WindGustStrength ? 1.8f : 0.48f;
    WindGustStrength = FMath::FInterpTo(
        WindGustStrength,
        TargetWindGustStrength,
        DeltaTime,
        GustResponse);

    WindDirection = FMath::VInterpTo(
        WindDirection,
        TargetWindDirection,
        DeltaTime,
        0.82f).GetSafeNormal();
}

TStatId UQuietAtlasWindSubsystem::GetStatId() const
{
    RETURN_QUICK_DECLARE_CYCLE_STAT(UQuietAtlasWindSubsystem, STATGROUP_Tickables);
}

bool UQuietAtlasWindSubsystem::IsTickable() const
{
    return !IsTemplate() && GetWorld() != nullptr && !GetWorld()->IsPaused();
}

void UQuietAtlasWindSubsystem::SetWind(const FVector& WorldDirection, const float Strength)
{
    TargetWindStrength = FMath::Clamp(Strength, 0.0f, 1.0f);
    TargetWindDirection = TargetWindStrength > KINDA_SMALL_NUMBER
        ? WorldDirection.GetSafeNormal()
        : FVector::ZeroVector;

    if (TargetWindDirection.IsNearlyZero())
    {
        TargetWindStrength = 0.0f;
    }

    TargetWindGustStrength = 0.0f;
    bManualOverride = true;
}

void UQuietAtlasWindSubsystem::ClearWindOverride()
{
    bManualOverride = false;
}
