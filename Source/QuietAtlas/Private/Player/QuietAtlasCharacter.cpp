#include "Player/QuietAtlasCharacter.h"
#include "Camera/CameraComponent.h"
#include "Character/CharacterConditionComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "GameFramework/Controller.h"
#include "Components/InputComponent.h"
#include "Interaction/PlayerInteractionComponent.h"
#include "Journal/FieldJournalComponent.h"
#include "PhysicsEngine/PhysicsHandleComponent.h"
#include "Save/PlayerSaveComponent.h"

AQuietAtlasCharacter::AQuietAtlasCharacter()
{
    PrimaryActorTick.bCanEverTick = false;
    bUseControllerRotationPitch = false;
    bUseControllerRotationYaw = false;
    bUseControllerRotationRoll = false;

    GetCharacterMovement()->bOrientRotationToMovement = true;
    GetCharacterMovement()->RotationRate = FRotator(0.0f, 540.0f, 0.0f);
    GetCharacterMovement()->JumpZVelocity = 650.0f;
    GetCharacterMovement()->AirControl = 0.25f;

    CameraBoom = CreateDefaultSubobject<USpringArmComponent>(TEXT("CameraBoom"));
    CameraBoom->SetupAttachment(GetRootComponent());
    CameraBoom->TargetArmLength = 350.0f;
    CameraBoom->bUsePawnControlRotation = true;

    FollowCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("FollowCamera"));
    FollowCamera->SetupAttachment(CameraBoom, USpringArmComponent::SocketName);
    FollowCamera->bUsePawnControlRotation = false;

    CharacterCondition = CreateDefaultSubobject<UCharacterConditionComponent>(TEXT("CharacterCondition"));
    PhysicsHandle = CreateDefaultSubobject<UPhysicsHandleComponent>(TEXT("PhysicsHandle"));
    InteractionComponent = CreateDefaultSubobject<UPlayerInteractionComponent>(TEXT("InteractionComponent"));
    SaveComponent = CreateDefaultSubobject<UPlayerSaveComponent>(TEXT("SaveComponent"));
    JournalComponent = CreateDefaultSubobject<UFieldJournalComponent>(TEXT("FieldJournalComponent"));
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

    if (IsValid(InteractionComponent))
    {
        PlayerInputComponent->BindAction(TEXT("Interact"), IE_Pressed,
            InteractionComponent, &UPlayerInteractionComponent::TryInteract);
    }

    if (IsValid(SaveComponent))
    {
        PlayerInputComponent->BindAction(TEXT("SaveGame"), IE_Pressed,
            SaveComponent, &UPlayerSaveComponent::SaveFromInput);
        PlayerInputComponent->BindAction(TEXT("LoadGame"), IE_Pressed,
            SaveComponent, &UPlayerSaveComponent::LoadFromInput);
    }
}

void AQuietAtlasCharacter::MoveForward(float Value)
{
    if (!Controller || FMath::IsNearlyZero(Value))
    {
        return;
    }
    const FRotator ControlRotation(0.0f, Controller->GetControlRotation().Yaw, 0.0f);
    AddMovementInput(FRotationMatrix(ControlRotation).GetUnitAxis(EAxis::X), Value);
}

void AQuietAtlasCharacter::MoveRight(float Value)
{
    if (!Controller || FMath::IsNearlyZero(Value))
    {
        return;
    }
    const FRotator ControlRotation(0.0f, Controller->GetControlRotation().Yaw, 0.0f);
    AddMovementInput(FRotationMatrix(ControlRotation).GetUnitAxis(EAxis::Y), Value);
}

void AQuietAtlasCharacter::Turn(float Value)
{
    AddControllerYawInput(Value);
}

void AQuietAtlasCharacter::LookUp(float Value)
{
    AddControllerPitchInput(Value);
}
