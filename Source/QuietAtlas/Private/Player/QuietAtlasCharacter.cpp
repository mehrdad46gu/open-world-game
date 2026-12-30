#include "Player/QuietAtlasCharacter.h"

#include "Camera/CameraComponent.h"
#include "Character/CharacterConditionComponent.h"
#include "Components/InputComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/Controller.h"
#include "GameFramework/SpringArmComponent.h"
#include "Interaction/PlayerInteractionComponent.h"
#include "Journal/FieldJournalComponent.h"
#include "PhysicsEngine/PhysicsHandleComponent.h"
#include "Save/PlayerSaveComponent.h"

AQuietAtlasCharacter::AQuietAtlasCharacter()
{
    PrimaryActorTick.bCanEverTick = true;
    PrimaryActorTick.bStartWithTickEnabled = true;

    bUseControllerRotationPitch = false;
    bUseControllerRotationYaw = false;
    bUseControllerRotationRoll = false;

    UCharacterMovementComponent* Movement = GetCharacterMovement();
    Movement->bOrientRotationToMovement = true;
    Movement->RotationRate = FRotator(0.0f, 720.0f, 0.0f);
    Movement->JumpZVelocity = 560.0f;
    Movement->AirControl = 0.28f;
    Movement->MaxAcceleration = 1500.0f;
    Movement->BrakingDecelerationWalking = 1800.0f;
    Movement->GroundFriction = 8.0f;
    Movement->MaxWalkSpeed = WalkSpeed;
    Movement->MaxWalkSpeedCrouched = CrouchSpeed;
    Movement->GetNavAgentPropertiesRef().bCanCrouch = true;
    Movement->SetCrouchedHalfHeight(CrouchedCapsuleHalfHeight);

    CameraBoom = CreateDefaultSubobject<USpringArmComponent>(TEXT("CameraBoom"));
    CameraBoom->SetupAttachment(GetRootComponent());
    CameraBoom->TargetArmLength = 335.0f;
    CameraBoom->bUsePawnControlRotation = true;
    CameraBoom->bDoCollisionTest = true;
    CameraBoom->bEnableCameraLag = true;
    CameraBoom->CameraLagSpeed = 12.0f;
    CameraBoom->bEnableCameraRotationLag = true;
    CameraBoom->CameraRotationLagSpeed = 14.0f;

    FollowCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("FollowCamera"));
    FollowCamera->SetupAttachment(CameraBoom, USpringArmComponent::SocketName);
    FollowCamera->bUsePawnControlRotation = false;
    FollowCamera->SetFieldOfView(BaseCameraFOV);

    CharacterCondition = CreateDefaultSubobject<UCharacterConditionComponent>(TEXT("CharacterCondition"));
    PhysicsHandle = CreateDefaultSubobject<UPhysicsHandleComponent>(TEXT("PhysicsHandle"));
    InteractionComponent = CreateDefaultSubobject<UPlayerInteractionComponent>(TEXT("InteractionComponent"));
    SaveComponent = CreateDefaultSubobject<UPlayerSaveComponent>(TEXT("SaveComponent"));
    JournalComponent = CreateDefaultSubobject<UFieldJournalComponent>(TEXT("FieldJournalComponent"));

    CurrentStamina = MaximumStamina;
}

void AQuietAtlasCharacter::Tick(const float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);

    UpdateStamina(DeltaSeconds);

    if (IsValid(FollowCamera))
    {
        const float TargetFOV = bIsSprinting ? SprintCameraFOV : BaseCameraFOV;
        const float NewFOV = FMath::FInterpTo(
            FollowCamera->FieldOfView,
            TargetFOV,
            DeltaSeconds,
            CameraFOVInterpSpeed);
        FollowCamera->SetFieldOfView(NewFOV);
    }
}

void AQuietAtlasCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
    Super::SetupPlayerInputComponent(PlayerInputComponent);
    check(PlayerInputComponent);

    PlayerInputComponent->BindAxis(TEXT("MoveForward"), this, &AQuietAtlasCharacter::MoveForward);
    PlayerInputComponent->BindAxis(TEXT("MoveRight"), this, &AQuietAtlasCharacter::MoveRight);
    PlayerInputComponent->BindAxis(TEXT("Turn"), this, &AQuietAtlasCharacter::Turn);
    PlayerInputComponent->BindAxis(TEXT("LookUp"), this, &AQuietAtlasCharacter::LookUp);
    PlayerInputComponent->BindAction(TEXT("Jump"), IE_Pressed, this, &ACharacter::Jump);
    PlayerInputComponent->BindAction(TEXT("Jump"), IE_Released, this, &ACharacter::StopJumping);
    PlayerInputComponent->BindAction(TEXT("Sprint"), IE_Pressed, this, &AQuietAtlasCharacter::StartSprinting);
    PlayerInputComponent->BindAction(TEXT("Sprint"), IE_Released, this, &AQuietAtlasCharacter::StopSprinting);
    PlayerInputComponent->BindAction(TEXT("Crouch"), IE_Pressed, this, &AQuietAtlasCharacter::ToggleCrouch);

    if (IsValid(InteractionComponent))
    {
        PlayerInputComponent->BindAction(
            TEXT("Interact"),
            IE_Pressed,
            InteractionComponent,
            &UPlayerInteractionComponent::TryInteract);
    }

    if (IsValid(SaveComponent))
    {
        PlayerInputComponent->BindAction(
            TEXT("SaveGame"),
            IE_Pressed,
            SaveComponent,
            &UPlayerSaveComponent::SaveFromInput);
        PlayerInputComponent->BindAction(
            TEXT("LoadGame"),
            IE_Pressed,
            SaveComponent,
            &UPlayerSaveComponent::LoadFromInput);
    }
}

