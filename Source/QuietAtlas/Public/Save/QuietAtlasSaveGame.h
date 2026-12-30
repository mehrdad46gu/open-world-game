#pragma once
#include "CoreMinimal.h"
#include "GameFramework/SaveGame.h"
#include "Character/CharacterConditionComponent.h"
#include "Journal/FieldJournalComponent.h"
#include "QuietAtlasSaveGame.generated.h"

/** Versioned local save data for the player's first playable state. */
UCLASS()
class QUIETATLAS_API UQuietAtlasSaveGame : public USaveGame
{
    GENERATED_BODY()

public:
    static constexpr int32 CurrentSaveVersion = 1;

    UPROPERTY(VisibleAnywhere, SaveGame, Category = "Save")
    int32 SaveVersion = CurrentSaveVersion;

    UPROPERTY(VisibleAnywhere, SaveGame, Category = "Save")
    FVector PlayerLocation = FVector::ZeroVector;

    UPROPERTY(VisibleAnywhere, SaveGame, Category = "Save")
    FRotator PlayerActorRotation = FRotator::ZeroRotator;

    UPROPERTY(VisibleAnywhere, SaveGame, Category = "Save")
    FRotator PlayerControlRotation = FRotator::ZeroRotator;

    UPROPERTY(VisibleAnywhere, SaveGame, Category = "Save")
    FCharacterConditionSaveData CharacterConditionData;

    UPROPERTY(VisibleAnywhere, SaveGame, Category = "Save")
    FQuietAtlasJournalSaveData JournalData;

    UPROPERTY(VisibleAnywhere, SaveGame, Category = "Save")
    FDateTime SavedAtUtc;
};
