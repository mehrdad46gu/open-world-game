#include "Animation/QuietAtlasAnimInstance.h"

#include "Engine/World.h"

#include "Environment/FootstepSurfaceComponent.h"
#include "Environment/QuietAtlasWindSubsystem.h"

#include "GameFramework/CharacterMovementComponent.h"
#include "Player/QuietAtlasCharacter.h"

void UQuietAtlasAnimInstance::NativeInitializeAnimation()
{
    Super::NativeInitializeAnimation();

    RefreshCharacterReference();
    ResetAnimationData();
}

void UQuietAtlasAnimInstance::NativeUpdateAnimation(const float DeltaSeconds)
{
    Super::NativeUpdateAnimation(DeltaSeconds);

    RefreshCharacterReference();

    if (!IsValid(CachedCharacter))
    {
        ResetAnimationData();
        return;
    }

    const FVector Velocity = CachedCharacter->GetVelocity();
    const FVector PlanarVelocity(Velocity.X, Velocity.Y, 0.0f);

    GroundSpeed = PlanarVelocity.Size();
    VerticalSpeed = Velocity.Z;
    StaminaFraction = FMath::Clamp(CachedCharacter->GetStaminaFraction(), 0.0f, 1.0f);
    bIsSprinting = CachedCharacter->IsSprinting();

    if (const UFootstepSurfaceComponent* GroundResponse = CachedCharacter->GetFootstepSurfaceComponent())
    {
        GaitStrideMultiplier = GroundResponse->GetStrideLengthMultiplier();
        SurfaceMovementMultiplier = GroundResponse->GetMovementSpeedMultiplier();
        FootingStability = GroundResponse->GetFootingStability();
        MudAccumulation = GroundResponse->GetMudAccumulation();
        MudWetness = GroundResponse->GetMudWetness();

        // Shorter steps should not keep the same cadence. The ratio lowers
        // animation playback rate without creating a sudden state transition.
        GaitPlayRateMultiplier = FMath::Clamp(
            SurfaceMovementMultiplier / FMath::Max(GaitStrideMultiplier, 0.15f),
            0.55f,
            1.15f);
    }
    else
    {
        GaitStrideMultiplier = 1.0f;
        GaitPlayRateMultiplier = 1.0f;
        SurfaceMovementMultiplier = 1.0f;
        FootingStability = 1.0f;
        MudAccumulation = 0.0f;
        MudWetness = 0.0f;
    }

    if (const UWorld* World = CachedCharacter->GetWorld())
    {
        if (const UQuietAtlasWindSubsystem* Wind = World->GetSubsystem<UQuietAtlasWindSubsystem>())
        {
            const FVector TargetDirection = CachedCharacter->GetActorTransform().InverseTransformVectorNoScale(
                Wind->GetWindDirection()).GetSafeNormal();
            WindDirectionLocal = FMath::VInterpTo(
                WindDirectionLocal,
                TargetDirection,
                DeltaSeconds,
                3.2f).GetSafeNormal();
            WindStrength = FMath::FInterpTo(
                WindStrength,
                Wind->GetWindStrength(),
                DeltaSeconds,
                2.4f);
            WindGustStrength = FMath::FInterpTo(
                WindGustStrength,
                Wind->GetWindGustStrength(),
                DeltaSeconds,
                4.0f);
        }
        else
        {
            WindDirectionLocal = FVector::ZeroVector;
            WindStrength = 0.0f;
            WindGustStrength = 0.0f;
        }
    }

    const UCharacterMovementComponent* Movement = CachedCharacter->GetCharacterMovement();
    if (IsValid(Movement))
    {
        const FVector CurrentAcceleration = Movement->GetCurrentAcceleration();
        const FVector PlanarAcceleration(CurrentAcceleration.X, CurrentAcceleration.Y, 0.0f);

        AccelerationAmount = PlanarAcceleration.Size();
        bHasMovementInput = AccelerationAmount > 3.0f;
        bIsFalling = Movement->IsFalling();
        bIsOnGround = Movement->IsMovingOnGround();
        bIsCrouched = Movement->IsCrouching();

        bIsAscending = bIsFalling && VerticalSpeed > 8.0f;
        bIsDescending = bIsFalling && VerticalSpeed < -8.0f;
        bShouldMove = GroundSpeed > 3.0f && !bIsFalling;
    }
    else
    {
        AccelerationAmount = 0.0f;
        bHasMovementInput = false;
        bIsFalling = false;
        bIsOnGround = true;
        bIsCrouched = false;
        bIsAscending = false;
        bIsDescending = false;
        bShouldMove = false;
    }

    if (GroundSpeed > 3.0f)
    {
        const FVector LocalVelocity = CachedCharacter->GetActorRotation().UnrotateVector(PlanarVelocity);
        Direction = FMath::RadiansToDegrees(FMath::Atan2(LocalVelocity.Y, LocalVelocity.X));
    }
    else
    {
        Direction = 0.0f;
    }

    const FRotator AimDelta = (
        CachedCharacter->GetBaseAimRotation() - CachedCharacter->GetActorRotation()
    ).GetNormalized();
    AimYaw = AimDelta.Yaw;
    AimPitch = AimDelta.Pitch;

    if (IsValid(CachedConditionComponent))
    {
        LeftHandFunctionalValue = FMath::Clamp(
            CachedConditionComponent->GetFunctionalValue(ECharacterBodyRegion::LeftHand),
            0.0f,
            1.0f);
        RightHandFunctionalValue = FMath::Clamp(
            CachedConditionComponent->GetFunctionalValue(ECharacterBodyRegion::RightHand),
            0.0f,
            1.0f);

        LeftHandCondition = CachedConditionComponent->GetConditionLevel(ECharacterBodyRegion::LeftHand);
        RightHandCondition = CachedConditionComponent->GetConditionLevel(ECharacterBodyRegion::RightHand);
        bCanUseLeftHand = CachedConditionComponent->CanUseHand(ECharacterBodyRegion::LeftHand);
        bCanUseRightHand = CachedConditionComponent->CanUseHand(ECharacterBodyRegion::RightHand);
        bCanUseBothHands = bCanUseLeftHand && bCanUseRightHand;
    }
    else
    {
        LeftHandFunctionalValue = 1.0f;
        RightHandFunctionalValue = 1.0f;
        LeftHandCondition = ECharacterConditionLevel::Normal;
        RightHandCondition = ECharacterConditionLevel::Normal;
        bCanUseLeftHand = true;
        bCanUseRightHand = true;
        bCanUseBothHands = true;
    }
}

