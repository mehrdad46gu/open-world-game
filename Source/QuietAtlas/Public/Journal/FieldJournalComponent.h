#pragma once
#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "FieldJournalComponent.generated.h"

USTRUCT(BlueprintType)
struct FQuietAtlasJournalEntry
{
    GENERATED_BODY()

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, SaveGame, Category = "Journal")
    FName DiscoveryId = NAME_None;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, SaveGame, Category = "Journal")
    FText Title;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, SaveGame, Category = "Journal")
    FText Description;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, SaveGame, Category = "Journal")
    FDateTime DiscoveredAtUtc;
};

USTRUCT(BlueprintType)
struct FQuietAtlasJournalSaveData
{
    GENERATED_BODY()

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, SaveGame, Category = "Journal")
    int32 SchemaVersion = 1;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, SaveGame, Category = "Journal")
    TArray<FQuietAtlasJournalEntry> Entries;
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(
    FQuietAtlasJournalEntryAdded,
    FName, DiscoveryId,
    FText, Title);

/** Stores discoveries by stable ID and rejects duplicate entries. */
UCLASS(ClassGroup = (Gameplay), meta = (BlueprintSpawnableComponent))
class QUIETATLAS_API UFieldJournalComponent : public UActorComponent
{
    GENERATED_BODY()

public:
    UFieldJournalComponent();

    UFUNCTION(BlueprintCallable, Category = "Journal")
    bool AddDiscovery(FName DiscoveryId, const FText& Title, const FText& Description);

    UFUNCTION(BlueprintPure, Category = "Journal")
    bool HasDiscovery(FName DiscoveryId) const;

    UFUNCTION(BlueprintPure, Category = "Journal")
    int32 GetEntryCount() const { return Entries.Num(); }

    UFUNCTION(BlueprintPure, Category = "Journal")
    FText GetLatestEntryTitle() const;

    UFUNCTION(BlueprintPure, Category = "Journal")
    FText GetLatestEntryDescription() const;

    UFUNCTION(BlueprintPure, Category = "Journal|Save")
    FQuietAtlasJournalSaveData ExportSaveData() const;

    UFUNCTION(BlueprintCallable, Category = "Journal|Save")
    bool ImportSaveData(const FQuietAtlasJournalSaveData& SaveData);

    UPROPERTY(BlueprintAssignable, Category = "Journal|Events")
    FQuietAtlasJournalEntryAdded OnEntryAdded;

private:
    UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, SaveGame, Category = "Journal", meta = (AllowPrivateAccess = "true"))
    TArray<FQuietAtlasJournalEntry> Entries;
};
