#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "QuietAtlasCharacter.generated.h"

class USpringArmComponent;
class UCameraComponent;
class UCharacterConditionComponent;
class UPhysicsHandleComponent;
class UPlayerInteractionComponent;
class UPlayerSaveComponent;
class UFieldJournalComponent;

UCLASS()
class QUIETATLAS_API AQuietAtlasCharacter : public ACharacter
{
    GENERATED_BODY()

public:
    AQuietAtlasCharacter();

protected:
    virtual void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) override;

    void MoveForward(float Value);
    void MoveRight(float Value);
    void Turn(float Value);
    void LookUp(float Value);

private:
    UPROPERTY(VisibleAnywhere, Category = "Camera")
    TObjectPtr<USpringArmComponent> CameraBoom;

    UPROPERTY(VisibleAnywhere, Category = "Camera")
    TObjectPtr<UCameraComponent> FollowCamera;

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
};
