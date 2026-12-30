#include "Character/CharacterConditionComponent.h"

#include "Math/UnrealMathUtility.h"

namespace
{
    constexpr int32 CharacterConditionSaveSchemaVersion = 1;
    constexpr float DefaultNormalConditionThreshold = 0.70f;
}

UCharacterConditionComponent::UCharacterConditionComponent()
{
    PrimaryComponentTick.bCanEverTick = false;

    FCharacterConditionRecord LeftHand;
    LeftHand.Region = ECharacterBodyRegion::LeftHand;
    LeftHand.FunctionalValue = 1.0f;
    Conditions.Add(LeftHand);

    FCharacterConditionRecord RightHand;
    RightHand.Region = ECharacterBodyRegion::RightHand;
    RightHand.FunctionalValue = 1.0f;
    Conditions.Add(RightHand);
}

bool UCharacterConditionComponent::IsKnownRegion(const ECharacterBodyRegion Region)
{
    switch (Region)
    {
    case ECharacterBodyRegion::LeftHand:
    case ECharacterBodyRegion::RightHand:
        return true;

    default:
        return false;
    }
}

FName UCharacterConditionComponent::GetStableRegionId(const ECharacterBodyRegion Region)
{
    switch (Region)
    {
    case ECharacterBodyRegion::LeftHand:
        return FName(TEXT("left_hand"));

    case ECharacterBodyRegion::RightHand:
        return FName(TEXT("right_hand"));

    default:
        return NAME_None;
    }
}

const FCharacterConditionRecord* UCharacterConditionComponent::FindCondition(const ECharacterBodyRegion Region) const
{
    for (const FCharacterConditionRecord& Condition : Conditions)
    {
        if (Condition.Region == Region)
        {
            return &Condition;
        }
    }

    return nullptr;
}

FCharacterConditionRecord* UCharacterConditionComponent::FindCondition(const ECharacterBodyRegion Region)
{
    for (FCharacterConditionRecord& Condition : Conditions)
    {
        if (Condition.Region == Region)
        {
            return &Condition;
        }
    }

    return nullptr;
}

float UCharacterConditionComponent::GetFunctionalValue(const ECharacterBodyRegion Region) const
{
    const FCharacterConditionRecord* Condition = FindCondition(Region);
    return Condition != nullptr ? Condition->FunctionalValue : 0.0f;
}

ECharacterConditionLevel UCharacterConditionComponent::GetConditionLevel(const ECharacterBodyRegion Region) const
{
    if (!IsKnownRegion(Region))
    {
        return ECharacterConditionLevel::Unavailable;
    }

    const float FunctionalValue = GetFunctionalValue(Region);
    if (FunctionalValue <= 0.0f)
    {
        return ECharacterConditionLevel::Unavailable;
    }

    const float ConfiguredThreshold = FMath::IsFinite(NormalConditionThreshold)
        ? NormalConditionThreshold
        : DefaultNormalConditionThreshold;
    const float SafeThreshold = FMath::Clamp(ConfiguredThreshold, KINDA_SMALL_NUMBER, 1.0f);

    return FunctionalValue >= SafeThreshold
        ? ECharacterConditionLevel::Normal
        : ECharacterConditionLevel::Limited;
}

bool UCharacterConditionComponent::CanUseHand(const ECharacterBodyRegion Region) const
{
    return IsKnownRegion(Region) && GetFunctionalValue(Region) > 0.0f;
}

bool UCharacterConditionComponent::CanPerformAction(const ECharacterActionRequirement Requirement) const
{
    switch (Requirement)
    {
    case ECharacterActionRequirement::AnyUsableHand:
        return CanUseHand(ECharacterBodyRegion::LeftHand)
            || CanUseHand(ECharacterBodyRegion::RightHand);

    case ECharacterActionRequirement::BothHands:
        return CanUseHand(ECharacterBodyRegion::LeftHand)
            && CanUseHand(ECharacterBodyRegion::RightHand);

    case ECharacterActionRequirement::LeftHand:
        return CanUseHand(ECharacterBodyRegion::LeftHand);

    case ECharacterActionRequirement::RightHand:
        return CanUseHand(ECharacterBodyRegion::RightHand);

    default:
        return false;
    }
}