void UQuietAtlasAnimInstance::RefreshCharacterReference()
{
    AQuietAtlasCharacter* CurrentCharacter = Cast<AQuietAtlasCharacter>(TryGetPawnOwner());

    if (CachedCharacter == CurrentCharacter && IsValid(CachedConditionComponent))
    {
        return;
    }

    CachedCharacter = CurrentCharacter;
    CachedConditionComponent = IsValid(CachedCharacter)
        ? CachedCharacter->FindComponentByClass<UCharacterConditionComponent>()
        : nullptr;
}

void UQuietAtlasAnimInstance::ResetAnimationData()
{
    GroundSpeed = 0.0f;
    VerticalSpeed = 0.0f;
    Direction = 0.0f;
    AccelerationAmount = 0.0f;
    AimYaw = 0.0f;
    AimPitch = 0.0f;
    StaminaFraction = 1.0f;
    GaitStrideMultiplier = 1.0f;
    GaitPlayRateMultiplier = 1.0f;
    SurfaceMovementMultiplier = 1.0f;
    FootingStability = 1.0f;
    MudAccumulation = 0.0f;
    MudWetness = 0.0f;
    WindStrength = 0.0f;
    WindGustStrength = 0.0f;
    WindDirectionLocal = FVector::ZeroVector;

    bShouldMove = false;
    bHasMovementInput = false;
    bIsFalling = false;
    bIsAscending = false;
    bIsDescending = false;
    bIsCrouched = false;
    bIsSprinting = false;
    bIsOnGround = true;

    LeftHandFunctionalValue = 1.0f;
    RightHandFunctionalValue = 1.0f;
    LeftHandCondition = ECharacterConditionLevel::Normal;
    RightHandCondition = ECharacterConditionLevel::Normal;
    bCanUseLeftHand = true;
    bCanUseRightHand = true;
    bCanUseBothHands = true;
}
