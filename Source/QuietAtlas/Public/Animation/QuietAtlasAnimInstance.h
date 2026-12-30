#pragma once

#include "CoreMinimal.h"
#include "Animation/AnimInstance.h"
#include "Character/CharacterConditionComponent.h"
#include "QuietAtlasAnimInstance.generated.h"

class AQuietAtlasCharacter;
class UCharacterConditionComponent;

/**
 * Native animation data provider for the player character.
 *
 * Create an Animation Blueprint with this class as its parent, then drive
 * locomotion, terrain adaptation, secondary hair motion and hand-pose graphs
 * from the exposed values. This class does not assume specific animation assets.
 */
UCLASS(Blueprintable, BlueprintType)
class QUIETATLAS_API UQuietAtlasAnimInstance : public UAnimInstance
{
    GENERATED_BODY()

public:
    virtual void NativeInitializeAnimation() override;
    virtual void NativeUpdateAnimation(float DeltaSeconds) override;

protected:
    UPROPERTY(Transient, BlueprintReadOnly, Category = "Animation|Movement", meta = (AllowPrivateAccess = "true"))
    float GroundSpeed = 0.0f;

    UPROPERTY(Transient, BlueprintReadOnly, Category = "Animation|Movement", meta = (AllowPrivateAccess = "true"))
    float VerticalSpeed = 0.0f;

    /** Local movement direction in degrees: -180 (left/back) to 180 (right/back). */
    UPROPERTY(Transient, BlueprintReadOnly, Category = "Animation|Movement", meta = (AllowPrivateAccess = "true"))
    float Direction = 0.0f;

    UPROPERTY(Transient, BlueprintReadOnly, Category = "Animation|Movement", meta = (AllowPrivateAccess = "true"))
    float AccelerationAmount = 0.0f;

    UPROPERTY(Transient, BlueprintReadOnly, Category = "Animation|Aim", meta = (AllowPrivateAccess = "true"))
    float AimYaw = 0.0f;

    UPROPERTY(Transient, BlueprintReadOnly, Category = "Animation|Aim", meta = (AllowPrivateAccess = "true"))
    float AimPitch = 0.0f;

    UPROPERTY(Transient, BlueprintReadOnly, Category = "Animation|Movement", meta = (AllowPrivateAccess = "true"))
    float StaminaFraction = 1.0f;

    /** Feed into Stride Warping; deep mud shortens the character's steps. */
    UPROPERTY(Transient, BlueprintReadOnly, Category = "Animation|Ground Response", meta = (AllowPrivateAccess = "true"))
    float GaitStrideMultiplier = 1.0f;

    /** Feed into locomotion sequence/player rate; mud reduces cadence smoothly. */
    UPROPERTY(Transient, BlueprintReadOnly, Category = "Animation|Ground Response", meta = (AllowPrivateAccess = "true"))
    float GaitPlayRateMultiplier = 1.0f;

    UPROPERTY(Transient, BlueprintReadOnly, Category = "Animation|Ground Response", meta = (AllowPrivateAccess = "true"))
    float SurfaceMovementMultiplier = 1.0f;

    UPROPERTY(Transient, BlueprintReadOnly, Category = "Animation|Ground Response", meta = (AllowPrivateAccess = "true"))
    float FootingStability = 1.0f;

    UPROPERTY(Transient, BlueprintReadOnly, Category = "Animation|Ground Response", meta = (AllowPrivateAccess = "true"))
    float MudAccumulation = 0.0f;

    UPROPERTY(Transient, BlueprintReadOnly, Category = "Animation|Ground Response", meta = (AllowPrivateAccess = "true"))
    float MudWetness = 0.0f;

    UPROPERTY(Transient, BlueprintReadOnly, Category = "Animation|Environment", meta = (AllowPrivateAccess = "true"))
    float WindStrength = 0.0f;

    /** Short gust envelope; combine with WindStrength for secondary-bone spring force. */
    UPROPERTY(Transient, BlueprintReadOnly, Category = "Animation|Environment", meta = (AllowPrivateAccess = "true"))
    float WindGustStrength = 0.0f;

    /** World wind transformed into character-local space. */
    UPROPERTY(Transient, BlueprintReadOnly, Category = "Animation|Environment", meta = (AllowPrivateAccess = "true"))
    FVector WindDirectionLocal = FVector::ZeroVector;

    UPROPERTY(Transient, BlueprintReadOnly, Category = "Animation|Movement", meta = (AllowPrivateAccess = "true"))
    bool bShouldMove = false;

    UPROPERTY(Transient, BlueprintReadOnly, Category = "Animation|Movement", meta = (AllowPrivateAccess = "true"))
    bool bHasMovementInput = false;

    UPROPERTY(Transient, BlueprintReadOnly, Category = "Animation|Movement", meta = (AllowPrivateAccess = "true"))
    bool bIsFalling = false;

    UPROPERTY(Transient, BlueprintReadOnly, Category = "Animation|Movement", meta = (AllowPrivateAccess = "true"))
    bool bIsAscending = false;

    UPROPERTY(Transient, BlueprintReadOnly, Category = "Animation|Movement", meta = (AllowPrivateAccess = "true"))
    bool bIsDescending = false;

    UPROPERTY(Transient, BlueprintReadOnly, Category = "Animation|Movement", meta = (AllowPrivateAccess = "true"))
    bool bIsCrouched = false;

    UPROPERTY(Transient, BlueprintReadOnly, Category = "Animation|Movement", meta = (AllowPrivateAccess = "true"))
    bool bIsSprinting = false;

    UPROPERTY(Transient, BlueprintReadOnly, Category = "Animation|Movement", meta = (AllowPrivateAccess = "true"))
    bool bIsOnGround = true;

    UPROPERTY(Transient, BlueprintReadOnly, Category = "Animation|Condition", meta = (AllowPrivateAccess = "true"))
    float LeftHandFunctionalValue = 1.0f;

    UPROPERTY(Transient, BlueprintReadOnly, Category = "Animation|Condition", meta = (AllowPrivateAccess = "true"))
    float RightHandFunctionalValue = 1.0f;

    UPROPERTY(Transient, BlueprintReadOnly, Category = "Animation|Condition", meta = (AllowPrivateAccess = "true"))
    ECharacterConditionLevel LeftHandCondition = ECharacterConditionLevel::Normal;

    UPROPERTY(Transient, BlueprintReadOnly, Category = "Animation|Condition", meta = (AllowPrivateAccess = "true"))
    ECharacterConditionLevel RightHandCondition = ECharacterConditionLevel::Normal;

    UPROPERTY(Transient, BlueprintReadOnly, Category = "Animation|Condition", meta = (AllowPrivateAccess = "true"))
    bool bCanUseLeftHand = true;

    UPROPERTY(Transient, BlueprintReadOnly, Category = "Animation|Condition", meta = (AllowPrivateAccess = "true"))
    bool bCanUseRightHand = true;

    UPROPERTY(Transient, BlueprintReadOnly, Category = "Animation|Condition", meta = (AllowPrivateAccess = "true"))
    bool bCanUseBothHands = true;

private:
    UPROPERTY(Transient)
    TObjectPtr<AQuietAtlasCharacter> CachedCharacter;

    UPROPERTY(Transient)
    TObjectPtr<UCharacterConditionComponent> CachedConditionComponent;

    void RefreshCharacterReference();
    void ResetAnimationData();
};