void AQuietAtlasCharacter::MoveForward(const float Value)
{
    if (!Controller || FMath::IsNearlyZero(Value))
    {
        return;
    }

    const FRotator ControlRotation(0.0f, Controller->GetControlRotation().Yaw, 0.0f);
    AddMovementInput(FRotationMatrix(ControlRotation).GetUnitAxis(EAxis::X), Value);
}

void AQuietAtlasCharacter::MoveRight(const float Value)
{
    if (!Controller || FMath::IsNearlyZero(Value))
    {
        return;
    }

    const FRotator ControlRotation(0.0f, Controller->GetControlRotation().Yaw, 0.0f);
    AddMovementInput(FRotationMatrix(ControlRotation).GetUnitAxis(EAxis::Y), Value);
}

void AQuietAtlasCharacter::Turn(const float Value)
{
    AddControllerYawInput(Value);
}

void AQuietAtlasCharacter::LookUp(const float Value)
{
    AddControllerPitchInput(Value);
}

void AQuietAtlasCharacter::StartSprinting()
{
    if (!bSprintExhausted && CurrentStamina > 1.0f && !IsCrouchingForGameplay())
    {
        bSprintInputHeld = true;
    }
}

void AQuietAtlasCharacter::StopSprinting()
{
    bSprintInputHeld = false;
    bSprintExhausted = false;
    SetSprintingState(false);

    if (GetWorld() != nullptr)
    {
        LastSprintStoppedAt = GetWorld()->GetTimeSeconds();
    }
}

void AQuietAtlasCharacter::ToggleCrouch()
{
    UCharacterMovementComponent* Movement = GetCharacterMovement();
    if (Movement == nullptr || !Movement->GetNavAgentPropertiesRef().bCanCrouch)
    {
        return;
    }

    if (Movement->IsCrouching())
    {
        UnCrouch();
        return;
    }

    StopSprinting();
    Crouch();
}

void AQuietAtlasCharacter::SetSprintingState(const bool bNewSprinting)
{
    if (bIsSprinting == bNewSprinting)
    {
        return;
    }

    bIsSprinting = bNewSprinting;

    if (UCharacterMovementComponent* Movement = GetCharacterMovement())
    {
        Movement->MaxWalkSpeed = bIsSprinting ? SprintSpeed : WalkSpeed;
    }

    if (!bIsSprinting && GetWorld() != nullptr)
    {
        LastSprintStoppedAt = GetWorld()->GetTimeSeconds();
    }
}

void AQuietAtlasCharacter::UpdateStamina(const float DeltaSeconds)
{
    if (MaximumStamina <= KINDA_SMALL_NUMBER || DeltaSeconds <= 0.0f)
    {
        CurrentStamina = FMath::Max(0.0f, MaximumStamina);
        SetSprintingState(false);
        return;
    }

    UCharacterMovementComponent* Movement = GetCharacterMovement();
    const bool bHasMovementSpeed = GetVelocity().SizeSquared2D() > FMath::Square(25.0f);
    const bool bCanSprintNow =
        bSprintInputHeld
        && !bSprintExhausted
        && !IsCrouchingForGameplay()
        && Movement != nullptr
        && Movement->IsMovingOnGround()
        && bHasMovementSpeed
        && CurrentStamina > 0.0f;

    if (bCanSprintNow)
    {
        SetSprintingState(true);
        CurrentStamina = FMath::Max(
            0.0f,
            CurrentStamina - SprintStaminaCostPerSecond * DeltaSeconds);

        if (CurrentStamina <= KINDA_SMALL_NUMBER)
        {
            CurrentStamina = 0.0f;
            bSprintExhausted = true;
            SetSprintingState(false);
        }

        return;
    }

    SetSprintingState(false);

    if (GetWorld() != nullptr
        && GetWorld()->GetTimeSeconds() >= LastSprintStoppedAt + StaminaRecoveryDelay)
    {
        CurrentStamina = FMath::Min(
            MaximumStamina,
            CurrentStamina + StaminaRecoveryPerSecond * DeltaSeconds);
    }
}

float AQuietAtlasCharacter::GetStaminaFraction() const
{
    if (MaximumStamina <= KINDA_SMALL_NUMBER)
    {
        return 0.0f;
    }

    return FMath::Clamp(CurrentStamina / MaximumStamina, 0.0f, 1.0f);
}

bool AQuietAtlasCharacter::IsCrouchingForGameplay() const
{
    const UCharacterMovementComponent* Movement = GetCharacterMovement();
    return Movement != nullptr && Movement->IsCrouching();
}
