#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "CharacterConditionComponent.generated.h"

UENUM(BlueprintType)
enum class ECharacterBodyRegion : uint8
{
    LeftHand UMETA(DisplayName = "Left Hand"),
    RightHand UMETA(DisplayName = "Right Hand")
};

UENUM(BlueprintType)
enum class ECharacterConditionLevel : uint8
{
    Normal UMETA(DisplayName = "Normal"),
    Limited UMETA(DisplayName = "Limited"),
    Unavailable UMETA(DisplayName = "Unavailable")
};

UENUM(BlueprintType)
enum class ECharacterActionRequirement : uint8
{
    AnyUsableHand UMETA(DisplayName = "Any Usable Hand"),
    BothHands UMETA(DisplayName = "Both Hands"),
    LeftHand UMETA(DisplayName = "Left Hand"),
    RightHand UMETA(DisplayName = "Right Hand")
};

USTRUCT(BlueprintType)
struct FCharacterConditionRecord
{
    GENERATED_BODY()

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Character|Condition")
    ECharacterBodyRegion Region = ECharacterBodyRegion::LeftHand;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Character|Condition", meta = (ClampMin = "0.0", ClampMax = "1.0"))
    float FunctionalValue = 1.0f;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Character|Condition")
    FName ReasonId = NAME_None;
};

USTRUCT(BlueprintType)
struct FCharacterConditionSnapshot
{
    GENERATED_BODY()

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Character|Condition")
    TArray<FCharacterConditionRecord> Regions;
};

USTRUCT(BlueprintType)
struct FCharacterConditionSaveEntry
{
    GENERATED_BODY()

    // Stable identifiers (for example: "left_hand") are used instead of enum ordinals.
    UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame, Category = "Save")
    FName RegionId = NAME_None;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame, Category = "Save", meta = (ClampMin = "0.0", ClampMax = "1.0"))
    float FunctionalValue = 1.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame, Category = "Save")
    FName ReasonId = NAME_None;
};

USTRUCT(BlueprintType)
struct FCharacterConditionSaveData
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame, Category = "Save")
    int32 SchemaVersion = 1;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame, Category = "Save")
    TArray<FCharacterConditionSaveEntry> Regions;
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_FIVE_PARAMS(
    FOnCharacterConditionChanged,
    ECharacterBodyRegion, Region,
    float, PreviousValue,
    float, NewValue,
    ECharacterConditionLevel, PreviousLevel,
    ECharacterConditionLevel, NewLevel);

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnCharacterConditionStateRestored);

/**
 * Owns the functional state of individual body regions.
 * This component contains gameplay data only; UI and animation are consumers.
 */
UCLASS(ClassGroup = (Character), meta = (BlueprintSpawnableComponent))
class QUIETATLAS_API UCharacterConditionComponent : public UActorComponent
{
    GENERATED_BODY()

public:
    UCharacterConditionComponent();

    UFUNCTION(BlueprintPure, Category = "Character|Condition")
    float GetFunctionalValue(ECharacterBodyRegion Region) const;

    UFUNCTION(BlueprintPure, Category = "Character|Condition")
    ECharacterConditionLevel GetConditionLevel(ECharacterBodyRegion Region) const;

    UFUNCTION(BlueprintPure, Category = "Character|Condition")
    bool CanUseHand(ECharacterBodyRegion Region) const;

    UFUNCTION(BlueprintPure, Category = "Character|Condition")
    bool CanPerformAction(ECharacterActionRequirement Requirement) const;

    /**
     * Sets a hand's normalized functional value.
     * Returns false for invalid input or when neither the value nor reason changed.
     * Finite values are clamped to [0, 1]; non-finite values are rejected.
     */
    UFUNCTION(BlueprintCallable, Category = "Character|Condition")
    bool SetFunctionalValue(ECharacterBodyRegion Region, float NewValue, FName ReasonId = NAME_None);

    UFUNCTION(BlueprintPure, Category = "Character|Condition")
    FCharacterConditionSnapshot GetConditionSnapshot() const;

    UFUNCTION(BlueprintPure, Category = "Character|Condition|Save")
    FCharacterConditionSaveData ExportSaveData() const;

    /**
     * Imports schema version 1. Unknown region IDs and invalid numeric entries
     * are ignored. Missing known regions use their default full value.
     */
    UFUNCTION(BlueprintCallable, Category = "Character|Condition|Save")
    bool ImportSaveData(const FCharacterConditionSaveData& SaveData);

    UPROPERTY(BlueprintAssignable, Category = "Character|Condition|Events")
    FOnCharacterConditionChanged OnConditionChanged;

    UPROPERTY(BlueprintAssignable, Category = "Character|Condition|Events")
    FOnCharacterConditionStateRestored OnConditionStateRestored;

protected:
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Character|Condition", meta = (ClampMin = "0.01", ClampMax = "1.0", UIMin = "0.01", UIMax = "1.0"))
    float NormalConditionThreshold = 0.70f;

private:
    UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Character|Condition", meta = (AllowPrivateAccess = "true"))
    TArray<FCharacterConditionRecord> Conditions;

    static bool IsKnownRegion(ECharacterBodyRegion Region);
    static FName GetStableRegionId(ECharacterBodyRegion Region);

    const FCharacterConditionRecord* FindCondition(ECharacterBodyRegion Region) const;
    FCharacterConditionRecord* FindCondition(ECharacterBodyRegion Region);
};
