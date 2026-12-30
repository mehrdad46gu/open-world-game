#include "Journal/FieldJournalComponent.h"

UFieldJournalComponent::UFieldJournalComponent()
{
    PrimaryComponentTick.bCanEverTick = false;
}

bool UFieldJournalComponent::HasDiscovery(const FName DiscoveryId) const
{
    if (DiscoveryId.IsNone())
    {
        return false;
    }

    return Entries.ContainsByPredicate([DiscoveryId](const FQuietAtlasJournalEntry& Entry)
    {
        return Entry.DiscoveryId == DiscoveryId;
    });
}

bool UFieldJournalComponent::AddDiscovery(
    const FName DiscoveryId,
    const FText& Title,
    const FText& Description)
{
    if (DiscoveryId.IsNone() || Title.IsEmpty() || Description.IsEmpty() || HasDiscovery(DiscoveryId))
    {
        return false;
    }

    FQuietAtlasJournalEntry& Entry = Entries.AddDefaulted_GetRef();
    Entry.DiscoveryId = DiscoveryId;
    Entry.Title = Title;
    Entry.Description = Description;
    Entry.DiscoveredAtUtc = FDateTime::UtcNow();

    OnEntryAdded.Broadcast(DiscoveryId, Title);
    return true;
}

FText UFieldJournalComponent::GetLatestEntryTitle() const
{
    return Entries.Num() > 0 ? Entries.Last().Title : FText::GetEmpty();
}

FText UFieldJournalComponent::GetLatestEntryDescription() const
{
    return Entries.Num() > 0 ? Entries.Last().Description : FText::GetEmpty();
}

FQuietAtlasJournalSaveData UFieldJournalComponent::ExportSaveData() const
{
    FQuietAtlasJournalSaveData SaveData;
    SaveData.SchemaVersion = 1;
    SaveData.Entries = Entries;
    return SaveData;
}

bool UFieldJournalComponent::ImportSaveData(const FQuietAtlasJournalSaveData& SaveData)
{
    if (SaveData.SchemaVersion != 1)
    {
        return false;
    }

    TArray<FQuietAtlasJournalEntry> ImportedEntries;
    TSet<FName> SeenIds;

    for (const FQuietAtlasJournalEntry& Entry : SaveData.Entries)
    {
        if (Entry.DiscoveryId.IsNone()
            || Entry.Title.IsEmpty()
            || Entry.Description.IsEmpty()
            || SeenIds.Contains(Entry.DiscoveryId))
        {
            continue;
        }

        SeenIds.Add(Entry.DiscoveryId);
        ImportedEntries.Add(Entry);
    }

    Entries = MoveTemp(ImportedEntries);
    return true;
}
