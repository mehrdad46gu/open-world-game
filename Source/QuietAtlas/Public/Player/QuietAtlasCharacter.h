#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "QuietAtlasCharacter.generated.h"

class USpringArmComponent;
class UCameraComponent;
class UStaticMeshComponent;
class UCharacterConditionComponent;
class UPhysicsHandleComponent;
class UPlayerInteractionComponent;
class UPlayerSaveComponent;
class UFieldJournalComponent;
class UFootstepSurfaceComponent;

UCLASS()
class QUIETATLAS_API AQuietAtlasCharacter : public ACharacter
{
    GENERATED_BODY()

public:
    AQuietAtlasCharacter();

    UFUNCTION(BlueprintPure, Category = "Character|Movement")
    float GetStaminaFraction() const;

    UFUNCTION(BlueprintPure, Category = "Character|Ground Response")
    UFootstepSurfaceComponent* GetFootstepSurfaceComponent() const { return FootstepSurfaceComponent; }

    void SetSurfaceMovementMultiplier(float NewMultiplier, float NewFootingStability);

    UFUNCTION(BlueprintPure, Category = "Character|Movement")
    bool IsSprinting() const { return bIsSprinting; }

    UFUNCTION(BlueprintPure, Category = "Character|Movement")
    bool IsCrouchingForGameplay() const;

protected:
    virtual void Tick(float DeltaSeconds) override;
    virtual void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) override;

    void MoveForward(float Value);
    void MoveRight(float Value);
    void Turn(float Value);
    void LookUp(float Value);
    void StartSprinting();
    void StopSprinting();
    void ToggleCrouch();

private:
    UPROPERTY(VisibleAnywhere, Category = "Camera")
    TObjectPtr<USpringArmComponent> CameraBoom;

    UPROPERTY(VisibleAnywhere, Category = "Camera")
    TObjectPtr<UCameraComponent> FollowCamera;

    /** Temporary primitive mannequin. Replace with the final skeletal mesh and AnimBP later. */
    UPROPERTY(VisibleAnywhere, Category = "Character|Prototype Visual")
    TObjectPtr<UStaticMeshComponent> ProxyTorso;

    UPROPERTY(VisibleAnywhere, Category = "Character|Prototype Visual")
    TObjectPtr<UStaticMeshComponent> ProxyPelvis;

    UPROPERTY(VisibleAnywhere, Category = "Character|Prototype Visual")
    TObjectPtr<UStaticMeshComponent> ProxyHead;

    UPROPERTY(VisibleAnywhere, Category = "Character|Prototype Visual")
    TObjectPtr<UStaticMeshComponent> ProxyNeck;

    UPROPERTY(VisibleAnywhere, Category = "Character|Prototype Visual")
    TObjectPtr<UStaticMeshComponent> ProxyLeftArm;

    UPROPERTY(VisibleAnywhere, Category = "Character|Prototype Visual")
    TObjectPtr<UStaticMeshComponent> ProxyRightArm;

    UPROPERTY(VisibleAnywhere, Category = "Character|Prototype Visual")
    TObjectPtr<UStaticMeshComponent> ProxyLeftHand;

    UPROPERTY(VisibleAnywhere, Category = "Character|Prototype Visual")
    TObjectPtr<UStaticMeshComponent> ProxyRightHand;

    UPROPERTY(VisibleAnywhere, Category = "Character|Prototype Visual")
    TObjectPtr<UStaticMeshComponent> ProxyLeftLeg;

    UPROPERTY(VisibleAnywhere, Category = "Character|Prototype Visual")
    TObjectPtr<UStaticMeshComponent> ProxyRightLeg;

    UPROPERTY(VisibleAnywhere, Category = "Character|Prototype Visual")
    TObjectPtr<UStaticMeshComponent> ProxyLeftBoot;

    UPROPERTY(VisibleAnywhere, Category = "Character|Prototype Visual")
    TObjectPtr<UStaticMeshComponent> ProxyRightBoot;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Character|Condition", meta = (AllowPrivateAccess = "true"))
    TObjectPtr<UCharacterConditionComponent> CharacterCondition;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Character|Interaction", meta = (AllowPrivateAccess = "true"))
    TObjectPtr<UPhysicsHandleComponent> PhysicsHandle;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Character|Interaction", meta = (AllowPrivateAccess = "true"))
    TObjectPtr<UPlayerInteractionComponent> InteractionComponent;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Character|Save", meta = (AllowPrivateAccess = "true"))
    TObjectPtr<UPlayerSaveComponent> SaveComponent;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Character|Journal", meta = (AllowPrivateAccess = "true"))
    TObjectPtr<UFieldJournalComponent> JournalComponent;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Character|Ground Response", meta = (AllowPrivateAccess = "true"))
    TObjectPtr<UFootstepSurfaceComponent> FootstepSurfaceComponent;

    UPROPERTY(EditDefaultsOnly, Category = "Character|Movement", meta = (ClampMin = "150.0", ClampMax = "600.0"))
    float WalkSpeed = 360.0f;

    UPROPERTY(EditDefaultsOnly, Category = "Character|Movement", meta = (ClampMin = "250.0", ClampMax = "900.0"))
    float SprintSpeed = 640.0f;

    UPROPERTY(EditDefaultsOnly, Category = "Character|Movement", meta = (ClampMin = "80.0", ClampMax = "300.0"))
    float CrouchSpeed = 170.0f;

    UPROPERTY(EditDefaultsOnly, Category = "Character|Movement", meta = (ClampMin = "20.0", ClampMax = "80.0"))
    float CrouchedCapsuleHalfHeight = 55.0f;

    UPROPERTY(EditDefaultsOnly, Category = "Character|Stamina", meta = (ClampMin = "10.0", ClampMax = "200.0"))
    float MaximumStamina = 100.0f;

    UPROPERTY(EditDefaultsOnly, Category = "Character|Stamina", meta = (ClampMin = "1.0", ClampMax = "80.0"))
    float SprintStaminaCostPerSecond = 24.0f;

    UPROPERTY(EditDefaultsOnly, Category = "Character|Stamina", meta = (ClampMin = "1.0", ClampMax = "60.0"))
    float StaminaRecoveryPerSecond = 18.0f;

    UPROPERTY(EditDefaultsOnly, Category = "Character|Stamina", meta = (ClampMin = "0.0", ClampMax = "3.0"))
    float StaminaRecoveryDelay = 0.85f;

    UPROPERTY(EditDefaultsOnly, Category = "Camera", meta = (ClampMin = "70.0", ClampMax = "100.0"))
    float BaseCameraFOV = 82.0f;

    UPROPERTY(EditDefaultsOnly, Category = "Camera", meta = (ClampMin = "75.0", ClampMax = "110.0"))
    float SprintCameraFOV = 91.0f;

    UPROPERTY(EditDefaultsOnly, Category = "Camera", meta = (ClampMin = "1.0", ClampMax = "20.0"))
    float CameraFOVInterpSpeed = 8.0f;

    UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Character|Stamina", meta = (AllowPrivateAccess = "true"))
    float CurrentStamina = 100.0f;

    bool bSprintInputHeld = false;
    bool bSprintExhausted = false;
    bool bIsSprinting = false;
    float LastSprintStoppedAt = -1000.0f;
    float SurfaceMovementMultiplier = 1.0f;

    void SetSprintingState(bool bNewSprinting);
    void UpdateStamina(float DeltaSeconds);
};