bool UCharacterConditionComponent::SetFunctionalValue(
    const ECharacterBodyRegion Region,
    const float NewValue,
    const FName ReasonId)
{
    if (!IsKnownRegion(Region) || !FMath::IsFinite(NewValue))
    {
        return false;
    }

    FCharacterConditionRecord* Condition = FindCondition(Region);
    if (Condition == nullptr)
    {
        return false;
    }

    const float ClampedValue = FMath::Clamp(NewValue, 0.0f, 1.0f);
    const float PreviousValue = Condition->FunctionalValue;
    const FName PreviousReasonId = Condition->ReasonId;

    if (FMath::IsNearlyEqual(PreviousValue, ClampedValue, KINDA_SMALL_NUMBER)
        && PreviousReasonId == ReasonId)
    {
        return false;
    }

    const ECharacterConditionLevel PreviousLevel = GetConditionLevel(Region);

    Condition->FunctionalValue = ClampedValue;
    Condition->ReasonId = ReasonId;

    const ECharacterConditionLevel NewLevel = GetConditionLevel(Region);
    OnConditionChanged.Broadcast(
        Region,
        PreviousValue,
        ClampedValue,
        PreviousLevel,
        NewLevel);

    return true;
}

FCharacterConditionSnapshot UCharacterConditionComponent::GetConditionSnapshot() const
{
    FCharacterConditionSnapshot Snapshot;
    Snapshot.Regions = Conditions;
    return Snapshot;
}

FCharacterConditionSaveData UCharacterConditionComponent::ExportSaveData() const
{
    FCharacterConditionSaveData SaveData;
    SaveData.SchemaVersion = CharacterConditionSaveSchemaVersion;
    SaveData.Regions.Reserve(Conditions.Num());

    for (const FCharacterConditionRecord& Condition : Conditions)
    {
        FCharacterConditionSaveEntry& Entry = SaveData.Regions.AddDefaulted_GetRef();
        Entry.RegionId = GetStableRegionId(Condition.Region);
        Entry.FunctionalValue = Condition.FunctionalValue;
        Entry.ReasonId = Condition.ReasonId;
    }

    return SaveData;
}

bool UCharacterConditionComponent::ImportSaveData(const FCharacterConditionSaveData& SaveData)
{
    if (SaveData.SchemaVersion != CharacterConditionSaveSchemaVersion)
    {
        return false;
    }

    // Build a fresh, valid state first so import is atomic from consumers' perspective.
    TArray<FCharacterConditionRecord> ImportedConditions;

    FCharacterConditionRecord LeftHand;
    LeftHand.Region = ECharacterBodyRegion::LeftHand;
    LeftHand.FunctionalValue = 1.0f;
    ImportedConditions.Add(LeftHand);

    FCharacterConditionRecord RightHand;
    RightHand.Region = ECharacterBodyRegion::RightHand;
    RightHand.FunctionalValue = 1.0f;
    ImportedConditions.Add(RightHand);

    bool bSawLeftHand = false;
    bool bSawRightHand = false;

    for (const FCharacterConditionSaveEntry& Entry : SaveData.Regions)
    {
        if (!FMath::IsFinite(Entry.FunctionalValue))
        {
            continue;
        }

        ECharacterBodyRegion Region;
        if (Entry.RegionId == GetStableRegionId(ECharacterBodyRegion::LeftHand))
        {
            Region = ECharacterBodyRegion::LeftHand;
            if (bSawLeftHand)
            {
                continue;
            }
            bSawLeftHand = true;
        }
        else if (Entry.RegionId == GetStableRegionId(ECharacterBodyRegion::RightHand))
        {
            Region = ECharacterBodyRegion::RightHand;
            if (bSawRightHand)
            {
                continue;
            }
            bSawRightHand = true;
        }
        else
        {
            // Unknown stable IDs are intentionally ignored for forward compatibility.
            continue;
        }

        for (FCharacterConditionRecord& Condition : ImportedConditions)
        {
            if (Condition.Region == Region)
            {
                Condition.FunctionalValue = FMath::Clamp(Entry.FunctionalValue, 0.0f, 1.0f);
                Condition.ReasonId = Entry.ReasonId;
                break;
            }
        }
    }

    Conditions = MoveTemp(ImportedConditions);
    OnConditionStateRestored.Broadcast();
    return true;
}
