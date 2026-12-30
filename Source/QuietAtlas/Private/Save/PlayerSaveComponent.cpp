#include "Save/PlayerSaveComponent.h"

#include "Character/CharacterConditionComponent.h"
#include "GameFramework/Controller.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PawnMovementComponent.h"
#include "Interaction/PlayerInteractionComponent.h"
#include "Journal/FieldJournalComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Save/QuietAtlasSaveGame.h"

namespace
{
    bool IsFiniteVector(const FVector& Value)
    {
        return FMath::IsFinite(Value.X)
            && FMath::IsFinite(Value.Y)
            && FMath::IsFinite(Value.Z);
    }

    bool IsFiniteRotator(const FRotator& Value)
    {
        return FMath::IsFinite(Value.Pitch)
            && FMath::IsFinite(Value.Yaw)
            && FMath::IsFinite(Value.Roll);
    }
}

UPlayerSaveComponent::UPlayerSaveComponent()
{
    PrimaryComponentTick.bCanEverTick = false;
}

void UPlayerSaveComponent::BeginPlay()
{
    Super::BeginPlay();

    if (AActor* Owner = GetOwner())
    {
        ConditionComponent = Owner->FindComponentByClass<UCharacterConditionComponent>();
        JournalComponent = Owner->FindComponentByClass<UFieldJournalComponent>();
        InteractionComponent = Owner->FindComponentByClass<UPlayerInteractionComponent>();
    }
}

bool UPlayerSaveComponent::HasSaveData() const
{
    return !SlotName.IsNone()
        && UGameplayStatics::DoesSaveGameExist(SlotName.ToString(), UserIndex);
}

void UPlayerSaveComponent::CompleteOperation(const bool bSucceeded, const FText& Message)
{
    OnSaveOperationCompleted.Broadcast(bSucceeded, Message);
}

bool UPlayerSaveComponent::SaveToSlot()
{
    AActor* Owner = GetOwner();
    APawn* OwnerPawn = Cast<APawn>(Owner);

    if (!IsValid(Owner) || !IsValid(OwnerPawn)
        || !IsValid(ConditionComponent) || !IsValid(JournalComponent) || SlotName.IsNone())
    {
        CompleteOperation(false, NSLOCTEXT("QuietAtlas", "SaveUnavailable", "Save failed: player or save data is unavailable."));
        return false;
    }

    UQuietAtlasSaveGame* SaveObject = Cast<UQuietAtlasSaveGame>(
        UGameplayStatics::CreateSaveGameObject(UQuietAtlasSaveGame::StaticClass()));

    if (!IsValid(SaveObject))
    {
        CompleteOperation(false, NSLOCTEXT("QuietAtlas", "SaveCreateFailed", "Save failed: could not create save data."));
        return false;
    }

    if (IsValid(InteractionComponent))
    {
        InteractionComponent->DropHeldObject();
    }

    SaveObject->SaveVersion = UQuietAtlasSaveGame::CurrentSaveVersion;
    SaveObject->PlayerLocation = Owner->GetActorLocation();
    SaveObject->PlayerActorRotation = Owner->GetActorRotation();

    if (AController* Controller = OwnerPawn->GetController())
    {
        SaveObject->PlayerControlRotation = Controller->GetControlRotation();
    }
    else
    {
        SaveObject->PlayerControlRotation = SaveObject->PlayerActorRotation;
    }

    SaveObject->CharacterConditionData = ConditionComponent->ExportSaveData();
    SaveObject->JournalData = JournalComponent->ExportSaveData();
    SaveObject->SavedAtUtc = FDateTime::UtcNow();

    const bool bSaved = UGameplayStatics::SaveGameToSlot(
        SaveObject,
        SlotName.ToString(),
        UserIndex);

    CompleteOperation(
        bSaved,
        bSaved
            ? NSLOCTEXT("QuietAtlas", "SaveSucceeded", "Game saved.")
            : NSLOCTEXT("QuietAtlas", "SaveFailed", "Save failed: storage could not write the file."));

    return bSaved;
}

bool UPlayerSaveComponent::LoadFromSlot()
{
    AActor* Owner = GetOwner();
    APawn* OwnerPawn = Cast<APawn>(Owner);

    if (!IsValid(Owner) || !IsValid(OwnerPawn)
        || !IsValid(ConditionComponent) || !IsValid(JournalComponent) || SlotName.IsNone())
    {
        CompleteOperation(false, NSLOCTEXT("QuietAtlas", "LoadUnavailable", "Load failed: player or save data is unavailable."));
        return false;
    }

    if (!HasSaveData())
    {
        CompleteOperation(false, NSLOCTEXT("QuietAtlas", "NoSaveFound", "No saved game was found."));
        return false;
    }

    UQuietAtlasSaveGame* SaveObject = Cast<UQuietAtlasSaveGame>(
        UGameplayStatics::LoadGameFromSlot(SlotName.ToString(), UserIndex));

    if (!IsValid(SaveObject))
    {
        CompleteOperation(false, NSLOCTEXT("QuietAtlas", "LoadReadFailed", "Load failed: save data could not be read."));
        return false;
    }

    if (SaveObject->SaveVersion != UQuietAtlasSaveGame::CurrentSaveVersion
        || SaveObject->CharacterConditionData.SchemaVersion != 1
        || SaveObject->JournalData.SchemaVersion != 1
        || !IsFiniteVector(SaveObject->PlayerLocation)
        || !IsFiniteRotator(SaveObject->PlayerActorRotation)
        || !IsFiniteRotator(SaveObject->PlayerControlRotation))
    {
        CompleteOperation(false, NSLOCTEXT("QuietAtlas", "SaveInvalid", "Load failed: save version or data is invalid."));
        return false;
    }

    if (!ConditionComponent->ImportSaveData(SaveObject->CharacterConditionData)
        || !JournalComponent->ImportSaveData(SaveObject->JournalData))
    {
        CompleteOperation(false, NSLOCTEXT("QuietAtlas", "RestoreDataFailed", "Load failed: player data could not be restored."));
        return false;
    }

    if (!Owner->SetActorLocationAndRotation(
        SaveObject->PlayerLocation,
        SaveObject->PlayerActorRotation,
        false,
        nullptr,
        ETeleportType::TeleportPhysics))
    {
        CompleteOperation(false, NSLOCTEXT("QuietAtlas", "RestorePositionFailed", "Load failed: player position could not be restored."));
        return false;
    }

    if (IsValid(InteractionComponent))
    {
        InteractionComponent->DropHeldObject();
    }

    if (UPawnMovementComponent* Movement = OwnerPawn->GetMovementComponent())
    {
        Movement->StopMovementImmediately();
    }

    if (AController* Controller = OwnerPawn->GetController())
    {
        Controller->SetControlRotation(SaveObject->PlayerControlRotation);
    }

    CompleteOperation(true, NSLOCTEXT("QuietAtlas", "LoadSucceeded", "Game loaded."));
    return true;
}

void UPlayerSaveComponent::SaveFromInput()
{
    SaveToSlot();
}

void UPlayerSaveComponent::LoadFromInput()
{
    LoadFromSlot();
}
